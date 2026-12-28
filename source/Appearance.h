#pragma once
namespace appearance {
enum Theme {Automatic, Dark, Light};
int theme=Automatic, color=0;
int custom=0x72cfff;
const vector<Str> themes={L"Adaptive glass",L"Dark",L"Light"};
const vector<Str> names={L"Neutral",L"Sky",L"Mint",L"Lilac",L"Rose",L"Amber",L"Custom"};
constexpr UINT onDark[]={0xF3F3F3,0x88CBFF,0x80E4C1,0xC7AEFF,0xFFA6C3,0xFFCB77};
constexpr UINT onLight[]={0x171717,0x005FA8,0x006B50,0x673AB2,0xA52056,0x844900};
static_assert(size(onDark)==size(onLight));
UINT shade(bool light,int index){
    if(index<int(size(onDark)))return light?onLight[index]:onDark[index];
    // Keep small text and the switch thumb legible on both themes.
    int r=custom>>16,g=(custom>>8)&255,b=custom&255;
    float luma=(r*3+g*6+b)*.1f;
    if(light&&luma>118){float f=118/luma;return (int(r*f)<<16)|(int(g*f)<<8)|int(b*f);}
    if(!light&&luma<155){
        float f=100/(255-luma);
        return (int(255-(255-r)*f)<<16)|(int(255-(255-g)*f)<<8)|int(255-(255-b)*f);
    }
    return custom;
}
}
