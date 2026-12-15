//! Own every build-tool descendant from creation through completion.
//! The initial thread stays suspended until the process belongs to our job.
use anyhow::{Context, Result, ensure};
use std::{
    ffi::OsString,
    mem::{MaybeUninit, size_of},
    os::windows::{
        ffi::OsStringExt,
        io::{AsRawHandle, FromRawHandle, OwnedHandle},
        process::{ChildExt, CommandExt},
    },
    path::Path,
    process::{Child, Command, ExitStatus},
    ptr::{null, null_mut},
    sync::atomic::{AtomicBool, Ordering},
    thread,
    time::{Duration, Instant},
};
use windows_sys::Win32::{
    Foundation::{WAIT_OBJECT_0, WAIT_TIMEOUT},
    System::{
        JobObjects::{
            AssignProcessToJobObject, CreateJobObjectW, IsProcessInJob,
            JOB_OBJECT_LIMIT_KILL_ON_JOB_CLOSE, JOBOBJECT_BASIC_ACCOUNTING_INFORMATION,
            JOBOBJECT_BASIC_PROCESS_ID_LIST, JOBOBJECT_EXTENDED_LIMIT_INFORMATION,
            JobObjectBasicAccountingInformation, JobObjectBasicProcessIdList,
            JobObjectExtendedLimitInformation, QueryInformationJobObject, SetInformationJobObject,
            TerminateJobObject,
        },
        Threading::{
            CREATE_SUSPENDED, OpenProcess, PROCESS_QUERY_LIMITED_INFORMATION, PROCESS_SYNCHRONIZE,
            PROCESS_TERMINATE, QueryFullProcessImageNameW, ResumeThread, TerminateProcess,
            WaitForSingleObject,
        },
    },
};

#[repr(C)]
struct JobProcessIds {
    assigned: u32,
    listed: u32,
    ids: [usize; 16],
}

const _: () = assert!(
    std::mem::offset_of!(JobProcessIds, ids)
        == std::mem::offset_of!(JOBOBJECT_BASIC_PROCESS_ID_LIST, ProcessIdList)
);

struct Job(OwnedHandle);
impl Job {
    fn new() -> Result<Self> {
        // SAFETY: no name/security descriptor; the returned handle is owned.
        let raw = unsafe { CreateJobObjectW(null(), null()) };
        ensure!(
            !raw.is_null(),
            "Cannot create build job: {}",
            std::io::Error::last_os_error()
        );
        // SAFETY: CreateJobObjectW returned a fresh, non-null owned handle.
        let job = Self(unsafe { OwnedHandle::from_raw_handle(raw) });
        // SAFETY: this Win32 POD structure accepts zero for all unused limits.
        let mut limits: JOBOBJECT_EXTENDED_LIMIT_INFORMATION = unsafe { std::mem::zeroed() };
        limits.BasicLimitInformation.LimitFlags = JOB_OBJECT_LIMIT_KILL_ON_JOB_CLOSE;
        // SAFETY: handle is live; buffer size/type matches the information class.
        let ok = unsafe {
            SetInformationJobObject(
                job.0.as_raw_handle(),
                JobObjectExtendedLimitInformation,
                (&limits as *const JOBOBJECT_EXTENDED_LIMIT_INFORMATION).cast(),
                size_of::<JOBOBJECT_EXTENDED_LIMIT_INFORMATION>() as u32,
            )
        };
        ensure!(
            ok != 0,
            "Cannot configure build job: {}",
            std::io::Error::last_os_error()
        );
        Ok(job)
    }
    fn assign(&self, child: &Child) -> Result<()> {
        // SAFETY: both handles remain owned/live; child has not run user code.
        let ok = unsafe { AssignProcessToJobObject(self.0.as_raw_handle(), child.as_raw_handle()) };
        ensure!(
            ok != 0,
            "Cannot assign suspended build process: {}",
            std::io::Error::last_os_error()
        );
        Ok(())
    }
    fn active(&self) -> Result<u32> {
        let mut info = MaybeUninit::<JOBOBJECT_BASIC_ACCOUNTING_INFORMATION>::uninit();
        // SAFETY: correctly sized output, read only after API success.
        let ok = unsafe {
            QueryInformationJobObject(
                self.0.as_raw_handle(),
                JobObjectBasicAccountingInformation,
                info.as_mut_ptr().cast(),
                size_of::<JOBOBJECT_BASIC_ACCOUNTING_INFORMATION>() as u32,
                null_mut(),
            )
        };
        ensure!(
            ok != 0,
            "Cannot query build job: {}",
            std::io::Error::last_os_error()
        );
        // SAFETY: the successful query initialized the complete structure.
        Ok(unsafe { info.assume_init() }.ActiveProcesses)
    }
    fn process_ids(&self) -> Option<JobProcessIds> {
        let mut list = JobProcessIds {
            assigned: 0,
            listed: 0,
            ids: [0; 16],
        };
        // SAFETY: this buffer follows the Win32 layout with 16 PID slots.
        let complete = unsafe {
            QueryInformationJobObject(
                self.0.as_raw_handle(),
                JobObjectBasicProcessIdList,
                (&mut list as *mut JobProcessIds).cast(),
                size_of::<JobProcessIds>() as u32,
                null_mut(),
            )
        };
        (complete != 0 && list.assigned == list.listed && list.listed as usize <= list.ids.len())
            .then_some(list)
    }

    fn open_member(&self, pid: u32, access: u32) -> Option<OwnedHandle> {
        // SAFETY: the non-inheritable handle is used only after checking
        // membership on that same handle, which also guards against PID reuse.
        let raw = unsafe { OpenProcess(access, 0, pid) };
        if raw.is_null() {
            return None;
        }
        // SAFETY: the handle is fresh and non-null.
        let process = unsafe { OwnedHandle::from_raw_handle(raw) };
        let mut owned = 0;
        // SAFETY: both handles are live and owned is valid writable storage.
        if unsafe { IsProcessInJob(process.as_raw_handle(), self.0.as_raw_handle(), &mut owned) }
            == 0
            || owned == 0
        {
            return None;
        }
        Some(process)
    }

    fn optional_helper(&self, expected: &Path) -> Option<OwnedHandle> {
        let list = self.process_ids()?;
        if list.listed != 1 {
            return None;
        }
        let pid = u32::try_from(list.ids[0]).ok()?;
        let process = self.open_member(
            pid,
            PROCESS_QUERY_LIMITED_INFORMATION | PROCESS_TERMINATE | PROCESS_SYNCHRONIZE,
        )?;
        // Linker children can be reported with an 8.3 directory name.
        let image = std::fs::canonicalize(Path::new(&process_image(&process)?)).ok()?;
        (rea_launcher::paths::simplify_extended_length(&image) == expected).then_some(process)
    }

    fn describe_members(&self) -> String {
        let Some(list) = self.process_ids() else {
            return match self.active() {
                Ok(count) => format!("{count} active, process list unavailable"),
                Err(_) => "process list unavailable".into(),
            };
        };
        let mut members = Vec::new();
        for &id in &list.ids[..list.listed as usize] {
            let image = u32::try_from(id)
                .ok()
                .and_then(|pid| {
                    self.open_member(pid, PROCESS_QUERY_LIMITED_INFORMATION | PROCESS_SYNCHRONIZE)
                })
                .and_then(|process| {
                    // SAFETY: the verified member handle has synchronize access.
                    if unsafe { WaitForSingleObject(process.as_raw_handle(), 0) } == WAIT_TIMEOUT {
                        return process_image(&process);
                    }
                    None
                });
            let detail = match image {
                Some(path) => format!("PID {id} {path:?}"),
                None => format!("PID {id} (live image unavailable)"),
            };
            members.push(detail);
        }
        format!(
            "{} reported member(s) [{}]",
            list.listed,
            members.join(", ")
        )
    }

    fn wait_empty(&self, limit: Duration) -> Result<bool> {
        let until = Instant::now() + limit;
        loop {
            if self.active()? == 0 {
                return Ok(true);
            }
            if Instant::now() >= until {
                return Ok(false);
            }
            thread::sleep(Duration::from_millis(10));
        }
    }
    fn stop(&self) -> Result<()> {
        // SAFETY: only our private job and its descendants are terminated.
        let ok = unsafe { TerminateJobObject(self.0.as_raw_handle(), 1) };
        ensure!(
            ok != 0,
            "Cannot terminate build job: {}",
            std::io::Error::last_os_error()
        );
        Ok(())
    }
}

fn process_image(process: &OwnedHandle) -> Option<OsString> {
    let mut image = vec![0u16; 32_768];
    let mut length = image.len() as u32;
    // SAFETY: the buffer capacity and the writable length match the API.
    if unsafe {
        QueryFullProcessImageNameW(process.as_raw_handle(), 0, image.as_mut_ptr(), &mut length)
    } == 0
    {
        return None;
    }
    Some(OsString::from_wide(&image[..length as usize]))
}

fn reap(child: &mut Child) -> Result<()> {
    let until = Instant::now() + Duration::from_secs(5);
    loop {
        if child.try_wait()?.is_some() {
            child.wait()?;
            return Ok(());
        }
        ensure!(
            Instant::now() < until,
            "Build root did not exit after termination"
        );
        thread::sleep(Duration::from_millis(10));
    }
}

pub(crate) fn run(
    command: &mut Command,
    timeout: Option<Duration>,
    cancel: &AtomicBool,
    optional_helper: Option<&Path>,
) -> Result<ExitStatus> {
    let job = Job::new()?;
    command.creation_flags(CREATE_SUSPENDED);
    let mut child = command
        .spawn()
        .with_context(|| format!("Cannot start {:?}", command.get_program()))?;
    let outcome = (|| {
        job.assign(&child)?;
        let started = Instant::now();
        let check_limit = || -> Result<()> {
            ensure!(
                !cancel.load(Ordering::Relaxed)
                    && timeout.is_none_or(|limit| started.elapsed() < limit),
                "Process stopped (interrupted or time limit reached)"
            );
            Ok(())
        };
        // The caller can be cancelled while preparing the command.
        check_limit()?;
        // SAFETY: std owns the suspended main thread, borrowed for this call.
        let suspended = unsafe { ResumeThread(child.main_thread_handle().as_raw_handle()) };
        ensure!(
            suspended != u32::MAX,
            "Cannot resume build process: {}",
            std::io::Error::last_os_error()
        );
        ensure!(
            suspended == 1,
            "Build main thread has an unexpected suspend count"
        );
        let mut drain_until = None;
        let mut stopping_helper: Option<OwnedHandle> = None;
        loop {
            check_limit()?;
            if let Some(status) = child.try_wait()? {
                let drained = || -> Result<bool> {
                    Ok(job.active()? == 0
                        && stopping_helper.as_ref().is_none_or(|process| {
                            // SAFETY: the retained handle has synchronize access.
                            (unsafe { WaitForSingleObject(process.as_raw_handle(), 0) })
                                == WAIT_OBJECT_0
                        }))
                };
                if drained()? {
                    child.wait()?;
                    check_limit()?;
                    if stopping_helper.is_some() {
                        eprintln!("Stopped the MSVC telemetry helper after the native build");
                    }
                    return Ok(status);
                }
                let deadline =
                    drain_until.get_or_insert_with(|| Instant::now() + Duration::from_secs(1));
                if Instant::now() >= *deadline {
                    let helper = if status.success() && stopping_helper.is_none() {
                        optional_helper.and_then(|expected| job.optional_helper(expected))
                    } else {
                        None
                    };
                    check_limit()?;
                    // SAFETY: the same handle proved identity and job membership.
                    if let Some(process) = helper.filter(|process| unsafe {
                        TerminateProcess(process.as_raw_handle(), 1) != 0
                    }) {
                        stopping_helper = Some(process);
                        *deadline = Instant::now() + Duration::from_secs(5);
                    } else {
                        // The last process can exit during the identity check.
                        ensure!(
                            drained()?,
                            "Build root exited with active descendants (root PID {}, {status}): {}",
                            child.id(),
                            job.describe_members()
                        );
                    }
                }
            }
            thread::sleep(Duration::from_millis(25));
        }
    })();
    if outcome.is_err() {
        // Attempt every cleanup even if an earlier operation fails. Direct kill
        // also handles assignment failure while the child is still suspended.
        let stopped = job.stop();
        let _ = child.kill();
        let reaped = reap(&mut child);
        let drained = job.wait_empty(Duration::from_secs(5));
        stopped.context("Windows build-tree cleanup failed")?;
        reaped?;
        ensure!(
            drained?,
            "Build descendants remained active after termination"
        );
    }
    outcome
    // Closing the non-inheritable job handle is the last RAII backstop.
}

#[cfg(test)]
mod tests {
    use super::*;
    use std::{
        fs,
        path::{Path, PathBuf},
        sync::Arc,
        time::{SystemTime, UNIX_EPOCH},
    };
    use windows_sys::Win32::{
        Foundation::{ERROR_ACCESS_DENIED, ERROR_SHARING_VIOLATION},
        System::Threading::GetExitCodeProcess,
    };

    const FIXTURE: &str = "windows_process::tests::child_fixture";
    const ROOT_ENV: &str = "PS2_OWN_PROCESS_FIXTURE_DIR";
    const MODE_ENV: &str = "PS2_OWN_PROCESS_FIXTURE_MODE";
    const ROLE_ENV: &str = "PS2_OWN_PROCESS_FIXTURE_ROLE";
    const SHORT_HELPER_ENV: &str = "PS2_RELOADED_TEST_SHORT_HELPER_PATH";

    fn requires_short_helper(mode: &str) -> bool {
        mode == "helper" && std::env::var_os(SHORT_HELPER_ENV).is_some()
    }

    fn fixture_command(root: &Path, mode: &str, role: &str) -> Result<Command> {
        let executable = match (mode, role) {
            ("helper" | "helper-and-orphan" | "cancel-helper", "leaf") => {
                root.join("selected/vctip.exe")
            }
            ("same-name", "leaf") => root.join("other/vctip.exe"),
            _ => std::env::current_exe().with_context(|| {
                format!(
                    "Cannot locate own {mode}/{role} process fixture: {}",
                    root.display()
                )
            })?,
        };
        let executable = if role == "leaf" && requires_short_helper(mode) {
            PathBuf::from(crate::gs_windows::cmake_path(&executable)?)
        } else {
            executable
        };
        let mut command = Command::new(executable);
        command
            .args([FIXTURE, "--exact", "--ignored", "--nocapture"])
            .current_dir(root)
            .env(ROOT_ENV, root)
            .env(MODE_ENV, mode)
            .env(ROLE_ENV, role);
        Ok(command)
    }
    fn wait_file(path: &Path) -> Result<()> {
        let until = Instant::now() + Duration::from_secs(20);
        while !path
            .try_exists()
            .with_context(|| format!("Cannot inspect own process handshake: {}", path.display()))?
        {
            ensure!(
                Instant::now() < until,
                "Own process fixture handshake timed out"
            );
            thread::sleep(Duration::from_millis(10));
        }
        Ok(())
    }
    #[test]
    #[ignore = "Executed only as an owned child fixture by the process-tree tests"]
    fn child_fixture() -> Result<()> {
        let root =
            PathBuf::from(std::env::var_os(ROOT_ENV).context("Missing owned fixture directory")?);
        let mode = std::env::var(MODE_ENV)?;
        let role = std::env::var(ROLE_ENV)?;
        if matches!(role.as_str(), "leaf" | "extra") {
            rea_launcher::fsx::write_atomic(
                &root.join(format!("{role}.pid")),
                std::process::id().to_string(),
            )?;
            wait_file(&root.join("leaf-stop"))?;
        } else {
            ensure!(role == "root", "Unknown process fixture role");
            rea_launcher::fsx::write_atomic(
                &root.join("root.pid"),
                std::process::id().to_string(),
            )?;
            let mut leaf = fixture_command(&root, &mode, "leaf")?.spawn()?;
            if mode == "helper-and-orphan" {
                let mut extra = fixture_command(&root, &mode, "extra")?.spawn()?;
                // Deliberately leave this owned grandchild running too.
                ensure!(extra.try_wait()?.is_none(), "Extra fixture exited too soon");
            }
            wait_file(&root.join("observed"))?;
            if matches!(mode.as_str(), "normal" | "failure") {
                fs::write(root.join("leaf-stop"), "stop")?;
            }
            if matches!(mode.as_str(), "normal" | "failure" | "cancel" | "deadline") {
                ensure!(leaf.wait()?.success(), "Own leaf failed");
            }
            ensure!(mode != "failure", "Intentional own fixture failure");
        }
        Ok(())
    }
    fn observe(root: PathBuf, cancel: Arc<AtomicBool>, mode: String) -> Result<Vec<OwnedHandle>> {
        let mut files = vec!["root.pid", "leaf.pid"];
        if mode == "helper-and-orphan" {
            files.push("extra.pid");
        }
        let mut handles = Vec::new();
        for name in files {
            wait_file(&root.join(name))?;
            let pid = fs::read_to_string(root.join(name))
                .with_context(|| {
                    format!(
                        "Cannot read own process handshake: {}",
                        root.join(name).display()
                    )
                })?
                .parse::<u32>()?;
            // SAFETY: observation only; these PIDs came from this owned fixture.
            let raw = unsafe {
                OpenProcess(
                    PROCESS_QUERY_LIMITED_INFORMATION | PROCESS_SYNCHRONIZE,
                    0,
                    pid,
                )
            };
            ensure!(
                !raw.is_null(),
                "Cannot observe live own process: {}",
                std::io::Error::last_os_error()
            );
            // SAFETY: OpenProcess returned a newly owned, non-null handle.
            handles.push(unsafe { OwnedHandle::from_raw_handle(raw) });
        }
        if requires_short_helper(&mode) {
            let image = PathBuf::from(
                process_image(&handles[1]).context("Cannot read the owned helper process image")?,
            );
            let expected = root.join("selected/vctip.exe").canonicalize()?;
            ensure!(
                image
                    .components()
                    .any(|name| name.as_os_str().to_string_lossy().contains('~'))
                    && rea_launcher::paths::simplify_extended_length(&image)
                        != rea_launcher::paths::simplify_extended_length(&expected)
                    && image.canonicalize()? == expected,
                "The owned helper did not launch through its 8.3 alias"
            );
            eprintln!("Observed the owned telemetry helper through its 8.3 path");
        }
        fs::write(root.join("observed"), "ready").with_context(|| {
            format!("Cannot publish own process observation: {}", root.display())
        })?;
        if mode == "cancel" {
            cancel.store(true, Ordering::Relaxed);
        }
        if mode == "cancel-helper" {
            // SAFETY: the root handle has synchronize access and is owned here.
            let stopped = unsafe { WaitForSingleObject(handles[0].as_raw_handle(), 5_000) };
            ensure!(stopped == WAIT_OBJECT_0, "Root did not exit before cancel");
            cancel.store(true, Ordering::Relaxed);
        }
        Ok(handles)
    }
    fn exercise(mode: &str) -> Result<()> {
        let root = Path::new(env!("CARGO_MANIFEST_DIR"))
            .join("../../.work/windows-process-tests")
            .join(format!(
                "{}-{}-{mode} espaço d'água",
                std::process::id(),
                SystemTime::now().duration_since(UNIX_EPOCH)?.as_nanos()
            ));
        fs::create_dir_all(&root)
            .with_context(|| format!("Cannot create own process fixture: {}", root.display()))?;
        let helper = if matches!(
            mode,
            "helper" | "same-name" | "helper-and-orphan" | "cancel-helper"
        ) {
            let selected = root.join("selected");
            fs::create_dir(&selected)?;
            let helper = selected.join("vctip.exe");
            fs::copy(std::env::current_exe()?, &helper)?;
            if mode == "same-name" {
                let other = root.join("other");
                fs::create_dir(&other)?;
                fs::copy(&helper, other.join("vctip.exe"))?;
            }
            Some(rea_launcher::paths::simplify_extended_length(
                &helper.canonicalize()?,
            ))
        } else {
            None
        };
        let cancel = Arc::new(AtomicBool::new(false));
        let observer = {
            let root = root.clone();
            let cancel = cancel.clone();
            let mode = mode.to_owned();
            thread::spawn(move || observe(root, cancel, mode))
        };
        let mut command = fixture_command(&root, mode, "root")?;
        let outcome = crate::run_logged_inner(
            &mut command,
            &root.join("process.log"),
            Some(Duration::from_secs(if mode == "deadline" { 5 } else { 15 })),
            &cancel,
            helper.as_deref(),
        );
        let handles = observer
            .join()
            .map_err(|_| anyhow::anyhow!("Own process observer panicked"))?
            .with_context(|| format!("Own process observer failed: {}", root.display()))?;
        for (index, handle) in handles.iter().enumerate() {
            let mut exit = 259u32; // STILL_ACTIVE
            // SAFETY: handles were acquired while both own processes were live.
            let ok = unsafe { GetExitCodeProcess(handle.as_raw_handle(), &mut exit) };
            ensure!(
                ok != 0 && exit != 259,
                "Owned process is still active after run_logged returned"
            );
            if mode == "helper" {
                ensure!(exit == index as u32, "Unexpected optional helper exit");
            }
            // SAFETY: the observer opened a synchronize handle while the process was alive.
            let signaled = unsafe { WaitForSingleObject(handle.as_raw_handle(), 5_000) };
            ensure!(
                signaled == WAIT_OBJECT_0,
                "Fixture process did not signal exit"
            );
        }
        if matches!(mode, "normal" | "helper") {
            ensure!(outcome?.success(), "Normal process tree failed");
        } else if mode == "failure" {
            ensure!(!outcome?.success(), "Nonzero root status was lost");
        } else if mode == "cancel-helper" {
            let error = outcome.expect_err("Cancelled drain was accepted");
            ensure!(format!("{error:#}").contains("interrupted or time limit reached"));
        } else if mode == "helper-and-orphan" {
            let error = outcome.expect_err("A second surviving process was accepted");
            let report = format!("{error:#}");
            let leaf = fs::read_to_string(root.join("leaf.pid"))?;
            let extra = fs::read_to_string(root.join("extra.pid"))?;
            ensure!(report.contains("2 reported member(s)"), "{report}");
            ensure!(report.contains(&format!("PID {leaf} ")), "{report}");
            ensure!(report.contains(&format!("PID {extra} ")), "{report}");
            ensure!(report.contains("vctip.exe"), "{report}");
        } else {
            ensure!(
                outcome.is_err(),
                "Interrupted or orphaned process tree was accepted"
            );
        }
        drop(handles);
        // Windows can briefly retain the copied executable's image mapping.
        // Retry removal only after confirming the owned processes have exited.
        let until = Instant::now() + Duration::from_secs(3);
        loop {
            match fs::remove_dir_all(&root) {
                Err(error)
                    if Instant::now() < until
                        && error.raw_os_error().is_some_and(|code| {
                            matches!(code as u32, ERROR_ACCESS_DENIED | ERROR_SHARING_VIOLATION)
                        }) =>
                {
                    thread::sleep(Duration::from_millis(50));
                }
                result => {
                    return result.with_context(|| {
                        format!(
                            "Cannot remove exited own process fixture: {}",
                            root.display()
                        )
                    });
                }
            }
        }
    }
    #[test]
    fn normal_tree_completes_and_all_handles_report_exit() -> Result<()> {
        exercise("normal")
    }
    #[test]
    fn nonzero_root_status_is_preserved() -> Result<()> {
        exercise("failure")
    }
    #[test]
    fn cancellation_stops_root_and_grandchild() -> Result<()> {
        exercise("cancel")
    }
    #[test]
    fn deadline_stops_root_and_grandchild() -> Result<()> {
        exercise("deadline")
    }
    #[test]
    fn successful_root_cannot_leave_a_live_grandchild() -> Result<()> {
        exercise("orphan")
    }
    #[test]
    fn successful_root_can_finish_after_stopping_the_selected_helper() -> Result<()> {
        exercise("helper")
    }
    #[test]
    fn successful_root_cannot_leave_same_named_helper_from_another_path() -> Result<()> {
        exercise("same-name")
    }
    #[test]
    fn selected_helper_does_not_allow_an_unrelated_survivor() -> Result<()> {
        exercise("helper-and-orphan")
    }
    #[test]
    fn cancellation_during_drain_keeps_the_build_failed() -> Result<()> {
        exercise("cancel-helper")
    }
}
