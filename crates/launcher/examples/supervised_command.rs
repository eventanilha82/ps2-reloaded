//! CI adapter for the existing Windows build Job; it never opens a game itself.
#[cfg(windows)]
fn main() -> anyhow::Result<()> {
    use anyhow::{Context, ensure};
    use std::{
        path::PathBuf,
        process::Command,
        sync::{
            Arc,
            atomic::{AtomicBool, Ordering},
        },
        time::Duration,
    };
    let args: Vec<_> = std::env::args_os().skip(1).collect();
    ensure!(
        args.len() >= 4,
        "usage: supervised_command LOG TIMEOUT CWD COMMAND [ARGS...]"
    );
    let seconds: u64 = args[1].to_str().context("Timeout must be UTF-8")?.parse()?;
    ensure!(
        seconds > 0 && seconds <= 1200,
        "Timeout must be 1..1200 seconds"
    );
    let cancel = Arc::new(AtomicBool::new(false));
    let signal = cancel.clone();
    ctrlc::set_handler(move || signal.store(true, Ordering::Relaxed))?;
    let mut command = Command::new(&args[3]);
    command
        .args(&args[4..])
        .current_dir(PathBuf::from(&args[2]));
    let status = runtime_bridge::run_logged(
        &mut command,
        &PathBuf::from(&args[0]),
        Some(Duration::from_secs(seconds)),
        &cancel,
    )?;
    println!(
        "{}",
        serde_json::json!({"exit": status.code(),
        "root_reaped": true, "tree_closed": true, "supervisor": "native-build-job"})
    );
    Ok(())
}

#[cfg(not(windows))]
fn main() -> std::process::ExitCode {
    eprintln!(
        "This CI adapter requires native Windows; POSIX proofs use their existing bounded runner."
    );
    std::process::ExitCode::from(2)
}
