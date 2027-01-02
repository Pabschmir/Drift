// Adapted from Crust, Copyright (c) 2026 kleo6647. MIT, see notices/Crust-MIT.txt.
use crate::buffer::{Packet, SECOND, Shared};
use crate::config::{Apart, Config};

use crate::now;
use std::collections::VecDeque;
use std::mem::ManuallyDrop;
use std::sync::atomic::{AtomicBool, Ordering};
use std::sync::mpsc;
use std::time::Duration;
use windows::Win32::Foundation::ERROR_TIMEOUT;
use windows::Win32::Media::Audio::*;
use windows::Win32::System::Com::StructuredStorage::PROPVARIANT;
use windows::Win32::System::Com::*;
use windows::Win32::System::Variant::VT_BLOB;
use windows::core::{HRESULT, HSTRING, Interface, Ref, Result, implement_decl};

/// Sound is kept as 48 kHz stereo 16-bit.
#[cfg(test)]
#[path = "audio_checks.rs"]
mod tests;

pub const RATE: i64 = 48_000;
pub const BLOCK: i64 = 4;

/// Windows sends nothing while the PC is silent, so gaps are filled to keep sound and video in step.
struct Timeline {
    start: i64,
    frames: i64,
}

/// Set with a hotkey, to leave the microphone out for a while without starting over.
pub static MUTED: AtomicBool = AtomicBool::new(false);

const DRIFT: i64 = SECOND / 25;

/// Some sound devices stamp packets up to 200 ms in the future, which would put sound behind the
/// picture. A packet cannot end after it was read, so any excess is the device's offset.
#[derive(Default)]
struct Offset(i64);

impl Offset {
    fn fix(&mut self, t: i64, frames: i64, now: i64) -> i64 {
        self.0 = self.0.max(t + frames * SECOND / RATE - now);
        t - self.0
    }
}

impl Timeline {
    fn next(&self) -> i64 {
        self.start + self.frames * SECOND / RATE
    }

    fn emit(&mut self, data: &[u8], out: &mut impl FnMut(Packet)) {
        if !data.is_empty() {
            out(Packet {
                pts: self.next(),
                key: false,
                data: data.into(),
            });
            self.frames += data.len() as i64 / BLOCK;
        }
    }

    fn silence_until(&mut self, t: i64, out: &mut impl FnMut(Packet)) {
        let gap = t - self.next();
        if gap > 5 * SECOND {
            // The PC was asleep. Start over instead of inventing hours of silence.
            *self = Timeline {
                start: t,
                frames: 0,
            };
        } else if gap > 0 {
            self.emit(&vec![0; (gap * RATE / SECOND * BLOCK) as usize], out);
        }
    }

    fn push(&mut self, t: i64, data: &[u8], out: &mut impl FnMut(Packet)) {
        let gap = t - self.next();
        if gap > DRIFT {
            self.silence_until(t, out);
        }
        let overlap = if gap < -DRIFT {
            (-gap * RATE / SECOND * BLOCK) as usize
        } else {
            0
        };
        self.emit(&data[overlap.min(data.len())..], out);
    }

    /// Real sound arrives within about 20 ms, so 200 ms without any means silence.
    fn idle(&mut self, now: i64, out: &mut impl FnMut(Packet)) {
        if now - self.next() > SECOND / 5 {
            self.silence_until(now - SECOND / 10, out);
        }
    }
}

/// Meter events are coalesced. The preview branch never constructs a video or file writer.
pub fn run(shared: Option<&Shared>, config: &Config, stop: &AtomicBool) {
    use crate::sound::{self, Peak};
    use std::sync::atomic::Ordering::Acquire;
    let mut game = Track::new(eRender, config.output_device.clone());
    game.off = !config.pc_sound;
    game.pid = config.pid;
    let mut voice = Track::new(eCapture, config.mic_device.clone());
    let mut gate = sound::Gate::default();
    let (mut mic, mut pc) = (Peak::default(), Peak::default());
    let begin = now();
    let mut next = begin;
    let mut test_data = Vec::new();
    let mut had_mic = false;
    let mut generation = sound::MIC_RESET.load(Acquire);
    const THREE: usize = 3 * 48000 * 4;
    while !stop.load(Acquire) {
        std::thread::sleep(Duration::from_millis(if game.pid > 0 { 10 } else { 25 }));
        let meters = sound::METERS.load(Acquire);
        let level = sound::MIC.load(Acquire);
        let gain = sound::PC.load(Acquire);
        let granted = sound::GRANTED.load(Acquire);
        let on = granted && !MUTED.load(Acquire);
        let current = sound::MIC_RESET.load(Acquire);
        if (!on && had_mic) || generation != current {
            generation = current;
            voice = Track::new(eCapture, config.mic_device.clone());
            gate = sound::Gate::default();
            mic = Peak::default();
        }
        had_mic = on;
        let was = game.packets.len();
        if !game.off {
            game.poll("OUTPUT");
        } else if shared.is_some() {
            game.timeline
                .idle(now(), &mut |p| game.packets.push_back(p));
        }
        if meters {
            for p in game.packets.iter().skip(was) {
                pc.measure(&p.data, gain);
            }
        }
        if on {
            let first = voice.packets.len();
            voice.poll("MIC");
            for p in voice.packets.iter_mut().skip(first) {
                if meters {
                    mic.measure(&p.data, level);
                }
                gate.filter(&mut p.data);
                if config.listen == 2 && voice.device.is_some() {
                    let buf = louder(p.clone(), level);
                    test_data.extend_from_slice(
                        &buf.data[..buf.data.len().min(THREE - test_data.len())],
                    );
                }
            }
        }
        if meters && now() >= next {
            println!(
                "LEVEL {} {} {} {}",
                pc.db(),
                mic.db(),
                pc.clip as u8,
                mic.clip as u8
            );
            (pc, mic) = (Peak::default(), Peak::default());
            next = now() + SECOND / 8;
        }
        let Some(shared) = shared else {
            game.packets.clear();
            voice.packets.clear();
            if config.listen == 2 {
                if !on || voice.device.is_none() {
                    break;
                }
                if test_data.len() == THREE {
                    drop(voice);
                    if !stop.load(Acquire) {
                        playback(&test_data, stop);
                    }
                    break;
                }
                if now() - begin > 5 * SECOND {
                    println!("MIC LOST");
                    break;
                }
            }
            if now() - begin >= 30 * SECOND {
                break;
            }
            continue;
        };
        while let Some(p) = game.packets.front() {
            if on && end(p) > voice.timeline.next() {
                break;
            }
            let p = louder(game.packets.pop_front().unwrap(), gain);
            let volume = if on && sound::GRANTED.load(Acquire) && !MUTED.load(Acquire) {
                level
            } else {
                0
            };
            let pair = if config.apart != Apart::No {
                let silent = Packet {
                    data: vec![0; p.data.len()].into(),
                    ..p
                };
                (p, Some(mix(silent, &mut voice.packets, volume)))
            } else if on {
                (mix(p, &mut voice.packets, volume), None)
            } else {
                (p, None)
            };
            shared.lock().unwrap().push_audio(pair);
        }
    }
}
fn playback(samples: &[u8], stop: &AtomicBool) {
    use windows::core::PCWSTR;
    let bytes = crate::sound::wave(samples);
    // The asynchronous player borrows bytes until the explicit stop below.
    unsafe {
        if !PlaySoundW(
            PCWSTR(bytes.as_ptr().cast()),
            None,
            SND_MEMORY | SND_ASYNC | SND_NODEFAULT,
        )
        .as_bool()
        {
            println!("OUTPUT LOST");
            return;
        }
        println!("PLAYBACK");
        let until = now() + SECOND * 31 / 10;
        while now() < until && !stop.load(Ordering::Acquire) {
            std::thread::sleep(Duration::from_millis(25));
        }
        let _ = PlaySoundW(PCWSTR::null(), None, SND_FLAGS(0));
    }
}
fn end(p: &Packet) -> i64 {
    p.pts + p.data.len() as i64 / BLOCK * SECOND / RATE
}

/// `volume` is in percent.
fn louder(p: Packet, volume: u32) -> Packet {
    if volume == 100 {
        return p;
    }
    let mut data = p.data.to_vec();
    for a in data.chunks_exact_mut(2) {
        let sound = i16::from_le_bytes([a[0], a[1]]) as i32 * volume as i32 / 100;
        a.copy_from_slice(&(sound.clamp(i16::MIN as i32, i16::MAX as i32) as i16).to_le_bytes());
    }
    Packet {
        data: data.into(),
        ..p
    }
}

/// Adds the microphone to a piece of game sound, and drops the microphone packets that are used up.
pub fn mix(game: Packet, mic: &mut VecDeque<Packet>, volume: u32) -> Packet {
    let mut data = game.data.to_vec();
    for m in mic.iter() {
        let late = ((m.pts - game.pts) * RATE + SECOND / 2).div_euclid(SECOND) * BLOCK;
        let (to, from) = (late.max(0) as usize, (-late).max(0) as usize);
        if to >= data.len() || from >= m.data.len() {
            continue;
        }
        for (a, b) in data[to..]
            .chunks_exact_mut(2)
            .zip(m.data[from..].chunks_exact(2))
        {
            let voice = i16::from_le_bytes([b[0], b[1]]) as i32 * volume as i32 / 100;
            let sum = (i16::from_le_bytes([a[0], a[1]]) as i32 + voice)
                .clamp(i16::MIN as i32, i16::MAX as i32);
            a.copy_from_slice(&(sum as i16).to_le_bytes());
        }
    }
    let done = end(&game);
    while mic.front().is_some_and(|m| end(m) <= done) {
        mic.pop_front();
    }
    Packet {
        data: data.into(),
        ..game
    }
}

/// The sound of one device, without holes, whatever happens to the device.
struct Track {
    kind: EDataFlow,
    /// The id of a device, or empty for the default one.
    wanted: String,
    /// Stays silent and opens no device. The microphone still needs its clock.
    off: bool,
    pid: u32,
    timeline: Timeline,
    packets: VecDeque<Packet>,
    device: Option<Device>,
    status: &'static str,
    retry: i64,
}

impl Track {
    fn new(kind: EDataFlow, wanted: String) -> Self {
        Track {
            kind,
            wanted,
            off: false,
            pid: 0,
            timeline: Timeline {
                start: now(),
                frames: 0,
            },
            packets: VecDeque::new(),
            device: None,
            status: "",
            retry: 0,
        }
    }

    fn poll(&mut self, name: &str) {
        let t = now();
        if t >= self.retry {
            let result = self.read();
            let status = self.result(t, result);
            if status != self.status {
                self.status = status;
                println!("{name} {status}");
            }
        }
        self.timeline.idle(t, &mut |p| self.packets.push_back(p));
    }

    fn result(&mut self, t: i64, outcome: Result<()>) -> &'static str {
        match outcome {
            Ok(()) => {
                self.retry = 0;
                "1"
            }
            Err(e) => {
                self.device = None;
                // A denied endpoint may only be retried after a new explicit action.
                if e.code() == windows::Win32::Foundation::E_ACCESSDENIED {
                    self.retry = i64::MAX;
                    "DENIED"
                } else {
                    self.retry = t + SECOND;
                    "LOST"
                }
            }
        }
    }

    fn read(&mut self) -> Result<()> {
        if self.device.is_none() {
            self.device = Some(if self.pid != 0 {
                Device::of_process(self.pid, String::new())?
            } else {
                let devices: IMMDeviceEnumerator =
                    unsafe { CoCreateInstance(&MMDeviceEnumerator, None, CLSCTX_ALL)? };
                let (d, id) = find_device(&devices, self.kind, &self.wanted)?;
                Device::open(&d, id, self.kind)?
            });
        }
        self.collect()
    }

    fn collect(&mut self) -> Result<()> {
        match &mut self.device {
            Some(d) => d.read(&mut self.timeline, &mut |p| self.packets.push_back(p)),
            None => Ok(()),
        }
    }
}

/// Only use the Windows default when it was selected explicitly.
fn find_device(
    devices: &IMMDeviceEnumerator,
    kind: EDataFlow,
    wanted: &str,
) -> Result<(IMMDevice, String)> {
    unsafe {
        if !wanted.is_empty()
            && let Ok(device) = devices.GetDevice(&HSTRING::from(wanted))
            && device.GetState()? == DEVICE_STATE_ACTIVE
            && device.cast::<IMMEndpoint>()?.GetDataFlow()? == kind
        {
            return Ok((device, wanted.into()));
        }
        if !wanted.is_empty() {
            return Err(ERROR_TIMEOUT.into());
        }
        let device = devices.GetDefaultAudioEndpoint(kind, eConsole)?;
        let id = id_of(&device)?;
        Ok((device, id))
    }
}

fn id_of(device: &IMMDevice) -> Result<String> {
    unsafe {
        let id = device.GetId()?;
        let text = id.to_string().unwrap_or_default();
        CoTaskMemFree(Some(id.0 as _));
        Ok(text)
    }
}

struct Device {
    client: IAudioClient,
    source: IAudioCaptureClient,
    _id: String,
    offset: Offset,
}

impl Device {
    fn open(device: &IMMDevice, id: String, kind: EDataFlow) -> Result<Self> {
        Self::start(
            unsafe { device.Activate(CLSCTX_ALL, None)? },
            id,
            kind == eRender,
        )
    }

    /// Records one app and everything it started. Windows does this itself, so the app is not touched.
    fn of_process(process: u32, id: String) -> Result<Self> {
        let wanted = std::sync::Arc::new(AUDIOCLIENT_ACTIVATION_PARAMS {
            ActivationType: AUDIOCLIENT_ACTIVATION_TYPE_PROCESS_LOOPBACK,
            Anonymous: AUDIOCLIENT_ACTIVATION_PARAMS_0 {
                ProcessLoopbackParams: AUDIOCLIENT_PROCESS_LOOPBACK_PARAMS {
                    TargetProcessId: process,
                    ProcessLoopbackMode: PROCESS_LOOPBACK_MODE_INCLUDE_TARGET_PROCESS_TREE,
                },
            },
        });
        // Never dropped, because that would free `wanted`.
        let mut blob = ManuallyDrop::new(PROPVARIANT::default());
        let (done, answer) = mpsc::channel();
        unsafe {
            let inner = &mut *blob.Anonymous.Anonymous;
            inner.vt = VT_BLOB;
            inner.Anonymous.blob = BLOB {
                cbSize: size_of_val(&*wanted) as u32,
                pBlobData: std::sync::Arc::as_ptr(&wanted) as *mut u8,
            };
            let handler: IActivateAudioInterfaceCompletionHandler =
                Activated(done, wanted.clone()).into();
            let work = ActivateAudioInterfaceAsync(
                VIRTUAL_AUDIO_DEVICE_PROCESS_LOOPBACK,
                &IAudioClient::IID,
                Some(&*blob),
                &handler,
            )?;
            if answer.recv_timeout(Duration::from_secs(2)).is_err() {
                return Err(ERROR_TIMEOUT.into());
            }
            let (mut result, mut client) = (HRESULT(0), None);
            work.GetActivateResult(&mut result, &mut client)?;
            result.ok()?;
            Self::start(client.ok_or(ERROR_TIMEOUT)?.cast()?, id, true)
        }
    }

    fn start(client: IAudioClient, id: String, loopback: bool) -> Result<Self> {
        unsafe {
            let format = WAVEFORMATEX {
                wFormatTag: 1, // PCM
                nChannels: 2,
                nSamplesPerSec: RATE as u32,
                nAvgBytesPerSec: (RATE * BLOCK) as u32,
                nBlockAlign: BLOCK as u16,
                wBitsPerSample: 16,
                cbSize: 0,
            };
            // Loopback records what a speaker plays. A microphone is recorded directly.
            let loopback = if loopback {
                AUDCLNT_STREAMFLAGS_LOOPBACK
            } else {
                0
            };
            let flags = loopback
                | AUDCLNT_STREAMFLAGS_AUTOCONVERTPCM
                | AUDCLNT_STREAMFLAGS_SRC_DEFAULT_QUALITY;
            client.Initialize(AUDCLNT_SHAREMODE_SHARED, flags, SECOND, 0, &format, None)?;
            let source = client.GetService()?;
            client.Start()?;
            Ok(Device {
                client,
                source,
                _id: id,
                offset: Offset::default(),
            })
        }
    }

    fn read(&mut self, timeline: &mut Timeline, out: &mut impl FnMut(Packet)) -> Result<()> {
        unsafe {
            while self.source.GetNextPacketSize()? > 0 {
                let (mut data, mut frames, mut flags, mut time) = (std::ptr::null_mut(), 0, 0, 0);
                self.source
                    .GetBuffer(&mut data, &mut frames, &mut flags, None, Some(&mut time))?;
                if frames == 0
                    || frames > 48000
                    || (data.is_null() && flags & AUDCLNT_BUFFERFLAGS_SILENT.0 as u32 == 0)
                {
                    self.source.ReleaseBuffer(frames)?;
                    return Err(ERROR_TIMEOUT.into());
                }
                let size = frames as usize * BLOCK as usize;
                let t = if flags & AUDCLNT_BUFFERFLAGS_TIMESTAMP_ERROR.0 as u32 != 0 {
                    timeline.next()
                } else {
                    self.offset.fix(time as i64, frames as i64, now())
                };
                if flags & AUDCLNT_BUFFERFLAGS_SILENT.0 as u32 != 0 {
                    timeline.push(t, &vec![0; size], out);
                } else {
                    timeline.push(t, std::slice::from_raw_parts(data, size), out);
                }
                self.source.ReleaseBuffer(frames)?;
            }
            Ok(())
        }
    }
}

/// Tells the waiting thread that Windows is done.
struct Activated(
    mpsc::Sender<()>,
    #[allow(dead_code)] std::sync::Arc<AUDIOCLIENT_ACTIVATION_PARAMS>,
);

implement_decl! {
    impl Activated as Activated_Impl: [IActivateAudioInterfaceCompletionHandler]
}

impl IActivateAudioInterfaceCompletionHandler_Impl for Activated_Impl {
    fn ActivateCompleted(&self, _: Ref<IActivateAudioInterfaceAsyncOperation>) -> Result<()> {
        let _ = self.0.send(());
        Ok(())
    }
}

impl Drop for Device {
    fn drop(&mut self) {
        let _ = unsafe { self.client.Stop() };
    }
}
