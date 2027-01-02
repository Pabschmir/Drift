use crate::{audio, config::Config};
use std::{
    io::{self, BufRead, Read},
    sync::{atomic::Ordering, mpsc},
};
pub type R<T> = Result<T, Box<dyn std::error::Error>>;
pub fn line() -> R<String> {
    let mut s = String::new();
    io::stdin().lock().take(8193).read_line(&mut s)?;
    if s.len() > 8192 || !s.ends_with('\n') {
        return Err("closed".into());
    }
    Ok(s.trim_end_matches(['\n', '\r']).into())
}
#[cfg(feature = "live")]
fn parent() -> R<()> {
    use windows::Win32::{
        Foundation::*,
        System::{Console::*, Pipes::*, Threading::*},
    };
    unsafe {
        let mut owner = 0;
        let mut peer = 0;
        GetNamedPipeServerProcessId(GetStdHandle(STD_INPUT_HANDLE)?, &mut owner)?;
        GetNamedPipeServerProcessId(GetStdHandle(STD_OUTPUT_HANDLE)?, &mut peer)?;
        if owner != peer || owner == 0 {
            return Err("pipe".into());
        }
        let handle = OpenProcess(
            PROCESS_QUERY_LIMITED_INFORMATION | PROCESS_SYNCHRONIZE,
            false,
            owner,
        )?;
        let mut buf = [0u16; 32768];
        let mut n = buf.len() as u32;
        QueryFullProcessImageNameW(
            handle,
            PROCESS_NAME_WIN32,
            windows::core::PWSTR(buf.as_mut_ptr()),
            &mut n,
        )?;
        let actual = std::path::PathBuf::from(String::from_utf16(&buf[..n as usize])?);
        let expected = std::env::current_exe()?.with_file_name("Drift.exe");
        if actual.canonicalize()? != expected.canonicalize()? {
            return Err("host".into());
        }
        let h = handle.0 as usize;
        std::thread::spawn(move || {
            WaitForSingleObject(HANDLE(h as _), INFINITE);
            std::process::exit(3);
        });
    }
    Ok(())
}
pub fn accept() -> R<(Config, mpsc::Receiver<String>)> {
    let hello = line()?;
    let token = hello.strip_prefix("DRIFT1 ").ok_or("version")?;
    if token.len() != 32 || !token.bytes().all(|b| b.is_ascii_hexdigit()) {
        return Err("nonce".into());
    }
    println!("HELLO {token}");
    let request = line()?;
    #[cfg(feature = "live")]
    if request == format!("PROBE {token}") {
        parent()?;
        println!("DONE PROBE");
        std::process::exit(0);
    }
    let mut cfg = Config::parse(&request)?;
    cfg.output_device = line()?.strip_prefix("OUTPUT ").ok_or("output")?.into();
    cfg.mic_device = line()?.strip_prefix("MIC ").ok_or("microphone")?.into();
    if !cfg.synthetic {
        #[cfg(feature = "live")]
        parent()?;
        cfg.group = line()?.strip_prefix("GROUP ").ok_or("group")?.into();
        if !cfg.group.is_empty()
            && (!cfg.group.starts_with("App-")
                || cfg.group.len() > 80
                || !cfg
                    .group
                    .bytes()
                    .all(|b| b.is_ascii_alphanumeric() || b == b'_' || b == b'-'))
        {
            return Err("group".into());
        }
        let mut consent = line()?;
        if let Some(v) = consent.strip_prefix("OPTIONS ") {
            let mut values = v.split(' ');
            cfg.window = values.next().ok_or("window")?.parse()?;
            cfg.owner = values.next().ok_or("owner")?.parse()?;
            cfg.borderless = match values.next() {
                Some("0") => false,
                Some("1") => true,
                _ => return Err("border".into()),
            };
            cfg.gate = values.next().ok_or("gate")?.parse()?;
            let preview: u32 = values.next().ok_or("audio")?.parse()?;
            cfg.grace = values.next().ok_or("grace")?.parse()?;
            if (cfg.listen != 0 && (cfg.window != 0 || cfg.borderless || cfg.record || cfg.disk))
                || cfg.gate > 60
                || preview > 2
                || (cfg.listen == 0) != (preview == 0)
                || (preview == 2 && (!cfg.mic || cfg.pc_sound))
                || (cfg.window == 0) != (cfg.owner == 0)
                || (cfg.window != 0 && cfg.pid != 0 && cfg.pid != cfg.owner)
                || cfg.grace > 120
                || (cfg.window == 0 && cfg.grace != 0)
                || values.next().is_some()
            {
                return Err("scope".into());
            }
            cfg.listen = preview;
            consent = line()?;
        }
        if consent != format!("CONSENT {token} {}", if cfg.mic { "MIC" } else { "NO_MIC" }) {
            return Err("consent".into());
        }
    }
    let window_or_fixture = cfg.window != 0 || cfg.synthetic;
    let video = cfg.listen == 0 && !cfg.synthetic;
    let (tx, rx) = mpsc::sync_channel(8);
    std::thread::spawn(move || {
        while let Ok(s) = line() {
            if !(window_or_fixture && s == "SOURCE_END")
                && !(video && matches!(s.as_str(), "BORDERLESS 0" | "BORDERLESS 1"))
                && !crate::sound::control(&s)
                && !matches!(
                    s.as_str(),
                    "SAVE" | "RECORD" | "END" | "STOP" | "MUTE" | "UNMUTE" | "REPLAY" | "NO_REPLAY"
                )
            {
                break;
            }
            if tx.try_send(s).is_err() {
                break;
            }
        }
        crate::STOP.store(true, Ordering::Release);
    });
    Ok((cfg, rx))
}
pub fn mute(s: &str, _c: &Config) {
    if crate::sound::GRANTED.load(Ordering::Acquire) {
        audio::MUTED.store(s == "MUTE", Ordering::Release);
        if s == "MUTE" {
            crate::sound::MIC_RESET.fetch_add(1, Ordering::Release);
            println!("MIC 0");
        }
    }
}
