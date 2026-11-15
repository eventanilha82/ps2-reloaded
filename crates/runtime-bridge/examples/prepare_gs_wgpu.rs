//! Development preparation only; does not build or run a game.
use std::{path::Path, process::ExitCode};

fn main() -> ExitCode {
    let args: Vec<_> = std::env::args_os().skip(1).collect();
    if args.len() == 1 && args[0] == "--help" {
        println!("usage: prepare_gs_wgpu PROJECT PINNED_PCSX2_SOURCE");
        return ExitCode::SUCCESS;
    }
    if args.len() != 2
        || args
            .iter()
            .any(|arg| arg.to_string_lossy().starts_with('-'))
    {
        eprintln!("usage: prepare_gs_wgpu PROJECT PINNED_PCSX2_SOURCE");
        return ExitCode::from(2);
    }
    let result = runtime_bridge::ContextPaths::new(Path::new(&args[0]), None)
        .and_then(|ctx| runtime_bridge::gs_wgpu::prepare_resources(&ctx, Path::new(&args[1])));
    match result {
        Ok(directory) => {
            println!("{}", directory.display());
            ExitCode::SUCCESS
        }
        Err(error) => {
            eprintln!("{error:#}");
            ExitCode::FAILURE
        }
    }
}
