//! Developer build only; never starts a game or opens a window.
use std::{
    path::Path,
    process::ExitCode,
    sync::{
        Arc,
        atomic::{AtomicBool, Ordering},
    },
};
fn main() -> ExitCode {
    let args: Vec<_> = std::env::args_os().skip(1).collect();
    if args.len() == 1 && args[0] == "--help" {
        println!("usage: build_gs_native PROJECT PINNED_PCSX2_ARCHIVE");
        return ExitCode::SUCCESS;
    }
    if args.len() != 2 || args.iter().any(|a| a.to_string_lossy().starts_with('-')) {
        eprintln!("usage: build_gs_native PROJECT PINNED_PCSX2_ARCHIVE");
        return ExitCode::from(2);
    }
    let result = (|| -> anyhow::Result<_> {
        let cancel = Arc::new(AtomicBool::new(false));
        let signal = cancel.clone();
        ctrlc::set_handler(move || signal.store(true, Ordering::Relaxed))?;
        let ctx = runtime_bridge::ContextPaths::new(Path::new(&args[0]), None)?;
        runtime_bridge::gs_component::build_for_backend(
            &ctx,
            Path::new(&args[1]),
            runtime_bridge::gs_backend::Backend::native_for(std::env::consts::OS)?,
            &cancel,
        )
    })();
    match result {
        Ok(build) => {
            println!(
                "{}",
                serde_json::to_string_pretty(&build).expect("serializable paths")
            );
            ExitCode::SUCCESS
        }
        Err(error) => {
            eprintln!("{error:#}");
            ExitCode::FAILURE
        }
    }
}
