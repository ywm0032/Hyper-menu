#include <Geode/Geode.hpp>
#include <Geode/modify/MenuLayer.hpp>
#include <Geode/modify/PauseLayer.hpp>
#include <Geode/modify/EditorUI.hpp>
#include <Geode/modify/PlayLayer.hpp>
#include <Geode/utils/file.hpp>
#include <Geode/utils/async.hpp>
#include "runtime.hpp"
#include "ui_math.hpp"
#include "studio.hpp"
#include <Geode/ui/TextInput.hpp>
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
const auto panel=rgba(.085f,.088f,.12f,.93f);
const auto tile=rgba(.14f,.145f,.19f,.94f);
const auto line=rgba(.46f,.38f,.65f,.65f);
const auto violet=rgba(.42f,.30f,.68f);
const ccColor3B white={239,236,249},muted={167,168,188},purple={199,176,255};
void rect(CCDrawNode* d,float x,float y,float w,float h,float radius,ccColor4F fill,ccColor4F border=rgba(0,0,0,0)){
    if(w<=0||h<=0)return;
    radius=std::clamp(radius,0.f,std::min(w,h)*.5f);
    std::array<CCPoint,24> p{};
    const std::array<CCPoint,4> centers{{{x+w-radius,y+radius},{x+w-radius,y+h-radius},{x+radius,y+h-radius},{x+radius,y+radius}}};
    for(int c=0;c<4;++c)for(int i=0;i<6;++i){
        float a=(-90.f+c*90.f+i*18.f)*.01745329252f;
        p[c*6+i]=CCPoint(centers[c].x+radius*std::cos(a),centers[c].y+radius*std::sin(a));
    }
    d->drawPolygon(p.data(),static_cast<unsigned>(p.size()),fill,border.a>0?.45f:0.f,border);
}
ccColor4F accent(){
    static const std::array<ccColor4F,4> colors={rgba(.62f,.38f,.90f),rgba(.25f,.60f,.88f),rgba(.22f,.67f,.54f),rgba(.83f,.34f,.57f)};
    return colors[std::clamp(mod()->getSavedValue<int>("accent-index",0),0,3)];
}
void glow(CCDrawNode* d,float x,float y,float w,float h,float radius,float strength=.65f){
    if(flag("no-glow"))return;
    auto a=accent();
    for(int i=5;i>=1;--i){float n=i*1.15f;rect(d,x-n,y-n,w+2*n,h+2*n,radius+n,rgba(0,0,0,0),rgba(a.r,a.g,a.b,(.085f+.018f*(5-i))*strength));}
}
void star(CCDrawNode* d,float x,float y,float r,bool on){
    auto c=on?rgba(1,.79f,.38f):rgba(.82f,.79f,.91f);
    for(int i=0;i<10;++i){float a=(90+i*36)*.01745329252f,b=(90+(i+1)*36)*.01745329252f;float r1=i%2?r*.46f:r,r2=(i+1)%2?r*.46f:r;
        d->drawSegment({x+std::cos(a)*r1,y+std::sin(a)*r1},{x+std::cos(b)*r2,y+std::sin(b)*r2},.65f,c);}
}
void mark(CCDrawNode* d,float x,float y,float k){
    auto a=accent();
    CCPoint l[]={{x-9*k,y-10*k},{x-2*k,y+10*k},{x-4*k,y+1*k},{x+4*k,y-1*k}};
    CCPoint r[]={{x+9*k,y+10*k},{x+2*k,y-10*k},{x+4*k,y-1*k},{x-4*k,y+1*k}};
    d->drawPolygon(l,4,a,0,rgba(0,0,0,0));d->drawPolygon(r,4,a,0,rgba(0,0,0,0));
}
int totalAttempts(){auto stats=GameStatsManager::sharedState();return stats?std::max(0,stats->getStat("2")):0;}
CCLabelTTF* text(CCNode* parent,std::string const& value,float x,float y,float size,ccColor3B color=white,bool left=true,float maxWidth=0){
    auto label=CCLabelTTF::create(value.c_str(),FONT,size);
    if(!label)return nullptr;
    label->setAnchorPoint({left?0.f:.5f,.5f});label->setPosition({x,y});label->setColor(color);
    if(maxWidth>0&&label->getContentSize().width>maxWidth)label->setScale(maxWidth/label->getContentSize().width);
    parent->addChild(label,2);return label;
}
hypermenu::LabelValues liveValues(){return {static_cast<std::uint64_t>(totalAttempts()),static_cast<std::uint64_t>(retries()),static_cast<std::uint64_t>(std::max(0,GameStatsManager::sharedState()?GameStatsManager::sharedState()->getStat("4"):0))};}
ccColor3B scriptColor(unsigned c){return {static_cast<GLubyte>((c>>16)&255),static_cast<GLubyte>((c>>8)&255),static_cast<GLubyte>(c&255)};}
void drawProgram(CCNode* parent,hypermenu::studio::Program const& p,hypermenu::LabelValues v,float x,float top,float w,float fit=1.f){
    auto d=CCDrawNode::create();parent->addChild(d);
    float row=(p.size+5)*fit,h=(p.labels.size()*row+(p.bar?18*fit:0)+12*fit);
    if(p.panel)rect(d,x,top-h,w,h,6,rgba(.075f,.08f,.12f,.86f),accent());
    float y=top-6*fit-row/2;
    for(auto const& l:p.labels){text(parent,hypermenu::formatLabel(l,v),x+6*fit,y,p.size*fit,scriptColor(p.color),true,w-12*fit);y-=row;}
    if(p.bar){float by=top-h+7*fit;rect(d,x+6*fit,by,w-12*fit,5*fit,2.5f,rgba(.25f,.25f,.34f));float fill=(w-12*fit)*hypermenu::studio::fraction(p,v);if(fill>0)rect(d,x+6*fit,by,fill,5*fit,2.5f,accent());}
}
void refreshHUD(PlayLayer* layer){
    if(!layer)return;
    if(auto old=layer->getChildByID(HUD_ID))old->removeFromParent();
    if(flag("studio-hud")){
        auto p=hypermenu::studio::parse(mod()->getSavedValue<std::string>("studio-active-source",""));
        if(p.error.empty()){
            auto root=CCNode::create();root->setID(HUD_ID);layer->addChild(root,100);
            auto s=CCDirector::sharedDirector()->getWinSize();drawProgram(root,p,liveValues(),6,s.height-7,std::min(195.f,s.width*.45f),.78f);return;
        }
    }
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
    bool pickingAvatar=false;std::string profileNotice;int catalogueFilter=0;
    int scriptSlot=0,filesPage=0,deleteSlot=-1;bool onlyStars=false;std::string fileSearch,studioNotice;
    std::vector<CCRect> editorInputs;TextInput* codeInput=nullptr;TextInput* searchInput=nullptr;TextInput* nameInput=nullptr;
    CCPoint start{};
    CCTouch* active=nullptr;
    std::chrono::steady_clock::time_point pressed;
    int hit(CCPoint p)const{for(auto it=actions.rbegin();it!=actions.rend();++it)if(it->bounds.containsPoint(p))return it->id;return -1;}
    void box(float x,float y,float w,float h,ccColor4F color=tile,float radius=7){rect(draw,x,y,w,h,radius,color,line);}
    void button(std::string const& label,float x,float y,float w,float h,int id,bool selected=false){
        auto a=accent();box(x,y,w,h,selected?rgba(a.r*.65f,a.g*.65f,a.b*.65f,.95f):tile,5);text(canvas,label,x+w/2,y+h/2,10,white,false,w-5);actions.push_back({CCRect(x,y,w,h),id});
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
        mark(draw,15,top-14,.72f);label("Hyper Menu",30,top-10,13,white,74);label("v1.00",30,top-21,8,muted);
        for(int i=0;i<7;++i){float x=105+i*32.f;box(x,top-24,27,22,page==i?accent():tile,5);icon(i,x+13.5f,top-13);actions.push_back({CCRect(x,top-24,27,22),100+i});}
        button("",width-52,top-24,22,22,190);
        float fx=width-41,fy=top-13;
        for(int k=0;k<4;++k){float sx=k%2?1.f:-1.f,sy=k/2?1.f:-1.f;draw->drawSegment({fx+sx*6,fy+sy*6},{fx+sx*2,fy+sy*6},.7f,rgba(.9f,.87f,.96f));draw->drawSegment({fx+sx*6,fy+sy*6},{fx+sx*6,fy+sy*2},.7f,rgba(.9f,.87f,.96f));}
        draw->drawSegment({8,top-29},{width-8,top-29},.35f,line);
        button("X",width-27,top-24,22,22,191);
    }
    std::string featureKey(int i){return std::string(hypermenu::nativeFeatures[i].id);}
    bool favourite(int i){return flag("fav-"+featureKey(i));}
    void switcher(float x,float y,int id,bool on){
        auto a=accent();rect(draw,x,y,23,12,6,on?a:rgba(.28f,.29f,.37f),line);
        draw->drawDot({x+(on?16.8f:6.2f),y+6},4.5f,rgba(.96f,.96f,1));
        actions.push_back({CCRect(x-3,y-4,29,20),id});
    }
    void featureCard(int i,float x,float y,float w,float h,bool preview=false,bool selected=false){
        auto a=accent();if(selected)glow(draw,x,y,w,h,7,.72f);
        rect(draw,x,y,w,h,7,selected?rgba(.23f,.15f,.33f,.97f):tile,selected?a:line);
        actions.push_back({CCRect(x,y,w,h),200+i});
        if(w<32)return;
        float left=x+7;rect(draw,left,y+h-20,15,15,4,selected?rgba(a.r*.8f,a.g*.8f,a.b*.8f):rgba(.26f,.35f,.48f));
        icon(i==0?3:i==1?2:i==2?1:6,left+7.5f,y+h-12.5f);
        star(draw,x+w-10,y+h-10,5,favourite(i));actions.push_back({CCRect(x+w-21,y+h-20,21,20),400+i});
        label(std::string(hypermenu::nativeFeatures[i].name),left,y+h-29,selected?12:10,white,w-14);
        label(flag(featureKey(i))?"Enabled":"Disabled",left,y+10,8,flag(featureKey(i))?ccColor3B{133,218,176}:muted,w-34);
        if(!preview)switcher(x+w-30,y+4,300+i,flag(featureKey(i)));
    }
    static std::string extName(int i){static const std::array<std::string,3> names={"Violet Accent","Compact HUD","Label Presets"};return names[i];}
    static std::string extDesc(int i){static const std::array<std::string,3> names={"Theme extension","HUD layout","Formatting preset"};return names[i];}
    bool extInstalled(int i){return flag("ext-installed-"+std::to_string(i));}
    void extensionCard(int i,float x,float y,float w,float h,bool selected){
        auto a=accent();if(selected)glow(draw,x,y,w,h,7,.65f);
        rect(draw,x,y,w,h,7,selected?rgba(.22f,.14f,.33f,.97f):tile,selected?a:line);
        actions.push_back({CCRect(x,y,w,h),500+i});
        if(w<32)return;
        rect(draw,x+7,y+h-20,15,15,4,rgba(.30f,.24f,.47f));icon(i==0?6:i==1?2:4,x+14.5f,y+h-12.5f);
        star(draw,x+w-10,y+h-10,5,flag("ext-fav-"+std::to_string(i)));actions.push_back({CCRect(x+w-21,y+h-20,21,20),800+i});
        label(extName(i),x+7,y+h-29,selected?12:10,white,w-14);
        button(extInstalled(i)?"Applied":"Apply",x+7,y+3,w-14,15,810+i,extInstalled(i));
    }
    void pickAvatar(){
        if(pickingAvatar)return;pickingAvatar=true;
        geode::utils::file::FilePickOptions options;options.filters.push_back({"PNG image",{"*.png"}});
        geode::async::spawn(geode::utils::file::pick(geode::utils::file::PickMode::OpenFile,std::move(options)),[](geode::utils::file::PickResult result){
            std::string notice;
            if(result.isOk()){
                auto chosen=std::move(result).unwrap();
                if(chosen){
                    auto bytes=geode::utils::file::readBinary(*chosen);
                    if(bytes.isOk()){
                        auto data=std::move(bytes).unwrap();
                        if(hypermenu::validAvatarPng(data)){
                            int n=std::clamp(mod()->getSavedValue<int>("avatar-generation",0),0,1000000);
                            n=n>=1000000?1:n+1;
                            auto dest=mod()->getSaveDir()/("avatar-"+std::to_string(n)+".png");
                            auto written=geode::utils::file::writeBinary(dest,data);
                            if(written.isOk()){
                                std::string path=dest.string();
                                if(CCSprite::create(path.c_str())){
                                    mod()->setSavedValue("avatar-path",path);mod()->setSavedValue("avatar-generation",n);notice="Profile updated";
                                }else notice="PNG could not be decoded";
                            }else notice="Could not save image";
                        }else notice="Use PNG: 2 MB / 1024 px max";
                    }else notice="Could not read image";
                }
            }else notice="Image picker unavailable";
            auto scene=CCDirector::sharedDirector()->getRunningScene();
            if(scene)if(auto node=scene->getChildByID(PANEL_ID)){
                auto p=static_cast<HyperPanel*>(node);p->pickingAvatar=false;p->profileNotice=notice;p->render();
            }
        });
    }
    void home(float top){
        float y=top-33;box(8,8,124,y-8);
        box(14,y-51,112,45,rgba(.18f,.14f,.26f,.98f));
        rect(draw,19,y-44,35,35,6,rgba(.29f,.22f,.43f),accent());
        auto path=mod()->getSavedValue<std::string>("avatar-path","");
        auto avatar=path.empty()?nullptr:CCSprite::create(path.c_str());
        if(avatar){auto sz=avatar->getContentSize();avatar->setScale(32.f/std::max(1.f,std::max(sz.width,sz.height)));avatar->setPosition({36.5f,y-26.5f});canvas->addChild(avatar,2);}
        else mark(draw,36.5f,y-26.5f,1.05f);
        actions.push_back({CCRect(19,y-44,35,35),620});
        button("Edit",39,y-45,18,11,620);
        label("Welcome",60,y-17,9,muted);label("Player",60,y-31,15,white,61);label("v1.00 | FREE",60,y-43,8,purple,61);
        box(14,y-83,112,27);icon(1,25,y-69);label("FPS display",36,y-65,10);label("Diagnostics",36,y-76,7.5f,muted);
        switcher(98,y-76,302,flag("fps-display"));
        box(14,y-115,112,27);icon(4,25,y-101);label("Speed",36,y-96,10);label("Not active",36,y-107,8,muted);label("1x",105,y-101,11,purple);
        box(14,y-147,112,27);icon(2,25,y-133);label("Total attempts",36,y-128,9,white,83);label(std::to_string(totalAttempts()),36,y-140,12,purple,83);
        button("Favourites",14,43,112,17,180,favourites);
        box(14,14,112,25);draw->drawDot({24,26},3.5f,rgba(.30f,.81f,.51f));label("Free / Local",34,27,10);label(profileNotice.empty()?"No account needed":profileNotice,34,18,7.5f,muted,88);
        float x=140,w=width-x-8;
        box(x,y-93,w,93,rgba(.11f,.11f,.16f,.72f));
        label("Popular Cheats",x+8,y-11,13);button("<",width-57,y-20,22,16,170);button(">",width-32,y-20,22,16,171);
        float inset=x+6,available=w-12,edge=12,gap=4,side=(available-2*edge-4*gap)*.27f,mid=available-2*edge-4*gap-2*side;
        float cy=y-78;
        featureCard((cheat+2)%4,inset,cy+5,edge,47,true);
        featureCard((cheat+3)%4,inset+edge+gap,cy+3,side,51);
        featureCard(cheat,inset+edge+side+2*gap,cy,mid,57,false,true);
        featureCard((cheat+1)%4,inset+edge+side+mid+3*gap,cy+3,side,51);
        featureCard((cheat+2)%4,inset+edge+2*side+mid+4*gap,cy+5,edge,47,true);
        for(int i=0;i<4;++i)draw->drawDot({x+w/2-12+i*8,y-86},i==cheat?2.f:1.25f,i==cheat?accent():line);
        float eh=y-101;box(x,8,w,eh-8,rgba(.11f,.11f,.16f,.72f));
        label("Featured Community",x+8,eh-10,12);button("+ Create",width-117,eh-19,55,16,104);button("<",width-57,eh-19,22,16,172);button(">",width-32,eh-19,22,16,173);
        float cardY=20,cardH=eh-44;
        extensionCard((extension+2)%3,inset,cardY+4,edge,cardH-8,false);
        extensionCard((extension+2)%3,inset+edge+gap,cardY+2,side,cardH-4,false);
        extensionCard(extension,inset+edge+side+2*gap,cardY,mid,cardH,true);
        extensionCard((extension+1)%3,inset+edge+side+mid+3*gap,cardY+2,side,cardH-4,false);
        extensionCard((extension+1)%3,inset+edge+2*side+mid+4*gap,cardY+4,edge,cardH-8,false);
        for(int i=0;i<3;++i)draw->drawDot({x+w/2-8+i*8,13},i==extension?2.f:1.25f,i==extension?accent():line);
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
        for(int i=0;i<3;++i){static const std::array<std::string,3> tabs={"All","Cheats","Extensions"};button(tabs[i],14+i*90,top-73,85,20,830+i,catalogueFilter==i);}
        if(catalogueFilter==1){label("Built-in tools are in the Cheats page.",14,top-97,12,muted);button("Open cheats",14,top-128,120,22,101);}
        else for(int i=0;i<3;++i){float y=top-115-i*30;box(14,y,width-28,26);label(extName(i),23,y+13,11);label(extDesc(i),145,y+13,9,muted);button(extInstalled(i)?"Applied":"Apply",width-91,y+4,55,18,810+i,extInstalled(i));star(draw,width-25,y+13,5,flag("ext-fav-"+std::to_string(i)));actions.push_back({CCRect(width-34,y+3,18,20),800+i});}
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
    bool hasFile(int i){return flag(hypermenu::studio::fileKey(i,"exists"),i==0);}
    std::string scriptSource(int i){return mod()->getSavedValue<std::string>(hypermenu::studio::fileKey(i,"source"),i==0?std::string(hypermenu::studio::starter):std::string{});}
    std::string scriptName(int i){return mod()->getSavedValue<std::string>(hypermenu::studio::fileKey(i,"name"),hypermenu::studio::defaultName(i));}
    void storeSource(std::string const& value){mod()->setSavedValue(hypermenu::studio::fileKey(scriptSlot,"source"),value);mod()->setSavedValue(hypermenu::studio::fileKey(scriptSlot,"exists"),true);}
    void changeProgram(int id){
        auto p=hypermenu::studio::parse(scriptSource(scriptSlot));
        if(!p.error.empty()){studioNotice="Fix Code first: "+p.error;return;}
        if(id==760)p.panel=!p.panel;
        else if(id==761)p.bar=!p.bar;
        else if(id==762)p.size=p.size>=20?10:p.size+2;
        else if(id==763)p.color=p.color==0xc5a8ff?0x87dfba:p.color==0x87dfba?0x8bc9ff:0xc5a8ff;
        else if(id==764){if(p.labels.size()<4)p.labels.push_back("Attempts: {attempts}");else studioNotice="Four labels maximum";}
        else if(id==765){if(!p.labels.empty()&&(p.labels.size()>1||p.bar))p.labels.pop_back();}
        else if(id==766)p.onReset=!p.onReset;
        storeSource(hypermenu::studio::serialize(p));
    }
    void selectFile(int i){
        if(!hasFile(i))return;scriptSlot=i;deleteSlot=-1;studioNotice.clear();
    }
    TextInput* inputAt(float x,float y,float w,float h,std::string hint,std::string value,bool multi=false){
        // The editor uses a packaged, non-GD bitmap font; all surrounding widgets are custom drawn.
        auto in=multi?TextInput::createMultiline(CCSize(w,h),hint,"studio-mono.fnt"_spr):TextInput::create(CCSize(w,h),hint,"studio-mono.fnt"_spr);
        if(!in){label("Input unavailable",x+4,y+h/2,10,muted,w-8);return nullptr;}
        in->hideBG();in->setAnchorPoint({.5f,.5f});in->setPosition({x+w/2,y+h/2});in->setPadding({4,3});
        in->setFontScale(.60f);in->setPlaceholderScale(.60f);in->setDisplayEmojis(false);
        in->setMaxCharCount(multi?hypermenu::studio::maxSource:40);
        in->setString(value);canvas->addChild(in,4);editorInputs.push_back(CCRect(x,y,w,h));return in;
    }
    void studioPage(float top){
        if(!hasFile(scriptSlot)){for(int i=0;i<hypermenu::studio::slots;++i)if(hasFile(i)){scriptSlot=i;break;}}
        label("Hyper Studio",14,top-40,15);label("Local workspace",110,top-40,9,muted);
        static const std::array<std::string,4> names={"Design","Logic","Code","Preview"};
        for(int i=0;i<4;++i)button(names[i],14+i*(width-28)/4,top-69,(width-28)/4-4,20,700+i,i==studio);
        float x=14,y=29,h=top-103,w=width-152,sideX=x+w+6,sideW=width-sideX-10;
        box(x,y,w,h,rgba(.045f,.05f,.075f,.98f));box(sideX,y,sideW,h);
        label(scriptName(scriptSlot),x+7,y+h-9,10,purple,w-14);
        auto p=hypermenu::studio::parse(scriptSource(scriptSlot));
        if(studio==2){
            float iy=y+23,ih=h-43;
            rect(draw,x+5,iy,w-10,ih,4,rgba(.025f,.029f,.047f,.98f));
            // A compact line-number gutter for the beginning of the document.
            for(int i=0;i<5;++i)label(std::to_string(i+1),x+8,iy+ih-8-i*10,8,muted);
            codeInput=inputAt(x+22,iy,w-29,ih,"Write HyperScript...",scriptSource(scriptSlot),true);
            if(codeInput){codeInput->setWrap(false);codeInput->setCallback([this](std::string const& v){storeSource(v);});}
            button("Save",x+6,y+3,39,16,730);button("Check",x+49,y+3,42,16,731);
            button("Run",x+95,y+3,39,16,732);button("Export",x+138,y+3,43,16,733);
            button("Clear",x+185,y+3,40,16,734);
        }else if(studio==0){
            label("Components",x+8,y+h-25,10,muted);
            float bw=(w-20)/2;
            button(p.panel?"Panel: ON":"Panel: OFF",x+7,y+h-49,bw,18,760,p.panel);
            button(p.bar?"Bar: ON":"Bar: OFF",x+11+bw,y+h-49,bw,18,761,p.bar);
            button("Text size: "+std::to_string(p.size),x+7,y+h-72,bw,18,762);
            button("Cycle colour",x+11+bw,y+h-72,bw,18,763);
            button("+ Label",x+7,y+h-95,bw,18,764);
            button("- Label",x+11+bw,y+h-95,bw,18,765);
            label("Design changes update the same source file.",x+7,y+12,9,muted,w-14);
        }else if(studio==1){
            label("Event",x+8,y+h-27,10,muted);
            button(p.onReset?"On level reset":"Manual preview / refresh",x+8,y+h-53,w-16,21,766,true);
            label("Action",x+8,y+h-66,10,muted);box(x+8,y+h-94,w-16,21);
            label("Render formatted HUD",x+14,y+h-83,11,white,w-28);
            label("Reset events refresh installed HUDs.",x+8,y+12,9,muted,w-16);
        }else{
            if(p.error.empty())drawProgram(canvas,p,liveValues(),x+8,y+h-22,w-16,.67f);
            else label("Cannot preview: "+p.error,x+8,y+h-38,11,muted,w-16);
            button("Apply HUD",x+7,y+3,78,16,735,true);button("Disable",x+90,y+3,62,16,736);
        }
        label("Files",sideX+7,y+h-10,12);
        rect(draw,sideX+5,y+h-34,sideW-10,17,4,rgba(.07f,.075f,.10f));
        searchInput=inputAt(sideX+6,y+h-34,sideW-27,17,"Search files",fileSearch);
        if(searchInput){searchInput->setMaxCharCount(30);searchInput->setCallback([this](std::string const& v){fileSearch=v;filesPage=0;});}
        button("?",sideX+sideW-19,y+h-34,14,17,737);
        button("+",sideX+5,y+h-54,24,16,738);
        button(onlyStars?"All":"Star",sideX+32,y+h-54,33,16,739,onlyStars);
        button("Del",sideX+68,y+h-54,sideW-73,16,740,deleteSlot==scriptSlot);
        std::vector<int> shown;for(int i=0;i<hypermenu::studio::slots;++i)if(hasFile(i)&&(!onlyStars||flag(hypermenu::studio::fileKey(i,"star")))&&hypermenu::studio::lower(scriptName(i)).find(hypermenu::studio::lower(fileSearch))!=std::string::npos)shown.push_back(i);
        int pages=std::max(1,(static_cast<int>(shown.size())+2)/3);filesPage=std::clamp(filesPage,0,pages-1);
        for(int j=0;j<3&&filesPage*3+j<static_cast<int>(shown.size());++j){int i=shown[filesPage*3+j];float fy=y+h-74-j*17;
            button(scriptName(i),sideX+5,fy,sideW-28,15,900+i,i==scriptSlot);star(draw,sideX+sideW-13,fy+7.5f,4.5f,flag(hypermenu::studio::fileKey(i,"star")));actions.push_back({CCRect(sideX+sideW-23,fy,21,15),920+i});
        }
        button("<",sideX+5,y+3,17,15,741);button(">",sideX+24,y+3,17,15,742);
        button("Name",sideX+44,y+3,sideW-49,15,743);
        if(studioNotice=="Rename file"){
            nameInput=inputAt(x+7,y+23,w-58,22,"File name",scriptName(scriptSlot));
            button("OK",x+w-46,y+23,39,22,744,true);
        }
        std::string status=studioNotice.empty()?(p.error.empty()?"Ready | Local only":"Line "+std::to_string(p.errorLine)+": "+p.error):studioNotice;
        label(status,14,17,9,p.error.empty()?muted:ccColor3B{255,153,152},width-28);
    }
    void studioAction(int id){
        deleteSlot=id==740?deleteSlot:-1;
        if(id==730){studioNotice="Saved locally";}
        else if(id==731||id==732||id==735){
            auto p=hypermenu::studio::parse(scriptSource(scriptSlot));
            if(!p.error.empty()){studioNotice="Line "+std::to_string(p.errorLine)+": "+p.error;return;}
            studioNotice="Validation passed";
            if(id==732)studio=3;
            if(id==735){mod()->setSavedValue("studio-active-source",scriptSource(scriptSlot));mod()->setSavedValue("studio-hud",true);refreshHUD(PlayLayer::get());studioNotice="HUD applied locally";}
        }else if(id==733){
            auto p=hypermenu::studio::parse(scriptSource(scriptSlot));if(!p.error.empty()){studioNotice="Check script first";return;}
            auto dest=mod()->getSaveDir()/("hyper-script-"+std::to_string(scriptSlot+1)+".hui");
            auto r=geode::utils::file::writeString(dest,scriptSource(scriptSlot));studioNotice=r.isOk()?"Exported to mod save folder":"Export failed";
        }else if(id==734){
            storeSource(std::string(hypermenu::studio::starter));studioNotice="Starter restored";
        }else if(id==736){mod()->setSavedValue("studio-hud",false);refreshHUD(PlayLayer::get());studioNotice="Studio HUD disabled";}
        else if(id==737){filesPage=0;studioNotice.clear();}
        else if(id==738){int free=-1;for(int i=0;i<hypermenu::studio::slots;++i)if(!hasFile(i)){free=i;break;}if(free<0){studioNotice="8 local files maximum";return;}scriptSlot=free;storeSource(std::string(hypermenu::studio::starter));mod()->setSavedValue(hypermenu::studio::fileKey(free,"name"),hypermenu::studio::defaultName(free));mod()->setSavedValue(hypermenu::studio::fileKey(free,"star"),false);fileSearch.clear();onlyStars=false;filesPage=free/3;studioNotice="New file created";studio=2;}
        else if(id==739){onlyStars=!onlyStars;filesPage=0;}
        else if(id==740){if(deleteSlot!=scriptSlot){deleteSlot=scriptSlot;studioNotice="Tap Del again to confirm";return;}if(scriptSlot==0){storeSource(std::string(hypermenu::studio::starter));studioNotice="First file reset";}else{mod()->setSavedValue(hypermenu::studio::fileKey(scriptSlot,"exists"),false);mod()->setSavedValue(hypermenu::studio::fileKey(scriptSlot,"source"),std::string{});scriptSlot=0;studioNotice="File deleted";}deleteSlot=-1;}
        else if(id==741)filesPage=std::max(0,filesPage-1);
        else if(id==742)++filesPage;
        else if(id==743){studioNotice="Rename file";}
        else if(id==744){if(nameInput&&hypermenu::studio::validName(nameInput->getString())){mod()->setSavedValue(hypermenu::studio::fileKey(scriptSlot,"name"),nameInput->getString());studioNotice="Renamed";}else studioNotice="Invalid name";}
        else if(id>=760&&id<=766)changeProgram(id);
        else if(id>=900&&id<908)selectFile(id-900);
        else if(id>=920&&id<928)toggle(hypermenu::studio::fileKey(id-920,"star"));
    }
    void changes(float top){
        label("Changelog",14,top-40,17);label("v1.00  /  Interface development",14,top-63,13,purple);
        label("Custom panels, icons and system sans-serif type.",14,top-86,11,white,width-28);
        label("Gradient orb in menu, pause and editor.",14,top-105,11,white,width-28);
        label("Persistent favourites and native label presets.",14,top-124,11,white,width-28);
        label("Native compilation and device QA required.",14,top-146,11,muted,width-28);
    }
    void settings(float top){
        label("Appearance",14,top-40,17);
        label("Accent colour",14,top-66,11,muted);
        static const std::array<ccColor4F,4> colors={rgba(.62f,.38f,.9f),rgba(.25f,.6f,.88f),rgba(.22f,.67f,.54f),rgba(.83f,.34f,.57f)};
        for(int i=0;i<4;++i){float x=110+i*25;draw->drawDot({x,top-66},8,colors[i]);if(mod()->getSavedValue<int>("accent-index",0)==i)draw->drawDot({x,top-66},2,rgba(1,1,1));actions.push_back({CCRect(x-10,top-76,20,20),840+i});}
        button(flag("no-glow")?"Outer glow: OFF":"Outer glow: ON",14,top-99,(width-36)/2,24,613,!flag("no-glow"));
        button(flag("motion")?"Reduced motion: ON":"Reduced motion: OFF",width/2+4,top-99,(width-36)/2,24,303,flag("motion"));
        button(flag("orb-lock")?"Orb: locked":"Orb: draggable",14,top-129,(width-36)/2,24,610,flag("orb-lock"));
        button(flag("orb-small")?"Orb: compact":"Orb: normal",width/2+4,top-129,(width-36)/2,24,611,flag("orb-small"));
        button(flag("orb-snap")?"Edge snap: ON":"Edge snap: OFF",14,top-159,(width-36)/2,24,614,flag("orb-snap"));
        button("Reset orb position",width/2+4,top-159,(width-36)/2,24,615);
        button("Change profile PNG",14,top-189,(width-36)/2,24,620);
        button("Reset profile image",width/2+4,top-189,(width-36)/2,24,621);
        label("Orb appearance and reset apply when reopening the game screen.",14,12,9,muted,width-28);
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
        actions.clear();editorInputs.clear();if(codeInput)codeInput->unfocus();if(searchInput)searchInput->unfocus();if(nameInput)nameInput->unfocus();codeInput=nullptr;searchInput=nullptr;nameInput=nullptr;if(canvas)canvas->removeFromParent();
        auto s=CCDirector::sharedDirector()->getWinSize();width=expanded?480.f:440.f;height=245.f;
        float scale=hypermenu::panelScale(s.width,s.height,width,height,expanded);
        canvas=CCNode::create();canvas->setContentSize({width,height});canvas->setAnchorPoint({0,0});
        canvas->setScale(scale);canvas->setPosition({(s.width-width*scale)/2,(s.height-height*scale)/2});addChild(canvas,2);
        draw=CCDrawNode::create();canvas->addChild(draw);
        glow(draw,0,0,width,height,11,1.f);rect(draw,0,0,width,height,11,panel,accent());nav(height-3);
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
        else if(id==620){pickAvatar();return;}
        else if(id==621){mod()->setSavedValue("avatar-path",std::string{});profileNotice="Profile reset";}
        else if(id==613)toggle("no-glow");
        else if(id==614)toggle("orb-snap");
        else if(id==615){for(auto ctx:{"main","pause","editor"}){mod()->setSavedValue(std::string("orb-")+ctx+"-x",.94f);mod()->setSavedValue(std::string("orb-")+ctx+"-y",.72f);}}
        else if(id>=800&&id<803)toggle("ext-fav-"+std::to_string(id-800));
        else if(id>=810&&id<813){int i=id-810;if(i==0)mod()->setSavedValue("accent-index",0);if(i==1){mod()->setSavedValue("compact",true);mod()->setSavedValue("hud",true);}if(i==2)mod()->setSavedValue("native-label-format",std::string("Session resets: {resets}"));mod()->setSavedValue("ext-installed-"+std::to_string(i),true);refreshHUD(PlayLayer::get());}
        else if(id>=830&&id<833)catalogueFilter=id-830;
        else if(id>=840&&id<844)mod()->setSavedValue("accent-index",id-840);
        else if(id>=700&&id<704){studio=id-700;studioNotice.clear();}
        else if((id>=730&&id<=744)||(id>=760&&id<=766)||(id>=900&&id<908)||(id>=920&&id<928))studioAction(id);
        render();
    }
    bool init(){
        if(!CCLayer::init())return false;setID(PANEL_ID);setTouchEnabled(true);setKeypadEnabled(true);
        auto s=CCDirector::sharedDirector()->getWinSize();auto dim=CCLayerColor::create({0,0,0,36},s.width,s.height);addChild(dim,0);
        render();if(!flag("motion")){auto target=canvas->getPosition();canvas->setPosition({target.x,target.y-8});canvas->runAction(CCMoveTo::create(.15f,target));}
        return true;
    }
public:
    static HyperPanel* create(){auto p=new HyperPanel;if(p->init()){p->autorelease();return p;}delete p;return nullptr;}
    void registerWithTouchDispatcher()override{CCDirector::sharedDirector()->getTouchDispatcher()->addTargetedDelegate(this,-2000,true);}
    bool ccTouchBegan(CCTouch* touch,CCEvent*)override{if(active)return true;auto p=canvas->convertToNodeSpace(touch->getLocation());for(auto const& bounds:editorInputs)if(bounds.containsPoint(p))return false;active=touch;start=p;pressed=std::chrono::steady_clock::now();return true;}
    void ccTouchEnded(CCTouch* touch,CCEvent*)override{
        if(active!=touch)return;active=nullptr;auto end=canvas->convertToNodeSpace(touch->getLocation());
        float dx=end.x-start.x,dy=end.y-start.y;
        if(page==0&&detail<0&&std::abs(dx)>25&&std::abs(dx)>std::abs(dy)&&start.x>140){
            if(start.y>height-135)cheat=(cheat+(dx>0?3:1))%4;else extension=(extension+(dx>0?2:1))%3;render();return;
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
        auto s=CCDirector::sharedDirector()->getWinSize();
        auto q=hypermenu::clampOrb({p.x,p.y},s.width,s.height,radius+3);return CCPoint(q.x,q.y);
    }
    void place(CCPoint p){center=bounded(p);art->setPosition(convertToNodeSpace(center));}
    void savePosition(){
        auto s=CCDirector::sharedDirector()->getWinSize();
        mod()->setSavedValue(key("x"),center.x/std::max(1.f,s.width));mod()->setSavedValue(key("y"),center.y/std::max(1.f,s.height));
    }
    void restore(){
        auto s=CCDirector::sharedDirector()->getWinSize();place({mod()->getSavedValue<float>(key("x"),.94f)*s.width,mod()->getSavedValue<float>(key("y"),.72f)*s.height});
    }
    bool init(std::string const& ctx){
        if(!CCLayer::init())return false;context=ctx;setID(ORB_ID);setTouchEnabled(true);radius=flag("orb-small")?10.f:13.f;
        art=CCDrawNode::create();addChild(art);
        auto a=accent();if(!flag("no-glow"))for(int i=5;i>0;--i)art->drawDot({0,0},radius+i*.8f,rgba(a.r,a.g,a.b,.025f));
        art->drawDot({0,0},radius,rgba(a.r*.47f,a.g*.48f,a.b*.64f));
        for(int i=0;i<18;++i){float t=i/18.f;art->drawDot({-t*radius*.29f,t*radius*.30f},radius*(1-t)*.96f,rgba(a.r*.6f+.38f*t,a.g*.58f+.35f*t,a.b*.83f+.16f*t));}
        art->drawSegment({-5,-5},{-2,5},1.05f,rgba(1,1,1,.88f));art->drawSegment({2,-5},{5,5},1.05f,rgba(1,1,1,.88f));art->drawSegment({-3,0},{3,0},1.05f,rgba(1,1,1,.88f));
        return true;
    }
public:
    static HyperOrb* create(std::string const& ctx){auto p=new HyperOrb;if(p->init(ctx)){p->autorelease();return p;}delete p;return nullptr;}
    void onEnter()override{CCLayer::onEnter();restore();}
    void onExit()override{if(active&&moved)savePosition();active=nullptr;CCLayer::onExit();}
    void registerWithTouchDispatcher()override{CCDirector::sharedDirector()->getTouchDispatcher()->addTargetedDelegate(this,-1000,true);}
    bool ccTouchBegan(CCTouch* t,CCEvent*)override{
        auto scene=CCDirector::sharedDirector()->getRunningScene();if(active||(scene&&scene->getChildByID(PANEL_ID))||!isVisible())return false;
        auto p=t->getLocation();if(std::hypot(p.x-center.x,p.y-center.y)>radius+5)return false;
        active=t;start=p;original=center;moved=false;return true;
    }
    void ccTouchMoved(CCTouch* t,CCEvent*)override{
        if(active!=t)return;auto p=t->getLocation();float dx=p.x-start.x,dy=p.y-start.y;
        if(std::hypot(dx,dy)>4)moved=true;
        if(moved&&!flag("orb-lock"))place({original.x+dx,original.y+dy});
    }
    void ccTouchEnded(CCTouch* t,CCEvent*)override{
        if(active!=t)return;ccTouchMoved(t,nullptr);active=nullptr;
        if(moved&&!flag("orb-lock")){
            auto s=CCDirector::sharedDirector()->getWinSize();
            auto q=hypermenu::finishOrb({center.x,center.y},s.width,s.height,radius+3,flag("orb-snap"));
            place(CCPoint(q.x,q.y));savePosition();
        }else if(!moved)openHyper();
    }
    void ccTouchCancelled(CCTouch* t,CCEvent*)override{if(active==t){if(moved&&!flag("orb-lock"))savePosition();active=nullptr;}}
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
    void resetLevel(){PlayLayer::resetLevel();int n=retries();if(n<std::numeric_limits<int>::max())mod()->setSavedValue("observed-retries",n+1);if(!flag("studio-hud")||hypermenu::studio::parse(mod()->getSavedValue<std::string>("studio-active-source","")).onReset||!getChildByID(HUD_ID))refreshHUD(this);}
};
$execute {log::info("Hyper Menu v1.00 interface development build loaded");}
