use crate::{FAILED, buffer::*, controller::R, mp4};
use std::{
    path::{Path, PathBuf},
    sync::{atomic::Ordering, mpsc},
    thread,
    time::Instant,
};
pub struct Writer {
    pub task: Option<thread::JoinHandle<()>>,
    pub recording: bool,
}
fn publish(p: PathBuf) -> R<()> {
    let name = p
        .file_name()
        .ok_or("name")?
        .to_string_lossy()
        .replace(".partial ", " ");
    // MoveFileW cannot replace an existing destination. Repeated saves in the same
    // second may have reused a partial name after the first save was published.
    use windows::{
        Win32::{
            Foundation::{ERROR_ALREADY_EXISTS, ERROR_FILE_EXISTS},
            Storage::FileSystem::MoveFileW,
        },
        core::HSTRING,
    };
    let stem = name.strip_suffix(".mp4").ok_or("extension")?;
    for i in 1..=1000 {
        let ready = if i == 1 {
            p.with_file_name(&name)
        } else {
            p.with_file_name(format!("{stem} ({i}).mp4"))
        };
        match unsafe { MoveFileW(&HSTRING::from(p.as_path()), &HSTRING::from(ready.as_path())) } {
            Ok(()) => {
                println!("CLIP\t{}", ready.display());
                return Ok(());
            }
            Err(e)
                if e.code() == ERROR_ALREADY_EXISTS.to_hresult()
                    || e.code() == ERROR_FILE_EXISTS.to_hresult() =>
            {
                continue;
            }
            Err(e) => return Err(e.into()),
        }
    }
    Err("too many collisions".into())
}
#[cfg(test)]
#[test]
fn preserves_existing_recordings() {
    use std::fs;
    let dir =
        std::env::temp_dir().join(format!("DriftPub-{}-{}", std::process::id(), crate::now()));
    fs::create_dir(&dir).unwrap();
    let first = dir.join("Replay 2027.mp4");
    let second = dir.join("Replay 2027 (2).mp4");
    let partial = dir.join("Replay.partial 2027.mp4");
    fs::write(&first, b"original").unwrap();
    fs::write(&partial, b"new").unwrap();
    publish(partial).unwrap();
    assert_eq!(fs::read(&first).unwrap(), b"original");
    assert_eq!(fs::read(&second).unwrap(), b"new");
    fs::remove_file(first).unwrap();
    fs::remove_file(second).unwrap();
    fs::remove_dir(dir).unwrap();
}
fn spawn(work: impl FnOnce() -> R<()> + Send + 'static) -> thread::JoinHandle<()> {
    thread::spawn(move || {
        let result = crate::apartment().and_then(|_com| work());
        if result.is_err() {
            FAILED.store(true, Ordering::Release)
        }
    })
}
impl Writer {
    pub fn new() -> Self {
        Self {
            task: None,
            recording: false,
        }
    }
    pub fn finish(&mut self, wait: bool) -> R<()> {
        if self.task.as_ref().is_some_and(|t| wait || t.is_finished()) {
            self.task.take().unwrap().join().map_err(|_| "writer")?;
            if self.recording || FAILED.load(Ordering::Acquire) {
                return Err("write".into());
            }
            println!("WRITTEN");
        }
        Ok(())
    }
    pub fn begin(&mut self, shared: &Shared, dir: &Path) {
        if self.task.is_some() {
            return;
        }
        let folder = dir.to_owned();
        let (tx, rx) = mpsc::sync_channel(96);
        shared.lock().unwrap().start_recording(tx);
        self.recording = true;
        self.task = Some(spawn(move || {
            let files = mp4::record(&folder, "Recording.partial", rx)?;
            for file in files {
                publish(file)?
            }
            Ok(())
        }));
        println!("RECORDING");
    }
    pub fn end(&mut self, shared: &Shared) {
        if self.recording {
            shared.lock().unwrap().stop_recording();
            self.recording = false;
            println!("FINALIZING");
        }
    }
    pub fn save(&mut self, shared: &Shared, dir: &Path) {
        if self.task.is_some() {
            println!("BUSY");
            return;
        }
        let start = Instant::now();
        let Some(snapshot) = shared.lock().unwrap().snapshot() else {
            println!("NOT_READY");
            return;
        };
        let folder = dir.to_owned();
        println!("SAVING");
        self.task = Some(spawn(move || {
            publish(mp4::save_replay(&folder, "Replay.partial", snapshot)?)?;
            println!("SAVE_MS {}", start.elapsed().as_millis());
            Ok(())
        }));
    }
}
