#pragma once
#include <algorithm>
#include <cstddef>
#include <vector>
#include "lab.hpp"

namespace hypermenu::hx {
// Shared by individual emitters, sprite effects and Cocos particle batches.
struct ParticleFilter {
    bool all=false,land=false,move=false,ship=false,robot=false,ufo=false;
    bool dash=false,swing=false,temp=false,level=false,death=false;
    bool any()const{return all||land||move||ship||robot||ufo||dash||swing||temp||level||death;}
    bool trailing(bool inShip)const{return move||(ship&&inShip);}
    static ParticleFilter resolve(Config const& cfg,bool photo,bool reduced,bool suspended){
        auto on=[&](int i){return !suspended&&cfg.active[i];};
        bool all=on(Particles)||reduced||(photo&&cfg.opt[Photo].yes("particles"))||
            (on(Performance)&&cfg.opt[Performance].yes("particles",true));
        const auto& settings=cfg.opt[SelectParticles];
        auto selected=[&](char const* key,bool def=false){
            return all||(on(SelectParticles)&&settings.yes(key,def));
        };
        return {all,selected("land",true),selected("move",true),
            selected("ship")||on(ShipFire),selected("robot")||on(RobotFire),selected("ufo"),
            selected("dash")||on(DashFire),selected("swing"),selected("temp"),selected("level"),
            selected("death")||(on(NoDeath)&&cfg.opt[NoDeath].yes("parts",true))};
    }
};

// A mixed batch can hold both visible and filtered emitters. Blank only the
// filtered quad ranges during draw, never edit the simulation or particle count.
template<class Quad> class QuadMask {
    struct Range {std::size_t start,offset,count;};
    Quad* data;
    std::size_t total;
    std::vector<Quad> saved;
    std::vector<Range> ranges;
public:
    QuadMask(Quad* ptr,std::size_t size):data(ptr),total(size){}
    QuadMask(QuadMask const&)=delete;
    QuadMask& operator=(QuadMask const&)=delete;
    void hide(std::size_t start,std::size_t count){
        if(!data||!count||start>=total||count>total-start)return;
        auto offset=saved.size();
        saved.insert(saved.end(),data+start,data+start+count);
        ranges.push_back({start,offset,count});
        std::fill_n(data+start,count,Quad{});
    }
    ~QuadMask(){
        for(auto it=ranges.rbegin();it!=ranges.rend();++it)
            std::copy_n(saved.data()+it->offset,it->count,data+it->start);
    }
};
}
