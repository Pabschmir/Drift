//! Session-local DSP. No endpoint is opened here. Zero gate means bypass.
use crate::{audio::MUTED, config::Config};
use std::sync::atomic::{AtomicBool, AtomicU32, Ordering::*};
// Discard buffered input even when a rapid mute/unmute spans only one WASAPI poll.
pub static MIC_RESET: AtomicU32 = AtomicU32::new(0);
pub static GRANTED: AtomicBool = AtomicBool::new(false);
pub static METERS: AtomicBool = AtomicBool::new(false);
pub static PC: AtomicU32 = AtomicU32::new(100);
pub static MIC: AtomicU32 = AtomicU32::new(100);
static GATE: AtomicU32 = AtomicU32::new(0);
pub fn init(c: &Config) {
    GRANTED.store(c.mic, Release);
    METERS.store(c.listen > 0, Release);
    set(c.pc_volume, c.mic_volume, c.gate);
}
fn set(a: u32, b: u32, c: u32) {
    PC.store(a, Release);
    MIC.store(b, Release);
    GATE.store(c, Release);
}
fn parse(s: &str) -> Option<(u32, u32, u32)> {
    let mut it = s.strip_prefix("MIX ")?.split(' ');
    let a = it.next()?.parse().ok()?;
    let b = it.next()?.parse().ok()?;
    let c = it.next()?.parse().ok()?;
    (a <= 150 && b <= 150 && c <= 60 && it.next().is_none()).then_some((a, b, c))
}
pub fn control(s: &str) -> bool {
    matches!(s, "METERS" | "QUIET" | "ALLOW_MIC" | "REVOKE_MIC") || parse(s).is_some()
}
pub fn apply(s: &str) {
    match s {
        "METERS" => METERS.store(true, Release),
        "QUIET" => METERS.store(false, Release),
        "ALLOW_MIC" => {
            MUTED.store(false, Release);
            GRANTED.store(true, Release);
        }
        "REVOKE_MIC" => {
            GRANTED.store(false, Release);
            MUTED.store(true, Release);
            MIC_RESET.fetch_add(1, Release);
            println!("MIC OFF");
        }
        _ => {
            if let Some((a, b, c)) = parse(s) {
                set(a, b, c)
            }
        }
    }
}
#[derive(Default)]
pub struct Gate {
    threshold: u32,
    cutoff: f32,
    hold: usize,
    gain: f32,
}
#[derive(Default)]
pub struct Peak {
    pub value: u32,
    pub clip: bool,
}
impl Peak {
    pub fn measure(&mut self, pcm: &[u8], volume: u32) {
        let peak = pcm
            .chunks_exact(2)
            .map(|s| i16::from_le_bytes([s[0], s[1]]).unsigned_abs() as u32)
            .max()
            .unwrap_or(0)
            * volume
            / 100;
        self.value = self.value.max(peak);
        self.clip |= peak >= 32767;
    }
    pub fn db(&self) -> i32 {
        (20. * (self.value.max(1) as f32 / 32768.).log10())
            .round()
            .clamp(-60., 0.) as i32
    }
}
impl Gate {
    pub fn process(&mut self, pcm: &mut [u8], db: u32) {
        if db == 0 {
            *self = Self::default();
            return;
        }
        if db != self.threshold {
            self.cutoff = 32768. * 10f32.powf(-(db as f32) / 20.);
            self.threshold = db;
        }
        // Link stereo, hold for 120 ms, fade in over 2 ms and out over 20 ms.
        for frame in pcm.chunks_exact_mut(4) {
            let l = i16::from_le_bytes([frame[0], frame[1]]);
            let r = i16::from_le_bytes([frame[2], frame[3]]);
            if l.unsigned_abs().max(r.unsigned_abs()) as f32 >= self.cutoff {
                self.hold = 5760;
            }
            if self.hold > 0 {
                self.hold -= 1;
                self.gain = (self.gain + 1. / 96.).min(1.)
            } else {
                self.gain = (self.gain - 1. / 960.).max(0.)
            }
            frame[..2].copy_from_slice(&((l as f32 * self.gain) as i16).to_le_bytes());
            frame[2..].copy_from_slice(&((r as f32 * self.gain) as i16).to_le_bytes());
        }
    }
    pub fn filter(&mut self, data: &mut std::sync::Arc<[u8]>) {
        let level = GATE.load(Acquire);
        if level != 0 {
            self.process(std::sync::Arc::make_mut(data), level)
        } else {
            *self = Self::default()
        }
    }
}
pub fn wave(data: &[u8]) -> Vec<u8> {
    let mut w = Vec::with_capacity(44 + data.len());
    w.extend(b"RIFF");
    w.extend(((data.len() + 36) as u32).to_le_bytes());
    w.extend(b"WAVEfmt ");
    w.extend(16u32.to_le_bytes());
    w.extend([1, 0, 2, 0]);
    w.extend(48000u32.to_le_bytes());
    w.extend(192000u32.to_le_bytes());
    w.extend([4, 0, 16, 0]);
    w.extend(b"data");
    w.extend((data.len() as u32).to_le_bytes());
    w.extend(data);
    w
}
#[cfg(test)]
mod tests {
    use super::*;
    fn pcm(x: i16, n: usize) -> Vec<u8> {
        x.to_le_bytes().repeat(n * 2)
    }
    #[test]
    fn threshold_hold_release_and_bypass() {
        let mut g = Gate::default();
        let mut quiet = pcm(320, 100);
        g.process(&mut quiet, 40);
        assert_eq!(quiet, pcm(0, 100));
        let mut speech = pcm(340, 200);
        g.process(&mut speech, 40);
        assert_eq!(&speech[600..], pcm(340, 50));
        let mut tail = pcm(50, 7100);
        g.process(&mut tail, 40);
        assert_eq!(&tail[..512], pcm(50, 128));
        assert_eq!(&tail[7000 * 4..], pcm(0, 100));
        g.process(&mut speech, 0);
        assert_eq!(&speech[600..], pcm(340, 50));
    }
    #[test]
    fn levels_and_clip() {
        let mut peak = Peak::default();
        peak.measure(&pcm(16384, 100), 100);
        assert_eq!(peak.db(), -6);
        assert!(!peak.clip);
        peak.measure(&pcm(-32768, 10), 150);
        assert!(peak.clip);
        assert_eq!(peak.db(), 0);
        assert_eq!(Peak::default().db(), -60);
        assert_eq!(&wave(&pcm(123, 12))[44..], pcm(123, 12));
    }
    #[test]
    fn authorization_and_mute() {
        apply("REVOKE_MIC");
        assert!(!GRANTED.load(Acquire));
        apply("ALLOW_MIC");
        assert!(GRANTED.load(Acquire) && !MUTED.load(Acquire));
        apply("REVOKE_MIC");
        assert!(MUTED.load(Acquire));
        assert!(!control("MIX 1 200 30"));
        assert!(control("MIX 1 150 32"));
    }
}
