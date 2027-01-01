mod adapter;
mod audio;
mod buffer;
mod clock;
mod config;
mod controller;
mod drive;
mod encoder;
mod input;
mod mp4;
mod pack;
mod video;
mod writer;
use buffer::*;
use clock::now;
use config::Config;
use controller::R;
use std::{
    fs,
    path::{Path, PathBuf},
    sync::{
        Arc, Mutex,
        atomic::{AtomicBool, AtomicU64, Ordering::*},
        mpsc,
    },
    thread,
};
use windows::Win32::{Media::MediaFoundation::*, System::Com::*};
static FAILED: AtomicBool = AtomicBool::new(false);
static STOP: AtomicBool = AtomicBool::new(false);
static WRITES: AtomicU64 = AtomicU64::new(0);
#[cfg(test)]
#[test]
fn disarm_discards_history_and_requires_a_new_key() {
    let mut b = Buffer::new(30, config::Apart::No);
    let frame = |key| Packet {
        pts: 0,
        key,
        data: Arc::from([1u8]),
    };
    b.push_video(frame(true));
    b.push_audio((frame(false), None));
    assert!(b.has_video());
    b.replay(0);
    b.push_video(frame(true));
    assert_eq!(b.metrics(), (0, 0, 0));
    b.replay(30);
    b.push_video(frame(false));
    assert!(!b.has_video());
    b.push_video(frame(true));
    assert_eq!(b.metrics(), (1, 0, 1));
}
fn log(_: &str) {
    eprintln!("Media warning")
}
struct Apartment;
impl Drop for Apartment {
    fn drop(&mut self) {
        unsafe { CoUninitialize() }
    }
}
fn apartment() -> R<Apartment> {
    unsafe { CoInitializeEx(None, COINIT_MULTITHREADED).ok()? }
    Ok(Apartment)
}
fn usage(root: &Path) -> R<u64> {
    let mut bytes = 0;
    let mut pending = vec![root.to_owned()];
    let mut n = 0;
    while let Some(dir) = pending.pop() {
        for file in fs::read_dir(dir)? {
            use std::os::windows::fs::MetadataExt;
            let item = file?;
            let m = item.metadata()?;
            if m.file_attributes() & 1024 != 0 {
                continue;
            }
            n += 1;
            if n > 20000 {
                return Err("directory too large".into());
            }
            if m.is_dir() {
                pending.push(item.path())
            } else {
                bytes += m.len()
            }
        }
    }
    Ok(bytes)
}
fn session_dir(c: &Config) -> R<PathBuf> {
    use std::os::windows::fs::MetadataExt;
    use windows::{Win32::Storage::FileSystem::GetDriveTypeW, core::HSTRING};
    let path = &c.folder;
    if !matches!(
        unsafe { GetDriveTypeW(&HSTRING::from(path.ancestors().last().ok_or("root")?)) },
        2 | 3
    ) {
        return Err("local drive required".into());
    }
    for d in path.ancestors() {
        if let Ok(m) = d.symlink_metadata() {
            if m.file_attributes() & 1024 != 0 {
                return Err("redirected folder".into());
            }
        }
    }
    fs::create_dir_all(path)?;
    let used = usage(path)?;
    println!("USED {used}");
    if used + 16 * 1024 * 1024 >= c.quota {
        return Err("quota".into());
    }
    let parent = path.join(&c.group);
    if !c.group.is_empty() {
        fs::create_dir_all(&parent)?;
        if parent.symlink_metadata()?.file_attributes() & 1024 != 0 {
            return Err("redirected group".into());
        }
    }
    let dir = parent.join(format!("Session-{}-{}", std::process::id(), now()));
    fs::create_dir(&dir)?;
    Ok(dir)
}
fn tone(pts: i64, frame: i64, fps: u32) -> Sound {
    let count = 48000 / fps as i64;
    let data: Vec<u8> = (frame * count..(frame + 1) * count)
        .flat_map(|i| {
            let a = (i % 48000) as f64 / 48000.;
            let y = (a * std::f64::consts::TAU * 440.).sin() * (1. - a).powi(6);
            [(y * 2600.) as i16; 2]
                .into_iter()
                .flat_map(i16::to_le_bytes)
        })
        .collect();
    (
        Packet {
            pts,
            key: false,
            data: data.into(),
        },
        None,
    )
}
fn run(c: &Config, rx: mpsc::Receiver<String>, dir: &Path) -> R<()> {
    let (w, h, fps) = (c.width, c.height, c.fps);
    let monitor = windows::Win32::Graphics::Gdi::HMONITOR(c.monitor as _);
    let card = if c.synthetic {
        None
    } else {
        Some(adapter::card(monitor).ok_or("display")?.1)
    };
    let (device, context) = video::create_device(card.as_ref())?;
    let pattern = if c.synthetic {
        Some(input::Pattern::new(&device, &context, w, h)?)
    } else {
        None
    };
    #[cfg(feature = "live")]
    let mut live = if c.synthetic {
        None
    } else {
        Some(input::live::Session::new(&device, monitor, c.mouse)?)
    };
    #[cfg(feature = "live")]
    let (sw, sh) = live.as_ref().map_or((w, h), |l| l.size());
    #[cfg(not(feature = "live"))]
    let (sw, sh) = (w, h);
    if !(64..=16384).contains(&sw) || !(64..=16384).contains(&sh) {
        return Err("size".into());
    }
    let mut converter = video::Converter::new(&device, &context, sw, sh, w, h, false)?;
    let mut enc = encoder::Encoder::new(
        &device,
        encoder::Settings {
            width: w,
            height: h,
            fps,
            bitrate: c.bitrate,
            hevc: false,
        },
        &c.vendor,
    )?;
    // Asynchronous MFTs can take several frame intervals to issue the first input request.
    let until = now() + 3 * SECOND;
    while !enc.primed() {
        if STOP.load(Acquire) || now() > until {
            return Err("encoder startup".into());
        }
        enc.poll(|_| {})?;
        if !enc.primed() {
            thread::sleep(std::time::Duration::from_millis(1));
        }
    }
    let mut allow_replay = !c.record || c.save > 0;
    let shared = Arc::new(Mutex::new(Buffer::new(
        if allow_replay { c.seconds } else { 0 },
        c.apart,
    )));
    let mut record = writer::Writer::new();
    let mut replay = writer::Writer::new();
    if c.record {
        record.begin(&shared, dir)
    }
    let mut workers = vec![];
    // Keep metadata enumeration off the frame scheduler.
    let over = Arc::new(AtomicBool::new(false));
    let (folder, quota, flag) = (c.folder.clone(), c.quota, over.clone());
    workers.push(thread::spawn(move || {
        let mut n = 0;
        while !STOP.load(Acquire) {
            thread::sleep(std::time::Duration::from_millis(50));
            n += 1;
            if n == 20 {
                n = 0;
                if usage(&folder)
                    .map_or(true, |used| used.saturating_add(16 * 1024 * 1024) >= quota)
                {
                    flag.store(true, Release);
                    break;
                }
            }
        }
    }));
    if c.disk {
        let (buf, folder) = (shared.clone(), dir.to_owned());
        workers.push(thread::spawn(move || {
            drive::run(&buf, &folder, &STOP, |_| FAILED.store(true, Release))
        }));
    }
    if !c.synthetic {
        let (buf, c) = (shared.clone(), c.clone());
        workers.push(thread::spawn(move || {
            let Ok(_com) = apartment() else {
                FAILED.store(true, Release);
                return;
            };
            audio::run(&buf, &c, &STOP, |_| FAILED.store(true, Release));
        }));
    }
    let timer = video::Timer::new()?;
    let mut ready = false;
    let mut frame = 0i64;
    let mut encoded = 0;
    let mut last = 0;
    let mut gaps = Vec::new();
    let mut refused = 0;
    let (mut demand_late, mut pool_full, mut recovered) = (0u64, 0u64, 0u64);
    let mut skipped = 0;
    let start = now();
    let mut tick = start;
    let mut data_bytes = 0usize;
    let mut saved = false;
    let last_output = std::cell::Cell::new(start);
    let mut emit = |p: Packet| {
        let mut b = shared.lock().unwrap();
        if !b.initialized() {
            let header = video::parameter_sets(&p.data, false);
            if !p.key || header.is_empty() {
                return;
            }
            b.set_format(VideoFormat {
                width: w,
                height: h,
                fps,
                bitrate: c.bitrate,
                hevc: false,
                header,
            });
        }
        last_output.set(now());
        data_bytes += p.data.len();
        encoded += 1;
        if c.synthetic {
            b.push_audio(tone(p.pts, (p.pts - start) * fps as i64 / SECOND, fps));
        }
        b.push_video(p);
    };
    let mut request = false;
    while !STOP.load(Acquire) {
        if over.load(Acquire) {
            println!("LIMIT");
            break;
        }
        if FAILED.load(Acquire) {
            return Err("provider".into());
        }
        for cmd in rx.try_iter() {
            match cmd.as_str() {
                "STOP" => STOP.store(true, Release),
                "SAVE" if allow_replay => request = true,
                "RECORD" => record.begin(&shared, dir),
                "END" => record.end(&shared),
                "REPLAY" | "NO_REPLAY" => {
                    allow_replay = cmd == "REPLAY";
                    shared
                        .lock()
                        .unwrap()
                        .replay(if allow_replay { c.seconds } else { 0 });
                    request = false;
                    println!("RING {}", allow_replay as u8);
                }
                "MUTE" | "UNMUTE" => controller::mute(&cmd, c),
                _ => {}
            }
        }
        if STOP.load(Acquire) || (!allow_replay && !record.recording) {
            break;
        }
        replay.finish(false)?;
        record.finish(false)?;
        let at = now();
        if c.duration > 0 && at - start >= c.duration as i64 * SECOND {
            break;
        }
        let index = ((at - start) * fps as i64 / SECOND).max(frame);
        if c.duration > 0 && index >= c.duration as i64 * fps as i64 {
            break;
        }
        skipped += index - frame;
        frame = index;
        timer.wait_until(start + frame * SECOND / fps as i64)?;
        let t = now();
        if last > 0 && gaps.len() < 36000 {
            gaps.push(t - last)
        }
        last = t;
        enc.poll(&mut emit)?;
        let picture = if let Some(p) = &pattern {
            converter.set_input(p.draw(frame)?)?;
            Some(true)
        } else {
            #[cfg(feature = "live")]
            {
                live.as_mut().ok_or("live")?.receive(&mut converter)?
            }
            #[cfg(not(feature = "live"))]
            {
                return Err("disabled".into());
            }
        };
        if let Some(new) = picture {
            // NeedInput may arrive during acquisition. Do one nonblocking recheck
            // before dropping the slot. Never stall the frame scheduler or busy-wait.
            if !enc.primed() {
                enc.poll(&mut emit)?;
                if enc.primed() {
                    recovered += 1;
                }
            }
            if !enc.encode(&converter, new, start + frame * SECOND / fps as i64)? {
                if enc.primed() {
                    pool_full += 1;
                } else {
                    demand_late += 1;
                }
                refused += 1
            }
        }
        frame += 1;
        let has = shared.lock().unwrap().initialized();
        if has && !ready {
            ready = true;
            println!("READY")
        }
        if !has && at - start > 5 * SECOND {
            return Err("keyframe".into());
        }
        if c.save > 0 && !saved && at - start >= c.save as i64 * SECOND {
            request = true;
            saved = true;
        }
        if request && has && shared.lock().unwrap().has_video() {
            request = false;
            replay.save(&shared, dir)
        }
        if at >= tick {
            tick = at + SECOND;
            let ((ram, disk, n), span) = {
                let ring = shared.lock().unwrap();
                (ring.metrics(), ring.span_ms())
            };
            println!("SPAN {span}");
            println!(
                "STAT {} {ram} {disk} {n} {skipped} {refused} {}",
                (at - start) / 10000,
                WRITES.load(Relaxed)
            );
            if ram > 512 * 1024 * 1024 || disk > 4usize << 30 {
                return Err("budget".into());
            }
            if at - last_output.get() > 5 * SECOND {
                return Err("stall".into());
            }
        }
    }
    STOP.store(true, Release);
    #[cfg(feature = "live")]
    drop(live);
    for t in workers {
        t.join().map_err(|_| "worker")?
    }
    enc.drain(&mut emit)?;
    drop(enc);
    record.end(&shared);
    replay.finish(true)?;
    record.finish(true)?;
    println!("BACKPRESSURE {demand_late} {pool_full} {recovered}");
    gaps.sort_unstable();
    let p95 = gaps.get(gaps.len() * 95 / 100).copied().unwrap_or(0);
    println!(
        "DONE {frame} {encoded} {skipped} {refused} {p95} {data_bytes} {}",
        WRITES.load(Relaxed)
    );
    if encoded == 0 {
        return Err("empty".into());
    }
    Ok(())
}
fn main() -> R<()> {
    let (cfg, rx) = controller::accept()?;
    let _com = apartment()?;
    let dir = session_dir(&cfg).inspect_err(|error| {
        if error.to_string() == "quota" {
            println!("ERROR QUOTA");
        } else {
            println!("ERROR FOLDER");
        }
    })?;
    unsafe { MFStartup(MF_VERSION, MFSTARTUP_FULL)? }
    let result = run(&cfg, rx, &dir);
    STOP.store(true, Release);
    if let Err(error) = result {
        let reason = match error.to_string().as_str() {
            "budget" => "BUDGET",
            "provider" => "SOURCE",
            "size" | "encoder startup" | "stall" | "empty" | "keyframe" => "ENCODER",
            _ => "SESSION",
        };
        println!("ERROR {reason}");
        std::process::exit(2)
    }
    unsafe { MFShutdown()? }
    let _ = fs::remove_dir(dir);
    Ok(())
}
