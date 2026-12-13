#pragma once
#include <array>
#include <cstdint>
namespace hypermenu::hx {
// Only the nine player forms are covered by the Icons switch.
struct CosmeticOptions {
    enum Slot {Cube,Ship,Ball,Ufo,Wave,Robot,Spider,Swing,Jetpack,Colours,Trails,Death,Icons,Everything,Count};
    static constexpr std::array<const char*,Count> names={
        "Unlock All Cubes","Unlock All Ships","Unlock All Balls","Unlock All UFOs",
        "Unlock All Waves","Unlock All Robots","Unlock All Spiders","Unlock All Swings",
        "Unlock All Jetpacks","Unlock All Colours","Unlock All Trails","Unlock All Death Effects",
        "Unlock All Icons","Unlock Everything"
    };
    unsigned bits=0;
    bool direct(int i)const{return i>=0&&i<Count&&(bits&(1u<<i));}
    bool includes(int i)const{
        return i>=0&&i<Count&&(direct(Everything)||direct(i)||(i<Colours&&direct(Icons)));
    }
    void toggle(int i){if(i>=0&&i<Count)bits^=1u<<i;}
    static constexpr int icon(int type){
        return type>=0&&type<Colours?type:type==98?Death:type==99?Trails:-1;
    }
};
struct LocalSelection {
    int original=0,local=0;
    bool temporary=false;
    void change(int before,int after,bool borrowed){
        if(before==after)return;
        if(!temporary||before!=local)original=before;
        temporary=borrowed;local=after;
    }
    int normal(int current,bool owned){
        if(current!=local||owned)temporary=false;
        return temporary?original:current;
    }
};
} // namespace hypermenu::hx
