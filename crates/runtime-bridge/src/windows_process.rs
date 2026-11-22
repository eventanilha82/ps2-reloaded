//! Own every build-tool descendant from creation through completion.
//! The initial thread stays suspended until the process belongs to our job.
use anyhow::{Context, Result, bail, ensure};
use std::{
    mem::{MaybeUninit, size_of},
    os::windows::{
        io::{AsRawHandle, FromRawHandle, OwnedHandle},
        process::{ChildExt, CommandExt},
    },
    process::{Child, Command, ExitStatus},
    ptr::{null, null_mut},
    sync::atomic::{AtomicBool, Ordering},
    thread,
    time::{Duration, Instant},
};
use windows_sys::Win32::System::{
    JobObjects::{
        AssignProcessToJobObject, CreateJobObjectW, JOB_OBJECT_LIMIT_KILL_ON_JOB_CLOSE,
        JOBOBJECT_BASIC_ACCOUNTING_INFORMATION, JOBOBJECT_EXTENDED_LIMIT_INFORMATION,
        JobObjectBasicAccountingInformation, JobObjectExtendedLimitInformation,
        QueryInformationJobObject, SetInformationJobObject, TerminateJobObject,
    },
    Threading::{CREATE_SUSPENDED, ResumeThread},
};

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
) -> Result<ExitStatus> {
    let job = Job::new()?;
    command.creation_flags(CREATE_SUSPENDED);
    let mut child = command
        .spawn()
        .with_context(|| format!("Cannot start {:?}", command.get_program()))?;
    let outcome = (|| {
        job.assign(&child)?;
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
        let started = Instant::now();
        loop {
            if let Some(status) = child.try_wait()? {
                ensure!(
                    job.wait_empty(Duration::from_secs(1))?,
                    "Build root exited with active descendants"
                );
                child.wait()?;
                return Ok(status);
            }
            if cancel.load(Ordering::Relaxed)
                || timeout.is_some_and(|limit| started.elapsed() >= limit)
            {
                bail!("Process stopped (interrupted or time limit reached)");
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
    use windows_sys::Win32::System::Threading::{
        GetExitCodeProcess, OpenProcess, PROCESS_QUERY_LIMITED_INFORMATION,
    };

    const FIXTURE: &str = "windows_process::tests::child_fixture";
    const ROOT_ENV: &str = "PS2_OWN_PROCESS_FIXTURE_DIR";
    const MODE_ENV: &str = "PS2_OWN_PROCESS_FIXTURE_MODE";
    const ROLE_ENV: &str = "PS2_OWN_PROCESS_FIXTURE_ROLE";

    fn fixture_command(root: &Path, mode: &str, role: &str) -> Result<Command> {
        let executable = std::env::current_exe().with_context(|| {
            format!(
                "Cannot locate own {mode}/{role} process fixture: {}",
                root.display()
            )
        })?;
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
        if std::env::var(ROLE_ENV)? == "leaf" {
            rea_launcher::fsx::write_atomic(
                &root.join("leaf.pid"),
                std::process::id().to_string(),
            )?;
            wait_file(&root.join("leaf-stop"))?;
        } else {
            rea_launcher::fsx::write_atomic(
                &root.join("root.pid"),
                std::process::id().to_string(),
            )?;
            let mut leaf = fixture_command(&root, &mode, "leaf")?.spawn()?;
            wait_file(&root.join("observed"))?;
            if matches!(mode.as_str(), "normal" | "failure") {
                fs::write(root.join("leaf-stop"), "stop")?;
            }
            if mode != "orphan" {
                ensure!(leaf.wait()?.success(), "Own leaf failed");
            }
            ensure!(mode != "failure", "Intentional own fixture failure");
        }
        Ok(())
    }
    fn observe(root: PathBuf, cancel: Arc<AtomicBool>, mode: String) -> Result<Vec<OwnedHandle>> {
        wait_file(&root.join("root.pid"))?;
        wait_file(&root.join("leaf.pid"))?;
        let mut handles = Vec::new();
        for name in ["root.pid", "leaf.pid"] {
            let pid = fs::read_to_string(root.join(name))
                .with_context(|| {
                    format!(
                        "Cannot read own process handshake: {}",
                        root.join(name).display()
                    )
                })?
                .parse::<u32>()?;
            // SAFETY: observation only; these PIDs came from this owned fixture.
            let raw = unsafe { OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION, 0, pid) };
            ensure!(
                !raw.is_null(),
                "Cannot observe live own process: {}",
                std::io::Error::last_os_error()
            );
            // SAFETY: OpenProcess returned a newly owned, non-null handle.
            handles.push(unsafe { OwnedHandle::from_raw_handle(raw) });
        }
        fs::write(root.join("observed"), "ready").with_context(|| {
            format!("Cannot publish own process observation: {}", root.display())
        })?;
        if mode == "cancel" {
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
        let cancel = Arc::new(AtomicBool::new(false));
        let observer = {
            let root = root.clone();
            let cancel = cancel.clone();
            let mode = mode.to_owned();
            thread::spawn(move || observe(root, cancel, mode))
        };
        let mut command = fixture_command(&root, mode, "root")?;
        let outcome = crate::run_logged(
            &mut command,
            &root.join("process.log"),
            Some(Duration::from_secs(if mode == "deadline" { 5 } else { 15 })),
            &cancel,
        );
        let handles = observer
            .join()
            .map_err(|_| anyhow::anyhow!("Own process observer panicked"))?
            .with_context(|| format!("Own process observer failed: {}", root.display()))?;
        for handle in &handles {
            let mut exit = 259u32; // STILL_ACTIVE
            // SAFETY: handles were acquired while both own processes were live.
            let ok = unsafe { GetExitCodeProcess(handle.as_raw_handle(), &mut exit) };
            ensure!(
                ok != 0 && exit != 259,
                "Owned process is still active after run_logged returned"
            );
        }
        if mode == "normal" {
            ensure!(outcome?.success(), "Normal process tree failed");
        } else if mode == "failure" {
            ensure!(!outcome?.success(), "Nonzero root status was lost");
        } else {
            ensure!(
                outcome.is_err(),
                "Interrupted or orphaned process tree was accepted"
            );
        }
        drop(handles);
        // Only this fresh own fixture, after both handles prove exit.
        fs::remove_dir_all(&root).with_context(|| {
            format!(
                "Cannot remove exited own process fixture: {}",
                root.display()
            )
        })?;
        Ok(())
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
}
