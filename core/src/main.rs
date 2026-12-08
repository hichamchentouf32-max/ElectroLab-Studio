use std::{env, io::{self, BufRead}, path::Path, process::{Command, ExitCode, Stdio}, sync::mpsc, thread, time::{Duration, Instant}};
fn main() -> ExitCode {
    let args: Vec<_> = env::args_os().skip(1).collect();
    if args.len() != 2 { eprintln!("Usage: electrolab-core <engine> <netlist>"); return ExitCode::from(2); }
    let net = match Path::new(&args[1]).canonicalize() { Ok(p) if p.is_file() => p, _ => { eprintln!("Invalid netlist"); return ExitCode::from(2); } };
    let timeout = env::var("ELECTROLAB_TIMEOUT_MS").ok().and_then(|v| v.parse::<u64>().ok()).filter(|v| *v > 0 && *v <= 3_600_000).unwrap_or(30_000);
    let (tx, rx) = mpsc::channel();
    thread::spawn(move || { for line in io::stdin().lock().lines() { match line { Ok(s) if s.trim() == "cancel" => { let _ = tx.send(()); break; }, Ok(_) => {}, Err(_) => break } } });
    let mut child = match Command::new(&args[0]).arg("-b").arg(&net).stdin(Stdio::null()).spawn() { Ok(c) => c, Err(e) => { eprintln!("Engine unavailable: {e}"); return ExitCode::from(3); } };
    let start = Instant::now();
    loop {
        match child.try_wait() { Ok(Some(s)) => return if s.success() { ExitCode::SUCCESS } else { eprintln!("Engine failed: {s}"); ExitCode::from(4) }, Ok(None) => {}, Err(e) => { let _ = child.kill(); let _ = child.wait(); eprintln!("Wait failed: {e}"); return ExitCode::from(5); } }
        let cancelled = rx.try_recv().is_ok();
        if cancelled || start.elapsed() >= Duration::from_millis(timeout) {
            if let Err(e) = child.kill() { eprintln!("Termination request: {e}"); }
            if let Err(e) = child.wait() { eprintln!("Reap failed: {e}"); return ExitCode::from(5); }
            eprintln!("{}", if cancelled { "Simulation cancelled" } else { "Simulation timed out" });
            return ExitCode::from(if cancelled { 130 } else { 124 });
        }
        thread::sleep(Duration::from_millis(20));
    }
}
