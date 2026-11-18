//! Developer-only experimental build. Never executes a game or changes its receipt.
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
        println!(
            "usage: build_gs_runner PROJECT PINNED_PCSX2_ARCHIVE GAME_ID [STATE_DIRECTORY [SPU2_BACKEND]]"
        );
        return ExitCode::SUCCESS;
    }
    if !(3..=5).contains(&args.len())
        || args
            .iter()
            .any(|arg| arg.to_string_lossy().starts_with('-'))
    {
        eprintln!(
            "usage: build_gs_runner PROJECT PINNED_PCSX2_ARCHIVE GAME_ID [STATE_DIRECTORY [SPU2_BACKEND]]"
        );
        return ExitCode::from(2);
    }
    let result = (|| -> anyhow::Result<_> {
        let cancel = Arc::new(AtomicBool::new(false));
        let signal = cancel.clone();
        ctrlc::set_handler(move || signal.store(true, Ordering::Relaxed))?;
        let ctx =
            runtime_bridge::ContextPaths::new(Path::new(&args[0]), args.get(3).map(Path::new))?;
        let id = args[2]
            .to_str()
            .ok_or_else(|| anyhow::anyhow!("Game id must be UTF-8"))?;
        let audio = args
            .get(4)
            .map(|value| {
                value
                    .to_str()
                    .ok_or_else(|| anyhow::anyhow!("SPU2 backend must be UTF-8"))
            })
            .transpose()?
            .unwrap_or("web-recomp");
        runtime_bridge::gs_runner::build_with_spu2(
            &ctx,
            Path::new(&args[1]),
            id,
            runtime_bridge::gs_backend::Backend::native_for(std::env::consts::OS)?,
            runtime_bridge::spu2::Backend::parse(audio)?,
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
