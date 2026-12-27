#pragma once
struct WeatherReport{
    struct Hour{Str label,condition;int temp;bool night;};
    struct Day{Str label,condition;int low,high;};
    vector<Hour> hours;
    vector<Day> days;
    Str wind,direction,humidity,uv,feels;
} outlook;
Str weatherLabel(int code){
    return code==0?L"Clear":code<=2?L"Partly cloudy":code==3?L"Cloudy":code<=48?L"Fog":code<=57?L"Drizzle":
           code<=67?L"Rain":code<=77?L"Snow":code<=82?L"Showers":code<=86?L"Snow showers":L"Thunderstorms";
}
WeatherReport parseWeather(JObject json){
    WeatherReport data;
    auto now=json.GetNamedObject(L"current"),hour=json.GetNamedObject(L"hourly"),day=json.GetNamedObject(L"daily");
    auto number=[](JObject obj,PCWSTR key,int i){return int(lround(obj.GetNamedArray(key).GetNumberAt(i)));};
    Str date=now.GetNamedString(L"time").c_str();
    auto times=hour.GetNamedArray(L"time");unsigned i=0;
    while(i<times.Size()&&Str(times.GetStringAt(i).c_str()).substr(0,13)!=date.substr(0,13))++i;
    data.feels=to_wstring(lround(now.GetNamedNumber(L"apparent_temperature")))+L"°";
    data.humidity=to_wstring(lround(now.GetNamedNumber(L"relative_humidity_2m")))+L"%";
    data.wind=to_wstring(lround(now.GetNamedNumber(L"wind_speed_10m")))+L" km/h";
    static const Str directions[]={L"N",L"NE",L"E",L"SE",L"S",L"SW",L"W",L"NW"};
    data.direction=directions[lround(now.GetNamedNumber(L"wind_direction_10m")/45.)%8];
    data.uv=to_wstring(number(hour,L"uv_index",i));
    for(int k=0;k<8&&i+k<times.Size();++k){
        data.hours.push_back({k?Str(times.GetStringAt(i+k).c_str()).substr(11,2):L"Now",
            weatherLabel(number(hour,L"weather_code",i+k)),number(hour,L"temperature_2m",i+k),!number(hour,L"is_day",i+k)});
    }
    static const Str labels[]={L"Sun",L"Mon",L"Tue",L"Wed",L"Thu",L"Fri",L"Sat"};
    SYSTEMTIME t{};t.wYear=stoi(date.substr(0,4));t.wMonth=stoi(date.substr(5,2));t.wDay=stoi(date.substr(8,2));
    FILETIME ft{};SystemTimeToFileTime(&t,&ft);FileTimeToSystemTime(&ft,&t);
    for(int k=0;k<5;++k)data.days.push_back({k?labels[(t.wDayOfWeek+k)%7]:L"Today",
        weatherLabel(number(day,L"weather_code",k)),number(day,L"temperature_2m_min",k),number(day,L"temperature_2m_max",k)});
    return data;
}
unsigned weatherRequest=0;
