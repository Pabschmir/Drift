#pragma once
namespace units {
struct Unit{const wchar_t* name;double factor;double offset=0;};
const std::vector<std::vector<Unit>> groups{
    {{L"km",1000},{L"mi",1609.344},{L"m",1},{L"ft",.3048},{L"in",.0254},{L"cm",.01},{L"mm",.001},{L"yd",.9144},{L"nmi",1852}},
    {{L"kg",1},{L"lb",.45359237},{L"g",.001},{L"oz",.028349523125}},
    {{L"°C",1},{L"°F",5./9.,-32*5./9.},{L"K",1,-273.15}},
    {{L"km/h",1},{L"mph",1.609344},{L"m/s",3.6},{L"knots",1.852}},
    {{L"L",1},{L"US gal",3.785411784},{L"mL",.001},{L"US fl oz",.0295735295625},{L"UK gal",4.54609}},
    {{L"m²",1},{L"ft²",.09290304},{L"ha",10000},{L"acres",4046.8564224}},
    {{L"USD",1},{L"IDR",1},{L"SGD",1},{L"EUR",1},{L"GBP",1},{L"AUD",1},{L"MYR",1},{L"PHP",1},{L"THB",1},{L"JPY",1},{L"KRW",1},{L"INR",1},{L"CAD",1},{L"CNY",1},{L"HKD",1},{L"VND",1},{L"NZD",1},{L"TWD",1},{L"CHF",1},{L"AED",1}}
};
inline double convert(double amount,Unit from,Unit to){
    return (amount*from.factor+from.offset-to.offset)/to.factor;
}
}
