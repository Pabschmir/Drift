// Adapted from Crust, Copyright (c) 2026 kleo6647. MIT, see notices/Crust-MIT.txt.
use windows::Win32::Graphics::{Dxgi::*, Gdi::HMONITOR};
pub fn card(monitor: HMONITOR) -> Option<(u32, IDXGIAdapter1, IDXGIOutput)> {
    unsafe {
        let factory: IDXGIFactory1 = CreateDXGIFactory1().ok()?;
        let cards = (0..).map_while(|n| Some((n, factory.EnumAdapters1(n).ok()?)));
        cards.into_iter().find_map(|(n, card)| {
            let mut outputs = (0..).map_while(|m| card.EnumOutputs(m).ok());
            let output = outputs.find(|o| o.GetDesc().is_ok_and(|d| d.Monitor == monitor))?;
            Some((n, card, output))
        })
    }
}
