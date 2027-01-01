#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#define _WIN32_WINNT 0x0A00
#include <windows.h>
#include <objbase.h>
#include <atomic>
#include <string>
#include <filesystem>
#include <thread>
#include <deque>
#include <mutex>
#include <vector>
#include <functional>
#include <cstdio>
using namespace std;
#include "../source/CapturePipe.h"
int main(){
    capturePipe::Session s;
    bool authenticated=false;
    capturePipe::Child probe;
    if(!probe.run(s,"PROBE @NONCE@\n",[&](string line){authenticated=line=="DONE PROBE";})||!authenticated)return 1;
    puts("PASS authenticated sibling on private pipes");
    // Exercise the exact host transport using generated frames only.
    capturePipe::Child child;
    bool saved=false,started=false,disabled=false;
    string path=filesystem::current_path().string()+"\\fixture";
    string request="START\tPATTERN\t0\t1280\t720\t30\tauto\t10\t3\t0\t0\t0\t0\t0\t0\t0\t100\t100\t4\t"+path+
                   "\t12\t0\nOUTPUT \nMIC \n";
    int stage=0;
    bool ok=child.run(s,request,[&](string line){
        if(line=="RECORDING")started=true;
        if(line=="RING 0")disabled=true;
        if(line.starts_with("CLIP\t"))saved=true;
        if(!line.starts_with("STAT "))return;
        switch(stage++){
            case 1:s.enqueue("RECORD");break;
            case 2:s.enqueue("SAVE");break;
            case 3:s.enqueue("NO_REPLAY");break;
            case 4:s.enqueue("REPLAY");break;
            case 5:s.enqueue("END");break;
            case 6:s.stop=true;break;
        }
    });
    if(!(started&&ok&&saved&&disabled))return 2;
    puts("PASS recording, replay save, release and re-arm, end, stop");
}
