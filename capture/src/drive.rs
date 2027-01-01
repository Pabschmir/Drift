// Adapted from Crust, Copyright (c) 2026 kleo6647. MIT, see notices/Crust-MIT.txt.
//! Keeps the video of the replay in files on the drive instead of in memory.

use crate::buffer::{Packet, SECOND, Shared};
use std::fs::{File, OpenOptions};
use std::io::Result;
use std::os::windows::fs::{FileExt, OpenOptionsExt};
use std::path::Path;
use std::sync::Arc;
use std::sync::atomic::{AtomicBool, Ordering};
use std::time::Duration;
use windows::Win32::Storage::FileSystem::{
    FILE_ATTRIBUTE_HIDDEN, FILE_ATTRIBUTE_SYSTEM, FILE_FLAG_DELETE_ON_CLOSE,
};

/// Seconds of video in one file. A file is deleted when the replay needs nothing in it anymore.
const FILE_SECONDS: i64 = 10;
const PREFIX: &str = "drift-buffer-";

/// A piece of a file.
#[derive(Clone)]
pub struct Place {
    file: Arc<File>,
    start: u64,
    pub(crate) length: usize,
}

impl Place {
    pub fn read(&self) -> Result<Arc<[u8]>> {
        let mut data = vec![0; self.length];
        let mut done = 0;
        while done < data.len() {
            match self
                .file
                .seek_read(&mut data[done..], self.start + done as u64)?
            {
                0 => return Err(std::io::ErrorKind::UnexpectedEof.into()),
                n => done += n,
            }
        }
        Ok(data.into())
    }
}

struct Writer<'a> {
    folder: &'a Path,
    files: Vec<Arc<File>>,
    /// Time of the first frame in the newest file, and the size of that file.
    begin: i64,
    size: u64,
}

impl<'a> Writer<'a> {
    fn new(folder: &'a Path) -> Result<Self> {
        std::fs::create_dir_all(folder)?;
        Ok(Writer {
            folder,
            files: Vec::new(),
            begin: 0,
            size: 0,
        })
    }

    fn write(&mut self, p: &Packet) -> Result<Place> {
        if self.files.is_empty() || p.pts - self.begin >= FILE_SECONDS * SECOND {
            let path = self
                .folder
                .join(format!("{PREFIX}{}-{}.tmp", std::process::id(), p.pts));
            let file = OpenOptions::new()
                .read(true)
                .write(true)
                .create_new(true)
                // Nobody else can open it, and Windows deletes it once this app lets go of it.
                .share_mode(0)
                // As a system file it stays out of sight even for people who let Explorer show hidden files.
                .attributes(FILE_ATTRIBUTE_HIDDEN.0 | FILE_ATTRIBUTE_SYSTEM.0)
                .custom_flags(FILE_FLAG_DELETE_ON_CLOSE.0)
                .open(path)?;
            self.files.push(Arc::new(file));
            (self.begin, self.size) = (p.pts, 0);
        }
        let file = self.files.last().unwrap().clone();
        let start = self.size;
        let mut done = 0;
        while done < p.data.len() {
            let n = file.seek_write(&p.data[done..], start + done as u64)?;
            if n == 0 {
                return Err(std::io::ErrorKind::WriteZero.into());
            }
            done += n;
        }
        self.size += p.data.len() as u64;
        crate::WRITES.fetch_add(p.data.len() as u64, Ordering::Relaxed);
        Ok(Place {
            file,
            start,
            length: p.data.len(),
        })
    }

    fn pass(&mut self, shared: &Shared) -> Result<()> {
        // The drive may be slow, so nobody has to wait for it: new frames stay in memory until they are written.
        let waiting = shared.lock().unwrap().in_memory();
        let mut written = Vec::with_capacity(waiting.len());
        for p in waiting {
            written.push((p.pts, self.write(&p)?));
        }
        shared.lock().unwrap().moved(written);
        // Closed here and not where the last frame is dropped, because deleting takes time too.
        if !shared.lock().unwrap().has_video() {
            self.files.clear();
            return Ok(());
        }
        let newest = self.files.len().saturating_sub(1);
        let mut n = 0;
        self.files.retain(|f| {
            n += 1;
            n > newest || Arc::strong_count(f) > 1
        });
        Ok(())
    }
}

/// Moves new frames to the drive twice a second. After an error the replay goes on in memory.
pub fn run(shared: &Shared, folder: &Path, stop: &AtomicBool, report: impl Fn(&str)) {
    let work = || -> Result<()> {
        let mut writer = Writer::new(folder)?;
        for n in 1u64.. {
            std::thread::sleep(Duration::from_millis(100));
            if stop.load(Ordering::Relaxed) {
                break;
            }
            if n % 5 == 0 {
                writer.pass(shared)?;
            }
        }
        Ok(())
    };
    if let Err(e) = work() {
        report(&format!("Disk buffer failed. {e}"));
    }
}
