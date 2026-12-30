//! Stateless layout functions shared with the Windows UI. Coordinates are logical pixels.
#![no_std]
#![deny(unsafe_code)]

#[repr(C)]
pub struct Placement {
    x: i32,
    y: i32,
    width: i32,
    row_height: i32,
    next_column: i32,
}

// These are the only two exported symbols. Neither borrows C++ data.
#[allow(unsafe_code)]
#[no_mangle]
pub extern "C" fn drift_place_tile(
    column: i32,
    top: i32,
    row: i32,
    span: i32,
    height: i32,
) -> Placement {
    let span = span.clamp(1, 4);
    let mut col = column.clamp(0, 4);
    let mut y = top;
    let mut row_height = row;
    if col + span > 4 {
        y = top.saturating_add(row).saturating_add(8);
        col = 0;
        row_height = 0;
    }
    Placement {
        x: 16 + col * 80,
        y,
        width: span * 80 - 8,
        row_height: row_height.max(height),
        next_column: col + span,
    }
}

#[allow(unsafe_code)]
#[no_mangle]
pub extern "C" fn drift_settings_hit(
    x: i32,
    y: i32,
    step: i32,
    columns: i32,
    pitch: i32,
    height: i32,
    count: i32,
) -> i32 {
    if x < 0 || y < 0 || step <= 10 || pitch <= 0 || !(1..=2).contains(&columns) {
        return -1;
    }
    let col = x / step;
    if col >= columns || x % step >= step - 10 || y % pitch >= height {
        return -1;
    }
    let index = (y / pitch).saturating_mul(columns).saturating_add(col);
    if index < count {
        index
    } else {
        -1
    }
}

/// One word per module. Low byte is width, then height, priority and preferred cell + 1.
#[repr(C)]
pub struct Batch {
    pub cells: [u32; 32],
}

#[allow(unsafe_code)]
#[no_mangle]
pub extern "C" fn drift_grid(input: Batch) -> Batch {
    let mut result = Batch { cells: [0; 32] };
    let mut occupied = [0u8; 132];
    for priority in 0..4 {
        for (index, word) in input.cells.iter().copied().enumerate() {
            if word == 0 || (word >> 16) & 3 != priority {
                continue;
            }
            let w = (word & 255).clamp(1, 4) as usize;
            let h = ((word >> 8) & 255).clamp(1, 4) as usize;
            let start = (word >> 20).saturating_sub(1) as usize;
            for step in 0..512 {
                let cell = (start + step) % 512;
                let col = cell % 4;
                if col + w > 4 {
                    continue;
                }
                let row = cell / 4;
                let mask = (((1u32 << w) - 1) << col) as u8;
                if occupied[row..row + h].iter().any(|bits| bits & mask != 0) {
                    continue;
                }
                for bits in &mut occupied[row..row + h] {
                    *bits |= mask;
                }
                result.cells[index] = cell as u32 + 1;
                break;
            }
        }
    }
    result
}

#[allow(unsafe_code)]
#[no_mangle]
pub extern "C" fn drift_module(kind: u32, w: u32, h: u32, slot: u32, flags: u32) -> u32 {
    let mut width = w.clamp(1, 4);
    let mut height = h.clamp(1, 4);
    match kind {
        4 | 26 => {
            if width == 1 {
                height = height.max(2)
            } else {
                height = 1
            }
        }
        5 => {
            width = 4;
            height = 1;
        }
        0..=3 | 27 | 28 => width = width.max(2),
        _ => {}
    }
    (kind & 255) | (width << 8) | (height << 12) | (slot.min(511) << 16) | ((flags & 3) << 25)
}

#[repr(C)]
pub struct Spring {
    x: f32,
    velocity: f32,
}
#[allow(unsafe_code)]
#[no_mangle]
pub extern "C" fn drift_step(
    x: f32,
    velocity: f32,
    target: f32,
    omega: f32,
    dt: f32,
    decay: f32,
) -> Spring {
    let d = x - target;
    let b = velocity + omega * d;
    Spring {
        x: target + (d + b * dt) * decay,
        velocity: (velocity - omega * b * dt) * decay,
    }
}

// Low byte = current slot, then undo depth and redo depth. A 33-slot ring
// leaves room to record the current state on either traversal direction.
#[allow(unsafe_code)]
#[no_mangle]
pub extern "C" fn drift_history(state: u32, action: u32) -> u32 {
    let mut slot = (state & 255) % 33;
    let mut past = ((state >> 8) & 255).min(32);
    let mut future = (state >> 16).min(32 - past);
    match action {
        0 => { slot = (slot + 1) % 33; past = (past + 1).min(32); future = 0; }
        1 if past > 0 => { slot = (slot + 32) % 33; past -= 1; future += 1; }
        2 if future > 0 => { slot = (slot + 1) % 33; past += 1; future -= 1; }
        _ => {}
    }
    slot | (past << 8) | (future << 16)
}

// MSVC COFF marks objects using floating point. The MinGW runtime supplies
// the floating-point environment but does not export this MSVC marker.
#[cfg(target_env = "msvc")]
#[allow(unsafe_code)]
#[no_mangle]
pub static _fltused: i32 = 0x9875;
