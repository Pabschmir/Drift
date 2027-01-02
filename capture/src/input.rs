use windows::{
    Win32::Graphics::{Direct3D11::*, Dxgi::Common::*},
    core::Result,
};
// Generated entirely on the GPU. The target is never attached to an HWND or desktop.
pub struct Pattern {
    texture: ID3D11Texture2D,
    rt: ID3D11RenderTargetView,
    ctx: ID3D11DeviceContext1,
    w: i32,
    h: i32,
}
impl Pattern {
    pub fn new(d: &ID3D11Device, c: &ID3D11DeviceContext, w: u32, h: u32) -> Result<Self> {
        use windows::core::Interface;
        unsafe {
            let desc = D3D11_TEXTURE2D_DESC {
                Width: w,
                Height: h,
                MipLevels: 1,
                ArraySize: 1,
                Format: DXGI_FORMAT_B8G8R8A8_UNORM,
                SampleDesc: DXGI_SAMPLE_DESC {
                    Count: 1,
                    Quality: 0,
                },
                BindFlags: D3D11_BIND_RENDER_TARGET.0 as u32,
                ..Default::default()
            };
            let mut t = None;
            d.CreateTexture2D(&desc, None, Some(&mut t))?;
            let texture = t.unwrap();
            let mut r = None;
            d.CreateRenderTargetView(&texture, None, Some(&mut r))?;
            Ok(Self {
                texture,
                rt: r.unwrap(),
                ctx: c.cast()?,
                w: w as i32,
                h: h as i32,
            })
        }
    }
    pub fn draw(&self, frame: i64) -> Result<&ID3D11Texture2D> {
        use windows::Win32::Foundation::RECT;
        let (w, h) = (self.w, self.h);
        let block = |x: i32, y: i32, a: i32, b: i32, col: [f32; 4]| unsafe {
            let rect = RECT {
                left: x,
                top: y,
                right: (x + a).min(w),
                bottom: (y + b).min(h),
            };
            self.ctx.ClearView(&self.rt, &col, Some(&[rect]));
        };
        block(0, 0, w, h, [0.025, 0.055, 0.12, 1.]);
        for i in 0..48 {
            let x = i * w / 48;
            let t = (frame as f32 * 0.055 + i as f32 * 0.23).sin();
            let a = ((0.23 + 0.135 * t) * h as f32) as i32;
            block(
                x,
                h / 2 - a,
                (w / 48 - 3).max(1),
                a * 2,
                [0.12 + 0.24 * (1. + t), 0.68 + 0.15 * t, 0.88, 1.],
            );
        }
        let x = ((frame * 7) % w as i64) as i32;
        block(0, h - 18, x.max(1), 8, [0.94, 0.54, 0.22, 1.]);
        block(x, 0, 6, h, [1., 0.92, 0.67, 1.]);
        Ok(&self.texture)
    }
}
#[cfg(feature = "live")]
pub mod live {
    use std::sync::{
        Arc,
        atomic::{AtomicBool, Ordering},
    };
    use windows::{
        Graphics::{
            Capture::*,
            DirectX::{Direct3D11::IDirect3DDevice, DirectXPixelFormat},
            SizeInt32,
        },
        Win32::{
            Foundation::*,
            Graphics::{Direct3D11::*, Dxgi::IDXGIDevice, Gdi::HMONITOR},
            System::WinRT::{Direct3D11::*, Graphics::Capture::IGraphicsCaptureItemInterop},
        },
        core::{Interface, Result, factory},
    };
    pub struct Session {
        item: GraphicsCaptureItem,
        cookie: i64,
        pool: Direct3D11CaptureFramePool,
        session: GraphicsCaptureSession,
        size: SizeInt32,
        frame: Option<Direct3D11CaptureFrame>,
        closed: Arc<AtomicBool>,
        owner: u32,
        window: usize,
        resized: bool,
    }
    impl Session {
        pub fn new(d: &ID3D11Device, m: HMONITOR, c: &crate::Config) -> Result<Self> {
            unsafe {
                let interop = factory::<GraphicsCaptureItem, IGraphicsCaptureItemInterop>()?;
                let item: GraphicsCaptureItem = if c.window == 0 {
                    interop.CreateForMonitor(m)?
                } else {
                    use windows::Win32::UI::WindowsAndMessaging::GetWindowThreadProcessId;
                    let win = HWND(c.window as _);
                    let mut pid = 0;
                    if GetWindowThreadProcessId(win, Some(&mut pid)) == 0 || pid != c.owner {
                        return Err(E_ACCESSDENIED.into());
                    }
                    let item = interop.CreateForWindow(win)?;
                    if GetWindowThreadProcessId(win, Some(&mut pid)) == 0 || pid != c.owner {
                        return Err(E_ACCESSDENIED.into());
                    }
                    item
                };
                let size = item.Size()?;
                let closed = Arc::new(AtomicBool::new(false));
                let flag = closed.clone();
                let cookie =
                    item.Closed(&windows::Foundation::TypedEventHandler::new(move |_, _| {
                        flag.store(true, Ordering::Release);
                        Ok(())
                    }))?;
                let dev: IDirect3DDevice =
                    CreateDirect3D11DeviceFromDXGIDevice(&d.cast::<IDXGIDevice>()?)?.cast()?;
                let pool = Direct3D11CaptureFramePool::CreateFreeThreaded(
                    &dev,
                    DirectXPixelFormat::B8G8R8A8UIntNormalized,
                    3,
                    size,
                )?;
                let session = pool.CreateCaptureSession(&item)?;
                session.SetIsCursorCaptureEnabled(c.mouse)?;
                // Only the visible host requests access. Check the child identity too.
                Self::apply_border(&session, c.borderless);
                if c.fps > 60 {
                    // Optional on newer Windows versions. Output is measured separately.
                    let _ = session.SetMinUpdateInterval(windows::Foundation::TimeSpan {
                        duration: crate::buffer::SECOND / i64::from(c.fps),
                    });
                }
                session.StartCapture()?;
                Ok(Self {
                    item,
                    cookie,
                    pool,
                    session,
                    size,
                    frame: None,
                    closed,
                    owner: c.owner,
                    window: c.window,
                    resized: false,
                })
            }
        }
        fn apply_border(session: &GraphicsCaptureSession, requested: bool) {
            use windows::Security::Authorization::AppCapabilityAccess::{
                AppCapability, AppCapabilityAccessStatus,
            };
            let access = requested
                && AppCapability::Create(&windows::core::HSTRING::from(
                    "graphicsCaptureWithoutBorder",
                ))
                .and_then(|cap| cap.CheckAccess())
                    == Ok(AppCapabilityAccessStatus::Allowed);
            let accepted = access
                && session.SetIsBorderRequired(false).is_ok()
                && session.IsBorderRequired() == Ok(false);
            if !accepted {
                let _ = session.SetIsBorderRequired(true);
            }
            // Readback only describes this session. A second capturer can require a border.
            println!(
                "BORDER {}",
                crate::border_status(requested, access, accepted)
            );
        }
        pub fn border(&self, requested: bool) {
            Self::apply_border(&self.session, requested);
        }
        pub fn resized(&self) -> bool {
            self.resized
        }
        pub fn size(&self) -> (u32, u32) {
            (self.size.Width as u32, self.size.Height as u32)
        }
        pub fn receive(&mut self, converter: &mut crate::video::Converter) -> Result<Option<bool>> {
            if self.closed.load(Ordering::Acquire) {
                return Err(E_ABORT.into());
            }
            if self.window != 0 {
                use windows::Win32::UI::WindowsAndMessaging::GetWindowThreadProcessId;
                let mut owner = 0;
                if unsafe { GetWindowThreadProcessId(HWND(self.window as _), Some(&mut owner)) }
                    == 0
                    || owner != self.owner
                {
                    return Err(E_ABORT.into());
                }
            }
            let mut fresh = false;
            for _ in 0..3 {
                let Ok(f) = self.pool.TryGetNextFrame() else {
                    break;
                };
                if f.ContentSize()? != self.size {
                    self.resized = true;
                    return Err(E_ABORT.into());
                }
                let access: IDirect3DDxgiInterfaceAccess = f.Surface()?.cast()?;
                converter.set_input(&unsafe { access.GetInterface::<ID3D11Texture2D>()? })?;
                if let Some(old) = self.frame.replace(f) {
                    old.Close()?;
                }
                fresh = true;
            }
            Ok(self.frame.as_ref().map(|_| fresh))
        }
    }
    impl Drop for Session {
        fn drop(&mut self) {
            let _ = self.item.RemoveClosed(self.cookie);
            let _ = self.session.Close();
            if let Some(f) = self.frame.take() {
                let _ = f.Close();
            }
            let _ = self.pool.Close();
        }
    }
}
