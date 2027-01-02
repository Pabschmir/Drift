// All packets and device results in these tests are synthetic.
use super::*;
use windows::Win32::Foundation::{E_ACCESSDENIED, E_FAIL};

fn block(pts: i64, x: i16) -> Packet {
    Packet {
        pts,
        key: false,
        data: x.to_le_bytes().repeat(960).into(),
    }
}
fn sample(p: &Packet, frame: usize) -> i16 {
    let i = frame * 4;
    i16::from_le_bytes([p.data[i], p.data[i + 1]])
}
#[test]
fn exact_mic_offset_and_clipped_mix() {
    let mut voice = VecDeque::from([block(SECOND / 200, 30000)]);
    let p = mix(block(0, 10000), &mut voice, 100);
    assert_eq!(sample(&p, 239), 10000);
    assert_eq!(sample(&p, 240), i16::MAX);
    assert_eq!(voice.len(), 1);
    let p = mix(block(SECOND / 100, -5000), &mut voice, 50);
    assert_eq!(sample(&p, 239), 10000);
    assert_eq!(sample(&p, 240), -5000);
    assert!(voice.is_empty());
    voice.push_back(block(0, 1000));
    let p = mix(block(0, 600), &mut voice, 0);
    assert!(voice.is_empty());
    assert_eq!(sample(&p, 10), 600);
}
#[test]
fn exactly_fill_device_gap_and_trim_overlap() {
    let mut timeline = Timeline {
        start: 0,
        frames: 0,
    };
    let mut output = vec![];
    let pkt = block(0, 700);
    timeline.push(0, &pkt.data, &mut |p| output.push(p));
    timeline.push(SECOND / 10, &pkt.data, &mut |p| output.push(p));
    assert_eq!(output.len(), 3);
    assert!(output[1].data.iter().all(|s| *s == 0));
    assert_eq!(end(&output[1]), output[2].pts);
    timeline.push(0, &pkt.data, &mut |p| output.push(p));
    assert_eq!(output.len(), 3);
    assert_eq!(
        Offset::default().fix(SECOND + SECOND / 10, 480, SECOND),
        SECOND - SECOND / 100
    );
}
#[test]
fn endpoint_loss_retry_and_denial() {
    // Never call read, poll or any endpoint activation.
    let mut mic = Track::new(eCapture, "fixture".into());
    assert_eq!(mic.result(1, Ok(())), "1");
    assert_eq!(mic.result(2, Err(E_FAIL.into())), "LOST");
    assert_eq!(mic.retry, 2 + SECOND);
    assert_eq!(mic.result(2 + SECOND, Ok(())), "1");
    assert_eq!(mic.retry, 0);
    assert_eq!(mic.wanted, "fixture");
    assert_eq!(mic.result(3 + SECOND, Err(E_ACCESSDENIED.into())), "DENIED");
    assert_eq!(mic.retry, i64::MAX);
    assert!(mic.device.is_none());
}
