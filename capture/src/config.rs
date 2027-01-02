use std::path::PathBuf;
#[derive(Clone, Copy, PartialEq, Eq, Debug, Default)]
pub enum Apart {
    #[default]
    No,
    Tracks,
    Files,
}
#[derive(Clone)]
pub struct Config {
    pub folder: PathBuf,
    pub group: String,
    pub monitor: usize,
    pub window: usize,
    pub owner: u32,
    pub borderless: bool,
    pub gate: u32,
    pub listen: u32,
    pub grace: u32,
    pub width: u32,
    pub height: u32,
    pub fps: u32,
    pub bitrate: u32,
    pub seconds: u32,
    pub disk: bool,
    pub record: bool,
    pub mouse: bool,
    pub vendor: String,
    pub pc_sound: bool,
    pub pid: u32,
    pub mic: bool,
    pub apart: Apart,
    pub output_device: String,
    pub mic_device: String,
    pub pc_volume: u32,
    pub mic_volume: u32,
    pub quota: u64,
    pub synthetic: bool,
    pub duration: u32,
    pub save: u32,
}
impl Config {
    pub fn parse(s: &str) -> Result<Self, &'static str> {
        let f: Vec<_> = s.split('\t').collect();
        if f.len() != 22 || f[0] != "START" || f.iter().any(|x| x.chars().any(char::is_control)) {
            return Err("protocol");
        }
        let num = |i: usize, lo, hi| {
            f[i].parse::<u32>()
                .ok()
                .filter(|n| (lo..=hi).contains(n))
                .ok_or("range")
        };
        let bit = |i| num(i, 0, 1).map(|n| n == 1);
        let synthetic = match f[1] {
            "PATTERN" => true,
            "DISPLAY" | "AUDIO" if cfg!(feature = "live") => false,
            _ => return Err("source"),
        };
        let audio_only = f[1] == "AUDIO";
        let monitor = f[2].parse().map_err(|_| "monitor")?;
        let width = num(3, 64, 8192)?;
        let height = num(4, 64, 4320)?;
        let fps = num(5, 15, 120)?;
        let vendor = f[6].to_string();
        if width % 2 != 0
            || height % 2 != 0
            || !matches!(vendor.as_str(), "auto" | "amd" | "nvidia" | "intel")
        {
            return Err("video");
        }
        let audio = num(12, 0, 2)?;
        let pid = num(13, 0, u32::MAX)?;
        let mic = bit(14)?;
        let duration = num(20, 0, 300)?;
        let save = num(21, 0, 300)?;
        if synthetic && (audio != 0 || pid != 0 || mic || monitor != 0 || duration == 0)
            || !synthetic && ((monitor == 0) != audio_only || duration != 0 || save != 0)
            || (audio == 2) != (pid != 0)
        {
            return Err("scope");
        }
        let folder = PathBuf::from(f[19]);
        if !folder.is_absolute()
            || f[19].starts_with(['\\', '/'])
            || f[19].len() > 1024
            || f[19][1..].matches(':').count() != 1
            || folder
                .components()
                .any(|p| matches!(p, std::path::Component::ParentDir))
            || folder.parent().is_none()
        {
            return Err("folder");
        }
        Ok(Self {
            folder,
            group: String::new(),
            monitor,
            window: 0,
            owner: 0,
            borderless: false,
            gate: 0,
            listen: if audio_only { 1 } else { 0 },
            grace: 0,
            width,
            height,
            fps,
            vendor,
            bitrate: num(7, 2, 120)? * 1_000_000,
            seconds: num(8, 1, 300)?,
            disk: bit(9)?,
            record: bit(10)?,
            mouse: bit(11)?,
            pc_sound: audio != 0,
            pid,
            mic,
            apart: if bit(15)? && mic {
                Apart::Tracks
            } else {
                Apart::No
            },
            output_device: String::new(),
            mic_device: String::new(),
            pc_volume: num(16, 0, 150)?,
            mic_volume: num(17, 0, 150)?,
            quota: (num(18, 1, 2048)? as u64) << 30,
            synthetic,
            duration,
            save,
        })
    }
}
#[cfg(test)]
mod tests {
    use super::*;
    #[test]
    fn denies_scope() {
        let s = "START\tPATTERN\t0\t1920\t1080\t30\tauto\t10\t5\t0\t0\t0\t0\t0\t0\t0\t100\t100\t4\tC:\\Clips\t6\t4";
        assert!(Config::parse(s).is_ok());
        for i in [2, 5, 12, 13, 14, 19] {
            let mut p: Vec<_> = s.split('\t').collect();
            p[i] = "1";
            assert!(Config::parse(&p.join("\t")).is_err());
        }
    }
}
