//! Prepare the pinned GS sources for native backend development; no GPU or game.
use anyhow::{Result, ensure};
use runtime_bridge::{ContextPaths, gs_source};
use std::{path::PathBuf, sync::atomic::AtomicBool};

fn main() -> Result<()> {
    let args: Vec<_> = std::env::args_os().collect();
    ensure!(
        args.len() == 3,
        "usage: prepare_gs_source PROJECT SOURCE_ARCHIVE"
    );
    let ctx = ContextPaths::new(&PathBuf::from(&args[1]), None)?;
    let source = gs_source::prepare(&ctx, &PathBuf::from(&args[2]), &AtomicBool::new(false))?;
    println!("{}", serde_json::to_string_pretty(&source)?);
    Ok(())
}
