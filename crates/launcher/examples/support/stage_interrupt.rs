use anyhow::{Context, Result, ensure};
use std::{
    collections::BTreeSet,
    fs,
    path::{Path, PathBuf},
    process::Command,
    sync::atomic::{AtomicBool, Ordering},
    time::{Duration, Instant},
};

fn stages(root: &Path) -> Result<BTreeSet<PathBuf>> {
    Ok(fs::read_dir(root)?
        .map(|entry| entry.map(|entry| entry.path()))
        .collect::<std::io::Result<_>>()?)
}

pub fn interrupt_after_prepare(
    root: &Path,
    command: &mut Command,
    log: &Path,
    timeout: Duration,
    parent_cancel: &AtomicBool,
) -> Result<PathBuf> {
    let known = stages(root)?;
    let stop = AtomicBool::new(false);
    let done = AtomicBool::new(false);
    let observation = timeout
        .checked_sub(Duration::from_secs(15))
        .context("Native preparation observation needs time before its deadline")?;
    std::thread::scope(|scope| -> Result<PathBuf> {
        let observer = scope.spawn(|| -> Result<PathBuf> {
            let result = (|| {
                let until = Instant::now() + observation;
                while Instant::now() < until {
                    ensure!(
                        !parent_cancel.load(Ordering::Relaxed),
                        "Own proof interrupted"
                    );
                    ensure!(
                        !done.load(Ordering::Relaxed),
                        "Build exited before native preparation could be interrupted"
                    );
                    for stage in stages(root)?.difference(&known) {
                        if stage.join("native-host.cmake").is_file() {
                            return Ok(stage.clone());
                        }
                    }
                    std::thread::sleep(Duration::from_millis(10));
                }
                anyhow::bail!("Own cancellation did not observe actual native preparation")
            })();
            stop.store(true, Ordering::Relaxed);
            result
        });
        let outcome = runtime_bridge::run_logged(command, log, Some(timeout), &stop);
        done.store(true, Ordering::Relaxed);
        let stage = observer
            .join()
            .map_err(|_| anyhow::anyhow!("Own native-preparation observer panicked"))??;
        let error = outcome.err().context("Interrupted build was accepted")?;
        ensure!(
            format!("{error:#}").contains("interrupted or time limit"),
            "Unexpected interrupted build outcome: {error:#}"
        );
        Ok(stage)
    })
}

#[cfg(all(test, unix))]
mod tests {
    use super::*;

    #[test]
    fn interrupts_a_new_stage_and_ignores_prepared_old_stages() -> Result<()> {
        let stamp = std::time::SystemTime::now()
            .duration_since(std::time::UNIX_EPOCH)?
            .as_nanos();
        let root = std::env::temp_dir().join(format!(
            "reloaded-stage-proof-{}-{stamp}",
            std::process::id()
        ));
        fs::create_dir(&root)?;
        let result = (|| {
            fs::create_dir(root.join("old"))?;
            fs::write(root.join("old/native-host.cmake"), "owned old stage")?;
            let mut command = Command::new("sh");
            command.args([
                "-c",
                "set -e; mkdir \"$1/new\"; echo prepared; : > \"$1/new/native-host.cmake\"; sleep 30",
                "own-stage",
            ]);
            command.arg(&root);
            let log = root.join("command.log");
            let stage = interrupt_after_prepare(
                &root,
                &mut command,
                &log,
                Duration::from_secs(20),
                &AtomicBool::new(false),
            )?;
            assert_eq!(stage, root.join("new"));
            assert_eq!(fs::read_to_string(log)?.trim(), "prepared");
            Ok(())
        })();
        let cleanup = fs::remove_dir_all(root);
        result.and_then(|_| cleanup.map_err(Into::into))
    }
}
