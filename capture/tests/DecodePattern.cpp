// Local Windows Media Foundation check for the two generated PATTERN files.
// No device enumeration, audio playback, video output or display acquisition.
#define NOMINMAX
#include <windows.h>
#include <mfapi.h>
#include <mfidl.h>
#include <mfreadwrite.h>
#include <wrl.h>
#include <filesystem>
#include <iostream>
using Microsoft::WRL::ComPtr;

void verify(HRESULT hr){if(FAILED(hr))throw hr;}
int decode(const wchar_t* file,bool audio){
    ComPtr<IMFSourceReader> reader;
    verify(MFCreateSourceReaderFromURL(file,nullptr,&reader));
    DWORD stream=audio?MF_SOURCE_READER_FIRST_AUDIO_STREAM:MF_SOURCE_READER_FIRST_VIDEO_STREAM;
    verify(reader->SetStreamSelection(MF_SOURCE_READER_ALL_STREAMS,FALSE));
    verify(reader->SetStreamSelection(stream,TRUE));
    ComPtr<IMFMediaType> format,source;
    verify(reader->GetNativeMediaType(stream,0,&source));
    GUID codec{};
    verify(source->GetGUID(MF_MT_SUBTYPE,&codec));
    if(codec!=(audio?MFAudioFormat_AAC:MFVideoFormat_H264))throw E_UNEXPECTED;
    verify(MFCreateMediaType(&format));
    verify(format->SetGUID(MF_MT_MAJOR_TYPE,audio?MFMediaType_Audio:MFMediaType_Video));
    verify(format->SetGUID(MF_MT_SUBTYPE,audio?MFAudioFormat_PCM:MFVideoFormat_NV12));
    verify(reader->SetCurrentMediaType(stream,nullptr,format.Get()));
    int n=0;
    LONGLONG last=0,worst=0,first=0,finish=0;
    for(;;){
        ComPtr<IMFSample> sample;
        DWORD flags=0;LONGLONG now=0;
        verify(reader->ReadSample(stream,0,nullptr,&flags,&now,&sample));
        if(flags&MF_SOURCE_READERF_ERROR)throw E_FAIL;
        if(sample){
            DWORD length=0;
            verify(sample->GetTotalLength(&length));
            if(!length||(n&&now<last))throw E_UNEXPECTED;
            if(n&&now-last>worst)worst=now-last;
            if(!n)first=now;
            LONGLONG duration=0;verify(sample->GetSampleDuration(&duration));finish=now+duration;
            last=now;++n;
        }
        if(flags&MF_SOURCE_READERF_ENDOFSTREAM)break;
    }
    if(!n)throw E_FAIL;
    std::cout<<(audio?" audio_ms=":" video_ms=")<<(finish-first)/10000.0
        <<(audio?" audio_start=":" video_start=")<<first/10000.0<<" ";
    if(!audio)std::cout<<"video_frames="<<n<<" max_interval_ms="<<worst/10000.0;
    else std::cout<<" audio_packets="<<n<<"\n";
    return n;
}
int wmain(int argc,wchar_t** argv)try{
    if(argc!=2||std::filesystem::path(argv[1]).extension()!=L".mp4")return 2;
    verify(CoInitializeEx(nullptr,COINIT_MULTITHREADED));
    verify(MFStartup(MF_VERSION));
    decode(argv[1],false);decode(argv[1],true);
    verify(MFShutdown());CoUninitialize();return 0;
}catch(HRESULT e){std::cerr<<"Decode error 0x"<<std::hex<<e<<"\n";return 1;}
