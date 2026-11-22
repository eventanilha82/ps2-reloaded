//! Original Windows GS dependencies; installs no global tools or game code.
use anyhow::{Result, ensure};
use runtime_bridge::{ContextPaths, gs_component, gs_windows, native_tools, sdl_windows};
use std::{
    path::PathBuf,
    sync::{
        Arc,
        atomic::{AtomicBool, Ordering},
    },
};
fn main() -> Result<()> {
    let args: Vec<_> = std::env::args_os().skip(1).collect();
    if args.len() == 1 && args[0] == "--pins" {
        println!("{}", serde_json::to_string_pretty(&gs_windows::recipe()?)?);
        return Ok(());
    }
    if args.len() == 1 && args[0] == "--sdl-pins" {
        println!("{}", serde_json::to_string_pretty(&sdl_windows::recipe()?)?);
        return Ok(());
    }
    ensure!(
        args.len() == 3 && args[0] == "--sdl"
            || args.len() == 2
            || (args.len() == 4 && args[0] == "--component"),
        "usage: prepare_gs_windows --pins | --sdl-pins | --recompilers PROJECT | --sdl PROJECT ARCHIVE_DIRECTORY | PROJECT ARCHIVE_DIRECTORY | --component PROJECT GS_ARCHIVE DEPENDENCY_ARCHIVES"
    );
    let cancel = Arc::new(AtomicBool::new(false));
    let signal = cancel.clone();
    ctrlc::set_handler(move || signal.store(true, Ordering::Relaxed))?;
    if args.len() == 2 && args[0] == "--recompilers" {
        let ctx = ContextPaths::new(&PathBuf::from(&args[1]), None)?;
        println!(
            "{}",
            serde_json::to_string_pretty(&native_tools::prepare_windows(&ctx, &cancel)?)?
        );
        return Ok(());
    }
    if args.len() == 3 {
        let ctx = ContextPaths::new(&PathBuf::from(&args[1]), None)?;
        println!(
            "{}",
            serde_json::to_string_pretty(&sdl_windows::prepare(
                &ctx,
                &PathBuf::from(&args[2]),
                &cancel
            )?)?
        );
        return Ok(());
    }
    if args.len() == 4 {
        let ctx = ContextPaths::new(&PathBuf::from(&args[1]), None)?;
        let built = gs_component::build_windows(
            &ctx,
            &PathBuf::from(&args[2]),
            &PathBuf::from(&args[3]),
            &cancel,
        )?;
        println!("{}", serde_json::to_string_pretty(&built)?);
        return Ok(());
    }
    let ctx = ContextPaths::new(&PathBuf::from(&args[0]), None)?;
    let built = gs_windows::prepare(&ctx, &PathBuf::from(&args[1]), &cancel)?;
    println!("{}", serde_json::to_string_pretty(&built)?);
    Ok(())
}
