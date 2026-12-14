#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <string>
#include <string_view>

namespace hypermenu::hx::input {
struct TouchOutline {
    static constexpr int count=12;
    static constexpr std::string_view initial="f7f7f7f7f7f7";
    struct Point {float x,y;};
    static inline const std::array<Point,count> directions=[] {
        std::array<Point,count> out{};
        for(int i=0;i<count;++i){
            float a=6.2831853f*i/count;
            out[i]={std::sin(a),std::cos(a)};
        }
        return out;
    }();
    std::array<int,count> radii{};
    static bool valid(std::string_view s){
        return s.size()==count&&s.find_first_not_of("123456789abcdef")==s.npos;
    }
    explicit TouchOutline(std::string_view s=initial){
        if(!valid(s))s=initial;
        for(int i=0;i<count;++i)radii[i]=s[i]<='9'?s[i]-'0':s[i]-'a'+10;
    }
    std::string encode()const{
        std::string out(count,'1');
        for(int i=0;i<count;++i)out[i]="0123456789abcdef"[radii[i]];
        return out;
    }
    Point point(int i)const{
        return {directions[i].x*radii[i]/15.f,directions[i].y*radii[i]/15.f};
    }
    int nearest(float x,float y)const{
        int best=0;float closest=4;
        for(int i=0;i<count;++i){
            auto p=point(i);float d=(p.x-x)*(p.x-x)+(p.y-y)*(p.y-y);
            if(d<closest){best=i;closest=d;}
        }
        return best;
    }
    void drag(int i,float x,float y){
        if(i<0||i>=count||!std::isfinite(x+y))return;
        float distance=std::clamp(x*directions[i].x+y*directions[i].y,1.f/15,1.f);
        radii[i]=int(std::round(distance*15));
    }
};
}
