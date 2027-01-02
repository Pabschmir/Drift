#pragma once
namespace runtimePolicy {
// opt.visible includes every enabled output. A dashboard requests all sensors,
// whereas the compact monitor shows only CPU and memory.
struct Demand {
    bool cpu,ram,disk,network,gpu,privacy;
    bool metrics()const{return cpu||ram||disk||network||gpu;}
    template<class Stats> bool changed(const Stats& a,const Stats& b)const{
        return (cpu&&a.cpu!=b.cpu)||(ram&&(a.ram!=b.ram||a.memory!=b.memory))||
            (disk&&a.storage!=b.storage)||(network&&(a.network!=b.network||a.networkLoad!=b.networkLoad))||
            (gpu&&a.gpuLoad!=b.gpuLoad)||(privacy&&(a.mic!=b.mic||a.camera!=b.camera));
    }
};
template<class Options> Demand demand(const Options& opt,bool full,bool header=false){
    bool compact=header||opt.visible(layout::Monitor);
    return {full||compact||opt.visible(layout::ToolCpu),
            full||compact||opt.visible(layout::ToolRam)||opt.visible(layout::ToolMemory),
            full||opt.visible(layout::ToolDisk),full||opt.visible(layout::ToolTraffic),
            full||opt.visible(layout::ToolGpu),opt.visible(layout::Privacy)};
}
// Conservation skips the idle OBS event probe, but must still slow the timer.
template<class Refresh> unsigned recorderPeriod(bool conserve,bool& active,bool controls,Refresh refresh){
    if(!conserve||active||controls)refresh();
    return active||controls?350u:2000u;
}
}
