#pragma once
extern "C" {
#include <hidsdi.h>
}
#include <xinput.h>
namespace receivers {
// CompX 8K status request. Only touch the vendor collection of this receiver.
// Packet layout reference: Wireless-Device-Battery-Monitor, drivers/kysona.cpp.
bool transfer(HANDLE device,BYTE (&packet)[17],bool send){
    OVERLAPPED op{};
    op.hEvent=CreateEventW(nullptr,TRUE,FALSE,nullptr);
    if(!op.hEvent)return false;
    DWORD bytes=0;
    BOOL ok=send?WriteFile(device,packet,17,&bytes,&op):ReadFile(device,packet,17,&bytes,&op);
    if(!ok&&GetLastError()==ERROR_IO_PENDING){
        if(WaitForSingleObject(op.hEvent,240)!=WAIT_OBJECT_0)CancelIoEx(device,&op);
        ok=GetOverlappedResult(device,&op,&bytes,TRUE);
    }
    CloseHandle(op.hEvent);
    return ok&&bytes==17;
}
int mouse(HANDLE h){
    PHIDP_PREPARSED_DATA desc=nullptr;
    if(!HidD_GetPreparsedData(h,&desc))return -1;
    HIDP_CAPS caps{};HidP_GetCaps(desc,&caps);HidD_FreePreparsedData(desc);
    if(caps.UsagePage!=0xff02||caps.Usage!=2||caps.InputReportByteLength!=17||caps.OutputReportByteLength!=17)return -1;
    BYTE data[17]={8,4};data[16]=0x49;
    if(!transfer(h,data,true))return -2;
    for(int i=0;i<4&&transfer(h,data,false);++i){
        BYTE sum=0;for(auto b:data)sum+=b;
        if(sum==0x55&&data[0]==8&&data[1]==4&&!data[2]&&data[6]<=100&&(data[6]||data[8]||data[9]))return data[6]+(data[7]==1?101:0);
    }
    return -2;
}
void scan(vector<Reading>& rows){
    // Serialized by dataBusy. Keep one last reading only while its receiver remains.
    static Str last,receiver;
    bool present=false;
    GUID g;HidD_GetHidGuid(&g);
    auto list=SetupDiGetClassDevsW(&g,nullptr,nullptr,DIGCF_PRESENT|DIGCF_DEVICEINTERFACE);
    if(list!=INVALID_HANDLE_VALUE){
        SP_DEVICE_INTERFACE_DATA iface{sizeof(iface)};
        for(DWORD n=0;SetupDiEnumDeviceInterfaces(list,nullptr,&g,n,&iface);n++){
            alignas(void*) BYTE buffer[2048]{};
            auto detail=reinterpret_cast<SP_DEVICE_INTERFACE_DETAIL_DATA_W*>(buffer);
            detail->cbSize=sizeof(*detail);
            if(!SetupDiGetDeviceInterfaceDetailW(list,&iface,detail,sizeof(buffer),nullptr,nullptr))continue;
            auto path=detail->DevicePath;
            if(!StrStrIW(path,L"vid_373b&pid_1278&"))continue;
            auto h=CreateFileW(path,GENERIC_READ|GENERIC_WRITE,FILE_SHARE_READ|FILE_SHARE_WRITE,nullptr,OPEN_EXISTING,FILE_FLAG_OVERLAPPED,nullptr);
            if(h==INVALID_HANDLE_VALUE)continue;
            int pct=mouse(h);CloseHandle(h);
            if(pct==-1)continue;
            present=true;
            if(receiver!=path){receiver=path;last.clear();}
            if(pct>=0)last=to_wstring(pct%101)+L"%";
            rows.push_back({L"Wireless mouse 8K",last.empty()?L"Move to wake":last+(pct<0?L" · Last":pct>=101?L" · Charging":L""),true});
            break;
        }
        SetupDiDestroyDeviceInfoList(list);
    }
    if(!present)last.clear();
    auto mod=LoadLibraryExW(L"xinput1_4.dll",nullptr,LOAD_LIBRARY_SEARCH_SYSTEM32);
    if(!mod)return;
    auto readBattery=reinterpret_cast<decltype(&XInputGetBatteryInformation)>(GetProcAddress(mod,"XInputGetBatteryInformation"));
    if(readBattery)for(DWORD i=0;i<4;i++){
        XINPUT_BATTERY_INFORMATION b{};
        const wchar_t* levels[]={L"Empty",L"Low",L"Medium",L"Full"};
        if(readBattery(i,BATTERY_DEVTYPE_GAMEPAD,&b)==ERROR_SUCCESS&&b.BatteryType>BATTERY_TYPE_WIRED&&b.BatteryType!=BATTERY_TYPE_UNKNOWN&&b.BatteryLevel<4)
            rows.push_back({L"Controller "+to_wstring(i+1),levels[b.BatteryLevel],true});
    }
    FreeLibrary(mod);
}
}
