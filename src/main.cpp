#include <Geode/Geode.hpp>
#include <Geode/modify/MenuLayer.hpp>
#include <Geode/modify/PauseLayer.hpp>
#include <Geode/modify/EditorUI.hpp>
#include <Geode/modify/PlayLayer.hpp>
#include "runtime.hpp"
#include <algorithm>
#include <array>
#include <chrono>
#include <cmath>
#include <functional>
#include <string>
#include <vector>
using namespace geode::prelude;
namespace {
constexpr char HUD_ID[]="ywm0032.hyper-menu/attempt-hud";
constexpr char ORB_ID[]="ywm0032.hyper-menu/orb";
constexpr char PANEL_ID[]="ywm0032.hyper-menu/panel";
Mod* mod(){return Mod::get();}
bool flag(std::string const& key,bool def=false){return mod()->getSavedValue<bool>(key,def);}
void toggle(std::string const& key){mod()->setSavedValue(key,!flag(key));}
int retries(){return std::max(0,mod()->getSavedValue<int>("observed-retries",0));}
#ifdef GEODE_IS_WINDOWS
constexpr char FONT[]="Segoe UI";
#else
constexpr char FONT[]="sans-serif";
#endif
ccColor4F rgba(float r,float g,float b,float a=1.f){return {r,g,b,a};}
const auto panel=rgba(.085f,.088f,.12f,.95f);
const auto tile=rgba(.14f,.145f,.19f,.94f);
const auto line=rgba(.33f,.31f,.44f,.55f);
const auto violet=rgba(.42f,.30f,.68f);
const ccColor3B white={239,236,249},muted={167,168,188},purple={199,176,255};
void rect(CCDrawNode* d,float x,float y,float w,float h,float radius,ccColor4F fill,ccColor4F border=rgba(0,0,0,0)){
    radius=std::min(radius,std::min(w,h)*.5f);
    std::array<CCPoint,24> p{};
    const std::array<CCPoint,4> centers{{{x+w-radius,y+radius},{x+w-radius,y+h-radius},{x+radius,y+h-radius},{x+radius,y+radius}}};
    for(int c=0;c<4;++c)for(int i=0;i<6;++i){
        float a=(-90.f+c*90.f+i*18.f)*.01745329252f;
        p[c*6+i]=CCPoint(centers[c].x+radius*std::cos(a),centers[c].y+radius*std::sin(a));
    }
    d->drawPolygon(p.data(),static_cast<unsigned>(p.size()),fill,border.a>0?.45f:0.f,border);
}
CCLabelTTF* text(CCNode* parent,std::string const& value,float x,float y,float size,ccColor3B color=white,bool left=true,float maxWidth=0){
    auto label=CCLabelTTF::create(value.c_str(),FONT,size);
    if(!label)return nullptr;
    label->setAnchorPoint({left?0.f:.5f,.5f});label->setPosition({x,y});label->setColor(color);
    if(maxWidth>0&&label->getContentSize().width>maxWidth)label->setScale(maxWidth/label->getContentSize().width);
    parent->addChild(label,2);return label;
}
void refreshHUD(PlayLayer* layer){
    if(!layer)return;
    if(auto old=layer->getChildByID(HUD_ID))old->removeFromParent();
    if(!flag("hud"))return;
    auto pattern=mod()->getSavedValue<std::string>("native-label-format","Retries: {resets}");
    auto value=hypermenu::formatLabel(pattern,{0,static_cast<std::uint64_t>(retries()),0});
    auto size=CCDirector::sharedDirector()->getWinSize();
    if(auto label=text(layer,value,8,size.height-14,flag("compact")?9:13,purple)){
        label->setID(HUD_ID);label->setZOrder(100);
    }
}
void applyFeature(int i){
    if(i<0||i>=static_cast<int>(hypermenu::nativeFeatures.size()))return;
    std::string key(hypermenu::nativeFeatures[i].id);toggle(key);
    if(key=="fps-display")CCDirector::sharedDirector()->setDisplayStats(flag(key));
    refreshHUD(PlayLayer::get());
}
class HyperPanel final:public CCLayer {
    struct Action{CCRect bounds;int id;};
    std::vector<Action> actions;
    CCNode* canvas=nullptr;
    CCDrawNode* draw=nullptr;
    float width=440,height=245;
    int page=0,cheat=0,extension=0,detail=-1,studio=0;
    bool expanded=false,favourites=false;
    CCPoint start{};
    CCTouch* active=nullptr;
    std::chrono::steady_clock::time_point pressed;
    int hit(CCPoint p)const{for(auto it=actions.rbegin();it!=actions.rend();++it)if(it->bounds.containsPoint(p))return it->id;return -1;}
    void box(float x,float y,float w,float h,ccColor4F color=tile,float radius=7){rect(draw,x,y,w,h,radius,color,line);}
    void button(std::string const& label,float x,float y,float w,float h,int id,bool selected=false){
        box(x,y,w,h,selected?violet:tile,5);text(canvas,label,x+w/2,y+h/2,10,white,false,w-5);actions.push_back({CCRect(x,y,w,h),id});
    }
    void label(std::string const& value,float x,float y,float s=11,ccColor3B c=white,float max=0){text(canvas,value,x,y,s,c,true,max);}
    void icon(int index,float x,float y){
        auto c=rgba(.86f,.83f,.96f);auto seg=[&](float a,float b,float e,float f){draw->drawSegment({x+a,y+b},{x+e,y+f},.65f,c);};
        switch(index){
        case 0:seg(-6,0,0,6);seg(0,6,6,0);seg(-4,1,-4,-5);seg(-4,-5,4,-5);seg(4,-5,4,1);break;
        case 1:seg(1,7,-5,-1);seg(-5,-1,1,-1);seg(1,-1,-1,-7);seg(-1,-7,6,2);seg(6,2,0,2);seg(0,2,1,7);break;
        case 2:seg(-6,5,6,5);seg(-6,5,-6,-5);seg(-6,-5,6,-5);seg(6,-5,6,5);seg(-3,2,3,2);seg(-3,-1,3,-1);break;
        case 3:seg(-6,6,6,6);seg(0,6,0,-6);seg(-3,-6,3,-6);break;
        case 4:seg(-3,5,-7,0);seg(-7,0,-3,-5);seg(3,5,7,0);seg(7,0,3,-5);seg(1,7,-1,-7);break;
        case 5:seg(-6,5,6,5);seg(-6,5,-6,-6);seg(6,5,6,-6);seg(-6,-6,6,-6);seg(-6,1,6,1);seg(-3,7,-3,3);seg(3,7,3,3);break;
        default:draw->drawDot({x,y},5,c);draw->drawDot({x,y},2.5f,selectedColor());break;
        }
    }
    ccColor4F selectedColor(){return violet;}
    void nav(float top){
        label("HYPER",12,top-14,16,purple);label("v1.00",67,top-14,8,muted);
        for(int i=0;i<7;++i){float x=105+i*32.f;box(x,top-24,27,22,page==i?violet:tile,5);icon(i,x+13.5f,top-13);actions.push_back({CCRect(x,top-24,27,22),100+i});}
        button(expanded?"-":"+",width-52,top-24,22,22,190);
        button("X",width-27,top-24,22,22,191);
    }
    std::string featureKey(int i){return std::string(hypermenu::nativeFeatures[i].id);}
    bool favourite(int i){return flag("fav-"+featureKey(i));}
    void featureCard(int i,float x,float y,float w,float h,bool preview=false){
        box(x,y,w,h);
        label(std::string(hypermenu::nativeFeatures[i].name),x+6,y+h-13,11,white,w-12);
        label(flag(featureKey(i))?"Enabled":"Disabled",x+6,y+h-28,9,flag(featureKey(i))?ccColor3B{133,218,176}:muted,w-12);
        actions.push_back({CCRect(x,y,w,h),200+i});
        if(!preview){
            button(flag(featureKey(i))?"ON":"OFF",x+6,y+6,w-34,18,300+i,flag(featureKey(i)));
            button(favourite(i)?"*":"+",x+w-24,y+6,18,18,400+i,favourite(i));
        }
    }
    void home(float top){
        float y=top-30;box(8,8,111,y-8);
        draw->drawDot({27,y-21},12,violet);text(canvas,"H",27,y-21,15,white,false);
        label("Welcome",44,y-15,10,muted);label("Player",44,y-28,13,white,69);
        label("Total attempts",16,y-54,10,muted);label(std::to_string(retries())+" observed",16,y-69,12,white,95);
        label("FPS display",16,y-94,10,muted);button(flag("fps-display")?"ON":"OFF",16,y-117,95,18,302,flag("fps-display"));
        label("FPS bypass / speed",16,y-132,9,muted,95);label("Not active in this build",16,y-145,9,muted,95);
        button("Favourites",16,16,95,23,180,favourites);
        float x=127,w=width-x-8;
        label("Popular Cheats",x,y-9,14);button("<",width-57,y-18,22,18,170);button(">",width-32,y-18,22,18,171);
        float cw=(w-48)/2;
        featureCard(cheat,x,y-80,cw,56);
        featureCard((cheat+1)%4,x+cw+5,y-80,cw,56);
        featureCard((cheat+2)%4,x+2*(cw+5),y-80,w-2*(cw+5),56,true);
        for(int i=0;i<4;++i)draw->drawDot({x+w/2-12+i*8,y-86},i==cheat?2.f:1.25f,i==cheat?rgba(.78f,.66f,.99f):line);
        label("Featured Community",x,y-103,14);button("<",width-57,y-111,22,18,172);button(">",width-32,y-111,22,18,173);
        static const std::array<std::string,3> names={"Violet Accent","Compact HUD","Label Presets"};
        static const std::array<std::string,3> descriptions={"Theme extension","HUD extension","Formatting extension"};
        float eh=std::max(28.f,y-130);
        for(int j=0;j<3;++j){
            int i=(extension+j)%3;float ex=x+j*(cw+5),ew=j==2?w-2*(cw+5):cw;
            box(ex,8,ew,eh);label(names[i],ex+6,eh-6,11,white,ew-12);
            if(j<2){label(descriptions[i],ex+6,eh-20,9,muted,ew-12);button("View",ex+6,13,ew-12,18,500+i);}
            else actions.push_back({CCRect(ex,8,ew,eh),500+i});
        }
    }
    void tools(float top){
        label(favourites?"Favourite Cheats":"Cheats and utilities",14,top-40,17);
        button(favourites?"All":"Favourites",width-97,top-49,82,20,180,favourites);
        int j=0;for(int i=0;i<4;++i)if(!favourites||favourite(i)){
            float x=14+(j%2)*(width-18)/2,y=top-111-(j/2)*64;
            featureCard(i,x,y,(width-36)/2,57);++j;
        }
        if(j==0)label("Star a cheat to save it here.",14,top-80,12,muted);
        label("Hold a card to open its description and settings.",14,17,10,muted,width-28);
    }
    void catalogue(float top){
        label("Hyper Catalogue",14,top-40,17);
        label("Local examples  /  Extensions",14,top-59,11,muted);
        for(int i=0;i<3;++i){static const std::array<std::string,3> names={"Violet Accent","Compact HUD","Label Presets"};button(names[i],14,top-95-i*32,width-28,25,500+i);}
        label("Online catalogue and community publishing not connected.",14,15,10,muted,width-28);
    }
    void formatting(float top){
        label("Formatting and labels",14,top-40,17);
        auto pattern=mod()->getSavedValue<std::string>("native-label-format","Retries: {resets}");
        box(14,top-108,width-28,48);label("Current format",22,top-72,10,muted);label(pattern,22,top-92,14,white,width-44);
        button("Retries: {resets}",14,top-137,130,22,600);
        button("Session resets: {resets}",150,top-137,width-164,22,601);
        button(flag("hud")?"Hide HUD":"Show HUD",14,top-166,130,22,300,flag("hud"));
        label("Preview: "+hypermenu::formatLabel(pattern,{0,static_cast<std::uint64_t>(retries()),0}),14,18,12,purple,width-28);
    }
    void studioPage(float top){
        label("Hyper Studio",14,top-40,17);
        static const std::array<std::string,4> names={"Design","Logic","Code","Preview"};
        for(int i=0;i<4;++i)button(names[i],14+i*(width-28)/4,top-76,(width-28)/4-4,22,700+i,i==studio);
        box(14,20,width-28,top-104);
        static const std::array<std::string,4> descriptions={"UI components and layout workspace","Events, conditions and actions","Lua / HyperScript editing workspace","Local preview workspace"};
        label(descriptions[studio],24,top-103,13,white,width-48);
        label("Workspace shell - runtime and editors are not connected.",24,top-126,11,muted,width-48);
    }
    void changes(float top){
        label("Changelog",14,top-40,17);label("v1.00  /  Interface development",14,top-63,13,purple);
        label("Custom panels, icons and system sans-serif type.",14,top-86,11,white,width-28);
        label("Gradient orb in menu, pause and editor.",14,top-105,11,white,width-28);
        label("Persistent favourites and native label presets.",14,top-124,11,white,width-28);
        label("Native compilation and device QA required.",14,top-146,11,muted,width-28);
    }
    void settings(float top){
        label("Settings",14,top-40,17);
        button(flag("motion")?"Reduced motion: ON":"Reduced motion: OFF",14,top-82,width-28,24,303,flag("motion"));
        button(flag("orb-lock")?"Orb position: locked":"Orb position: draggable",14,top-112,width-28,24,610,flag("orb-lock"));
        button(flag("orb-small")?"Orb size: compact":"Orb size: normal",14,top-142,width-28,24,611,flag("orb-small"));
        button("Reset observed retries",14,top-172,width-28,24,612);
    }
    void details(float top){
        button("Back",14,top-52,56,20,192);
        if(detail<4){int i=detail;label(std::string(hypermenu::nativeFeatures[i].name),80,top-42,15,white,width-94);
            box(14,top-115,width-28,48);label(std::string(hypermenu::nativeFeatures[i].description),23,top-91,12,white,width-46);
            button(flag(featureKey(i))?"Disable":"Enable",14,top-146,100,24,300+i,flag(featureKey(i)));
            button(favourite(i)?"Remove favourite":"Add favourite",121,top-146,120,24,400+i,favourite(i));
        }else{
            int i=detail-4;static const std::array<std::string,3> names={"Violet Accent","Compact HUD","Label Presets"};
            label(names[i],80,top-42,15);label("Built-in sample, not an online download.",14,top-78,12,muted);
            if(i==0)label("Violet is the default theme.",14,top-99,12);
            if(i==1)button(flag("compact")?"Disable compact HUD":"Enable compact HUD",14,top-127,180,24,301,flag("compact"));
            if(i==2)button("Open formatting",14,top-127,160,24,103);
        }
    }
    void render(){
        actions.clear();if(canvas)canvas->removeFromParent();
        auto s=CCDirector::sharedDirector()->getWinSize();width=expanded?480.f:440.f;height=245.f;
        float scale=std::min(s.width/(width+(expanded?4.f:14.f)),s.height/(height+(expanded?4.f:14.f)));
        canvas=CCNode::create();canvas->setContentSize({width,height});canvas->setAnchorPoint({0,0});
        canvas->setScale(scale);canvas->setPosition({(s.width-width*scale)/2,(s.height-height*scale)/2});addChild(canvas,2);
        draw=CCDrawNode::create();canvas->addChild(draw);
        rect(draw,0,0,width,height,11,panel,line);nav(height-3);
        if(detail>=0)details(height-3);
        else switch(page){case 0:home(height-3);break;case 1:tools(height-3);break;case 2:catalogue(height-3);break;case 3:formatting(height-3);break;case 4:studioPage(height-3);break;case 5:changes(height-3);break;default:settings(height-3);}
    }
    void close(){retain();removeFromParent();autorelease();}
    void invoke(int id,bool held){
        if(id==191){close();return;}
        if(id==190)expanded=!expanded;
        else if(id==192)detail=-1;
        else if(id>=100&&id<=106){page=id-100;detail=-1;if(page==1)favourites=false;}
        else if(id==170||id==171)cheat=(cheat+(id==170?3:1))%4;
        else if(id==172||id==173)extension=(extension+(id==172?2:1))%3;
        else if(id==180){favourites=page==1?!favourites:true;page=1;detail=-1;}
        else if(id>=200&&id<204){detail=id-200;}
        else if(id>=300&&id<304){if(held)detail=id-300;else applyFeature(id-300);}
        else if(id>=400&&id<404)toggle("fav-"+featureKey(id-400));
        else if(id>=500&&id<503)detail=4+id-500;
        else if(id==600||id==601){mod()->setSavedValue("native-label-format",std::string(id==600?"Retries: {resets}":"Session resets: {resets}"));refreshHUD(PlayLayer::get());}
        else if(id==610)toggle("orb-lock");
        else if(id==611)toggle("orb-small");
        else if(id==612){mod()->setSavedValue("observed-retries",0);refreshHUD(PlayLayer::get());}
        else if(id>=700&&id<704)studio=id-700;
        render();
    }
    bool init(){
        if(!CCLayer::init())return false;setID(PANEL_ID);setTouchEnabled(true);setKeypadEnabled(true);
        auto s=CCDirector::sharedDirector()->getWinSize();auto dim=CCLayerColor::create({0,0,0,65},s.width,s.height);addChild(dim,0);
        render();if(!flag("motion")){auto target=canvas->getPosition();canvas->setPosition({target.x,target.y-8});canvas->runAction(CCMoveTo::create(.15f,target));}
        return true;
    }
public:
    static HyperPanel* create(){auto p=new HyperPanel;if(p->init()){p->autorelease();return p;}delete p;return nullptr;}
    void registerWithTouchDispatcher()override{CCDirector::sharedDirector()->getTouchDispatcher()->addTargetedDelegate(this,-2000,true);}
    bool ccTouchBegan(CCTouch* touch,CCEvent*)override{if(active)return true;active=touch;start=canvas->convertToNodeSpace(touch->getLocation());pressed=std::chrono::steady_clock::now();return true;}
    void ccTouchEnded(CCTouch* touch,CCEvent*)override{
        if(active!=touch)return;active=nullptr;auto end=canvas->convertToNodeSpace(touch->getLocation());
        float dx=end.x-start.x,dy=end.y-start.y;
        if(page==0&&detail<0&&std::abs(dx)>25&&std::abs(dx)>std::abs(dy)&&start.x>120){
            if(start.y>height-125)cheat=(cheat+(dx>0?3:1))%4;else extension=(extension+(dx>0?2:1))%3;render();return;
        }
        if(std::abs(dx)>12||std::abs(dy)>12)return;
        int id=hit(start);if(id!=hit(end))return;
        bool held=std::chrono::steady_clock::now()-pressed>=std::chrono::milliseconds(450);
        if(id>=0)invoke(id,held);else if(start.x<0||start.y<0||start.x>width||start.y>height)close();
    }
    void ccTouchCancelled(CCTouch* touch,CCEvent*)override{if(active==touch)active=nullptr;}
    void keyBackClicked()override{close();}
};
void openHyper(){
    auto scene=CCDirector::sharedDirector()->getRunningScene();if(!scene||scene->getChildByID(PANEL_ID))return;
    if(auto p=HyperPanel::create())scene->addChild(p,10000);
}
class HyperOrb final:public CCLayer{
    std::string context;
    CCDrawNode* art=nullptr;CCPoint center{},start{},original{};CCTouch* active=nullptr;bool moved=false;float radius=13;
    std::string key(std::string const& suffix){return "orb-"+context+"-"+suffix;}
    CCPoint bounded(CCPoint p){
        auto s=CCDirector::sharedDirector()->getWinSize();return {std::clamp(p.x,radius+3,std::max(radius+3,s.width-radius-3)),std::clamp(p.y,radius+3,std::max(radius+3,s.height-radius-3))};
    }
    void place(CCPoint p){center=bounded(p);art->setPosition(center);}
    bool init(std::string const& ctx){
        if(!CCLayer::init())return false;context=ctx;setID(ORB_ID);setTouchEnabled(true);radius=flag("orb-small")?10.f:13.f;
        art=CCDrawNode::create();addChild(art);
        art->drawDot({0,0},radius+1.5f,rgba(.48f,.38f,.8f,.20f));
        art->drawDot({0,0},radius,rgba(.31f,.28f,.64f));
        for(int i=0;i<14;++i){float t=i/14.f;art->drawDot({-t*radius*.36f,t*radius*.36f},radius*(1-t)*.94f,rgba(.33f+.30f*t,.29f+.26f*t,.68f+.26f*t));}
        art->drawSegment({-5,-5},{-2,5},1.05f,rgba(1,1,1,.88f));art->drawSegment({2,-5},{5,5},1.05f,rgba(1,1,1,.88f));art->drawSegment({-3,0},{3,0},1.05f,rgba(1,1,1,.88f));
        auto s=CCDirector::sharedDirector()->getWinSize();place({mod()->getSavedValue<float>(key("x"),.94f)*s.width,mod()->getSavedValue<float>(key("y"),.72f)*s.height});
        return true;
    }
public:
    static HyperOrb* create(std::string const& ctx){auto p=new HyperOrb;if(p->init(ctx)){p->autorelease();return p;}delete p;return nullptr;}
    void registerWithTouchDispatcher()override{CCDirector::sharedDirector()->getTouchDispatcher()->addTargetedDelegate(this,-1000,true);}
    bool ccTouchBegan(CCTouch* t,CCEvent*)override{
        auto scene=CCDirector::sharedDirector()->getRunningScene();if(active||(scene&&scene->getChildByID(PANEL_ID))||!isVisible())return false;
        auto p=convertToNodeSpace(t->getLocation());if(std::hypot(p.x-center.x,p.y-center.y)>radius+5)return false;
        active=t;start=p;original=center;moved=false;return true;
    }
    void ccTouchMoved(CCTouch* t,CCEvent*)override{
        if(active!=t)return;auto p=convertToNodeSpace(t->getLocation());float dx=p.x-start.x,dy=p.y-start.y;
        if(std::hypot(dx,dy)>5)moved=true;
        if(moved&&!flag("orb-lock"))place({original.x+dx,original.y+dy});
    }
    void ccTouchEnded(CCTouch* t,CCEvent*)override{
        if(active!=t)return;active=nullptr;
        if(moved&&!flag("orb-lock")){auto s=CCDirector::sharedDirector()->getWinSize();place({center.x<s.width/2?radius+3:s.width-radius-3,center.y});mod()->setSavedValue(key("x"),center.x/std::max(1.f,s.width));mod()->setSavedValue(key("y"),center.y/std::max(1.f,s.height));}
        else if(!moved)openHyper();
    }
    void ccTouchCancelled(CCTouch* t,CCEvent*)override{if(active==t){active=nullptr;place(original);}}
};
void addOrb(CCNode* layer,std::string const& context){
    if(!layer||layer->getChildByID(ORB_ID))return;
    if(auto orb=HyperOrb::create(context)){orb->setPosition({0,0});layer->addChild(orb,1000);}
}
}
class $modify(HyperMainMenu,MenuLayer){
    bool init(){if(!MenuLayer::init())return false;addOrb(this,"main");return true;}
};
class $modify(HyperPause,PauseLayer){
    void customSetup(){PauseLayer::customSetup();addOrb(this,"pause");}
};
class $modify(HyperEditor,EditorUI){
    bool init(LevelEditorLayer* editor){if(!EditorUI::init(editor))return false;addOrb(this,"editor");return true;}
};
class $modify(HyperPlay,PlayLayer){
    void resetLevel(){PlayLayer::resetLevel();int n=retries();if(n<std::numeric_limits<int>::max())mod()->setSavedValue("observed-retries",n+1);refreshHUD(this);}
};
$execute {log::info("Hyper Menu v1.00 interface development build loaded");}
