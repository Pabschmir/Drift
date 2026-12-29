#pragma once
namespace cadence {
// An idle meter has no timer. Timeline-only consumers don't need audio peak sampling.
inline unsigned interval(bool playing,bool popup,bool player,bool lyrics,bool dock,bool strip,bool conserve){
    if(popup||player)return playing?(popup?24:45):240;
    if(playing&&dock&&!conserve)return 45;
    if(lyrics)return playing?200:500;
    if(!playing||conserve)return 0;
    return strip?500:0;
}
}
