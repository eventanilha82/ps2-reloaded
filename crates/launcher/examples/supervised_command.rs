//! CI adapter for the existing Windows build Job; it never opens a game itself.
#[cfg(windows)]
#[path = "support/stage_interrupt.rs"]
mod stage_interrupt;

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
    let (args, observe) = if args
        .first()
        .is_some_and(|arg| arg == "--cancel-on-prepared-stage")
    {
        let root = args
            .get(1)
            .context("Missing owned native build directory")?;
        (&args[2..], Some(PathBuf::from(root)))
    } else {
        (&args[..], None)
    };
    ensure!(
        args.len() >= 4,
        "usage: supervised_command [--cancel-on-prepared-stage ROOT] LOG TIMEOUT CWD COMMAND [ARGS...]"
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
    let log = PathBuf::from(&args[0]);
    let timeout = Duration::from_secs(seconds);
    let mut result = if let Some(root) = observe {
        let stage =
            stage_interrupt::interrupt_after_prepare(&root, &mut command, &log, timeout, &cancel)?;
        serde_json::json!({"stage": stage, "cancelled_after_prepare": true})
    } else {
        let status = runtime_bridge::run_logged(&mut command, &log, Some(timeout), &cancel)?;
        serde_json::json!({"exit": status.code()})
    };
    result["root_reaped"] = true.into();
    result["tree_closed"] = true.into();
    result["supervisor"] = "native-build-job".into();
    println!("{result}");
    Ok(())
}

#[cfg(not(windows))]
fn main() -> std::process::ExitCode {
    eprintln!(
        "This CI adapter requires native Windows; POSIX proofs use their existing bounded runner."
    );
    std::process::ExitCode::from(2)
}
