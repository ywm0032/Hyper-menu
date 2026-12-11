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
#include <Geode/cocos/platform/CCGL.h>
#include <Geode/cocos/extensions/GUI/CCControlExtension/CCScale9Sprite.h>
#include <Geode/binding/GJAccountManager.hpp>
#include <Geode/binding/GameManager.hpp>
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
const auto panel=rgba(.055f,.052f,.076f,.97f);
const auto tile=rgba(.065f,.065f,.085f,.88f);
const auto line=rgba(.30f,.29f,.35f,.25f);
const auto violet=rgba(.42f,.30f,.68f);
const ccColor3B white={239,236,249},muted={167,168,188},purple={199,176,255};
void rect(CCDrawNode* d,float x,float y,float w,float h,float radius,ccColor4F fill,ccColor4F border=rgba(0,0,0,0)){
    if(w<=0||h<=0)return;
    radius=std::clamp(radius,0.f,std::min(w,h)*.5f);
    std::array<CCPoint,52> p{};
    const std::array<CCPoint,4> centers{{{x+w-radius,y+radius},{x+w-radius,y+h-radius},{x+radius,y+h-radius},{x+radius,y+radius}}};
    for(int c=0;c<4;++c)for(int i=0;i<13;++i){
        float a=(-90.f+c*90.f+i*7.5f)*.01745329252f;
        p[c*13+i]=CCPoint(centers[c].x+radius*std::cos(a),centers[c].y+radius*std::sin(a));
    }
    d->drawPolygon(p.data(),static_cast<unsigned>(p.size()),fill,border.a>0?.23f:0.f,border);
}
ccColor4F accent(){
    static const std::array<ccColor4F,4> colors={rgba(.57f,.10f,.91f),rgba(.25f,.60f,.88f),rgba(.22f,.67f,.54f),rgba(.83f,.34f,.57f)};
    return colors[std::clamp(mod()->getSavedValue<int>("accent-index",0),0,3)];
}
ccColor3B tint(ccColor4F a){return {static_cast<GLubyte>(a.r*255),static_cast<GLubyte>(a.g*255),static_cast<GLubyte>(a.b*255)};}
CCSprite* asset(CCNode* parent,char const* name,float x,float y,float w,float h,ccColor3B c=white,GLubyte opacity=255,int z=1){
    auto sprite=CCSprite::create(name);if(!sprite)return nullptr;
    auto size=sprite->getContentSize();if(size.width<=0||size.height<=0)return nullptr;
    sprite->setPosition({x,y});sprite->setScaleX(w/size.width);sprite->setScaleY(h/size.height);
    sprite->setColor(c);sprite->setOpacity(opacity);parent->addChild(sprite,z);return sprite;
}
// Preserve the end caps at every aspect ratio. A uniform outer scale normalizes
// the texture's point density; only the flat centre and straight edges stretch.
CCNode* roundedAsset(CCNode* parent,char const* name,float x,float y,float w,float h,float radius,ccColor3B c=white,int z=1){
    auto sample=CCSprite::create(name);
    if(!sample||w<=0||h<=0)return nullptr;
    auto sz=sample->getContentSize();
    if(sz.width<=0||sz.height<=0)return nullptr;
    float cap=std::min(sz.width,sz.height)*.35f;
    float target=std::min({radius,w*.47f,h*.47f});
    float scale=target/cap;
    auto node=cocos2d::extension::CCScale9Sprite::create(name,CCRect(0,0,sz.width,sz.height),CCRect(cap,cap,sz.width-2*cap,sz.height-2*cap));
    if(!node)return nullptr;
    node->setContentSize(CCSize(w/scale,h/scale));
    node->setAnchorPoint(CCPoint(.5f,.5f));node->setPosition(CCPoint(x,y));
    node->setScale(scale);node->setColor(c);node->setCascadeOpacityEnabled(true);
    parent->addChild(node,z);return node;
}
void emission(CCNode* parent,char const* name,float x,float y,float w,float h,ccColor3B c,GLubyte opacity,int z=1){
    if(auto p=asset(parent,name,x,y,w,h,c,opacity,z)){
        auto source=p->getTexture()->hasPremultipliedAlpha()?GL_ONE:GL_SRC_ALPHA;
        p->setBlendFunc({static_cast<GLenum>(source),GL_ONE});
    }
}
// Rectangular scissor clipping uses the actual GL viewport instead of stencil
// buffers, which were unreliable on some Android devices. Restore all state.
class RailViewport final:public CCNodeRGBA {
    CCRect bounds;
public:
    static RailViewport* create(CCRect const& b){
        auto p=new RailViewport;
        if(p->init()){p->bounds=b;p->setCascadeOpacityEnabled(true);p->autorelease();return p;}
        delete p;return nullptr;
    }
    void visit()override{
        if(!isVisible())return;
        auto view=CCDirector::sharedDirector()->getOpenGLView();
        if(!view){CCNode::visit();return;}
        const auto a=convertToWorldSpace(bounds.origin);
        const auto b=convertToWorldSpace(CCPoint(bounds.origin.x+bounds.size.width,bounds.origin.y+bounds.size.height));
        GLboolean enabled=glIsEnabled(GL_SCISSOR_TEST);
        GLint saved[4];glGetIntegerv(GL_SCISSOR_BOX,saved);
        glEnable(GL_SCISSOR_TEST);
        view->setScissorInPoints(std::min(a.x,b.x),std::min(a.y,b.y),std::abs(b.x-a.x),std::abs(b.y-a.y));
        if(enabled){
            GLint next[4];glGetIntegerv(GL_SCISSOR_BOX,next);
            GLint left=std::max(saved[0],next[0]),bottom=std::max(saved[1],next[1]);
            GLint right=std::min(saved[0]+saved[2],next[0]+next[2]),top=std::min(saved[1]+saved[3],next[1]+next[3]);
            glScissor(left,bottom,std::max(0,right-left),std::max(0,top-bottom));
        }
        CCNode::visit();
        glScissor(saved[0],saved[1],saved[2],saved[3]);
        if(!enabled)glDisable(GL_SCISSOR_TEST);
    }
};
void glow(CCNode* parent,float x,float y,float w,float h,float strength,bool outer=false){
    if(flag("no-glow"))return;
    const char* name=outer?(w>450?"hm-glow-wide.png"_spr:"hm-glow-panel.png"_spr):"hm-glow-card.png"_spr;
    // Gaussian alpha textures are cached by Cocos; no runtime blur or outline loops.
    float opacity=std::clamp(strength,0.f,1.f)*255.f;
    emission(parent,name,x+w/2,y+h/2,w+36,h+36,tint(accent()),static_cast<GLubyte>(opacity),outer?-3:0);
}
void star(CCNode* parent,float x,float y,float r,bool on){
    asset(parent,on?"hm-star-fill.png"_spr:"hm-star.png"_spr,x,y,r*2.5f,r*2.5f,on?ccColor3B{255,204,112}:muted);
}
void brand(CCNode* parent,float x,float y,float k){
    asset(parent,"hm-brand.png"_spr,x,y,24*k,24*k,{255,255,255});
}
std::string gdUsername(){
    auto account=GJAccountManager::sharedState();
    if(account&&account->m_accountID>0&&!account->m_username.empty())return account->m_username;
    auto game=GameManager::sharedState();
    if(game&&!game->m_playerName.empty())return game->m_playerName;
    return "Guest";
}
bool gdSignedIn(){auto a=GJAccountManager::sharedState();return a&&a->m_accountID>0&&!a->m_username.empty();}
int totalAttempts(){auto stats=GameStatsManager::sharedState();return stats?std::max(0,stats->getStat("2")):0;}
// Scoped to menu rendering; gameplay HUD labels never receive entry animations.
bool animateMenuText=false;
template<class T>void revealText(T* label){
    if(!animateMenuText)return;
    label->setOpacity(0);
    label->runAction(CCSequence::create(CCDelayTime::create(.035f),CCFadeIn::create(.24f),nullptr));
}
CCNode* text(CCNode* parent,std::string const& value,float x,float y,float size,ccColor3B color=white,bool left=true,float maxWidth=0,bool strong=false){
    const bool ascii=std::all_of(value.begin(),value.end(),[](unsigned char c){return c>=32&&c<=126;});
    if(ascii){
        auto label=CCLabelBMFont::create(value.c_str(),strong?"hm-ui-bold.fnt"_spr:"hm-ui-regular.fnt"_spr);
        if(label){
            // BMFont metrics are expressed in device-dependent Cocos points.
            // Normalize against the actual line height rather than atlas pixels.
            float scale=hypermenu::fontScale(size,label->getContentSize().height);
            if(maxWidth>0&&label->getContentSize().width*scale>maxWidth)scale=maxWidth/label->getContentSize().width;
            label->setScale(scale);label->setAnchorPoint({left?0.f:.5f,.5f});
            label->setPosition({x,y});label->setColor(color);parent->addChild(label,2);revealText(label);return label;
        }
    }
    // Keep international account names readable via the system font.
    auto label=CCLabelTTF::create(value.c_str(),FONT,size);
    if(!label)return nullptr;
    label->setAnchorPoint({left?0.f:.5f,.5f});label->setPosition({x,y});label->setColor(color);
    if(maxWidth>0&&label->getContentSize().width>maxWidth)label->setScale(maxWidth/label->getContentSize().width);
    parent->addChild(label,2);revealText(label);return label;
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
    CCNodeRGBA* canvas=nullptr;
    CCDrawNode* draw=nullptr;
    float width=400,height=245,fullWidth=440;
    bool closing=false;
    std::array<CCNodeRGBA*,8> railBackgrounds{},railCards{};
    int pendingCheat=-1;
    bool railTransition=false, railGesture=false, railDragging=false, revealPage=true;
    CCNode* railTrack=nullptr;
    float railTravel=0;
    std::size_t railHits=0;
    std::array<CCSprite*,4> railDots{};
    hypermenu::CarouselGeometry railGeometry{};
    std::chrono::steady_clock::time_point railReady{};
    int page=0,cheat=0,extension=0,detail=-1,studio=0;
    bool expanded=true,favourites=false;
    CCNodeRGBA* screenFrame=nullptr;
    bool pickingAvatar=false;std::string profileNotice;int catalogueFilter=0;
    int scriptSlot=0,filesPage=0,deleteSlot=-1;bool onlyStars=false;std::string fileSearch,studioNotice;
    std::vector<CCRect> editorInputs;TextInput* codeInput=nullptr;TextInput* searchInput=nullptr;TextInput* nameInput=nullptr;
    CCPoint start{};
    CCTouch* active=nullptr;
    std::chrono::steady_clock::time_point pressed;
    int hit(CCPoint p)const{for(auto it=actions.rbegin();it!=actions.rend();++it)if(it->bounds.containsPoint(p))return it->id;return -1;}
    void box(float x,float y,float w,float h,ccColor4F color=tile,float radius=9){rect(draw,x,y,w,h,radius,color,line);}
    char const* buttonTexture(float w,float h,bool selected){
        float ratio=w/std::max(1.f,h);
        if(ratio<1.65f)return selected?"hm-square-active.png"_spr:"hm-square.png"_spr;
        if(ratio<2.65f)return selected?"hm-medium-active.png"_spr:"hm-medium.png"_spr;
        return selected?"hm-button-active.png"_spr:"hm-button.png"_spr;
    }
    void dot(float x,float y,float diameter,ccColor3B color,int z=3){
        asset(canvas,"hm-dot.png"_spr,x,y,diameter,diameter,color,255,z);
    }
    void button(std::string const& label,float x,float y,float w,float h,int id,bool selected=false){
        auto a=accent();
        if(!roundedAsset(canvas,buttonTexture(w,h,selected),x+w/2,y+h/2,w,h,7,selected?tint(a):ccColor3B{255,255,255},1))
            box(x,y,w,h,selected?rgba(a.r*.65f,a.g*.65f,a.b*.65f,.95f):tile,5);
        text(canvas,label,x+w/2,y+h/2,std::min(11.5f,h*.55f),white,false,w-7,true);actions.push_back({CCRect(x,y,w,h),id});
    }
    void label(std::string const& value,float x,float y,float s=11,ccColor3B c=white,float max=0){text(canvas,value,x,y,s,c,true,max,s>=13);}
    void heading(std::string const& value,float x,float y,float s=13,ccColor3B c=white,float max=0){text(canvas,value,x,y,s,c,true,max,true);}
    void icon(int index,float x,float y,float size=17,bool selected=false){
        static const std::array<char const*,10> files={"hm-home.png"_spr,"hm-bolt.png"_spr,"hm-bag.png"_spr,"hm-type.png"_spr,"hm-code.png"_spr,"hm-calendar.png"_spr,"hm-settings.png"_spr,"hm-gauge.png"_spr,"hm-layers.png"_spr,"hm-speed.png"_spr};
        if(index<0||index>=static_cast<int>(files.size()))return;
        asset(canvas,files[index],x,y,size,size,selected?white:ccColor3B{201,201,218},255,3);
    }
    void iconButton(char const* name,float x,float y,float w,float h,int id,bool selected=false,ccColor3B color=white){
        if(!roundedAsset(canvas,buttonTexture(w,h,selected),x+w/2,y+h/2,w,h,8,selected?tint(accent()):ccColor3B{255,255,255},1))box(x,y,w,h,selected?violet:tile,5);
        asset(canvas,name,x+w/2,y+h/2,std::min(w,h)*.68f,std::min(w,h)*.68f,color,255,3);
        actions.push_back({CCRect(x,y,w,h),id});
    }
    void nav(float top){
        brand(canvas,29,top-17,1.05f);
        draw->drawSegment({44,top-26},{44,top-7},.23f,line);
        heading("Hyper Menu",50,top-12,14,white,120);
        label("v1.0",50,top-25,8.5f,muted);
        const float nx=fullWidth-24, railTop=top-38, rh=146;
        roundedAsset(canvas,"hm-float-nav.png"_spr,nx,railTop-rh/2,28,rh,11,white,0);
        for(int i=0;i<7;++i){
            float cy=railTop-13-i*20;
            bool selected=page==i;
            if(selected)roundedAsset(canvas,"hm-square-active.png"_spr,nx,cy,22,22,8,tint(accent()),1);
            icon(i,nx,cy,14,selected);
            actions.push_back({CCRect(nx-13,cy-10,26,20),100+i});
        }
        iconButton("hm-expand.png"_spr,fullWidth-63,top-25,21,21,190);
        iconButton("hm-close.png"_spr,fullWidth-34,top-25,21,21,191,false,white);
    }
    void welcomeName(float x,float y,float maxWidth){
        const std::string name=gdUsername(),prefix="Welcome back, ";
        bool ascii=std::all_of(name.begin(),name.end(),[](unsigned char c){return c>=32&&c<=126;});
        if(!ascii){heading(prefix+name,x,y,13.5f,purple,maxWidth);return;}
        auto first=CCLabelBMFont::create(prefix.c_str(),"hm-ui-bold.fnt"_spr);
        auto user=CCLabelBMFont::create(name.c_str(),"hm-ui-bold.fnt"_spr);
        if(!first||!user){heading(prefix+name,x,y,13.5f,white,maxWidth);return;}
        float total=first->getContentSize().width+user->getContentSize().width;
        float scale=std::min(hypermenu::fontScale(13.5f,first->getContentSize().height),maxWidth/std::max(1.f,total));
        first->setAnchorPoint({0,.5f});user->setAnchorPoint({0,.5f});
        first->setPosition({x,y});user->setPosition({x+first->getContentSize().width*scale,y});
        first->setScale(scale);user->setScale(scale);
        first->setColor(white);user->setColor({200,148,255});
        for(std::size_t i=0;i<name.size();++i)if(auto glyph=user->getChildByTag(static_cast<int>(i))){
            float t=static_cast<float>(i)/std::max(1.f,static_cast<float>(name.size()-1));
            static_cast<CCSprite*>(glyph)->setColor({static_cast<GLubyte>(147+78*t),static_cast<GLubyte>(69+111*t),255});
        }
        canvas->addChild(first,2);canvas->addChild(user,2);revealText(first);revealText(user);
    }
    std::string featureKey(int i){return std::string(hypermenu::nativeFeatures[i].id);}
    bool favourite(int i){return flag("fav-"+featureKey(i));}
    void switcher(float x,float y,int id,bool on){
        asset(canvas,on?"hm-switch-on.png"_spr:"hm-switch-off.png"_spr,x+11.5f,y+6,23,12,on?tint(accent()):ccColor3B{255,255,255});
        // Separate neutral knob stays white when the track is recoloured.
        asset(canvas,"hm-knob.png"_spr,x+(on?16.8f:6.2f),y+6,9,9);
        actions.push_back({CCRect(x-3,y-4,29,20),id});
    }
    void surface(char const* resource,float x,float y,float w,float h,ccColor3B c={255,255,255}){
        if(!roundedAsset(canvas,resource,x+w/2,y+h/2,w,h,10,c,0))rect(draw,x,y,w,h,10,tile,line);
    }
    void updateRailColours(){
        if(!railTrack||railTravel<=0)return;
        auto a=accent();
        for(int j=0;j<8;++j)if(auto bg=railBackgrounds[j]){
            float t=std::clamp(1.f-std::abs((j-3)+railTrack->getPositionX()/railTravel),0.f,1.f);
            auto channel=[t](float n,float active){return static_cast<GLubyte>(std::clamp(n+(active-n)*t,0.f,255.f));};
            bg->setColor({channel(25,a.r*149.f),channel(24,a.g*160.f),channel(31,a.b*150.f)});
        }
    }
    void updateRailSelection(){
        updateRailColours();
        if(railHits+2<actions.size()){
            actions[railHits].id=200+cheat;
            actions[railHits+1].id=400+cheat;
            actions[railHits+2].id=300+cheat;
        }
        for(int i=0;i<4;++i)if(auto d=railDots[i]){
            float size=i==cheat?4.8f:3.6f;
            auto sz=d->getContentSize();d->setScaleX(size/sz.width);d->setScaleY(size/sz.height);
            d->setColor(i==cheat?tint(accent()):ccColor3B{100,94,119});
        }
    }
    void refreshRail(){
        if(!railTrack)return;
        railTrack->removeAllChildrenWithCleanup(true);railBackgrounds={};railCards={};
        railTrack->setPosition(CCPoint(0,0));
        // Eight cards, exactly two loops of the four utilities. Reuse every
        // node during scrolling; no texture loading or text rebuild on snap.
        for(int j=0;j<8;++j){
            auto card=buildRailCard(hypermenu::wrapRail(cheat+j-3,4),railGeometry,j);
            railCards[j]=card;
            card->setPositionX((j-3)*railTravel);
        }
        updateRailSelection();
    }
    void rebaseRail(int target){
        if(!railTrack)return;
        int delta=hypermenu::signedRailDelta(cheat,target,4);
        // For an animated half-turn use the actual direction travelled.
        if(railTransition&&railTravel>0)delta=static_cast<int>(std::round(-railTrack->getPositionX()/railTravel));
        auto oldCards=railCards,oldBg=railBackgrounds;
        for(int j=0;j<8;++j){
            int old=hypermenu::wrapRail(j+delta,8);
            railCards[j]=oldCards[old];railBackgrounds[j]=oldBg[old];
            if(railCards[j])railCards[j]->setPositionX((j-3)*railTravel);
        }
        cheat=target;railTrack->setPositionX(0);
        updateRailSelection();
    }
    void finishRail(){
        if(pendingCheat<0)return;
        rebaseRail(pendingCheat);pendingCheat=-1;railTransition=false;
    }
    void shiftRail(float dx){if(railTrack)railTrack->setPositionX(dx);}
    void goRailTo(int target,int direction){
        target=hypermenu::wrapRail(target,4);
        if(railTransition||target==cheat)return;
        if(flag("motion")||!railTrack){if(railTrack)rebaseRail(target);else cheat=target;return;}
        pendingCheat=target;railTransition=true;
        int steps=direction>0?hypermenu::wrapRail(target-cheat,4):hypermenu::wrapRail(cheat-target,4);
        float dest=-direction*railTravel*steps;
        float duration=hypermenu::settleDuration(dest-railTrack->getPositionX(),railTravel);
        railTrack->stopAllActions();
        railTrack->runAction(CCSequence::create(
            CCEaseSineOut::create(CCMoveTo::create(duration,CCPoint(dest,0))),
            CCCallFunc::create(this,callfunc_selector(HyperPanel::finishRail)),nullptr));
    }
    void goRail(int direction){goRailTo(cheat+direction,direction);}
    void settleRail(){
        if(!railTrack||railTransition)return;
        railTrack->stopAllActions();
        if(flag("motion"))shiftRail(0);
        else{
            railTrack->runAction(CCEaseSineOut::create(CCMoveTo::create(.18f,CCPoint(0,0))));
            railReady=std::chrono::steady_clock::now()+std::chrono::milliseconds(190);
        }
    }
    void featureCard(int i,float x,float y,float w,float h,bool preview=false,bool selected=false){
        auto a=accent();if(selected)glow(canvas,x,y,w,h,.58f);
        rect(draw,x,y,w,h,7,selected?rgba(.23f,.15f,.33f,.97f):tile,selected?a:line);
        actions.push_back({CCRect(x,y,w,h),200+i});
        if(w<32)return;
        float left=x+7;rect(draw,left,y+h-20,15,15,4,selected?rgba(a.r*.8f,a.g*.8f,a.b*.8f):rgba(.26f,.35f,.48f));
        icon(i==0?3:i==1?8:i==2?7:6,left+7.5f,y+h-12.5f,13,true);
        star(canvas,x+w-10,y+h-10,5,favourite(i));actions.push_back({CCRect(x+w-21,y+h-20,21,20),400+i});
        label(std::string(hypermenu::nativeFeatures[i].name),left,y+h-29,selected?12:10,white,w-14);
        bool enabled=flag(featureKey(i));
        draw->drawDot({left+2,y+9},1.65f,enabled?rgba(.36f,.82f,.60f):rgba(.49f,.51f,.60f));
        label(enabled?"On":"Off",left+6,y+9,8,enabled?ccColor3B{133,218,176}:muted,std::max(0.f,w-41));
        if(h>=67){static const std::array<std::string,4> sub={"Show retry count","Smaller label layout","Diagnostic frame rate","Simplify animations"};label(sub[i],left,y+h-43,9,muted,w-14);}
        if(!preview)switcher(x+w-30,y+4,300+i,flag(featureKey(i)));
    }
    static std::string extName(int i){static const std::array<std::string,3> names={"Violet Accent","Compact HUD","Label Presets"};return names[i];}
    static std::string extDesc(int i){static const std::array<std::string,3> names={"Theme extension","HUD layout","Formatting preset"};return names[i];}
    bool extInstalled(int i){return flag("ext-installed-"+std::to_string(i));}
    void extensionCard(int i,float x,float y,float w,float h,bool selected){
        auto a=accent();if(selected)glow(canvas,x,y,w,h,.52f);
        rect(draw,x,y,w,h,7,selected?rgba(.22f,.14f,.33f,.97f):tile,selected?a:line);
        actions.push_back({CCRect(x,y,w,h),500+i});
        if(w<32)return;
        rect(draw,x+7,y+h-20,15,15,4,rgba(.30f,.24f,.47f));icon(i==0?6:i==1?2:4,x+14.5f,y+h-12.5f);
        star(canvas,x+w-10,y+h-10,5,flag("ext-fav-"+std::to_string(i)));actions.push_back({CCRect(x+w-21,y+h-20,21,20),800+i});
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
    CCNodeRGBA* buildRailCard(int i,hypermenu::CarouselGeometry const& rail,int slot){
        static const std::array<char const*,4> icons={"hm-type.png"_spr,"hm-layers.png"_spr,"hm-gauge.png"_spr,"hm-settings.png"_spr};
        static const std::array<std::string,4> descriptions={"Show local retry count","Smaller HUD labels","Show diagnostic FPS","Simplify menu animation"};
        auto card=CCNodeRGBA::create();card->setCascadeOpacityEnabled(true);railTrack->addChild(card);
        
        const float bx=rail.centerX,cy=rail.cardY,cw=rail.cardWidth,ch=rail.cardHeight;
        
        if(auto bg=roundedAsset(card,"hm-feature.png"_spr,bx+cw/2,cy+ch/2,cw,ch,10,{28,27,35},0)){
            railBackgrounds[slot]=static_cast<CCNodeRGBA*>(bg);
        }else{
            auto d=CCDrawNode::create();card->addChild(d,0);rect(d,bx,cy,cw,ch,10,rgba(.14f,.12f,.19f,.95f),line);
        }
        roundedAsset(card,"hm-icon-tile.png"_spr,bx+20,cy+ch-17,23,23,7,tint(accent()),1);
        asset(card,icons[i],bx+20,cy+ch-17,18,18,white,255,3);
        text(card,std::string(hypermenu::nativeFeatures[i].name),bx+37,cy+ch-12,12.5f,white,true,cw-54,true);
        text(card,descriptions[i],bx+37,cy+ch-23,8.3f,{226,215,244},true,cw-44);
        asset(card,favourite(i)?"hm-star-fill.png"_spr:"hm-star.png"_spr,bx+cw-11,cy+ch-11,12,12,favourite(i)?ccColor3B{255,204,112}:ccColor3B{226,210,248},255,3);
        const bool enabled=flag(featureKey(i));
        text(card,enabled?"Enabled":"Disabled",bx+10,cy+8.5f,8,enabled?ccColor3B{135,213,173}:ccColor3B{208,192,234});
        asset(card,enabled?"hm-switch-on.png"_spr:"hm-switch-off.png"_spr,bx+cw-20,cy+10,23,11,enabled?tint(accent()):white,255,2);
        asset(card,"hm-knob.png"_spr,bx+cw-20+(enabled?5.5f:-5.5f),cy+10,8.5f,8.5f,white,255,3);

        return card;
    }
    void home(float top){
        const auto layout=hypermenu::homeLayout(width,height);
        const float left=layout.left, lw=layout.leftWidth, x=layout.right, w=layout.rightWidth, y=top-36;
        const float bottom=layout.bottom;
        // Profile: local username, user-supplied avatar, and exact packaged mod logo fallback.
        surface("hm-profile.png"_spr,left,y-40,lw,40);
        roundedAsset(canvas,"hm-avatar-frame.png"_spr,left+20,y-20,29,29,8,white,1);
        auto path=mod()->getSavedValue<std::string>("avatar-path","");
        auto avatar=path.empty()?nullptr:CCSprite::create(path.c_str());
        if(avatar){auto sz=avatar->getContentSize();avatar->setScale(26.f/std::max(1.f,std::max(sz.width,sz.height)));avatar->setPosition({left+20,y-20});canvas->addChild(avatar,2);}
        else brand(canvas,left+20,y-20,1.f);
        actions.push_back({CCRect(left+5,y-35,30,30),620});
        iconButton("hm-edit.png"_spr,left+26,y-35,11,10,620);
        if(gdSignedIn())dot(left+33,y-7,4.2f,{100,214,151});
        heading(gdUsername(),left+39,y-15,12,white,lw-45);
        label(gdSignedIn()?"GD Account":"Local GD profile",left+39,y-28,9,muted,lw-45);
        if(!profileNotice.empty())label(profileNotice,left+5,y-37,7,muted,lw-10);

        // The complete compact release summary replaces the old shortcut list and Free/Local row.
        const float logTop=y-103;
        surface("hm-log.png"_spr,left,bottom,lw,logTop-bottom);
        surface("hm-profile.png"_spr,left,y-95,lw,49);
        static const std::array<std::string,4> navNames={"Dashboard","Studio","Catalogue","Settings"};
        static const std::array<int,4> navPages={0,4,2,6};
        for(int j=0;j<4;++j){
            const float rowY=y-53-j*11;
            if(j==0)roundedAsset(canvas,"hm-button-active.png"_spr,left+lw/2,rowY-2,lw-10,11,5,tint(accent()),1);
            icon(navPages[j],left+10,rowY-2,8,true);
            text(canvas,navNames[j],left+20,rowY-2,9,white,true,lw-42,j==0);
            if(j==2)text(canvas,"v1.50",left+lw-17,rowY-2,7,purple,false,28,true);
            actions.push_back({CCRect(left+3,rowY-7,lw-6,10),100+navPages[j]});
        }

        roundedAsset(canvas,"hm-icon-tile.png"_spr,left+16,logTop-15,18,18,6,tint(accent()),1);
        asset(canvas,"hm-document.png"_spr,left+16,logTop-15,13,13,white,255,3);
        heading("Changelog",left+29,logTop-11,11.5f,white,lw-60);
        label("Development release",left+29,logTop-23,8.5f,muted,lw-36);
        roundedAsset(canvas,"hm-badge.png"_spr,left+lw-16,logTop-13,24,11,5,tint(accent()),1);
        text(canvas,"v1.0",left+lw-16,logTop-13,8,white,false,22,true);
        const float tx=left+9, topY=logTop-34;
        auto summary=[&](std::string const& value,float yy,ccColor3B c){
            dot(tx+3,yy,3.5f,c);
            label(value,tx+8,yy,8.2f,white,lw-21);
        };
        draw->drawSegment({left+7,logTop-29},{left+lw-7,logTop-29},.25f,line);
        summary("Added: Studio, HUDs, favourites",topY,purple);
        summary("Changed: UI and smooth swipes",topY-10,{78,179,245});
        summary("Fixed: orb and build issues",topY-20,{115,220,153});
        label("Catalogue coming in v1.50",tx,topY-30,7.9f,muted,lw-18);
        roundedAsset(canvas,"hm-button.png"_spr,left+lw/2,bottom+7,lw-14,11,5,white,1);
        label("Tap to view full changelog",tx+3,bottom+7,7.5f,muted,lw-25);
        asset(canvas,"hm-right.png"_spr,left+lw-12,bottom+7,8,8,muted,255,3);
        actions.push_back({CCRect(left,bottom,lw,logTop-bottom),105});

        // Welcome panel is separated from the rail and sidebar by actual gutters.
        const float welcomeH=32;
        surface("hm-welcome.png"_spr,x,y-welcomeH,w,welcomeH);
        welcomeName(x+10,y-10,w-52);
        label("Manage utilities and build your own interface.",x+10,y-23,8.8f,muted,w-52);
        brand(canvas,x+w-21,y-16,1.05f);
        // One continuously translated track. Full cards are clipped by the
        // viewport, including their glow, with no individual card fades or swaps.
        const float railBottom=layout.railBottom,railTop=layout.railTop;
        surface("hm-rail.png"_spr,x,railBottom,w,railTop-railBottom);
        asset(canvas,"hm-flame.png"_spr,x+15,railTop-10,14,14,tint(accent()),255,3);
        heading("Popular Cheats",x+26,railTop-10,12.5f,white,w*.44f-26);
        if(w>228)label("Recommended",x+w*.47f,railTop-10,8.5f,muted,w*.53f-48);
        iconButton("hm-left.png"_spr,x+w-45,railTop-19,18,16,170);
        iconButton("hm-right.png"_spr,x+w-23,railTop-19,18,16,171);
        railGeometry=hypermenu::carouselGeometry(x,w,railBottom);
        const auto& rail=railGeometry;
        railTravel=hypermenu::railStep(rail.cardWidth);
        auto viewport=RailViewport::create(CCRect(x+4,railBottom+10,w-8,railTop-railBottom-29));
        canvas->addChild(viewport,1);
        auto track=CCNodeRGBA::create();track->setCascadeOpacityEnabled(true);railTrack=track;viewport->addChild(railTrack);
        float bx=rail.centerX,cy=rail.cardY,cw=rail.cardWidth,ch=rail.cardHeight;
        actions.push_back({CCRect(x+5,cy,bx-x-5,ch),170});
        actions.push_back({CCRect(bx+cw,cy,x+w-5-bx-cw,ch),171});
        railHits=actions.size();
        actions.push_back({CCRect(bx,cy,cw,ch),200+cheat});
        actions.push_back({CCRect(bx+cw-24,cy+ch-23,23,23),400+cheat});
        actions.push_back({CCRect(bx+cw-37,cy+1,33,20),300+cheat});
        for(int i=0;i<4;++i){
            float dx=x+w/2-15+i*10;
            railDots[i]=asset(canvas,"hm-dot.png"_spr,dx,railBottom+5,3.6f,3.6f,white,255,3);
            actions.push_back({CCRect(dx-4,railBottom,8,10),870+i});
        }
        refreshRail();

        // Studio uses a matte surface and a single accent, no glass streaks or background art.
        const float studioTop=railBottom-8;
        surface("hm-studio.png"_spr,x,bottom,w,studioTop-bottom);
        roundedAsset(canvas,"hm-icon-tile.png"_spr,x+21,studioTop-15,23,23,8,tint(accent()),1);
        icon(4,x+21,studioTop-15,17,true);
        heading("Hyper Studio",x+38,studioTop-10,13.5f,white,w-65);
        label("Build your own interface, HUDs and more.",x+38,studioTop-22,8.8f,muted,w-62);
        actions.push_back({CCRect(x+7,studioTop-29,w-14,27),104});
        asset(canvas,"hm-right.png"_spr,x+w-12,studioTop-12,11,11,muted);
        const float bw=(w-28)/3;
        for(int i=0;i<3;++i){
            static const std::array<std::string,3> titles={"Design","Logic","Code"};
            float xx=x+7+i*(bw+7);bool selected=i==2;
            roundedAsset(canvas,buttonTexture(bw,22,selected),xx+bw/2,bottom+13,bw,19,8,selected?tint(accent()):white,1);
            static const std::array<char const*,3> modeIcons={"hm-design.png"_spr,"hm-logic.png"_spr,"hm-code.png"_spr};
            asset(canvas,modeIcons[i],xx+bw*.23f,bottom+13,12,12,white,255,3);
            text(canvas,titles[i],xx+bw*.37f,bottom+13,10,white,true,bw*.57f,true);
            actions.push_back({CCRect(xx,bottom+3.5f,bw,19),850+i});
        }
    }
    void tools(float top){
        label(favourites?"Favourite Cheats":"Cheats and utilities",14,top-42,17);
        label("Built-in tools  /  Local settings",14,top-58,9,muted);
        iconButton("hm-star.png"_spr,width-37,top-52,23,22,180,favourites,favourites?ccColor3B{255,204,112}:white);
        int j=0;for(int i=0;i<4;++i)if(!favourites||favourite(i)){
            float x=14+(j%2)*(width-24)/2,y=top-135-(j/2)*72;
            featureCard(i,x,y,(width-36)/2,67);++j;
        }
        if(j==0)label("Star a cheat to save it here.",14,top-80,12,muted);
        label("Tap a card for settings  /  Hold a toggle for details",14,16,9,muted,width-28);
    }
    void catalogue(float top){
        label("Hyper Catalogue",14,top-40,17);
        float cx=width/2;
        box(cx-19,top-96,38,32,rgba(.23f,.16f,.35f),9);
        icon(2,cx,top-80);
        text(canvas,"Coming in v1.50",cx,top-122,21,purple,false);
        text(canvas,"Community cheats and extensions will arrive in v1.50.",cx,top-146,11,muted,false,width-36);
        text(canvas,"Local creation is available in Hyper Studio.",cx,top-162,10,muted,false,width-36);
        button("Open Hyper Studio",cx-67,28,134,23,104);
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
            iconButton("hm-save.png"_spr,x+6,y+3,28,16,730);
            iconButton("hm-check.png"_spr,x+39,y+3,28,16,731,false,{166,224,196});
            iconButton("hm-play.png"_spr,x+72,y+3,28,16,732,true);
            iconButton("hm-download.png"_spr,x+105,y+3,28,16,733);
            iconButton("hm-reset.png"_spr,x+138,y+3,28,16,734);
            label("Local file",x+174,y+11,8,muted,w-180);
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
        iconButton("hm-search.png"_spr,sideX+sideW-19,y+h-34,14,17,737);
        iconButton("hm-plus.png"_spr,sideX+5,y+h-54,24,16,738);
        iconButton("hm-star.png"_spr,sideX+32,y+h-54,33,16,739,onlyStars,{255,204,112});
        iconButton("hm-trash.png"_spr,sideX+68,y+h-54,sideW-73,16,740,deleteSlot==scriptSlot,{239,145,156});
        std::vector<int> shown;for(int i=0;i<hypermenu::studio::slots;++i)if(hasFile(i)&&(!onlyStars||flag(hypermenu::studio::fileKey(i,"star")))&&hypermenu::studio::lower(scriptName(i)).find(hypermenu::studio::lower(fileSearch))!=std::string::npos)shown.push_back(i);
        int pages=std::max(1,(static_cast<int>(shown.size())+2)/3);filesPage=std::clamp(filesPage,0,pages-1);
        for(int j=0;j<3&&filesPage*3+j<static_cast<int>(shown.size());++j){int i=shown[filesPage*3+j];float fy=y+h-74-j*17;
            button(scriptName(i),sideX+5,fy,sideW-28,15,900+i,i==scriptSlot);star(canvas,sideX+sideW-13,fy+7.5f,4.5f,flag(hypermenu::studio::fileKey(i,"star")));actions.push_back({CCRect(sideX+sideW-23,fy,21,15),920+i});
        }
        iconButton("hm-left.png"_spr,sideX+5,y+3,17,15,741);iconButton("hm-right.png"_spr,sideX+24,y+3,17,15,742);
        iconButton("hm-edit.png"_spr,sideX+44,y+3,sideW-49,15,743);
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
        label("Changelog",14,top-42,18);
        label("v1.0  /  Development release",14,top-60,12,purple);
        const float cw=(width-36)/2;
        box(14,top-155,cw,84);
        label("Added",22,top-82,12,purple);
        label("Four built-in utilities",22,top-97,10,white,cw-16);
        label("Studio Design, Logic, Code, Preview",22,top-110,10,white,cw-16);
        label("Custom HUDs, labels, reset events",22,top-123,10,white,cw-16);
        label("Local presets, favourites, PNG avatar",22,top-136,10,white,cw-16);
        box(22+cw,top-155,cw,84);
        label("Changed / Fixed",30+cw,top-82,12,purple);
        label("Matte layout and long swipe cards",30+cw,top-97,10,white,cw-16);
        label("GD username and original mod logo",30+cw,top-110,10,white,cw-16);
        label("Soft glow, custom icons and font",30+cw,top-123,10,white,cw-16);
        label("Orb positioning and build fixes",30+cw,top-136,10,white,cw-16);
        box(14,15,width-28,61);
        label("Coming in v1.50",23,62,12,purple);
        label("Community cheat and extension Catalogue",23,46,10,white,width-46);
        label("FPS bypass and speed modification are not implemented in v1.0.",23,30,9,muted,width-46);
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
        iconButton("hm-left.png"_spr,14,top-52,25,20,192);
        if(detail<0||detail>=4)return;
        int i=detail;bool enabled=flag(featureKey(i));
        label(std::string(hypermenu::nativeFeatures[i].name),47,top-41,17,white,width-70);
        label("Built-in utility",47,top-56,9,muted);
        box(14,top-113,width-28,47);rect(draw,23,top-104,28,28,7,rgba(.26f,.20f,.40f),line);
        icon(i==0?3:i==1?8:i==2?7:6,37,top-90,20,true);
        label(std::string(hypermenu::nativeFeatures[i].description),60,top-82,12,white,width-84);
        label(enabled?"Currently enabled":"Currently disabled",60,top-98,10,enabled?ccColor3B{133,218,176}:muted,width-84);
        box(14,top-151,width-28,31);label("Enable utility",24,top-135,12);switcher(width-51,top-141,300+i,enabled);
        box(14,top-189,width-28,31);label("Save to favourites",24,top-173,12);
        star(canvas,width-39,top-173,6,favourite(i));actions.push_back({CCRect(width-58,top-188,38,29),400+i});
        label("Settings are saved automatically on this device.",14,17,10,muted,width-28);
    }
    void render(){
        railTrack=nullptr;railDots={};railBackgrounds={};railCards={};railGesture=false;railDragging=false;pendingCheat=-1;railTransition=false;
        const bool oldReveal=animateMenuText;animateMenuText=revealPage&&!flag("motion");revealPage=false;
        actions.clear();editorInputs.clear();if(codeInput)codeInput->unfocus();if(searchInput)searchInput->unfocus();if(nameInput)nameInput->unfocus();codeInput=nullptr;searchInput=nullptr;nameInput=nullptr;if(canvas)canvas->removeFromParent();
        auto s=CCDirector::sharedDirector()->getWinSize();height=245.f;
        fullWidth=expanded?hypermenu::fullscreenWidth(s.width,s.height):440.f;
        width=hypermenu::dashboardWidth(fullWidth);
        float scale=expanded?std::min(s.width/fullWidth,s.height/height):hypermenu::panelScale(s.width,s.height,fullWidth,height,false);
        if(screenFrame)screenFrame->removeFromParent();
        screenFrame=CCNodeRGBA::create();screenFrame->setCascadeOpacityEnabled(true);addChild(screenFrame,1);
        if(expanded){
            // A regular alpha-blended sprite, independent of CCLayerColor cascade quirks.
            asset(screenFrame,"hm-dim.png"_spr,s.width/2,s.height/2,s.width,s.height,{255,255,255},239,0);
            if(!flag("no-glow")){
                auto a=accent();
                ccColor3B c={static_cast<GLubyte>(std::min(255.f,a.r*270.f)),static_cast<GLubyte>(std::min(255.f,a.g*170.f)),static_cast<GLubyte>(std::min(255.f,a.b*270.f))};
                float ratio=s.width/std::max(1.f,s.height);
                const char* tex=ratio>2.1f?"hm-ambient-wide.png"_spr:ratio<1.65f?"hm-ambient-narrow.png"_spr:"hm-ambient.png"_spr;
                emission(screenFrame,tex,s.width/2,s.height/2,s.width,s.height,c,255,1);
            }
        }

        canvas=CCNodeRGBA::create();canvas->setCascadeOpacityEnabled(true);canvas->setContentSize({fullWidth,height});canvas->setAnchorPoint({.5f,.5f});canvas->ignoreAnchorPointForPosition(false);
        canvas->setScale(scale);canvas->setPosition({s.width/2,s.height/2});addChild(canvas,2);
        auto back=CCDrawNode::create();canvas->addChild(back,-2);
        if(!expanded){glow(canvas,0,0,fullWidth,height,.65f,true);
        if(!roundedAsset(canvas,"hm-shell.png"_spr,fullWidth/2,height/2,fullWidth,height,16,white,-2))rect(back,0,0,fullWidth,height,16,panel,line);}
        else if(!flag("no-glow")){ /* Fullscreen glow is drawn at the viewport edges, not the inner panels. */ }
        draw=CCDrawNode::create();canvas->addChild(draw,1);nav(height-3);
        if(detail>=0)details(height-3);
        else switch(page){case 0:home(height-3);break;case 1:tools(height-3);break;case 2:catalogue(height-3);break;case 3:formatting(height-3);break;case 4:studioPage(height-3);break;case 5:changes(height-3);break;default:settings(height-3);}
        animateMenuText=oldReveal;
    }
    void closeNow(){retain();stopAllActions();removeFromParent();autorelease();}
    void close(){
        if(closing)return;
        closing=true;active=nullptr;
        if(railTrack)railTrack->stopAllActions();
        if(flag("motion")||!canvas){closeNow();return;}
        canvas->stopAllActions();screenFrame->stopAllActions();
        screenFrame->runAction(CCFadeOut::create(.16f));
        canvas->runAction(CCSpawn::create(CCEaseSineIn::create(CCScaleTo::create(.16f,canvas->getScale()*.91f)),CCFadeOut::create(.16f),nullptr));
        runAction(CCSequence::create(CCDelayTime::create(.17f),CCCallFunc::create(this,callfunc_selector(HyperPanel::closeNow)),nullptr));
    }
    void invoke(int id,bool held){
        // Community catalogue is deliberately unavailable in v1.0.
        if(id==172||id==173||(id>=500&&id<503)||(id>=800&&id<803)||(id>=810&&id<813)||(id>=830&&id<833))return;
        if(id==191){close();return;}
        if(id==170||id==171){goRail(id==170?-1:1);return;}
        if(id>=870&&id<874){int target=id-870;int dir=hypermenu::railDirection(cheat,target,4);if(dir)goRailTo(target,dir);return;}
        if((id>=100&&id<=106&&page!=id-100)||id==192||(id>=200&&id<204)||(id>=850&&id<853)||(id>=700&&id<704&&studio!=id-700))revealPage=true;
        if(id==190){expanded=!expanded;mod()->setSavedValue("fullscreen-dashboard",expanded);revealPage=true;}
        else if(id==192)detail=-1;
        else if(id>=100&&id<=106){page=id-100;detail=-1;if(page==1)favourites=false;}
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
        else if(id>=850&&id<853){page=4;detail=-1;studio=id-850;studioNotice.clear();}
        else if(id>=700&&id<704){studio=id-700;studioNotice.clear();}
        else if((id>=730&&id<=744)||(id>=760&&id<=766)||(id>=900&&id<908)||(id>=920&&id<928))studioAction(id);
        render();
    }
    bool init(){
        if(!CCLayer::init())return false;setID(PANEL_ID);setTouchEnabled(true);setKeypadEnabled(true);scheduleUpdate();
        auto s=CCDirector::sharedDirector()->getWinSize();auto dim=CCLayerColor::create({0,0,0,36},s.width,s.height);addChild(dim,0);
        expanded=flag("fullscreen-dashboard",true);render();if(!flag("motion")){
            float target=canvas->getScale();canvas->setScale(target*.87f);canvas->setOpacity(0);screenFrame->setOpacity(0);
            screenFrame->runAction(CCFadeIn::create(.24f));
            canvas->runAction(CCSpawn::create(CCFadeIn::create(.21f),CCSequence::create(CCEaseSineOut::create(CCScaleTo::create(.21f,target*1.012f)),CCEaseSineInOut::create(CCScaleTo::create(.09f,target)),nullptr),nullptr));
            railReady=std::chrono::steady_clock::now()+std::chrono::milliseconds(310);
        }
        return true;
    }
public:
    void update(float)override{if(!closing&&railTrack&&(railTransition||railDragging||std::chrono::steady_clock::now()<railReady))updateRailColours();}
    static HyperPanel* create(){auto p=new HyperPanel;if(p->init()){p->autorelease();return p;}delete p;return nullptr;}
    void registerWithTouchDispatcher()override{CCDirector::sharedDirector()->getTouchDispatcher()->addTargetedDelegate(this,-2000,true);}
    bool ccTouchBegan(CCTouch* touch,CCEvent*)override{
        if(closing||active||railTransition||std::chrono::steady_clock::now()<railReady)return true;
        auto p=canvas->convertToNodeSpace(touch->getLocation());
        for(auto const& bounds:editorInputs)if(bounds.containsPoint(p))return false;
        active=touch;start=p;pressed=std::chrono::steady_clock::now();railDragging=false;
        auto l=hypermenu::homeLayout(width,height);
        auto g=hypermenu::carouselGeometry(l.right,l.rightWidth,l.railBottom);
        railGesture=page==0&&detail<0&&railTrack&&p.x>=l.right&&p.x<=l.right+l.rightWidth&&p.y>=g.cardY-5&&p.y<=g.cardY+g.cardHeight+5;
        return true;
    }
    void ccTouchMoved(CCTouch* touch,CCEvent*)override{
        if(active!=touch||!railGesture||!railTrack||railTransition)return;
        auto p=canvas->convertToNodeSpace(touch->getLocation());float dx=p.x-start.x,dy=p.y-start.y;
        if(!railDragging&&std::abs(dx)>5.f&&std::abs(dx)>std::abs(dy)*1.2f){
            railDragging=true;railTrack->stopAllActions();
        }
        if(railDragging&&!flag("motion"))shiftRail(hypermenu::trackDrag(dx,railTravel));
    }
    void ccTouchEnded(CCTouch* touch,CCEvent*)override{
        if(active!=touch)return;
        ccTouchMoved(touch,nullptr);active=nullptr;auto end=canvas->convertToNodeSpace(touch->getLocation());
        float dx=end.x-start.x,dy=end.y-start.y;
        const float elapsed=std::chrono::duration<float>(std::chrono::steady_clock::now()-pressed).count();
        if(railGesture&&railDragging){
            int dir=hypermenu::swipeDirection(dx,dy,elapsed);
            railGesture=false;railDragging=false;
            if(dir){goRail(dir);return;}
            settleRail();return;
        }
        railGesture=false;railDragging=false;
        if(std::abs(dx)>12||std::abs(dy)>12)return;
        int id=hit(start);if(id!=hit(end))return;
        bool held=std::chrono::steady_clock::now()-pressed>=std::chrono::milliseconds(450);
        if(id>=0)invoke(id,held);else if(start.x<0||start.y<0||start.x>fullWidth||start.y>height)close();
    }
    void ccTouchCancelled(CCTouch* touch,CCEvent*)override{
        if(active!=touch)return;
        active=nullptr;
        if(railGesture&&railDragging)settleRail();
        railGesture=false;railDragging=false;
    }
    void keyBackClicked()override{close();}
};
void openHyper(){
    auto scene=CCDirector::sharedDirector()->getRunningScene();if(!scene||scene->getChildByID(PANEL_ID))return;
    if(auto p=HyperPanel::create())scene->addChild(p,10000);
}
class HyperOrb final:public CCLayer{
    std::string context;
    CCNode* art=nullptr;CCPoint center{},start{},original{};CCTouch* active=nullptr;bool moved=false;float radius=13;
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
        art=CCNode::create();addChild(art);
        auto a=accent();auto c=tint(a);
        if(!flag("no-glow"))asset(art,"hm-orb-halo.png"_spr,0,0,radius*3.3f,radius*3.3f,c,105,0);
        auto body=asset(art,"hm-orb.png"_spr,0,0,radius*2,radius*2,c,255,1);
        if(!body){auto fallback=CCDrawNode::create();fallback->drawDot({0,0},radius,a);art->addChild(fallback,1);}
        asset(art,"hm-brand.png"_spr,0,0,radius*1.42f,radius*1.42f,{255,255,255},255,2);
        return true;
    }
public:
    static HyperOrb* create(std::string const& ctx){auto p=new HyperOrb;if(p->init(ctx)){p->autorelease();return p;}delete p;return nullptr;}
    void visit()override{auto scene=CCDirector::sharedDirector()->getRunningScene();if(scene&&scene->getChildByID(PANEL_ID))return;CCLayer::visit();}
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
$execute {log::info("Hyper Menu v1.0 interface development build loaded");}
