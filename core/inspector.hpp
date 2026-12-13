#pragma once
#include "lab.hpp"
#include "layout.hpp"
#include "markup.hpp"
namespace hypermenu::hx {
inline const std::array<string,4> sections={"General","Appearance","Transform","Connections"};
inline Fields properties(Item const& t,int section){
    Fields out;
    auto add=[&](std::initializer_list<Field> list){out.insert(out.end(),list);};
    auto toggle=[&](string key,string title,bool value=false){out.push_back(flagField(key,title,value));};
    auto color=[&](string key,string title,string def="#FFFFFF"){out.push_back(tintField(key,title,def));};
    auto ref=[&](string key,string title,string type){out.emplace_back(key,title,"0","@"+type);};
    if(section==0){
        add({{"name","Name"}});toggle("enabled","Enabled",true);
        if(t.drawable()||t.kind==Hud)ref("event","Event","event");
        if(t.kind==Component)add({{"type","Component","Progress bar",types}});
        if(t.drawable()){
            string type=t.type();
            if(type=="Text"||type=="Button")add({{"text","Content",type=="Text"?"FPS: {fps:0}":"Action"}});
            if(type=="Row"||type=="Column"||type=="Grid"||type=="Scroll view")
                add({{"gap","Item spacing",4,0,60}});
            if(type=="Grid")add({{"columns","Columns",2,1,12}});
            if(type=="Scroll view")add({{"scroll","Scroll offset",0,0,5000,5}});
            if(type=="Icon")add({{"icon","Icon","Bolt","Bolt|Code|Shield|Star|Flame"}});
            if(type=="Graph"||type=="Slider"||type=="Toggle"||type=="Progress bar"){
                add({{"value","Data source",type=="Graph"?"fps":"progress"},{"min","Minimum",0,-9999,9999},{"max","Maximum",100,0,100000}});
                if(type=="Progress bar")toggle("smooth","Smooth fill");
                if(type=="Graph"){
                    add({{"graph","Chart","Line","Line|Bar|Area|Circular|Heatmap"},{"history","History (s)",10,1,60},{"stroke","Line width",1,.2,6,.2}});
                    toggle("smooth","Smooth");toggle("grid","Grid",true);color("low","Low colour","#492167");
                }
            }
            add({{"condition","Condition"},{"visibility","Visible in","Always","Always|Normal|Practice|Editor|Pause"},
                 {"mode","Gamemode","Any",modes},{"interval","Refresh (ms)",150,50,5000,25}});
            toggle("noclipOnly","Noclip only");toggle("cheatsOnly","Cheats active");toggle("hideEnd","Hide after finish");
        }else if(t.kind==Variable)add({{"value","Expression","1"}});
        else if(t.kind==Event){
            add({{"trigger","Trigger","onDeath",triggers},{"condition","Condition"},{"action","Action","Play",actions},{"argument","Value","1"}});
            ref("target","Target","any");ref("animation","Animation","animation");ref("variable","Variable","variable");
            if(t.get("trigger")=="onProgressReached")add({{"threshold","Progress %",50,0,100,.1}});
            add({{"delay","Delay (ms)",0,0,60000,50},{"cooldown","Cooldown (ms)",0,0,60000,50},{"limit","Limit (0 off)",0,0,10000}});
        }else if(t.kind==Animation){
            add({{"effect","Animation","popup",effects},{"duration","Duration (ms)",300,16,60000,25},
                 {"delay","Delay (ms)",0,0,60000,25},{"ease","Easing","Smooth","Smooth|Linear|In|Out"},{"intensity","Intensity",1,0,5,.1},
                 {"from","Start",0,-2,2,.01},{"to","End",1,-2,2,.01},{"repeat","Repeat",1,1,100}});
            toggle("loop","Loop");toggle("reverse","Reverse");
            toggle("keyframe","Mid keyframe");add({{"at","Key time",.5,.01,.99,.01},{"mid","Key value",.8,0,1,.01}});
            color("color","From colour","#9333EA");color("endColor","To colour","#D8B4FE");
        }else if(t.kind==Preset){
            ref("hud","Select HUD","hud");toggle("auto","Automatic");add({{"condition","Condition","practice == 1"}});
        }else if(t.kind==Hud)add({{"condition","Condition"}});
    }
    if(section==1&&t.drawable()){
        if(t.type()=="Text"||t.type()=="Button"){
            add({{"font","Font","Inter","Inter|Inter Bold|Roboto Mono|GD Big|GD Chat|GD Gold|Inter Light|Inter Black|Roboto Mono Bold|GD 01|GD 05|GD 12"},{"size","Size",10,4,42}});
            toggle("b","Bold");toggle("i","Italic");toggle("u","Underline");toggle("s","Strikethrough");
            color("color","Text colour");toggle("gradient","Gradient");color("endColor","End colour","#D8B4FE");
            toggle("outline","Outline");color("outline.color","Edge colour","#000000");
            add({{"outline.thickness","Thickness",1,.1,3,.1}});toggle("shadow","Shadow");
            color("shadow.color","Shadow colour","#000000");
            add({{"spacing","Letter spacing",0,0,6,.1},{"align","Alignment",anchorAlignment(t),"Left|Centre|Right"}});
        }else color("color","Tint",t.type()=="Image"?"#FFFFFF":"#A855F7");
        add({{"opacity","Opacity",1,0,1,.05}});
        if(t.type()=="Image"){toggle("lock","Lock ratio",true);add({{"crop","Crop edges",0,0,.45,.01}});}
        else if(t.type()!="Icon"){
            color("background","Background","#0C0912");
            add({{"bgOpacity","BG opacity",t.defaultBackdrop(),0,1,.05},{"radius","Radius",5,0,30},{"padding","Padding",3,0,20}});
        }
    }
    if(section==2&&t.drawable()){
        auto offset=offsets(t);
        add({{"anchor","Anchor","0","anchor"},{"x","X offset",offset.x,-2048,2048},{"y","Y offset",offset.y,-2048,2048},
             {"width","Width",t.type()=="Text"?128.:100.,8,440},{"height","Height",t.type()=="Text"?19.:t.type()=="Progress bar"?10.:48.,4,245},
             {"scale","Scale",1,.1,4,.05},{"rotation","Angle",0,-360,360},{"z","Layer",0,-50,50}});
        toggle("snap","Snap to grid");add({{"gridSize","Grid size",5,1,30}});toggle("locked","Lock position");
    }
    if(section==3){
        if(t.kind==Event){
            for(string i:{"2","3"}){
                add({{"action"+i,"Action "+i,"None","None|"+actions},{"argument"+i,"Value "+i,"1"}});
                ref("target"+i,"Target "+i,"any");ref("variable"+i,"Variable "+i,"variable");
            }
        }else if(t.kind==Hud){
            ref("event","Event","event");ref("animation","Animation","animation");
        }else if(t.drawable()){
            ref("hud","HUD","hud");ref("event","Event","event");ref("animation","Animation","animation");
            ref("variable","Variable","variable");ref("parent","Group under","component");
            if(t.kind==Component){
                if(t.type()=="Image")ref("image","Image","image");
                if(t.type()=="Text")ref("label","Label","label");
            }
        }
    }
    return out;
}
} // namespace hypermenu::hx
