#pragma once
namespace style13 {
bool applications=true,suggested=true,compactMusic=true,musicHover=true,filled=true,minimal=false,mediaTint=true;
bool expanded=false;
int headerMode=1;
const vector<Str> headers{L"Off",L"Date and time",L"Weather and time",L"Now playing",L"CPU and memory"};
Str family=L"Onest";
Ptr<IDWriteFontCollection1> collection;
Ptr<IDWriteInMemoryFontFileLoader> loader;
PCWSTR face(){return family==L"DM Sans"?L"DM Sans 14pt":family.c_str();}
IDWriteFontCollection* fonts(){return family==L"Inter"||family==L"DM Sans"||family==L"Onest"?collection.Get():nullptr;}
void loadFonts(){
    if(collection)return;
    Ptr<IDWriteFactory5> factory;
    if(FAILED(dw.As(&factory))||FAILED(factory->CreateInMemoryFontFileLoader(&loader))||
       FAILED(factory->RegisterFontFileLoader(loader.Get())))return;
    Ptr<IDWriteFontSetBuilder1> builder;
    if(FAILED(factory->CreateFontSetBuilder(&builder)))return;
    for(int i:{140,141,142,143,146}){
        auto r=FindResourceW(nullptr,MAKEINTRESOURCEW(i),RT_RCDATA);if(!r)continue;
        Ptr<IDWriteFontFile> f;
        if(SUCCEEDED(loader->CreateInMemoryFontFileReference(factory.Get(),LockResource(LoadResource(nullptr,r)),SizeofResource(nullptr,r),nullptr,&f)))
            builder->AddFontFile(f.Get());
    }
    Ptr<IDWriteFontSet> list;
    if(SUCCEEDED(builder->CreateFontSet(&list)))factory->CreateFontCollectionFromFontSet(list.Get(),&collection);
}
void io(bool save){
    if(test)return;
    auto flag=[&](PCWSTR name,bool& value){
        if(save)WritePrivateProfileStringW(L"DesktopStyle",name,value?L"1":L"0",settings.c_str());
        else value=GetPrivateProfileIntW(L"DesktopStyle",name,value,settings.c_str())!=0;
    };
    flag(L"Applications",applications);flag(L"Suggestions",suggested);flag(L"SmallArtwork",compactMusic);
    flag(L"HoverMusic",musicHover);flag(L"AppIcons",filled);flag(L"Minimal",minimal);flag(L"MediaTint",mediaTint);
    if(save){
        WritePrivateProfileStringW(L"DesktopStyle",L"Header",to_wstring(headerMode).c_str(),settings.c_str());
        WritePrivateProfileStringW(L"DesktopStyle",L"Font",family.c_str(),settings.c_str());
    }else{
        headerMode=clamp(int(GetPrivateProfileIntW(L"DesktopStyle",L"Header",1,settings.c_str())),0,4);
        wchar_t name[100]{};GetPrivateProfileStringW(L"DesktopStyle",L"Font",L"Onest",name,100,settings.c_str());family=name;
    }
    if(family==L"Inter"||family==L"DM Sans"||family==L"Onest")loadFonts();
}

}
