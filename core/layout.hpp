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
struct Viewport {
    float w=440,h=245,scale=1;
    static Viewport fit(float width,float height){
        if(!(width>0&&height>0)||!std::isfinite(width+height))return {};
        float s=std::min(width/440.f,height/245.f);
        return {width/s,height/s,s};
    }
};
struct Vec {float x=0,y=0;};
inline Vec rotatePoint(Vec p,float degrees){
    float a=degrees*.01745329252f,c=std::cos(a),s=std::sin(a);
    return {p.x*c+p.y*s,p.y*c-p.x*s};
}
inline Vec halfExtent(float w,float h,float scale,float angle){
    auto x=rotatePoint({w*scale*.5f,0},angle),y=rotatePoint({0,h*scale*.5f},angle);
    return {std::abs(x.x)+std::abs(y.x),std::abs(x.y)+std::abs(y.y)};
}
inline int anchorOf(Item const& it){return int(it.n("anchor",0,0,8));}
inline float inset(int i){return (1-i)*8.f;}
inline Vec offsets(Item const& it){
    int anchor=anchorOf(it);
    return {float(it.n("x",inset(anchor%3),-2048,2048)),float(it.n("y",inset(anchor/3),-2048,2048))};
}
inline string anchorAlignment(Item const& it){
    if(it.type()=="Button")return "Centre";
    int col=anchorOf(it)%3;
    return col==0?"Left":col==1?"Centre":"Right";
}
inline void anchorItem(Item& it,int index){
    int a=std::clamp(index,0,8);
    it.set("anchor",a);it.set("x",inset(a%3));it.set("y",inset(a/3));
    if(it.type()=="Text"||it.type()=="Button")it.put("align",anchorAlignment(it));
}
inline Vec baseCentre(Item const& it,float w,float h,Viewport view){
    int a=anchorOf(it);
    auto extent=halfExtent(w,h,float(it.n("scale",1,.1,4)),float(it.n("rotation")));
    auto axis=[](int slot,float size,float half){
        return size*.5f+(slot-1)*std::max(0.f,size*.5f-half);
    };
    return {axis(a%3,view.w,extent.x),axis(2-a/3,view.h,extent.y)};
}
inline Box box(Item const& it,Viewport view={}){
    auto t=it.type();
    float w=float(it.n("width",t=="Text"?128:100,8,440)),h=float(it.n("height",t=="Text"?19:t=="Progress bar"?10:48,4,245));
    auto c=baseCentre(it,w,h,view),offset=offsets(it);
    return {c.x-w*.5f+offset.x,c.y-h*.5f-offset.y,w,h};
}
inline float dragAxis(float centre,float extent,float limit,float step,float tolerance){
    if(extent>=limit*.5f||std::abs(centre-limit*.5f)<=tolerance)return limit*.5f;
    if(step>0)centre=std::round(centre/step)*step;
    return std::clamp(centre,extent,limit-extent);
}
inline float lineOrigin(float width,float left,float right,float padding,float fit,View align){
    if(align=="Centre")return .5f*(width-(right+left)*fit);
    return align=="Right"?width-(right+padding)*fit:(padding-left)*fit;
}
struct Layout {
    std::map<int,Box> boxes;
    std::map<int,float> scroll;
    Viewport view;
    void build(Project const& doc,Viewport viewport={}){
        view=viewport;
        boxes.clear();scroll.clear();
        for(auto const& a:doc.items)if(a.drawable())boxes.emplace(a.id,box(a,view));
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
                if(flow&&!it.data.contains("anchor")){
                    b.x=outer.x+left+float(it.n("x",0,-2048,2048));
                    b.y=outer.y+outer.h-b.h-top-float(it.n("y",0,-2048,2048));
                }else{
                    auto local=box(it,{outer.w,outer.h});
                    b.x=outer.x+local.x;b.y=outer.y+local.y;
                }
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
    // Moving and resizing both solve for the centre on the very same anchor
    // used by build(). Unanchored flow children remain relative to their slot.
    void place(Project const& doc,Item& item,Vec centre,float w,float h)const{
        auto before=at(item.id);
        Vec origin=baseCentre(item,w,h,view);
        if(auto parent=doc.find(item.link("parent"));parent&&parent->drawable()){
            auto outer=at(parent->id);auto type=parent->type();
            bool flow=type=="Row"||type=="Column"||type=="Grid"||type=="Scroll view";
            if(flow&&!item.data.contains("anchor")){
                origin.x=before.x-float(item.n("x"))+w*.5f;
                origin.y=before.y+before.h+float(item.n("y"))-h*.5f;
            }else{
                origin=baseCentre(item,w,h,{outer.w,outer.h});
                origin.x+=outer.x;origin.y+=outer.y;
                if(auto it=scroll.find(parent->id);it!=scroll.end())origin.y+=it->second;
            }
        }
        item.set("x",centre.x-origin.x);item.set("y",origin.y-centre.y);
        if(w!=before.w)item.set("width",w);
        if(h!=before.h)item.set("height",h);
    }
    void shift(int id,float delta){
        if(auto i=scroll.find(id);i!=scroll.end())i->second=std::clamp(i->second+delta,0.f,boxes.at(id).extent);
    }
};
} // namespace hypermenu::hx
