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

/// Collects what the PC plays and the microphone, mixed or apart.
pub fn run(shared: &Shared, config: &Config, stop: &AtomicBool, report: impl Fn(&str)) {
    let mut game = Track::new(eRender, config.output_device.clone());
    game.off = !config.pc_sound;
    game.pid = config.pid;
    let mut voice = config
        .mic
        .then(|| Track::new(eCapture, config.mic_device.clone()));
    while !stop.load(Ordering::Acquire) {
        std::thread::sleep(Duration::from_millis(if game.pid > 0 { 10 } else { 40 }));
        if game.poll().is_some() {
            report("Audio source lost");
            return;
        }
        if let Some(v) = &mut voice {
            v.off = MUTED.load(Ordering::Acquire);
            if v.off {
                v.device = None;
                v.packets.clear();
            }
            if v.poll().is_some() {
                report("Mic lost");
                return;
            }
        }
        while let Some(p) = game.packets.front() {
            if voice.as_ref().is_some_and(|v| end(p) > v.timeline.next()) {
                break;
            }
            let p = louder(game.packets.pop_front().unwrap(), config.pc_volume);
            let volume = if MUTED.load(Ordering::Relaxed) {
                0
            } else {
                config.mic_volume
            };
            let sound = match &mut voice {
                None => (p, None),
                Some(v) if config.apart != Apart::No => {
                    let silence = Packet {
                        data: vec![0; p.data.len()].into(),
                        ..p
                    };
                    let mic = mix(silence, &mut v.packets, volume);
                    (p, Some(mic))
                }
                Some(v) => (mix(p, &mut v.packets, volume), None),
            };
            shared.lock().unwrap().push_audio(sound);
        }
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
    last_error: String,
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
            last_error: String::new(),
        }
    }

    /// Returns an error once, when it is a new one.
    fn poll(&mut self) -> Option<String> {
        let result = if self.off { Ok(()) } else { self.read() };
        self.timeline
            .idle(now(), &mut |p| self.packets.push_back(p));
        // No device, or it was unplugged. The track goes on in silence, and it is tried again.
        let error = result.err()?;
        // Windows has no text for most sound errors.
        let error = if error.message().is_empty() {
            format!("Error {:#010x}", error.code().0)
        } else {
            error.message()
        };
        self.device = None;
        if error == self.last_error {
            return None;
        }
        self.last_error.clone_from(&error);
        Some(error)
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

/// The wanted device, or the default one while that is not plugged in.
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
