"""Regenerate the curated engine modules from a verified local checkout of the pin. Never executes upstream."""
import hashlib,sys,re
from pathlib import Path
base=Path(sys.argv[1])
src=Path("src")
ledger=[]
def read(name):
    path=base/'src'/(name+'.rs')
    data=path.read_bytes().replace(b'\r\n',b'\n')
    oid=hashlib.sha1(b'blob '+str(len(data)).encode()+b'\0'+data).hexdigest()
    if oid+'  src/'+name+'.rs' not in Path('notices/input-blobs.txt').read_text().splitlines():
        raise ValueError('Review upstream changes and update the source ledger before regenerating '+name)
    ledger.append(f'{oid}  src/{name}.rs')
    return data.decode()
def save(name,s):
    (src/(name+'.rs')).write_text('// Adapted from Crust, Copyright (c) 2026 kleo6647. MIT, see notices/Crust-MIT.txt.\n'+s.strip()+'\n',encoding='utf8')
def cut(s,a,b,new=''):
    i=s.index(a);j=s.index(b,i)
    return s[:i]+new+s[j:]
v=read('video')
s='use crate::{now,buffer::SECOND};\n'+v[v.index('use std::cell'):v.index('use std::sync')]+v[v.index('use windows::Win32::Foundation'):v.index('use windows::Win32::System::WinRT')]+ 'use windows::core::{Error,Interface,Result};\n'+v[v.index('pub fn create_device'):v.index('#[cfg(test)]')]
s=cut(s,'    /// Draws the mouse','    outputs:').replace('pointer: None, area, screen: (screen_width, screen_height), ','')
s=cut(s,'    /// The newest picture','    pub fn set_input')
s=s.replace('self.pointer.as_ref().map_or(Ok(()), |p| p.draw(texture, slice, self.area, self.screen))','Ok(())')
s=s.replace('fn parameter_sets','pub fn parameter_sets').replace('struct Timer(', 'pub struct Timer(').replace('fn wait_until','pub fn wait_until').replace('fn new() -> Result<Self>', 'pub fn new() -> Result<Self>')
s=s.replace('use crate::{now,buffer::SECOND};','use crate::now;').replace(', IDXGIDevice','').replace('use windows::Win32::Graphics::Gdi::*;','').replace('{Error,Interface,Result}', '{Interface,Result}')
save('video',s)
e=read('encoder').replace('use crate::nvidia::Live;','')
e=cut(e,'    // Set this variable','    let input')
e=cut(e,'/// Whether Windows can open','fn name')
e=cut(e,'/// Recording, on whatever','struct Windows','pub type Encoder = Windows;\n').replace('struct Windows {','pub struct Windows {')
e=cut(e,'    /// For PCs without','impl Windows {','''}
impl Windows {
 pub fn new(device:&ID3D11Device,settings:Settings, vendor:&str)->Result<Self>{
    let mut error=Error::new(MF_E_TOPO_CODEC_NOT_FOUND,"No matching hardware H.264 encoder");
    for activate in available(true,false)?{
        let label=name(&activate).to_ascii_lowercase();
        if vendor!="auto" && !label.contains(vendor){continue}
        match Self::open(&activate,true,device,settings){
            Ok(w)=>{println!("ENCODER {}",label.replace(['\\r','\\n','\\t']," ")); return Ok(w)},
            Err(err)=>{let _=unsafe{activate.ShutdownObject()};error=err}
        }
    }
    Err(error)
 }
}
''')
e=cut(e,'            } else {\n                // Encoding takes','            transform.ProcessMessage(MFT_MESSAGE_NOTIFY_BEGIN','            } else {unreachable!()};\n')
e=cut(e,'            Kind::Cpu(cpu) => {','        };')
e=cut(e,'            Kind::Cpu(cpu) => return','        };')
e=cut(e,'impl Cpu {','/// Takes one encoded')
e=e.replace('fn poll(','pub fn poll(').replace('fn encode(','pub fn encode(')
e=e.replace('    frame_time: i64,','    frame_time:i64, drained:bool,').replace('Ok(Windows { activate:', 'Ok(Windows { drained:false,activate:')
e=e.replace('fn finish(&self)', 'pub fn drain(&mut self,mut emit:impl FnMut(Packet))').replace('let Kind::Chip { events, .. } = &self.kind else { return Ok(()) };','let Kind::Chip { events, .. } = &self.kind; self.drained=true;')
e=e.replace('drop(take_output(&self.transform, None)?)','if let Some(p)=take_output(&self.transform,None)?{emit(p)}').replace('let _ = self.finish();','if !self.drained {let _=self.drain(|_|{});}')
e=e.replace('crate::log("The video encoder did not finish in time.");\n        Ok(())','Err(E_FAIL.into())')
e=e.replace('let (mut data, mut length)', 'let pts=sample.GetSampleTime()?;\n        let (mut data, mut length)').replace('pts: sample.GetSampleTime()?,','pts,')
e=e.replace('let packet = Packet {','if data.is_null()||length==0||length>16777216 {buffer.Unlock()?;return Err(E_FAIL.into())}\n        let packet = Packet {')
e=e.replace('let textures = IMF','if raw.is_null(){return Err(E_FAIL.into())}\n                let textures = IMF').replace('let texture = ID3','if raw.is_null(){return Err(E_FAIL.into())}\n                let texture = ID3')
e=e.replace('let list = (0..count','if count>0 && found.is_null(){return Err(E_FAIL.into())}\n        let list = (0..count')
e=e.replace('use windows::Win32::System::Threading::{GetCurrentThread, SetThreadPriority, THREAD_PRIORITY_NORMAL};','').replace('use std::time::{Duration, Instant};','use std::time::{Duration, Instant};')
e=e.replace('use windows::Win32::Graphics::Dxgi::Common::*;', '').replace('    pub quality: u32,','').replace('    /// See ' + chr(96)+'Config::quality'+chr(96)+'.','')
e=e.replace('pub fn new(device:&ID3D11Device','''pub fn primed(&self)->bool{matches!(self.kind,Kind::Chip{wanted:1..,..})}
 pub fn new(device:&ID3D11Device''')
save('encoder',e)
s=read('buffer')
s=s.replace('Sender','SyncSender').replace('let _ = r.send(event());','if r.try_send(event()).is_err(){ crate::FAILED.store(true,std::sync::atomic::Ordering::Release); }')
s=s.replace('impl Buffer {','''impl Buffer {
    /// Span of the actually retained, keyframe-aligned video, in milliseconds.
    pub fn span_ms(&self) -> i64 {
        match (self.video.front(), self.video.back()) {
            (Some(first), Some(last)) => (last.pts - first.pts).max(0) / 10_000,
            _ => 0,
        }
    }

    pub fn metrics(&self)->(usize,usize,usize) {
       let audio:usize=self.audio.iter().map(|a|a.0.bytes()+a.1.as_ref().map_or(0,Packed::bytes)).sum();
       let mut ram=audio;let mut disk=0;
       for f in &self.video{match &f.data {Data::Memory(d)=>ram+=d.len(),Data::Drive(p)=>disk+=p.length}}
       (ram,disk,self.video.len())
    }
''').replace('self.video.clear();','self.video.clear();self.audio.clear();')
s=s.replace('impl Buffer {','''impl Buffer {
    pub fn initialized(&self)->bool {self.format.is_some()}
    pub fn replay(&mut self,seconds:u32){
        self.keep=seconds as i64*SECOND;
        if seconds==0 {self.video.clear();self.audio.clear();}
    }
''').replace('let (key, oldest_wanted)', 'if self.keep==0 || self.video.is_empty() && !p.key {return} let (key, oldest_wanted)').replace('let oldest_wanted = self.video','if self.keep==0 {return} let oldest_wanted = self.video')
s=s.replace('assert!(length <= 6 * SECOND);','assert_eq!(b.span_ms(), length / 10_000);\n            assert!(length <= 6 * SECOND);')
s=s.replace('assert!(b.audio.len() <= 75);','''assert!(b.audio.len() <= 75);
        b.replay(0);
        assert_eq!(b.span_ms(), 0);
        b.replay(5);
        b.push_video(packet(90 * SECOND, false));
        assert_eq!(b.span_ms(), 0);''')
save('buffer',s)
s=read('drive').split('#[cfg(test)]')[0]
s=cut(s,'        // Windows deletes','        Ok(Writer')
s=s.replace('    length: usize,','    pub(crate) length: usize,').replace('crust-replay-','drift-buffer-').replace('Keeping it in RAM instead.','Disk buffer failed.')
s=s.replace('done += file.seek_write(&p.data[done..], start + done as u64)?;', '''let n=file.seek_write(&p.data[done..], start + done as u64)?;
            if n==0{return Err(std::io::ErrorKind::WriteZero.into())}done+=n;''')
s=s.replace('self.size += p.data.len() as u64;', 'self.size += p.data.len() as u64;crate::WRITES.fetch_add(p.data.len() as u64,Ordering::Relaxed);')
s=s.replace('let newest = self.files.len().saturating_sub(1);','if !shared.lock().unwrap().has_video(){self.files.clear();return Ok(())} let newest = self.files.len().saturating_sub(1);')
save('drive',s)
s=read('pack').replace('impl Packed {','impl Packed {\n    pub(crate) fn bytes(&self)->usize {self.data.len()}')
s=s.split('    fn time_on_real_sound')[0].rstrip()
if s.endswith(']'):s=s[:s.rfind('#[test]')]+'}\n'
save('pack',s.replace('/// Needs a file with 48 kHz stereo sound in PCM.',''))
s=read('mp4').split('#[cfg(test)]')[0]
s=s.replace('let buffer = MFCreateMemoryBuffer','if data.is_empty()||data.len()>16777216{return Err(windows::Win32::Foundation::E_FAIL.into())}\n        let buffer = MFCreateMemoryBuffer').replace('std::ptr::copy_nonoverlapping','if to.is_null(){buffer.Unlock()?;return Err(windows::Win32::Foundation::E_FAIL.into())}\n        std::ptr::copy_nonoverlapping')
s=s.replace('self.early_audio.push(s.clone());','if self.early_audio.len()>400{return Err(windows::Win32::Foundation::E_FAIL.into())} self.early_audio.push(s.clone());')
s=s.replace('pub fn finish(self) -> Result<()> {','pub fn finish(self) -> Result<()> {if self.base.is_none(){return Err(windows::Win32::Foundation::E_FAIL.into())}')
save('mp4',s)
a=read('audio').split('#[cfg(test)]')[0].replace('use crate::game::{self, Game};','')
a=cut(a,'/// Waits 100','/// Collects')
a=cut(a,'    game.game_only','            let volume =','''    game.pid=config.pid;
    let mut voice=config.mic.then(||Track::new(eCapture,config.mic_device.clone()));
    while !stop.load(Ordering::Acquire){
        std::thread::sleep(Duration::from_millis(if game.pid>0{10}else{40}));
        if game.poll().is_some(){report("Audio source lost");return}
        if let Some(v)=&mut voice {
            v.off=MUTED.load(Ordering::Acquire);
            if v.off {v.device=None; v.packets.clear();}
            if v.poll().is_some(){report("Mic lost");return}
        }
        while let Some(p)=game.packets.front(){
            if voice.as_ref().is_some_and(|v|end(p)>v.timeline.next()){break}
            let p=louder(game.packets.pop_front().unwrap(),config.pc_volume);
''')
a=cut(a,'    /// Records only the game','    timeline: Timeline,','    pid:u32,\n')
a=cut(a,'            game_only: false,','            timeline:','            pid:0,\n')
a=cut(a,'        // Once a second','    fn collect','''        if self.device.is_none(){
            self.device=Some(if self.pid!=0 { Device::of_process(self.pid,String::new())? }
            else {
                let devices:IMMDeviceEnumerator=unsafe{CoCreateInstance(&MMDeviceEnumerator,None,CLSCTX_ALL)?};
                let (d,id)=find_device(&devices,self.kind,&self.wanted)?;
                Device::open(&d,id,self.kind)?
            });
        }
        self.collect()
    }

''')
a=a.replace('let device = devices.GetDefaultAudioEndpoint','if !wanted.is_empty(){return Err(ERROR_TIMEOUT.into())}\n        let device = devices.GetDefaultAudioEndpoint')
a=a.replace('let size = frames as usize','if frames==0||frames>48000|| (data.is_null() && flags & AUDCLNT_BUFFERFLAGS_SILENT.0 as u32==0){self.source.ReleaseBuffer(frames)?;return Err(ERROR_TIMEOUT.into())}\n                let size = frames as usize')
a=re.sub(r'^.*(?:THREAD_PRIORITY_HIGHEST|devices: Option<IMMDeviceEnumerator>|devices: None|polls: (?:u32|0),).*\n','',a,flags=re.M)
a=cut(a,'pub fn microphones()', 'struct Device {').replace('ERROR_TIMEOUT, PROPERTYKEY','ERROR_TIMEOUT').replace('{GUID, HRESULT','{HRESULT')
a=a.replace('    id: String,\n','    _id: String,\n').replace('client, source, id, offset:', 'client, source, _id:id, offset:')
a=a.replace('&& device.GetState()? == DEVICE_STATE_ACTIVE','&& device.GetState()? == DEVICE_STATE_ACTIVE && device.cast::<IMMEndpoint>()?.GetDataFlow()? == kind')
a=a.replace('let mut wanted = AUDIOCLIENT_ACTIVATION_PARAMS {','let wanted = Box::leak(Box::new(AUDIOCLIENT_ACTIVATION_PARAMS {').replace('};\n        // Never dropped','}));\n        // Never dropped')
a=a.replace('size_of_val(&wanted)','size_of_val(wanted)').replace('&raw mut wanted as _','wanted as *mut AUDIOCLIENT_ACTIVATION_PARAMS as _')
a=a.replace('Box::leak(Box::new(AUDIOCLIENT_ACTIVATION_PARAMS {','std::sync::Arc::new(AUDIOCLIENT_ACTIVATION_PARAMS {').replace('}));\n        // Never dropped','});\n        // Never dropped')
a=a.replace('size_of_val(wanted)','size_of_val(&*wanted)').replace('wanted as *mut AUDIOCLIENT_ACTIVATION_PARAMS as _','std::sync::Arc::as_ptr(&wanted) as *mut u8')
a=a.replace('struct Activated(mpsc::Sender<()>);','struct Activated(mpsc::Sender<()>,#[allow(dead_code)] std::sync::Arc<AUDIOCLIENT_ACTIVATION_PARAMS>);').replace('Activated(done).into()', 'Activated(done,wanted.clone()).into()')
save('audio',a)
s=read('screens')
save('adapter','use windows::Win32::Graphics::{Gdi::HMONITOR,Dxgi::*};\n'+s[s.index('pub fn card'):s.index('/// Whether a monitor shows HDR')])
s=read('main')
save('clock','use std::sync::OnceLock;\nuse windows::Win32::System::Performance::*;\nuse crate::buffer;\n'+s[s.index('pub fn now()'):s.index('\n}',s.index('pub fn now()'))+2])
assert ledger==Path('notices/input-blobs.txt').read_text().splitlines()
