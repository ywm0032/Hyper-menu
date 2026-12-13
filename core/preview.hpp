#pragma once
#include "lab.hpp"
namespace hypermenu::hx {
inline const Fields lookSettings={
    {"form","Form","Cube","Cube|Ship|Ball|UFO|Wave|Robot|Spider|Swing|Jetpack"},
    tintField("primary","Primary","#AD62FF"),tintField("secondary","Secondary","#79E3FF"),
    {"trail","Trail","Ribbon","Off|Ribbon|Dots|Wave|Rainbow"},tintField("tail","Trail colour","#C892FF"),
    {"burst","Death effect","Sparks","Off|Sparks|Rings|Shards"},tintField("particles","Burst colour","#FEC267"),
    flagField("outline","Glow outline",true),{"size","Scale",1,.6,1.5,.05}
};
inline const Fields practiceSettings={
    {"scenario","Obstacle","Mixed","Mixed|Spike|Saw|Block|Slope|Moving"},
    {"speed","Speed",1,.25,2.5,.25},flagField("flash","Flash",true),
    tintField("hit","Hit colour","#FF506D"),{"opacity","Opacity",.35,.05,1,.05},
    {"duration","Flash (ms)",250,50,1000,25}
};
inline int selectionIndex(Field const& field,Bag const& values){
    auto names=split(field.options);
    auto it=std::find(names.begin(),names.end(),field.read(values));
    return it==names.end()?0:int(it-names.begin());
}
// Menu-only test lane in logical coordinates. No PlayLayer, rewards, level
// objects, saved attempts or global game input are involved in the simulation.
struct PracticeLane {
    enum class Kind {Spike,Saw,Block,Slope,Moving};
    static constexpr float width=300,height=94,floorY=12,r=6;
    static constexpr double step=1./240;
    struct Obstacle {Kind kind;float x,y,w,h;};
    int mode=0,round=0,hits=0;
    double time=0,contact=0,remainder=0,since=10;
    float px=50,py=floorY+r,velocity=0,travel=0;
    bool running=false,dragging=false,inside=false,grounded=true;
    double accuracy()const{return time>0?std::clamp(100*(1-contact/time),0.,100.):100;}
    Obstacle obstacle()const{
        auto k=Kind(mode==0?round%5:mode-1);
        float w=k==Kind::Slope?44:k==Kind::Block?24:k==Kind::Moving?18:22;
        float h=k==Kind::Slope?26:k==Kind::Block?23:k==Kind::Saw?22:20;
        return {k,255-travel,floorY+(k==Kind::Moving?float(13+13*std::sin(time*6-2.5)):0),w,h};
    }
    static bool overlaps(Obstacle o,float x,float y){
        if(x+r<=o.x||x-r>=o.x+o.w||y+r<=o.y||y-r>=o.y+o.h)return false;
        if(o.kind==Kind::Saw){
            auto dx=std::max(0.f,std::abs(x-o.x-o.w*.5f)-r);
            auto dy=std::max(0.f,std::abs(y-o.y-o.h*.5f)-r);
            return dx*dx+dy*dy<o.w*o.w*.25f;
        }
        if(o.kind==Kind::Spike){
            auto dx=std::max(0.f,std::abs(x-o.x-o.w*.5f)-r);
            return y-r<o.y+o.h*(1-2*dx/o.w);
        }
        if(o.kind==Kind::Slope)return y-r<o.y+o.h*std::min(1.f,(x+r-o.x)/o.w);
        return true;
    }
    void sense(){
        bool hit=overlaps(obstacle(),px,py);
        if(hit&&!inside){++hits;since=0;}
        inside=hit;
    }
    void reset(int selected){
        *this={};mode=std::clamp(selected,0,5);
    }
    void place(float x,float y){
        if(!std::isfinite(x+y))return;
        dragging=true;velocity=0;
        px=std::clamp(x,r,width-r);py=std::clamp(y,floorY+r,height-r);
        grounded=py<=floorY+r;
        sense();
    }
    void jump(){
        if(!dragging&&grounded){
            velocity=143;grounded=false;running=true;
        }
    }
    void tick(){
        time+=step;
        travel+=float(94*step);
        if(travel>302){travel-=302;round=(round+1)%5;}
        if(!dragging){
            auto o=obstacle();
            float prev=py;
            velocity-=float(335*step);py+=velocity*float(step);
            float surface=floorY;
            if(o.kind==Kind::Block&&px+r>o.x&&px-r<o.x+o.w&&prev-r>=o.y+o.h-.001f)
                surface=o.y+o.h;
            grounded=py<=surface+r;
            if(grounded){py=surface+r;velocity=0;}
        }
        sense();if(inside)contact+=step;
    }
    void advance(double dt,double speed){
        if(!std::isfinite(dt+speed)||dt<=0)return;
        // Visual feedback uses elapsed UI time even when the lane is paused.
        since=std::min(10.,since+dt);
        if(!running)return;
        remainder+=std::min(.1,dt)*std::clamp(speed,.25,2.5);
        while(remainder+1e-10>=step){remainder-=step;tick();}
    }
};
} // namespace hypermenu::hx
