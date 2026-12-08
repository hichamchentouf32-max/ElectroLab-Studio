use std::{env, fs, thread, time::Duration, process::ExitCode};
fn main() -> ExitCode {
    let Some(path) = env::args_os().nth(2) else { return ExitCode::from(2); };
    match fs::read_to_string(path).unwrap_or_default().trim() {
        "success" => ExitCode::SUCCESS,
        "failure" => ExitCode::from(7),
        "sleep" => { thread::sleep(Duration::from_secs(60)); ExitCode::SUCCESS },
        _ => ExitCode::from(9),
    }
}
