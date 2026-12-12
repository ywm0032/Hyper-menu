#pragma once
#include "project.hpp"

namespace hypermenu::hx {
// The preview and in-game input use the same logical viewport and coordinates.
struct Box {
    float x=0,y=0,w=0,h=0;
    int clip=0;
    float extent=0;
    bool contains(float a,float b)const{return a>=x&&b>=y&&a<x+w&&b<y+h;}
};
inline Box box(Item const& it){
    auto t=it.type();
    float w=float(it.n("width",t=="Text"?128:100,8,440)),h=float(it.n("height",t=="Text"?19:t=="Progress bar"?10:48,4,245));
    int anchor=int(it.n("anchor",0,0,8));
    return {float((440-w)*(anchor%3)*.5+it.n("x",8,-440,440)),
            float((245-h)*(1-anchor/3*.5)-it.n("y",8,-245,245)),w,h};
}
struct Layout {
    std::map<int,Box> boxes;
    std::map<int,float> scroll;
    void build(Project const& doc){
        boxes.clear();scroll.clear();
        for(auto const& a:doc.items)if(a.drawable())boxes.emplace(a.id,box(a));
        auto arrange=[&](auto&& self,Item const& parent,int depth)->void{
            if(depth>=8)return;
            auto& outer=boxes.at(parent.id);
            auto type=parent.type();
            bool row=type=="Row",grid=type=="Grid",viewport=type=="Scroll view";
            bool flow=row||grid||viewport||type=="Column";
            float gap=float(parent.n("gap",4,0,60)),padding=float(parent.n("padding",3,0,20));
            float left=padding,top=padding,high=0;
            int col=0,columns=int(parent.n("columns",2,1,12));
            for(auto const& it:doc.items){
                if(!it.drawable()||it.link("parent")!=parent.id)continue;
                auto& b=boxes.at(it.id);
                float x=float(it.n("x",flow?0:8,-440,440));
                float y=float(it.n("y",flow?0:8,-245,245));
                b.x=outer.x+x+(flow?left:0);
                b.y=outer.y+outer.h-b.h-y-(flow?top:0);
                b.clip=viewport?parent.id:outer.clip;
                if(viewport)outer.extent=std::max(outer.extent,outer.y+padding-b.y);
                if(row)left+=b.w+gap;
                else if(grid){
                    high=std::max(high,b.h);
                    left+=(outer.w-2*padding+gap)/columns;
                    if(++col==columns){top+=high+gap;left=padding;high=0;col=0;}
                }else if(flow)top+=b.h+gap;
                self(self,it,depth+1);
            }
            if(viewport)scroll[parent.id]=float(parent.n("scroll",0,0,outer.extent));
        };
        for(auto const& a:doc.items)if(a.drawable()){
            auto parent=doc.find(a.link("parent"));
            if(!parent||!parent->drawable())arrange(arrange,a,0);
        }
    }
    Box at(int id)const{
        auto pos=boxes.find(id);if(pos==boxes.end())return {};
        auto b=pos->second;
        auto offset=scroll.find(b.clip);if(offset!=scroll.end())b.y+=offset->second;
        return b;
    }
    void shift(int id,float delta){
        if(auto i=scroll.find(id);i!=scroll.end())i->second=std::clamp(i->second+delta,0.f,boxes.at(id).extent);
    }
};
} // namespace hypermenu::hx
