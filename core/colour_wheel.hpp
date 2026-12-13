#pragma once
#include <algorithm>
#include <array>
#include <cmath>
namespace hypermenu::hx {
inline constexpr std::array<int,8> swatches={0xa855f7,0x53c5ff,0x42edb1,0xffd469,0xff5c83,0xffffff,0x19171f,0x000000};
struct ColourWheel {
    static constexpr double tau=6.283185307179586;
    double hue=0,saturation=0,value=1;
    int rgbAt(double brightness)const{
        double h=hue*6.;
        auto channel=[&](double shift){
            double k=std::fmod(h+shift,6.);
            double factor=1-saturation*std::clamp(std::min(k,4.-k),0.,1.);
            return int(std::round(255*brightness*factor));
        };
        return channel(5)*65536+channel(3)*256+channel(1);
    }
    int rgb()const{return rgbAt(value);}
    void load(int colour){
        double r=((colour>>16)&255)/255.,g=((colour>>8)&255)/255.,b=(colour&255)/255.;
        value=std::max({r,g,b});auto d=value-std::min({r,g,b});
        saturation=value>0?d/value:0;
        if(d>0){
            hue=(value==r?(g-b)/d:value==g?2+(b-r)/d:4+(r-g)/d)/6;
            if(hue<0)hue+=1;
        }
    }
    void pick(double dx,double dy){
        if(!std::isfinite(dx)||!std::isfinite(dy))return;
        saturation=std::min(1.,std::hypot(dx,dy));
        if(saturation>.0001){hue=std::atan2(dy,dx)/tau;if(hue<0)hue+=1;}
        if(value==0)value=1;
    }
    void brightness(double t){if(std::isfinite(t))value=std::clamp(t,0.,1.);}
    float x()const{return float(std::cos(tau*hue)*saturation);}
    float y()const{return float(std::sin(tau*hue)*saturation);}
};
}
