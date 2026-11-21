//! Original Windows GS dependencies; installs no global tools or game code.
use anyhow::{Result, ensure};
use runtime_bridge::{ContextPaths, gs_windows};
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
    ensure!(
        args.len() == 2,
        "usage: prepare_gs_windows --pins | PROJECT ARCHIVE_DIRECTORY"
    );
    let cancel = Arc::new(AtomicBool::new(false));
    let signal = cancel.clone();
    ctrlc::set_handler(move || signal.store(true, Ordering::Relaxed))?;
    let ctx = ContextPaths::new(&PathBuf::from(&args[0]), None)?;
    let built = gs_windows::prepare(&ctx, &PathBuf::from(&args[1]), &cancel)?;
    println!("{}", serde_json::to_string_pretty(&built)?);
    Ok(())
}
