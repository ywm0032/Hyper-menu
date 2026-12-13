#pragma once
#include "lab.hpp"
#include <set>
#include <tuple>

namespace hypermenu::workbench {
using hx::string;
using hx::View;
inline constexpr size_t selectionLimit=2000;
inline constexpr int bins=32;
struct Point {
    float x=0,y=0;
    bool valid()const{return std::isfinite(x)&&std::isfinite(y)&&std::abs(x)<=1e7f&&std::abs(y)<=1e7f;}
    bool operator==(Point const&)const=default;
};
struct Bounds {
    Point low{1e8f,1e8f},high{-1e8f,-1e8f};
    void add(Point p){
        low={std::min(low.x,p.x),std::min(low.y,p.y)};
        high={std::max(high.x,p.x),std::max(high.y,p.y)};
    }
    Point centre()const{return {(low.x+high.x)*.5f,(low.y+high.y)*.5f};}
    float width()const{return high.x-low.x;}
    float height()const{return high.y-low.y;}
};
enum Move { LeftEdge, MidX, RightEdge, BottomEdge, MidY, TopEdge, SpreadX, SpreadY,
    Snap, SnapX, SnapY, FlipX, FlipY, NudgeLeft, NudgeRight, NudgeUp, NudgeDown,
    Row, Column, Grid, Steps, Ring, Arc, Turn, MoveCount };
inline const auto moves=hx::split("Left|Centre X|Right|Bottom|Centre Y|Top|Space X|Space Y|Snap XY|Snap X|Snap Y|Mirror X|Mirror Y|Left|Right|Up|Down|Row|Column|Grid|Stairs|Circle|Arc|Rotate");
struct Plan {
    std::vector<Point> before,after;
    std::vector<int> ids;
    string title,error;
    int moved=0;
    bool ready()const{return error.empty()&&moved>0&&!after.empty();}
};
inline float snap(float x,float pitch,float origin=0){
    return origin+std::round((x-origin)/pitch)*pitch;
}
inline Plan arrange(std::vector<Point> const& points,int action,hx::Bag const& settings){
    Plan plan;
    auto fail=[&](string msg){plan.error=msg;plan.after.clear();return plan;};
    if(action<0||action>=MoveCount)return fail("Unknown layout");
    if(points.empty())return fail("Select one or more objects in the editor");
    if(points.size()>selectionLimit)return fail("Choose up to 2,000 objects");
    if((action==SpreadX||action==SpreadY)&&points.size()<3)return fail("Select at least three centres to distribute");
    if((action<Snap||action==FlipX||action==FlipY||action>=Row)&&points.size()<2)
        return fail("Select at least two objects");
    Bounds b;
    std::vector<size_t> order;
    for(auto p:points){
        if(!p.valid())return fail("Selection has invalid coordinates");
        b.add(p);order.push_back(order.size());
    }
    auto mid=b.centre();
    const int count=int(points.size());
    const float step=float(settings.n("step",5,.1,500));
    const float pitch=float(settings.n("grid",30,.1,500));
    const float origin=settings.yes("half",true)?pitch*.5f:0;
    const float across=float(settings.n("across",30,1,600)),up=float(settings.n("up",30,1,600));
    const float radius=float(settings.n("radius",90,1,3000));
    const float angle=float(settings.n("angle",90,-360,360))*.01745329252f;
    const int columns=std::min(count,int(settings.n("columns",4,1,100)));
    const int rows=(count+columns-1)/columns;
    bool vertical=action==SpreadY||action==Column;
    if(action==SpreadX||action==SpreadY||action>=Row)
        std::stable_sort(order.begin(),order.end(),[&](size_t i,size_t j){
            auto a=points[i],c=points[j];
            return vertical?std::tie(a.y,a.x)<std::tie(c.y,c.x):std::tie(a.x,a.y)<std::tie(c.x,c.y);
        });
    plan.title=moves[action];plan.before=points;plan.after=points;
    for(int i=0;i<count;++i){
        auto idx=order[i];auto p=points[idx];
        float fraction=float(i)/std::max(1,count-1),k=i-(count-1)*.5f;
        switch(action){
            case LeftEdge:p.x=b.low.x;break;
            case MidX:p.x=mid.x;break;
            case RightEdge:p.x=b.high.x;break;
            case BottomEdge:p.y=b.low.y;break;
            case MidY:p.y=mid.y;break;
            case TopEdge:p.y=b.high.y;break;
            case SpreadX:p.x=std::lerp(b.low.x,b.high.x,fraction);break;
            case SpreadY:p.y=std::lerp(b.low.y,b.high.y,fraction);break;
            case Snap:case SnapX:case SnapY:
                if(action!=SnapY)p.x=snap(p.x,pitch,origin);
                if(action!=SnapX)p.y=snap(p.y,pitch,origin);
                break;
            case FlipX:p.x=mid.x+(mid.x-p.x);break;
            case FlipY:p.y=mid.y+(mid.y-p.y);break;
            case NudgeLeft:p.x-=step;break;
            case NudgeRight:p.x+=step;break;
            case NudgeUp:p.y+=step;break;
            case NudgeDown:p.y-=step;break;
            case Row:p={mid.x+k*across,mid.y};break;
            case Column:p={mid.x,mid.y+k*up};break;
            case Steps:p={mid.x+k*across,mid.y+k*up};break;
            case Grid:p={mid.x+((i%columns)-(columns-1)*.5f)*across,mid.y+((i/columns)-(rows-1)*.5f)*up};break;
            case Ring:case Arc:{
                float theta=action==Ring?6.283185307f*i/count:angle*(fraction-.5f)+1.570796327f;
                if(action==Arc&&(std::abs(angle)<.001f||std::abs(angle)>6.28f))return fail("Use a nonzero arc below 360 degrees");
                p={mid.x+std::cos(theta)*radius,mid.y+std::sin(theta)*radius};break;
            }
            case Turn:{
                float x=p.x-mid.x,y=p.y-mid.y;
                p={mid.x+std::cos(angle)*x-std::sin(angle)*y,mid.y+std::sin(angle)*x+std::cos(angle)*y};break;
            }
        }
        if(!p.valid())return fail("The layout exceeds the coordinate limit");
        if(std::abs(p.x-points[idx].x)>.001f||std::abs(p.y-points[idx].y)>.001f){
            plan.after[idx]=p;++plan.moved;
        }
    }
    if(!plan.moved)return fail("Already in position");
    return plan;
}
inline constexpr char filters[]="Object ID|Triggers|Group|Colour|Duplicates|Target group|Layer|Layer 2|Decoration|High detail|Invisible|No touch|Linked ID|Off grid|No group|Rotated|Base colour|Detail colour|Start position|No effects|No fade|Inverted selection";
struct Object {
    Point p;
    int id=0,layer=0,layer2=0,base=-1,detail=-1,target=-1,link=0;
    float angle=0;
    bool trigger=false,decoration=false,high=false,invisible=false,noTouch=false,
         noEffects=false,noFade=false,selected=false,grouped=false,inGroup=false,start=false;
};
struct Search {
    string mode;
    int number=1;
    float grid=30,origin=15;
    bool selectedOnly=false;
    std::set<std::tuple<int,int,int,int,int,int,int,int>> seen;
    explicit Search(hx::Bag const& bag):mode(bag.get("find","Object ID")),number(int(bag.n("id",1,0,99999))),
        grid(float(bag.n("grid",30,.1,500))),origin(bag.yes("half",true)?grid*.5f:0),selectedOnly(bag.yes("scope")){}
    bool matches(Object const& o){
        if(!o.p.valid()||!std::isfinite(o.angle))return false;
        if(mode=="Inverted selection")return !o.selected;
        if(selectedOnly&&!o.selected)return false;
        if(mode=="Object ID")return o.id==number;
        if(mode=="Triggers")return o.trigger;
        if(mode=="Group")return o.inGroup;
        if(mode=="Colour")return o.base==number||o.detail==number;
        if(mode=="Duplicates")return !seen.emplace(o.id,int(std::round(o.p.x*10)),int(std::round(o.p.y*10)),
            int(std::round(std::remainder(o.angle,360.f)*10)),o.layer,o.layer2,o.base,o.detail).second;
        if(mode=="Target group")return number>0&&o.target==number;
        if(mode=="Layer")return o.layer==number;
        if(mode=="Layer 2")return o.layer2==number;
        if(mode=="Decoration")return o.decoration;
        if(mode=="High detail")return o.high;
        if(mode=="Invisible")return o.invisible;
        if(mode=="No touch")return o.noTouch;
        if(mode=="Linked ID")return number>0&&o.link==number;
        if(mode=="Off grid")return std::abs(o.p.x-snap(o.p.x,grid,origin))>.01f||std::abs(o.p.y-snap(o.p.y,grid,origin))>.01f;
        if(mode=="No group")return !o.grouped;
        if(mode=="Rotated")return std::abs(std::remainder(o.angle,360.f))>.01f;
        if(mode=="Base colour")return o.base==number;
        if(mode=="Detail colour")return o.detail==number;
        if(mode=="Start position")return o.start;
        if(mode=="No effects")return o.noEffects;
        if(mode=="No fade")return o.noFade;
        return false;
    }
};
struct Density {
    Bounds bounds;
    std::array<int,bins> counts{};
    std::array<Point,bins> sums{};
    int peak=0,total=0;
    int index(float x)const{return std::clamp(int((x-bounds.low.x)*bins/std::max(1.f,bounds.width())),0,bins-1);}
    void add(Point p){
        auto i=index(p.x);
        ++total;++counts[i];
        if(counts[i]>counts[peak])peak=i;
        sums[i].x+=p.x;sums[i].y+=p.y;
    }
    Point focus(int i)const{return {sums[i].x/std::max(1,counts[i]),sums[i].y/std::max(1,counts[i])};}
};
} // namespace hypermenu::workbench
