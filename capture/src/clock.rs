// Adapted from Crust, Copyright (c) 2026 kleo6647. MIT, see notices/Crust-MIT.txt.
use crate::buffer;
use std::sync::OnceLock;
use windows::Win32::System::Performance::*;
pub fn now() -> i64 {
    static FREQUENCY: OnceLock<i64> = OnceLock::new();
    unsafe {
        let frequency = *FREQUENCY.get_or_init(|| {
            let mut f = 0;
            let _ = QueryPerformanceFrequency(&mut f);
            f
        });
        let mut ticks = 0;
        let _ = QueryPerformanceCounter(&mut ticks);
        (ticks as i128 * buffer::SECOND as i128 / frequency as i128) as i64
    }
}
