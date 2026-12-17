#include <Geode/Geode.hpp>
#include <Geode/modify/GJBaseGameLayer.hpp>
#include <Geode/binding/MoreOptionsLayer.hpp>
#include <Geode/binding/VideoOptionsLayer.hpp>
#include <Geode/cocos/misc_nodes/CCRenderTexture.h>
#include <Geode/modify/GJEffectManager.hpp>
#include <Geode/modify/PlayerObject.hpp>
#include <Geode/modify/GameObject.hpp>
#include <Geode/modify/CCParticleSystemQuad.hpp>
#include <Geode/modify/CCParticleBatchNode.hpp>
#include <Geode/binding/PlayerFireBoostSprite.hpp>
#include "particles.hpp"
#include <Geode/modify/CCKeyboardDispatcher.hpp>
#include <Geode/modify/CCTouchDispatcher.hpp>
#include <Geode/modify/UILayer.hpp>
#include <Geode/cocos/misc_nodes/CCProgressTimer.h>
#include <Geode/cocos/support/zip_support/ZipUtils.h>
#include <Geode/modify/HardStreak.hpp>
#include <Geode/modify/CCDirector.hpp>
#include <Geode/modify/CCDisplayLinkDirector.hpp>
#include <Geode/modify/CCApplication.hpp>
#include <Geode/binding/CheckpointObject.hpp>
#include <Geode/binding/PlayerCheckpoint.hpp>
#include <Geode/binding/GhostTrailEffect.hpp>
#include <Geode/modify/ShaderLayer.hpp>
#include <Geode/modify/EndLevelLayer.hpp>
#include <Geode/modify/CCCircleWave.hpp>
#include <Geode/modify/RingObject.hpp>
#include <Geode/binding/StartPosObject.hpp>
#include <Geode/binding/GJGroundLayer.hpp>
#include <Geode/binding/GJSpriteColor.hpp>
#include <Geode/binding/EffectGameObject.hpp>
#include <Geode/binding/UILayer.hpp>
#include <Geode/binding/LevelEditorLayer.hpp>
#include <Geode/binding/GameLevelManager.hpp>
#include <Geode/modify/FMODAudioEngine.hpp>
#include <Geode/modify/CCTransitionScene.hpp>
#include <Geode/binding/MusicDownloadManager.hpp>
#include <Geode/binding/LevelTools.hpp>
#include <Geode/binding/LevelSettingsObject.hpp>
#include "telemetry.hpp"
#include "inspector.hpp"
#include "controls.hpp"
#include "quality.hpp"
#include "colour_wheel.hpp"
#include "overlays.hpp"
#include "editor_model.hpp"
#include "manual.hpp"
#include <Geode/binding/UndoObject.hpp>
#include <Geode/utils/general.hpp>
#include "welcome.hpp"
#include <ctime>
#include <set>
#include <fstream>
#ifdef GEODE_IS_WINDOWS
#include <psapi.h>
#else
#include <unistd.h>
#ifdef GEODE_IS_ANDROID
#include <Geode/cocos/platform/android/jni/JniHelper.h>
#include <EGL/egl.h>
#endif
#endif
#include <Geode/modify/MenuLayer.hpp>
#include <Geode/modify/GameManager.hpp>
#include <Geode/modify/CharacterColorPage.hpp>
#include "cosmetics.hpp"
#include "touch_image.hpp"
#include "touches.hpp"
#include "preview.hpp"
#include "icon_studio.hpp"
#include <Geode/modify/ProfilePage.hpp>
#include <Geode/modify/CommentCell.hpp>
#include <Geode/modify/GJScoreCell.hpp>
#include <Geode/binding/GJComment.hpp>
#include <Geode/binding/GJUserScore.hpp>
#include <Geode/binding/TableViewCell.hpp>
#include "format_editor.hpp"
#include <Geode/binding/SimplePlayer.hpp>
#include <cstring>
#include <Geode/modify/LeaderboardsLayer.hpp>
#include <Geode/modify/GauntletLayer.hpp>
#include <Geode/modify/GauntletSelectLayer.hpp>
#include <Geode/modify/LevelAreaLayer.hpp>
#include <Geode/modify/GJGarageLayer.hpp>
#include <Geode/modify/LevelListLayer.hpp>
#include <Geode/modify/LevelSelectLayer.hpp>
#include <Geode/modify/LevelPage.hpp>
#include <Geode/binding/BoomScrollLayer.hpp>
#include <Geode/modify/LevelInfoLayer.hpp>
#include <Geode/modify/EditLevelLayer.hpp>
#include <Geode/modify/LevelBrowserLayer.hpp>
#include <Geode/modify/LevelSearchLayer.hpp>
#include <Geode/modify/CreatorLayer.hpp>
#include <Geode/modify/PauseLayer.hpp>
#include <Geode/modify/EditorUI.hpp>
#include <Geode/modify/PlayLayer.hpp>
#include <Geode/modify/GJGameLevel.hpp>
#include <Geode/modify/GameStatsManager.hpp>
#include <Geode/modify/GameLevelManager.hpp>
#include <Geode/utils/file.hpp>
#include <Geode/utils/async.hpp>
#include "runtime.hpp"
#include "ui_math.hpp"
#include "workspace.hpp"
#include <Geode/ui/TextInput.hpp>
#include <Geode/cocos/platform/CCGL.h>
#include <Geode/cocos/extensions/GUI/CCControlExtension/CCScale9Sprite.h>
#include <Geode/binding/GJAccountManager.hpp>
#include <Geode/binding/GameManager.hpp>
#include <algorithm>
#include <array>
#include <chrono>
#include <thread>
#include <cmath>
#include <asp/fs/fs.hpp>
#include <string>
#include <vector>
using namespace geode::prelude;
namespace wb=hypermenu::workbench;
namespace {
constexpr char HUD_ID[]="ywm0032.hyper-menu/attempt-hud";
constexpr char ORB_ID[]="ywm0032.hyper-menu/orb";
constexpr char PANEL_ID[]="ywm0032.hyper-menu/panel";
constexpr char GUIDE_ID[]="ywm0032.hyper-menu/welcome";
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
const auto panel=rgba(.036f,.028f,.05f,.91f);
const auto tile=rgba(.067f,.055f,.086f,.83f);
const auto line=rgba(.30f,.29f,.35f,.25f);
const auto violet=rgba(.42f,.30f,.68f);
const ccColor3B white={250,248,253},muted={191,188,205},purple={199,154,255};
void rect(CCDrawNode* d,float x,float y,float w,float h,float radius,ccColor4F fill,ccColor4F border=rgba(0,0,0,0)){
    if(!d||w<=0||h<=0||!std::isfinite(x+y+w+h+radius))return;
    radius=std::clamp(radius,0.f,std::min(w,h)*.5f);
    if(radius<.05f){
        CCPoint quad[]={{x,y},{x+w,y},{x+w,y+h},{x,y+h}};
        d->drawPolygon(quad,4,fill,border.a>0?.23f:0.f,border);return;
    }
    std::array<CCPoint,52> p{};
    const std::array<CCPoint,4> centers{{{x+w-radius,y+radius},{x+w-radius,y+h-radius},{x+radius,y+h-radius},{x+radius,y+radius}}};
    for(int c=0;c<4;++c)for(int i=0;i<13;++i){
        float a=(-90.f+c*90.f+i*7.5f)*.01745329252f;
        p[c*13+i]=CCPoint(centers[c].x+radius*std::cos(a),centers[c].y+radius*std::sin(a));
    }
    d->drawPolygon(p.data(),static_cast<unsigned>(p.size()),fill,border.a>0?.23f:0.f,border);
}
int overrideAccent=-1,appearanceRevision=0;
float noticeDuration=2.5f;
std::string menuLanguage;
#include "language.inc"
ccColor4F accent(){
    if(overrideAccent>=0)return rgba((overrideAccent>>16)/255.f,((overrideAccent>>8)&255)/255.f,(overrideAccent&255)/255.f);
    static const std::array<ccColor4F,4> colors={rgba(.55f,.095f,.89f),rgba(.25f,.60f,.88f),rgba(.22f,.67f,.54f),rgba(.83f,.34f,.57f)};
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
cocos2d::extension::CCScale9Sprite* roundedAsset(CCNode* parent,char const* name,float x,float y,float w,float h,float radius,ccColor3B c=white,int z=1){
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
void star(CCNode* parent,float x,float y,float r,bool on){
    asset(parent,on?"hm-star-fill.png"_spr:"hm-star.png"_spr,x,y,r*2.5f,r*2.5f,on?ccColor3B{255,204,112}:muted);
}
void brand(CCNode* parent,float x,float y,float k){
    asset(parent,"hm-brand.png"_spr,x,y,25*k,22*k,{255,255,255});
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
// Centre the visible text, independent of the font baseline and side bearings.
// The optional width keeps an adjacent icon and its caption centred together.
CCPoint glyphCentre(CCLabelBMFont* label,float* visibleWidth){
    auto size=label->getContentSize();
    if(!label->getChildrenCount()||size.width<=0||size.height<=0)return {.5f,.5f};
    float left=1e6f,right=-1e6f,bottom=1e6f,top=-1e6f;
    for(auto glyph:CCArrayExt<CCNode>(label->getChildren())){
        if(!glyph||!glyph->isVisible())continue;
        auto r=glyph->boundingBox();
        if(r.size.width<=0||r.size.height<=0)continue;
        left=std::min(left,r.origin.x);right=std::max(right,r.origin.x+r.size.width);
        bottom=std::min(bottom,r.origin.y);top=std::max(top,r.origin.y+r.size.height);
    }
    if(left>=right||bottom>=top)return {.5f,.5f};
    if(visibleWidth)*visibleWidth=(right-left)*label->getScaleX();
    return {(left+right)*.5f/size.width,(bottom+top)*.5f/size.height};
}
CCLabelBMFont* menuFont(char const* value,char const* face){
    auto label=CCLabelBMFont::create(value,face);
    // Only our own power-of-two atlases have the gutters for downsampling.
    // Texture cache ownership also handles scene changes and context reloads.
    std::string_view path(face);
    if(label&&(path.find("hm-")!=path.npos||path.ends_with("studio-mono.fnt"))){
        if(auto texture=label->getTexture();texture&&!texture->hasMipmaps()){
            texture->generateMipmap();
            ccTexParams filter{GL_LINEAR_MIPMAP_LINEAR,GL_LINEAR,GL_CLAMP_TO_EDGE,GL_CLAMP_TO_EDGE};
            texture->setTexParameters(&filter);
        }
    }
    return label;
}
CCNode* text(CCNode* parent,std::string const& value,float x,float y,float size,ccColor3B color=white,bool left=true,float maxWidth=0,bool strong=false,float* visibleWidth=nullptr){
    const bool ascii=std::all_of(value.begin(),value.end(),[](unsigned char c){return c>=32&&c<=126;});
    if(ascii){
        auto face=strong?(size>=12?"hm-ui-display.fnt"_spr:"hm-ui-bold.fnt"_spr):"hm-ui-regular.fnt"_spr;
        auto label=menuFont(value.c_str(),face);
        if(label){
            // BMFont metrics are expressed in device-dependent Cocos points.
            // Normalize against the actual line height rather than atlas pixels.
            float scale=hypermenu::fontScale(size,label->getContentSize().height);
            if(maxWidth>0&&label->getContentSize().width*scale>maxWidth)scale=maxWidth/label->getContentSize().width;
            label->setScale(scale);label->setAnchorPoint(left?CCPoint(0,.5f):glyphCentre(label,visibleWidth));
            label->setPosition({x,y});label->setColor(color);parent->addChild(label,2);return label;
        }
    }
    // Give the system font enough pixels for international names even on a
    // low content-scale setting. Limit extra resolution for long strings.
    if(!hypermenu::hx::validText(value))return nullptr;
    const float density=std::max(1.f,CCDirector::sharedDirector()->getContentScaleFactor());
    const float estimate=size*float(hypermenu::studio::codepoints(value));
    const float raster=std::clamp(std::min(4.f,1900.f/std::max(1.f,estimate))/density,1.f,4.f);
    auto label=CCLabelTTF::create(value.c_str(),FONT,size*raster);
    if(!label)return nullptr;
    if(auto texture=label->getTexture())texture->setAntiAliasTexParameters();
    label->setAnchorPoint({left?0.f:.5f,.5f});label->setPosition({x,y});label->setColor(color);
    const float width=label->getContentSize().width;
    float scale=1.f/raster;
    if(maxWidth>0&&width*scale>maxWidth)scale=maxWidth/width;
    label->setScale(scale);
    if(visibleWidth)*visibleWidth=width*scale;
    parent->addChild(label,2);return label;
}
hypermenu::LabelValues liveValues(){return {static_cast<std::uint64_t>(totalAttempts()),static_cast<std::uint64_t>(retries()),static_cast<std::uint64_t>(std::max(0,GameStatsManager::sharedState()?GameStatsManager::sharedState()->getStat("4"):0))};}
ccColor3B scriptColor(unsigned c){return {static_cast<GLubyte>((c>>16)&255),static_cast<GLubyte>((c>>8)&255),static_cast<GLubyte>(c&255)};}
void drawProgram(CCNode* parent,hypermenu::studio::Program const& p,hypermenu::LabelValues v,float x,float top,float w,float fit=1.f,bool preview=false){
    auto d=CCDrawNode::create();parent->addChild(d);
    float row=(p.size+5)*fit,h=(p.labels.size()*row+(p.bar?18*fit:0)+12*fit);
    if(p.panel&&!preview)rect(d,x,top-h,w,h,6,rgba(.075f,.08f,.12f,.86f),accent());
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
constexpr char SAFE_ID[]="ywm0032.hyper-menu/safe-attempt";
hypermenu::Safety safetySettings(){
    hypermenu::Safety state{flag("safe-mode"),flag("auto-safe",true)};
    for(std::size_t i=0;i<hypermenu::nativeFeatures.size();++i){
        const auto key=std::string(hypermenu::nativeFeatures[i].id);
        if(flag(key))state.enabled|=1u<<i;
        if(flag("protect-"+key))state.triggers|=1u<<i;
    }
    return state;
}
bool markedAttempt(PlayLayer* layer);
#include "notices.inc"
#include "session.inc"
#include "cosmetics.inc"
#include "icon_art.inc"
#include "demons.inc"
bool markedAttempt(PlayLayer* layer){
    return layer&&layer==lab.owner&&lab.attempt.local;
}
void updateProtection(PlayLayer* layer,bool restart=false,bool force=false){
    if(!layer||lab.owner!=layer)return;
    lab.attempt.refresh(safetySettings(),lab.cfg.protect,force||lab.cfg.assisted||lab.demonTrial,restart);
    constexpr char dotID[]="ywm0032.hyper-menu/indicator";
    auto dot=static_cast<CCSprite*>(layer->getChildByID(dotID));
    auto marker=layer->getChildByID(SAFE_ID);
    if(lab.on(hx::LiveCheats)){
        if(marker)marker->removeFromParent();
        auto& a=lab.opt(hx::LiveCheats);
        auto size=CCDirector::sharedDirector()->getWinSize();
        auto diameter=float(a.n("size",7,4,16));
        if(!dot){
            dot=asset(layer,"hm-dot.png"_spr,0,0,diameter,diameter,white,255,109);
            if(!dot)return;
            dot->setID(dotID);
        }
        auto bounds=dot->getContentSize();
        dot->setScale(diameter/std::max(1.f,bounds.width));
        dot->setPosition({std::min(size.width-diameter/2,float(a.n("x",13))),std::max(diameter/2,size.height-float(a.n("y",13)))});
        dot->setColor(lab.attempt.restricted?ccColor3B{255,63,80}:ccColor3B{63,235,127});
        return;
    }
    if(dot)dot->removeFromParent();
    bool safe=lab.attempt.safe;
    constexpr int badgeTag=0x48590000;
    int tag=badgeTag+(safe?1:2);
    if(marker&&lab.attempt.local&&marker->getTag()==tag)return;
    if(marker)marker->removeFromParent();
    if(!lab.attempt.local)return;
    auto node=CCNode::create();node->setID(SAFE_ID);node->setTag(tag);layer->addChild(node,101);
    const auto s=CCDirector::sharedDirector()->getWinSize();
    auto tone=safe?ccColor3B{149,241,189}:ccColor3B{255,204,130};
    roundedAsset(node,"hm-panel.png"_spr,s.width-49,s.height-13,75,14,5,white,0);
    asset(node,safe?"hm-shield.png"_spr:"hm-info.png"_spr,s.width-78,s.height-13,9,9,tone);
    text(node,safe?"SAFE MODE":"LOCAL ONLY",s.width-70,s.height-13,8,tone,true,53,true);
}
// Let GD follow its test-run path only while it handles a protected result.
// Do not carry a synthetic test flag into the next attempt or alter practice mode.
struct TestResultScope {
    PlayLayer* layer;
    bool changed;
    explicit TestResultScope(PlayLayer* value):layer(value),changed(markedAttempt(value)&&!value->m_isTestMode){
        if(changed){layer->retain();layer->m_isTestMode=true;}
    }
    ~TestResultScope(){
        if(changed){layer->m_isTestMode=false;layer->release();}
    }
};
void applyFeature(int i){
    if(i<0||i>=static_cast<int>(hypermenu::nativeFeatures.size()))return;
    std::string key(hypermenu::nativeFeatures[i].id);toggle(key);
    if(key=="fps-display"){lab.showFps=flag(key);lab.nextFpsLabel=0;}
    updateProtection(PlayLayer::get());
    refreshHUD(PlayLayer::get());
}
#include "paint.inc"
#include "quick.inc"
#include "feedback.inc"
#include "widgets.inc"
#include "play.inc"
#include "snapshot.inc"
#include "welcome.inc"
// The saved centre is in screen coordinates. Scene transforms and transient
// animation offsets are deliberately excluded from the stored value.
unsigned orbRevision=0;
void setOrbAnchor(hypermenu::UiPoint anchor){
    mod()->setSavedValue("orb-shared-x",anchor.x);
    mod()->setSavedValue("orb-shared-y",anchor.y);
    ++orbRevision;
}
hypermenu::UiPoint orbAnchor(){
    auto has=[](std::string prefix){return mod()->hasSavedValue(prefix+"-x")&&mod()->hasSavedValue(prefix+"-y");};
    auto read=[](std::string prefix){
        return hypermenu::UiPoint{mod()->getSavedValue<float>(prefix+"-x",.94f),mod()->getSavedValue<float>(prefix+"-y",.72f)};
    };
    if(has("orb-shared"))return read("orb-shared");
    hypermenu::UiPoint anchor{.94f,.72f};
    for(auto ctx:{"orb-main","orb-browse","orb-pause","orb-editor"})if(has(ctx)){
        auto a=read(ctx);
        if(a.x>=0&&a.x<=1&&a.y>=0&&a.y<=1&&(a.x!=.94f||a.y!=.72f)){anchor=a;break;}
    }
    setOrbAnchor(anchor);return anchor;
}
class HyperPanel final:public CCLayer {
    struct Action{CCRect bounds;int id;};
    std::vector<Action> actions;
    CCNodeRGBA* canvas=nullptr;
    CCDrawNode* draw=nullptr;
    float width=400,height=245,fullWidth=440;
    bool closing=false;
    bool windowGesture=false,windowMoved=false;
    float restScale=1.f;
    CCPoint launcher{};
    CCPoint pointerStart{},windowStart{};
    struct RailCard {
        CCNodeRGBA* node = nullptr;
        cocos2d::extension::CCScale9Sprite* background = nullptr;
        CCNodeRGBA* controls = nullptr;
        int colourStep = -1;
    };
    static_assert(hypermenu::nativeFeatures.size() == hypermenu::RailMotion::count);
    std::array<RailCard, hypermenu::RailMotion::count> railCards{};
    std::array<CCSprite*, hypermenu::RailMotion::count> railDots{};
    hypermenu::RailMotion rail;
    hypermenu::CarouselGeometry railGeometry{};
    bool railGesture=false, railDragging=false, interrupted=false, revealPage=false;
    bool reduced=false;
    ccColor3B railAccent{};
    float railTravel=0;
    std::size_t railHits=0;
    int page=0,detail=-1,studio=2;
    bool expanded=true,favourites=false;
    CCNodeRGBA* screenFrame=nullptr;
    inline static std::uint64_t pickerSerial=0;
    bool pickingAvatar=false;std::string profileNotice;
    int scriptSlot=0,filesPage=0,deleteSlot=-1;bool onlyStars=false;std::string fileSearch,studioNotice;
    std::vector<CCRect> editorInputs;TextInput* codeInput=nullptr;TextInput* searchInput=nullptr;TextInput* nameInput=nullptr;
    CCPoint start{};
    CCTouch* active=nullptr;
    hypermenu::LongPress longPress;
    std::chrono::steady_clock::time_point pressed;
    int hit(CCPoint p)const{for(auto it=actions.rbegin();it!=actions.rend();++it)if(it->bounds.containsPoint(p))return it->id;return -1;}
    void box(float x,float y,float w,float h,ccColor4F color=tile,float radius=9){rect(draw,x,y,w,h,radius,color,line);}
    char const* buttonTexture(bool selected){
        return selected?"hm-accent.png"_spr:"hm-button.png"_spr;
    }
    void dot(float x,float y,float diameter,ccColor3B color,int z=3){
        asset(canvas,"hm-dot.png"_spr,x,y,diameter,diameter,color,255,z);
    }
    struct PressTarget { CCNodeRGBA* node;CCRect bounds;int id; };
    std::vector<PressTarget> pressTargets;
    CCNodeRGBA* heldControl=nullptr;
    int heldId=-1,returnId=-1,returnPage=-1;
    float returnScale=1;
    CCNodeRGBA* control(float x,float y,float w,float h,int id,float pad=0){
        auto node=CCNodeRGBA::create();node->setCascadeOpacityEnabled(true);
        node->setPosition({x+w/2,y+h/2});canvas->addChild(node,3);
        auto bounds=CCRect(x-pad,y-pad,w+pad*2,h+pad*2);
        actions.push_back({bounds,id});pressTargets.push_back({node,bounds,id});
        if(!reduced&&id==returnId&&returnPage==page&&returnScale>1){
            node->setScale(returnScale);
            node->runAction(CCEaseSineOut::create(CCScaleTo::create(.15f,1)));
        }
        return node;
    }
    void pressControl(CCPoint p){
        if(reduced||!lab.menu.yes("pop",true))return;
        heldId=hit(p);
        for(auto it=pressTargets.rbegin();it!=pressTargets.rend();++it){
            if(it->id!=heldId||!it->bounds.containsPoint(p))continue;
            heldControl=it->node;heldControl->stopAllActions();
            auto size=it->bounds.size;
            heldControl->runAction(CCEaseBackOut::create(CCScaleTo::create(.20f,hx::pressedScale(size.width,size.height))));
            break;
        }
    }
    void liftControl(bool keep=false){
        if(!heldControl)return;
        if(keep){returnScale=heldControl->getScale();returnId=heldId;returnPage=page;}
        heldControl->stopAllActions();
        heldControl->runAction(CCEaseSineOut::create(CCScaleTo::create(.15f,1)));
        heldControl=nullptr;heldId=-1;
    }
    void caption(CCNode* parent,char const* file,std::string const& title,float w,float h,float size){
        float iconSize=file?std::min(h*.57f,w*.31f):0, gap=file?std::min(4.f,h*.20f):0;
        float tw=0;
        auto body=text(parent,localised(title),0,0,size,white,false,std::max(1.f,w-8-iconSize-gap),true,&tw);
        if(body&&tw<=0)tw=body->getContentSize().width*body->getScaleX();
        auto centre=hx::centreCaption(iconSize,gap,tw);
        if(file)asset(parent,file,centre.icon,0,iconSize,iconSize,white,255,2);
        if(body)body->setPosition({centre.text,0});
    }
    void button(std::string const& title,float x,float y,float w,float h,int id,bool selected=false){
        auto node=control(x,y,w,h,id);
        roundedAsset(node,buttonTexture(selected),0,0,w,h,std::min(h*.32f,7.f),selected?tint(accent()):white);
        caption(node,nullptr,title,w,h,std::min(11.5f,h*.55f));
    }
    void label(std::string const& value,float x,float y,float s=11,ccColor3B c=white,float max=0){text(canvas,localised(value),x,y,s,c,true,max,s>=13);}
    void heading(std::string const& value,float x,float y,float s=13,ccColor3B c=white,float max=0){text(canvas,localised(value),x,y,s,c,true,max,true);}
    void icon(int index,float x,float y,float size=17,bool selected=false){
        static const std::array<char const*,11> files={"hm-home.png"_spr,"hm-bolt.png"_spr,"hm-bag.png"_spr,"hm-type.png"_spr,"hm-code.png"_spr,"hm-calendar.png"_spr,"hm-settings.png"_spr,"hm-gauge.png"_spr,"hm-layers.png"_spr,"hm-book.png"_spr,"hm-ruler.png"_spr};
        if(index<0||index>=static_cast<int>(files.size()))return;
        asset(canvas,files[index],x,y,size,size,selected?white:ccColor3B{238,236,244},255,3);
    }
    void iconButton(char const* name,float x,float y,float w,float h,int id,bool selected=false,ccColor3B color=white,float hitPad=0){
        auto node=control(x,y,w,h,id,hitPad);
        roundedAsset(node,buttonTexture(selected),0,0,w,h,8,selected?tint(accent()):white);
        asset(node,name,0,0,std::min(w,h)*.68f,std::min(w,h)*.68f,color,255,3);
    }
    void nav(float top){
        if(page!=3||classic||fieldIndex>=0||librarian||templateChoice>=0||sourceOpen){
        brand(canvas,33.5f,top-16,1.04f);
        draw->drawSegment({47.5f,top-25},{47.5f,top-7},.28f,rgba(.68f,.64f,.76f,.48f));
        heading("Hyper Menu",53.5f,top-11.5f,12,white,120);
        label("v1.00",53.5f,top-22,7.2f,muted);
        if(!expanded)asset(canvas,"hm-move.png"_spr,fullWidth/2,top-11,16,16,muted);

        }
        const float nx=fullWidth-31.5f, railTop=height-36.5f, rh=194.f;
        roundedAsset(canvas,"hm-panel.png"_spr,nx,railTop-rh/2,26.5f,rh,9,white,0);
        static constexpr int entries[]={0,1,8,3,4,7,2,5,6};
        for(int slot=0;slot<9;++slot){
            const int i=entries[slot];
            const float cy=railTop-13.f-slot*21.f;
            bool selected=page==i;
            if(selected)roundedAsset(canvas,"hm-accent.png"_spr,nx,cy,20,20,6,tint(accent()),1);
            icon(i==7?9:i==8?10:i,nx,cy,selected?13:12,selected);
            actions.push_back({CCRect(nx-13,cy-10,26,20),100+i});
        }
        iconButton(expanded?"hm-compact.png"_spr:"hm-expand.png"_spr,fullWidth-60.5f,top-22,18,18,190,false,white,3);
        iconButton("hm-close.png"_spr,fullWidth-36.5f,top-22,18,18,191,false,white,3);
    }
    void welcomeName(std::string const& name,float x,float y,float maxWidth){
        const std::string prefix="Welcome back,";
        auto first=menuFont(prefix.c_str(),"hm-ui-display.fnt"_spr);
        const bool ascii=std::all_of(name.begin(),name.end(),[](unsigned char c){return c>=32&&c<=126;});
        auto user=ascii?menuFont(name.c_str(),"hm-ui-display.fnt"_spr):nullptr;
        if(!first||!user){
            auto lead=text(canvas,prefix,x,y,12.f,white,true,maxWidth*.49f,true);
            const float advance=lead?lead->getContentSize().width*lead->getScale()+3.f:0.f;
            text(canvas,name,x+advance,y,12.f,purple,true,maxWidth-advance,true);
            return;
        }
        const float total=first->getContentSize().width+user->getContentSize().width;
        const float scale=std::min(hypermenu::fontScale(12.3f,first->getContentSize().height),(maxWidth-3)/std::max(1.f,total));
        first->setAnchorPoint({0,.5f});user->setAnchorPoint({0,.5f});
        first->setPosition({x,y});user->setPosition({x+first->getContentSize().width*scale+3,y});
        first->setScale(scale);user->setScale(scale);
        first->setColor(white);
        for(std::size_t i=0;i<name.size();++i)if(auto glyph=user->getChildByTag(static_cast<int>(i))){
            const float t=static_cast<float>(i)/std::max(1.f,static_cast<float>(name.size()-1));
            static_cast<CCSprite*>(glyph)->setColor({static_cast<GLubyte>(201-47*t),static_cast<GLubyte>(72-34*t),250});
        }
        canvas->addChild(first,2);canvas->addChild(user,2);
    }
    std::string featureKey(int i){return std::string(hypermenu::nativeFeatures[i].id);}
    bool favourite(int i){return flag("fav-"+featureKey(i));}
    void switcher(float x,float y,int id,bool on){
        auto node=control(x-3,y-4,29,20,id);
        asset(node,on?"hm-switch-on.png"_spr:"hm-switch-off.png"_spr,0,0,23,12,on?tint(accent()):white);
        asset(node,"hm-dot.png"_spr,on?5.3f:-5.3f,0,9,9);
    }
    void surface(float x,float y,float w,float h){
        if(!roundedAsset(canvas,"hm-panel.png"_spr,x+w/2,y+h/2,w,h,8,{255,255,255},0))
            rect(draw,x,y,w,h,8,tile,line);
    }
    bool hasRail() const { return railCards[0].node!=nullptr; }

    void layoutRail(){
        if(!hasRail())return;
        for(int i=0;i<static_cast<int>(railCards.size());++i){
            auto& card=railCards[i];
            const float d=rail.offset(i);
            const float intensity=std::clamp(1.f-std::abs(d),0.f,1.f);
            const float shift=d*railTravel;
            const bool visible=std::abs(shift)<railGeometry.cardWidth+railGeometry.rightPeek+6.f;
            card.node->setVisible(visible);
            if(visible){
                card.node->setPositionX(shift);
                const int step=static_cast<int>(intensity*255+.5f);
                if(card.background&&card.colourStep!=step){
                    card.colourStep=step;
                    auto channel=[intensity](float base,float selected){
                        return static_cast<GLubyte>(base+(selected-base)*intensity);
                    };
                    card.background->setColor({channel(28,railAccent.r*.50f),channel(26,railAccent.g*.50f),channel(33,railAccent.b*.51f)});
                }
            }
            if(auto dot=railDots[i]){
                const float size=3.45f+intensity*.85f;
                dot->setScale(size/dot->getContentSize().width);
                dot->setColor({static_cast<GLubyte>(110+intensity*railAccent.r*.53f),
                               static_cast<GLubyte>(105+intensity*(railAccent.g-92.f)*.65f),
                               static_cast<GLubyte>(126+intensity*railAccent.b*.5f)});
            }
        }
        if(!rail.moving()&&railHits+2<actions.size()){
            actions[railHits].id=200+rail.selected();
            actions[railHits+1].id=400+rail.selected();
            actions[railHits+2].id=300+rail.selected();
        }
    }
    // Only touch a numbered copy made by this mod. Never remove the selected
    // file or a path taken verbatim from saved settings.
    static void discardAvatarCopy(int generation,std::string const& path){
        if(generation<1||generation>1000000)return;
        const auto owned=mod()->getSaveDir()/("avatar-"+std::to_string(generation)+".png");
        if(owned.string()!=path)return;
        CCTextureCache::sharedTextureCache()->removeTextureForKey(path.c_str());
        if(!asp::fs::removeFile(owned).isOk())
            log::debug("Could not remove the previous Hyper Menu avatar copy");
    }
    static void setAvatar(std::string const& path,int generation){
        const int old=mod()->getSavedValue<int>("avatar-generation",0);
        const auto previous=mod()->getSavedValue<std::string>("avatar-path","");
        mod()->setSavedValue("avatar-path",path);
        mod()->setSavedValue("avatar-generation",generation);
        if(path!=previous)discardAvatarCopy(old,previous);
    }
    static std::string importAvatar(asp::fs::Path const& chosen,bool theme){
        auto size=asp::fs::fileSize(chosen);
        if(!size.isOk())return "Could not read image size";
        if(std::move(size).unwrap()>hypermenu::maxAvatarBytes)return "PNG limit is 2 MB";
        auto bytes=geode::utils::file::readBinary(chosen);
        if(!bytes.isOk())return "Could not read image";
        auto data=std::move(bytes).unwrap();
        if(!hypermenu::validAvatarPng(data))return "PNG only, up to 1024 px";
        if(theme){
            int serial=std::clamp(mod()->getSavedValue<int>("theme-sequence",0),0,999999)+1;
            auto path=mod()->getSaveDir()/("menu-image-"+std::to_string(serial)+".png");
            if(path==chosen||!geode::utils::file::writeBinary(path,data).isOk()||!CCSprite::create(path.string().c_str()))return "Image import failed";
            auto old=mod()->getSavedValue<std::string>("theme-path","");
            if(serial>1&&!old.empty()&&old==(mod()->getSaveDir()/("menu-image-"+std::to_string(serial-1)+".png")).string()){
                CCTextureCache::sharedTextureCache()->removeTextureForKey(old.c_str());
                (void)asp::fs::removeFile(asp::fs::Path(old));
            }
            mod()->setSavedValue("theme-sequence",serial);mod()->setSavedValue("theme-path",path.string());
            lab.menu.put("theme","Image");lab.preferences(true);return "Theme updated";
        }
        int n=std::clamp(mod()->getSavedValue<int>("avatar-generation",0),0,1000000);
        n=n>=1000000?1:n+1;
        auto dest=mod()->getSaveDir()/("avatar-"+std::to_string(n)+".png");
        if(chosen==dest)return "Choose a different PNG";
        if(!geode::utils::file::writeBinary(dest,data).isOk())return "Could not save image";
        const auto path=dest.string();
        if(!CCSprite::create(path.c_str())){
            discardAvatarCopy(n,path);
            return "PNG could not be decoded";
        }
        setAvatar(path,n);
        return "Profile updated";
    }
    void pickAvatar(bool theme=false){
        if(pickingAvatar||pickingFile)return;
        pickingAvatar=true;
        const auto request=++pickerSerial;
        geode::utils::file::FilePickOptions options;
        options.filters.push_back({"PNG image",{"*.png"}});
        geode::async::spawn(geode::utils::file::pick(geode::utils::file::PickMode::OpenFile,std::move(options)),
            [request,theme](geode::utils::file::PickResult result){
                auto scene=CCDirector::sharedDirector()->getRunningScene();
                if(!scene||pickerSerial!=request)return;
                auto p=static_cast<HyperPanel*>(scene->getChildByID(PANEL_ID));
                if(!p||p->closing||!p->pickingAvatar)return;
                p->pickingAvatar=false;
                if(result.isOk()){
                    auto chosen=std::move(result).unwrap();
                    if(!chosen)return;
                    p->profileNotice=importAvatar(*chosen,theme);
                }else p->profileNotice="Image picker unavailable";
                // A late picker result must not interrupt typing in Studio.
                if((p->page==0||p->page==6)&&p->detail<0){toast(p->profileNotice,(p->profileNotice=="Profile updated"||p->profileNotice=="Theme updated")?Notice::Success:Notice::Error);p->render();}
            });
    }
    void updateCardControls(int i){
        auto controls=railCards[i].controls;
        controls->removeAllChildrenWithCleanup(true);
        const auto& g=railGeometry;
        const float x=g.centerX,y=g.cardY,right=x+g.cardWidth;
        const bool saved=favourite(i),enabled=flag(featureKey(i));
        asset(controls,saved?"hm-star-fill.png"_spr:"hm-star.png"_spr,right-10,y+g.cardHeight-10,
              9.5f,9.5f,saved?ccColor3B{255,204,112}:white,255,3);
        text(controls,enabled?"Enabled":"Disabled",x+8,y+10,7.5f,
             enabled?ccColor3B{143,224,180}:ccColor3B{220,208,237});
        asset(controls,enabled?"hm-switch-on.png"_spr:"hm-switch-off.png"_spr,
              right-18,y+11,20,10,enabled?railAccent:white,255,2);
        asset(controls,"hm-dot.png"_spr,right-18+(enabled?4.7f:-4.7f),y+11,7,7,white,255,3);
    }

    void buildRailCard(int i,CCNode* parent){
        static const std::array<char const*,4> icons={
            "hm-type.png"_spr,"hm-layers.png"_spr,"hm-gauge.png"_spr,"hm-settings.png"_spr};
        static const std::array<std::string,4> descriptions={
            "Show local retry count","Smaller HUD labels","Show diagnostic FPS","Simplify menu animation"};
        const auto& g=railGeometry;
        const float x=g.centerX,y=g.cardY,w=g.cardWidth,h=g.cardHeight;
        auto& slot=railCards[i];
        auto card=CCNodeRGBA::create();
        card->setCascadeOpacityEnabled(true);
        parent->addChild(card);
        slot.node=card;
        slot.background=roundedAsset(card,"hm-feature.png"_spr,x+w/2,y+h/2,w,h,8,{28,26,33},0);
        if(!slot.background){
            auto d=CCDrawNode::create();card->addChild(d,0);
            rect(d,x,y,w,h,8,tile,line);
        }
        roundedAsset(card,"hm-accent.png"_spr,x+18,y+h-17,20,20,5.5f,railAccent);
        asset(card,icons[i],x+18,y+h-17,14,14,white,255,3);
        text(card,std::string(hypermenu::nativeFeatures[i].name),x+34,y+h-12,10.6f,white,true,w-52,true);
        text(card,descriptions[i],x+34,y+h-23,7.5f,{226,215,244},true,w-40);
        slot.controls=CCNodeRGBA::create();
        slot.controls->setCascadeOpacityEnabled(true);
        card->addChild(slot.controls,3);
        updateCardControls(i);
    }

    void popular(hypermenu::HomeLayout const& layout){
        const float x=layout.right,w=layout.rightWidth,bottom=layout.railBottom,top=layout.railTop;
        surface(x,bottom,w,top-bottom);
        railAccent=tint(accent());
        asset(canvas,"hm-flame.png"_spr,x+13,top-10.5f,13,13,railAccent,255,3);
        heading("Popular Cheats",x+23,top-10.5f,11.3f,white,w*.45f-23);
        label("Recommended",x+w*.475f,top-10.5f,7.8f,muted,w*.525f-46);
        iconButton("hm-left.png"_spr,x+w-40,top-18,14,14,170,false,white,3);
        iconButton("hm-right.png"_spr,x+w-20,top-18,14,14,171,false,white,3);

        railGeometry=hypermenu::carouselGeometry(x,w,bottom);
        const auto& g=railGeometry;
        railTravel=hypermenu::railStep(g.cardWidth);
        auto viewport=RailViewport::create(CCRect(g.leftX,g.cardY-1,w-1.2f,g.cardHeight+2));
        if(!viewport)return;
        canvas->addChild(viewport,1);
        const float bx=g.centerX,cy=g.cardY,cw=g.cardWidth,ch=g.cardHeight;
        actions.push_back({CCRect(g.leftX,cy,g.leftPeek,ch),170});
        actions.push_back({CCRect(g.rightX,cy,g.rightPeek,ch),171});
        railHits=actions.size();
        actions.push_back({CCRect(bx,cy,cw,ch),200+rail.selected()});
        actions.push_back({CCRect(bx+cw-22,cy+ch-21,22,21),400+rail.selected()});
        actions.push_back({CCRect(bx+cw-35,cy,35,21),300+rail.selected()});

        // A single copy of each utility is sufficient. Wrap at two pitches
        // from the centre, safely behind the viewport's scissor.
        for(int i=0;i<hypermenu::RailMotion::count;++i){
            buildRailCard(i,viewport);
            const float dx=g.centerX+g.cardWidth/2-14.25f+i*9.5f;
            railDots[i]=asset(canvas,"hm-dot.png"_spr,dx,bottom+6.5f,3.5f,3.5f,white,255,3);
            actions.push_back({CCRect(dx-4.75f,bottom,9.5f,13),870+i});
        }
        layoutRail();
    }

    void home(){
        const auto layout=hypermenu::homeLayout(width,height);
        const float left=layout.left,lw=layout.leftWidth,x=layout.right,w=layout.rightWidth;
        const float y=layout.top,bottom=layout.bottom;
        const auto name=gdUsername();
        const bool signedIn=gdSignedIn();
        const auto colour=tint(accent());
        surface(left,layout.profileBottom,lw,y-layout.profileBottom);
        roundedAsset(canvas,"hm-avatar-frame.png"_spr,left+20,y-19,29,27,6,white,1);
        const auto path=mod()->getSavedValue<std::string>("avatar-path","");
        auto avatar=path.empty()?nullptr:CCSprite::create(path.c_str());
        if(avatar){
            const auto size=avatar->getContentSize();
            avatar->setScale(23.f/std::max({1.f,size.width,size.height}));
            avatar->setPosition({left+20,y-19});
            canvas->addChild(avatar,2);
        }else brand(canvas,left+21,y-19,.91f);
        actions.push_back({CCRect(left+2,y-36,36,34),620});
        iconButton("hm-edit.png"_spr,left+26.5f,y-33.5f,10,10,620);
        if(signedIn)dot(left+32.5f,y-7.5f,4.3f,{70,241,105});
        heading(name,left+40,y-13.5f,8.5f,white,lw-46);
        label(profileNotice.empty()?(signedIn?"GD Account":"Local GD profile"):profileNotice,
              left+40,y-23.5f,7.7f,muted,lw-45);

        surface(left,layout.menuBottom,lw,layout.menuTop-layout.menuBottom);
        static const std::array<std::string,4> names={"Dashboard","Studio","Catalogue","Settings"};
        static constexpr std::array<int,4> pages={0,4,2,6},icons={0,4,8,6};
        for(int i=0;i<4;++i){
            const float row=layout.menuTop-10-(i?2.f+i*11.25f:0.f);
            if(!i)roundedAsset(canvas,"hm-accent.png"_spr,left+lw/2,row,lw-10,13,5,colour);
            icon(icons[i],left+15.5f,row,9.5f,true);
            text(canvas,names[i],left+26,row,7.7f,white,true,lw-49,i==0);
            if(i==2)text(canvas,"v1.50",left+lw-13,row,6.8f,muted,false,20);
            actions.push_back({CCRect(left+3,row-5.6f,lw-6,11.2f),100+pages[i]});
        }

        const float logTop=layout.logTop;
        surface(left,bottom,lw,logTop-bottom);
        roundedAsset(canvas,"hm-accent.png"_spr,left+16,logTop-14,17.5f,17,5,colour);
        asset(canvas,"hm-document.png"_spr,left+16,logTop-14,12,12,white,255,3);
        heading("Changelog",left+30,logTop-9.5f,8.6f,white,lw-56);
        label("Development release",left+30,logTop-19.5f,6.3f,muted,lw-35);
        roundedAsset(canvas,"hm-accent.png"_spr,left+lw-14.5f,logTop-10,18.5f,9,4.5f,colour);
        text(canvas,"v1.00",left+lw-14.5f,logTop-10,6.5f,white,false,16,true);
        auto summary=[&](std::string const& value,float yy,ccColor3B c){
            dot(left+10.5f,yy,3.6f,c);
            label(value,left+16.5f,yy,6.4f,white,lw-21);
        };
        summary("Eight Formatting pages",logTop-32,{179,57,245});
        summary("Practice tools and analytics",logTop-41.5f,{69,201,245});
        summary("Larger H and timed notices",logTop-51,{70,231,108});
        label("Catalogue coming in v1.50",left+10,logTop-60,6.3f,muted,lw-17);
        roundedAsset(canvas,"hm-button.png"_spr,left+lw/2,bottom+10,lw-12,12,6,white);
        label("Tap to view full changelog",left+14,bottom+10,6.3f,muted,lw-31);
        asset(canvas,"hm-right.png"_spr,left+lw-11,bottom+10,7,7,muted,255,3);
        actions.push_back({CCRect(left,bottom,lw,logTop-bottom),105});

        surface(x,layout.welcomeBottom,w,y-layout.welcomeBottom);
        welcomeName(name,x+10,y-10.5f,w-50);
        label("Manage utilities and build your own interface.",x+10.5f,y-22,7.9f,muted,w-48);
        brand(canvas,x+w-18,y-18,1.f);
        popular(layout);

        const float studioTop=layout.studioTop;
        surface(x,bottom,w,studioTop-bottom);
        roundedAsset(canvas,"hm-accent.png"_spr,x+20,studioTop-16,20.5f,19.5f,6,colour);
        icon(4,x+20,studioTop-16,15,true);
        heading("Hyper Studio",x+34,studioTop-10,10.6f,white,w-65);
        label("Build your own interface, HUDs and more.",x+34,studioTop-21,7.4f,muted,w-57);
        actions.push_back({CCRect(x+5,studioTop-30,w-10,29),104});
        asset(canvas,"hm-right.png"_spr,x+w-11,studioTop-16,11,11,muted);
        const float bw=(w-22)/3;
        for(int i=0;i<3;++i){
            static const std::array<std::string,3> titles={"Design","Logic","Code"};
            static const std::array<char const*,3> modeIcons={"hm-design.png"_spr,"hm-logic.png"_spr,"hm-code.png"_spr};
            command(modeIcons[i],titles[i],x+7+i*(bw+4),bottom+8.5f,bw,18,850+i,i==2,8.3f);
        }
    }
#include "pages.inc"
    bool hasFile(int i){return flag(hypermenu::studio::fileKey(i,"exists"),i==0);}
    std::string scriptSource(int i){return mod()->getSavedValue<std::string>(hypermenu::studio::fileKey(i,"source"),i==0?std::string(hypermenu::studio::starter):std::string{});}
    std::string scriptName(int i){return mod()->getSavedValue<std::string>(hypermenu::studio::fileKey(i,"name"),hypermenu::studio::defaultName(i));}
#include "editor.inc"
#include "studio_layout.inc"
#include "fields.inc"
#include "colour.inc"
#include "editor_tools.inc"
#include "manual.inc"
#include "theme.inc"
#include "customise.inc"
#include "decks.inc"
#include "safety.inc"
#include "touch_panel.inc"
#include "preview.inc"
#include "quality_files.inc"
#include "quality_panel.inc"
#include "icon_panel.inc"
#include "toolbox.inc"
#include "formatting.inc"
    void changeProgram(int id){
        namespace studioUI=hypermenu::studio;
        const auto source=scriptSource(scriptSlot);
        const auto p=studioUI::parse(source);
        if(!p.error.empty()){studioNotice="Fix Code first: "+p.error;return;}
        std::string op,arg;
        switch(id){
            case 760:op="panel";arg=p.panel?"off":"on";break;
            case 761:op="bar";arg=p.bar?"off":p.stat+" "+std::to_string(p.maximum);break;
            case 762:op="size";arg=std::to_string(p.size>=20?10:p.size+2);break;
            case 763:op="color";arg=p.color==0xc5a8ff?"#87dfba":p.color==0x87dfba?"#8bc9ff":"#c5a8ff";break;
            case 764:op="label";arg="Attempts: {attempts}";break;
            case 765:op="label";break;
            case 766:op="on";arg=p.onReset?"manual":"reset";break;
            case 767:{
                const std::string stat=p.stat=="attempts"?"resets":p.stat=="resets"?"completions":"attempts";
                op="bar";arg=stat+" "+std::to_string(p.maximum);break;
            }
            case 768:{
                const int goal=p.maximum<10?10:p.maximum<50?50:p.maximum<100?100:p.maximum<500?500:10;
                op="bar";arg=p.stat+" "+std::to_string(goal);break;
            }
            default:return;
        }
        const auto updated=studioUI::editCommand(source,op,arg);
        const auto check=studioUI::parse(updated);
        if(!check.error.empty()){studioNotice=check.error;return;}
        storeSource(updated);
        studioNotice.clear();
    }
    void saveDraft(std::string const& value){
        mod()->setSavedValue(hypermenu::studio::fileKey(scriptSlot,"source"),value);
        mod()->setSavedValue(hypermenu::studio::fileKey(scriptSlot,"exists"),true);
    }
    void storeSource(std::string const& value){
        const auto previous=scriptSource(scriptSlot);
        if(previous==value)return;
        history[scriptSlot].record(previous);
        saveDraft(value);
    }
    void selectFile(int i){
        if(!hasFile(i))return;
        scriptSlot=i;tabs.visit(i);
        deleteSlot=-1;studioNotice.clear();pane=StudioPane::Editor;nextMatch=0;
    }
    void studioAction(int id){
        namespace st=hypermenu::studio;
        if(id!=740)deleteSlot=-1;
        if(id!=714)showProblems=false;
        if(id>=700&&id<=703){
            studio=id-700;studioNotice.clear();pane=StudioPane::Editor;
        }else if(id==704){
            mod()->setSavedValue("studio-mobile-layout",!mobileStudio());
            pane=StudioPane::Editor;revealPage=true;
        }else if(id==705){
            focusLayout=!focusLayout;pane=StudioPane::Editor;
        }else if(id==707){
            studio=2;pane=pane==StudioPane::Find?StudioPane::Editor:StudioPane::Find;nextMatch=0;
        }else if(id==708||id==709){
            const auto target=id==708?StudioPane::Snippets:StudioPane::More;
            pane=pane==target?StudioPane::Editor:target;
        }else if(id==710||id==711){
            const auto current=scriptSource(scriptSlot);
            const auto restored=history[scriptSlot].step(current,id==711);
            studio=2;pane=StudioPane::Editor;
            if(restored!=current){
                saveDraft(restored);studioNotice=id==711?"Redone":"Undone";
            }else studioNotice=id==711?"Nothing to redo":"Nothing to undo";
        }else if(id==713||id==714){
            showProblems=id==714;
        }else if(id==716){
            pane=StudioPane::Editor;
        }else if(id==717){
            toggle("studio-large-type");studio=2;pane=StudioPane::Editor;
        }else if(id==718){
            filterVisible=!filterVisible;
            if(!filterVisible)fileSearch.clear();
            filesPage=0;
        }else if(id==719){
            pane=StudioPane::Restore;
        }else if(id>=720&&id<=722){
            const auto source=scriptSource(scriptSlot);
            const auto changed=id==720?st::editCommand(source,"label","Attempts: {attempts}"):
                id==721?st::editCommand(source,"bar","attempts 100"):st::editCommand(source,"on","reset");
            const auto parsed=st::parse(changed);
            if(!parsed.error.empty()){studioNotice=parsed.error;return;}
            storeSource(changed);studio=2;pane=StudioPane::Editor;
            studioNotice="Snippet applied";
        }else if(id==730){
            studioNotice="Saved locally";
        }else if(id==731||id==732||id==733||id==735){
            const auto source=scriptSource(scriptSlot);
            const auto p=st::parse(source);
            pane=StudioPane::Editor;
            if(!p.error.empty()){
                showProblems=true;studioNotice="Line "+std::to_string(p.errorLine)+": "+p.error;
                return;
            }
            if(id==731)studioNotice="HUD built   /   "+std::to_string(p.labels.size())+" labels";
            if(id==732){studio=3;revealPage=true;studioNotice="Preview ready";}
            if(id==733){
                auto dest=mod()->getSaveDir()/("hyper-script-"+std::to_string(scriptSlot+1)+".hui");
                studioNotice=geode::utils::file::writeString(dest,source).isOk()?"Exported to mod save folder":"Export failed";
            }
            if(id==735){
                mod()->setSavedValue("studio-active-source",source);
                mod()->setSavedValue("studio-hud",true);
                refreshHUD(PlayLayer::get());studioNotice="HUD applied locally";
            }
        }else if(id==734){
            storeSource(std::string(st::starter));studioNotice="Starter restored";pane=StudioPane::Editor;
        }else if(id==736){
            mod()->setSavedValue("studio-hud",false);refreshHUD(PlayLayer::get());studioNotice="Studio HUD disabled";
        }else if(id==737){filesPage=0;studioNotice.clear();}
        else if(id==738){
            int freeSlot=-1;
            for(int i=0;i<st::slots;++i)if(!hasFile(i)){freeSlot=i;break;}
            if(freeSlot<0){studioNotice="8 local files maximum";return;}
            scriptSlot=freeSlot;history[freeSlot]={};carets[freeSlot]=0;
            saveDraft(std::string(st::starter));
            mod()->setSavedValue(st::fileKey(freeSlot,"name"),st::defaultName(freeSlot));
            mod()->setSavedValue(st::fileKey(freeSlot,"star"),false);
            selectFile(freeSlot);fileSearch.clear();onlyStars=false;filterVisible=false;
            filesPage=freeSlot/4;studioNotice="New file created";studio=2;
        }else if(id==739){onlyStars=!onlyStars;filesPage=0;}
        else if(id==740){
            if(deleteSlot!=scriptSlot){
                deleteSlot=scriptSlot;
                studioNotice=scriptSlot==0?"Tap bin again to reset":"Tap bin again to delete";
                return;
            }
            if(scriptSlot==0){
                storeSource(std::string(st::starter));studioNotice="First file reset";
            }else{
                mod()->setSavedValue(st::fileKey(scriptSlot,"exists"),false);
                mod()->setSavedValue(st::fileKey(scriptSlot,"source"),std::string{});
                history[scriptSlot]={};
                selectFile(tabs.close(scriptSlot,scriptSlot));studioNotice="File deleted";
            }
            deleteSlot=-1;pane=StudioPane::Editor;
        }else if(id==741)filesPage=std::max(0,filesPage-1);
        else if(id==742)++filesPage;
        else if(id==743)pane=StudioPane::Rename;
        else if(id==744){
            if(nameInput&&st::validName(nameInput->getString())){
                mod()->setSavedValue(st::fileKey(scriptSlot,"name"),nameInput->getString());
                studioNotice="Renamed";pane=StudioPane::Editor;
            }else studioNotice="Invalid name";
        }else if(id>=750&&id<758)selectFile(tabs.close(id-750,scriptSlot));
        else if(id>=760&&id<=768)changeProgram(id);
        else if(id>=900&&id<908)selectFile(id-900);
        else if(id>=920&&id<928)toggle(st::fileKey(id-920,"star"));
    }
    hypermenu::WindowBounds windowBounds() const{
        const auto s=CCDirector::sharedDirector()->getWinSize();
        return hypermenu::compactBounds(s.width,s.height,fullWidth*restScale,height*restScale);
    }
    void positionWindow(){
        if(expanded){
            const auto s=CCDirector::sharedDirector()->getWinSize();
            canvas->setPosition({s.width/2,s.height/2});
        }else{
            const auto p=windowBounds().restore({mod()->getSavedValue<float>("window-x",.5f),
                                                 mod()->getSavedValue<float>("window-y",.5f)});
            canvas->setPosition({p.x,p.y});
        }
    }
    void finishWindowDrag(){
        if(windowMoved){
            const auto pos=canvas->getPosition();
            const auto saved=windowBounds().store({pos.x,pos.y});
            mod()->setSavedValue("window-x",saved.x);
            mod()->setSavedValue("window-y",saved.y);
        }
        windowMoved=false;windowGesture=false;
    }
    void dragWindow(CCTouch* touch){
        const auto here=convertToNodeSpace(touch->getLocation());
        const float dx=here.x-pointerStart.x,dy=here.y-pointerStart.y;
        if(!windowMoved&&std::hypot(dx,dy)<3.f)return;
        if(!windowMoved){
            canvas->stopAllActions();canvas->setOpacity(255);canvas->setScale(restScale);
            windowMoved=true;
        }
        const auto p=windowBounds().clamp({windowStart.x+dx,windowStart.y+dy});
        canvas->setPosition({p.x,p.y});
    }
    bool rebuildOnEnter=false;
    void releaseInputs(){
        // The keyboard may retain an input after its page leaves the scene.
        // Detach callbacks while the panel and its preview are still alive.
        for(auto field:{codeInput,searchInput,nameInput})if(field){
            field->setCallback({});
            if(field->isFocused())field->unfocus();
        }
        codeInput=searchInput=nameInput=nullptr;
    }
    void render(){
        if(windowGesture)finishWindowDrag();
        if(pickingFile||pickingAvatar){++pickerSerial;pickingAvatar=pickingFile=false;}
        // Discard references before dismantling the old page. Finish any
        // interrupted animation at its intended selection when leaving Home.
        active=nullptr;
        searchResults=nullptr;refreshSearch=false;
        touchPreview=nullptr;fpsReadout=nullptr;
        outlineInk=nullptr;outlineSpoke=-1;
        clearCubeTouch();clearPreviews();
        completionCells={};completionCounter=nullptr;completionCaret=-1;
        rail.jump(rail.selected());
        railDots={};railCards={};railGesture=false;railDragging=false;interrupted=false;
        reduced=quietMotion();
        heldControl=nullptr;heldId=-1;pressTargets.clear();
        actions.clear();editorInputs.clear();
        sliderKnob=nullptr;sliderPreview=nullptr;sliderDrag=false;stageNode=nullptr;previewRoot=nullptr;stageGuides=nullptr;playhead=nullptr;placed.clear();dragging=-1;divider=0;
        releaseInputs();
        resetEditorView();
        picker={};
        if(canvas)canvas->removeFromParent();

        const auto s=CCDirector::sharedDirector()->getWinSize();
        fullWidth=expanded?hypermenu::fullscreenWidth(s.width,s.height):440.f;
        width=hypermenu::dashboardWidth(fullWidth);
        const float scale=expanded?std::min(s.width/fullWidth,s.height/height)
                                  :hypermenu::panelScale(s.width,s.height,fullWidth,height,false);
        const bool glow=!flag("no-glow");
        if(screenFrame)screenFrame->removeFromParent();
        screenFrame=CCNodeRGBA::create();
        screenFrame->setCascadeOpacityEnabled(true);addChild(screenFrame,1);
        backdrop(s);
        if(expanded&&glow){
            const auto a=accent();
            const ccColor3B c={static_cast<GLubyte>(std::min(255.f,a.r*278.f)),static_cast<GLubyte>(a.g*65.f),
                               static_cast<GLubyte>(std::min(255.f,a.b*280.f))};
            const float ratio=s.width/std::max(1.f,s.height);
            const char* tex=ratio>2.1f?"hm-ambient-wide.png"_spr:ratio<1.65f?"hm-ambient-narrow.png"_spr:"hm-ambient.png"_spr;
            emission(screenFrame,tex,s.width/2,s.height/2,s.width,s.height,c,255,1);
        }
        canvas=CCNodeRGBA::create();
        canvas->setCascadeOpacityEnabled(true);
        canvas->setContentSize({fullWidth,height});canvas->setAnchorPoint({.5f,.5f});
        canvas->ignoreAnchorPointForPosition(false);
        restScale=std::min(std::min(s.width/fullWidth,s.height/height),scale*float(lab.menu.n("uiScale",1,.65,1.25)));canvas->setScale(restScale);positionWindow();addChild(canvas,2);
        if(!expanded){
            if(!roundedAsset(canvas,"hm-shell.png"_spr,fullWidth/2,height/2,fullWidth,height,16,white,-2)){
                auto back=CCDrawNode::create();canvas->addChild(back,-2);
                rect(back,0,0,fullWidth,height,16,panel,line);
            }
        }
        draw=CCDrawNode::create();canvas->addChild(draw,1);
        if(page!=4||detail>=0)nav(height-3);
        if(fieldIndex>=0)fieldEditor();
        else if(detail>=0)details(height-3);
        else switch(page){
            case 0:home();break;
            case 1:
                if(group==15&&tool<0)iconStudio();
                else if(group==14&&tool<0)qualityPage();
                else if(group==11&&tool<0)previewStudio();
                else if(group==12&&tool<0)sandboxPage();
                else if((group==10||group==13)&&tool<0&&!starsOnly&&!searching)cosmeticGrid();
                else if(group==9&&tool<0&&!starsOnly)shortcutsPage();
                else if(group==7&&tool<0&&!starsOnly&&!searching){
                    tools(height-3);
                    plainIcon("hm-back.png"_spr,34,197,13,1120,23);
                }else toolGrid();
                break;
            case 2:catalogue(height-3);break;
            case 3:formatScreen();break;
            case 4:studioPage(height-3);break;
            case 5:changes(height-3);break;
            case 7:manualPage();break;
            case 8:editorTools();break;
            default:settings(height-3);
        }
        if(safetyPrompt.open())safetyDialog();
        // Keep the scrim and page opaque throughout navigation.
        if(revealPage&&!reduced&&lab.menu.yes("animate",true)){
            const auto dest=canvas->getPosition();
            const auto style=lab.menu.get("slide","Left");
            const auto off=std::min(14.f,fullWidth*.027f)*restScale;
            const float duration=float(lab.menu.n("duration",230,80,650)/1000.);
            if(style=="Scale"){
                canvas->setScale(restScale*.968f);
                canvas->runAction(CCEaseSineOut::create(CCScaleTo::create(duration,restScale)));
            }else if(style!="Off"){
                canvas->setPosition({dest.x+(style=="Left"?off:style=="Right"?-off:0),dest.y+(style=="Up"?-off:style=="Down"?off:0)});
                canvas->runAction(CCEaseOut::create(CCMoveTo::create(duration,dest),2.6f));
            }
        }
        returnId=-1;
        revealPage=false;
    }
    void closeNow(){retain();stopAllActions();removeFromParent();autorelease();}
    void close(){
        if(closing)return;
        if(windowGesture)finishWindowDrag();
        closing=true;active=nullptr;lab.menuOpen=false;lab.fire("onMenuClose");
        releaseInputs();
        if(quietMotion()||!lab.menu.yes("animate",true)||!canvas){closeNow();return;}
        canvas->stopAllActions();screenFrame->stopAllActions();
        screenFrame->runAction(CCFadeTo::create(.16f,0));
        canvas->runAction(CCSpawn::create(CCEaseSineIn::create(CCScaleTo::create(.16f,canvas->getScale()*.91f)),CCFadeTo::create(.16f,0),nullptr));
        runAction(CCSequence::create(CCDelayTime::create(.17f),CCCallFunc::create(this,callfunc_selector(HyperPanel::closeNow)),nullptr));
    }
    void invoke(int id,bool held){
        if(safetyPrompt.open()){
            auto choice=safetyPrompt.finish(id==635);
            setSafety(choice,false);render();return;
        }
        if(id==3724||id==3725){cubeFile(id==3725);return;}
        if(id>=3700&&id<=3723){cubeAction(id);render();return;}
        if(id==3611||id==3632||id==3633){pickQualityFile(id);return;}
        if(id>=3600&&id<=3651){qualityAction(id);render();return;}
        if(id==630||id==631){askSafety(id);return;}
        if(id==191){close();return;}
        if(id==303)++touchRevision;
        if(page==1&&id>=3540&&id<=3555){previewAction(id);return;}
        if(page==1&&tool==hx::TouchDots&&id==3531){
            auto& a=lab.cfg.opt[tool];
            a.set("advancedTouch",!a.yes("advancedTouch"));
            touchTab=propertyPage=0;changed();revealPage=true;render();return;
        }
        if(page==1&&tool==hx::TouchDots&&id==3530){
            mod()->setSavedValue("touch-bank",TouchStorage::selected()%inputfx::presetCount+1);
            render();return;
        }
        if(page==1&&tool==hx::TouchDots&&id>=3520&&id<=3529){
            if(id==3527){pickTouchImage();return;}
            if(id==3528||id==3529)propertyPage+=id==3528?-1:1;
            else{touchTab=id-3520;propertyPage=0;revealPage=true;}
            render();return;
        }
        if(page==1&&((id>=3500&&id<=3501+Cosmetics::Count)||(id>=3560&&id<=3562))){
            unlockAction(id);render();return;
        }
        if(id==712){findNext();return;}
        if(page==8&&((id>=3000&&id<3100)||(id>=1150&&id<1180))){editorAction(id);render();return;}
        if(page==7&&id>=3200&&id<3400){manualAction(id);render();return;}
        if(id==1660){
            kind=studio==1?hx::Event:studio==0?hx::Hud:hx::Label;
            page=3;classic=false;sourceOpen=false;previewOnly=false;drawer=false;fold=false;selectProject(0);
            auto ids=lab.journal.project.list(kind);
            if(!ids.empty())selectProject(ids.front());
            if(studio==2&&selected)sourceEdit();
            revealPage=true;render();return;
        }
        if(page==3&&id>=1500&&id<=1659){if(formatAction(id))render();return;}
        if(id>=1180&&id<1300){if(fieldAction(id))render();return;}
        if(id>=1760&&id<=1764){settingsTab=id-1760;revealPage=true;render();return;}
        if(id==1765){resetSettingsTab();render();return;}
        if(id==1766){toast("Notification preview");return;}
        if(id==1768){WelcomeGuide::show(CCDirector::sharedDirector()->getRunningScene());return;}
        if(id==1767){page=1;group=9;starsOnly=false;searching=false;tool=-1;gadgetPage=0;revealPage=true;render();return;}
        if(id==1706){pickAvatar(true);return;}
        if(id>=1750&&id<1760){shortcutCommand(id);return;}
        if(id>=1700&&id<1800){deckAction(id,held);render();return;}
        if((id>=1100&&id<1500)||(id>=2000&&id<2600+hx::Tools)){if(toolAction(id,held))render();return;}
        if(id>=100&&id<=108){editorChanged();settingsTab=0;searching=false;speedTab=0;fieldIndex=-1;tool=-1;propertyPage=0;group=0;starsOnly=false;toolPage=0;editSource=0;sourceOpen=false;classic=false;librarian=false;templateChoice=-1;previewOnly=false;drawer=false;fold=false;}
        if(id==170||id==171){
            rail.step(id==170?-1:1,reduced);layoutRail();return;
        }
        if(id>=870&&id<874){
            rail.select(id-870,reduced);layoutRail();return;
        }
        if(hasRail()&&((id>=400&&id<404)||(id>=300&&id<304))){
            const int index=rail.selected();
            if(id>=400)toggle("fav-"+featureKey(index));
            else applyFeature(index);
            if(id>=400)toast(favourite(index)?"Added to favourites":"Removed from favourites",Notice::Info);
            else toast(std::string(hypermenu::nativeFeatures[index].name)+(flag(featureKey(index))?" enabled":" disabled"),flag(featureKey(index))?Notice::Success:Notice::Info);
            reduced=quietMotion();
            updateCardControls(index);
            return;
        }
        if((id>=100&&id<=108&&page!=id-100)||id==192||(id>=200&&id<204)||(id>=850&&id<853)||(id>=700&&id<704&&studio!=id-700))revealPage=true;
        if(id==190){expanded=!expanded;mod()->setSavedValue("fullscreen-dashboard",expanded);revealPage=true;}
        else if(id==192)detail=-1;
        else if(id>=100&&id<=108){profileNotice.clear();pane=StudioPane::Editor;deleteSlot=-1;page=id-100;detail=-1;if(page==1)favourites=false;}
        else if(id==180){group=7;tool=-1;starsOnly=false;favourites=page==1?!favourites:true;page=1;detail=-1;}
        else if(id>=200&&id<204){detail=id-200;}
        else if(id>=300&&id<304)applyFeature(id-300);
        else if(id>=400&&id<404)toggle("fav-"+featureKey(id-400));
        else if(id==600||id==601){mod()->setSavedValue("native-label-format",std::string(id==600?"Retries: {resets}":"Session resets: {resets}"));refreshHUD(PlayLayer::get());}
        else if(id>=640&&id<644){
            toggle("protect-"+featureKey(id-640));
            lab.resolve(lab.owner);updateProtection(PlayLayer::get());
        }
        else if(id==610)toggle("orb-lock");
        else if(id==611)toggle("orb-small");
        else if(id==612){mod()->setSavedValue("observed-retries",0);refreshHUD(PlayLayer::get());}
        else if(id==620){pickAvatar();return;}
        else if(id==621){pickingAvatar=false;++pickerSerial;setAvatar("",0);profileNotice="Profile reset";}
        else if(id==613)toggle("no-glow");
        else if(id==614)toggle("orb-snap");
        else if(id==615){
            setOrbAnchor({.94f,.72f});
            toast("H position reset");
        }
        else if(id>=840&&id<844){lab.menu.set("accentOn",0);lab.preferences(true);mod()->setSavedValue("accent-index",id-840);}
        else if(id>=850&&id<853){page=4;detail=-1;studio=id-850;pane=StudioPane::Editor;studioNotice.clear();}
        else if(page==4&&((id>=700&&id<=768)||(id>=900&&id<908)||(id>=920&&id<928)))studioAction(id);
        if(id>=300&&id<304)toast(std::string(hypermenu::nativeFeatures[id-300].name)+(flag(featureKey(id-300))?" enabled":" disabled"),flag(featureKey(id-300))?Notice::Success:Notice::Info);
        if(page==4&&!studioNotice.empty()&&id>=710&&id<=744)toast(studioNotice,showProblems?Notice::Error:deleteSlot>=0?Notice::Warning:Notice::Info);
        render();
    }
    bool init(CCPoint origin){
        if(!CCLayer::init())return false;
        launcher=origin;lab.load();lab.menuOpen=true;lab.resolve(lab.owner);lab.fire("onMenuOpen");
        setID(PANEL_ID);setTouchEnabled(true);setKeypadEnabled(true);scheduleUpdate();
        expanded=flag("fullscreen-dashboard",true);captureBackground();render();if(!reduced&&lab.menu.yes("animate",true)){
            const auto dest=canvas->getPosition();
            const auto start=CCPoint(dest.x+(launcher.x-dest.x)*.40f,dest.y+(launcher.y-dest.y)*.40f);
            canvas->setPosition(start);canvas->setScale(restScale*(lab.menu.yes("scaleIn",true)?.62f:1.f));
            if(lab.menu.yes("fadeIn",true)){canvas->setOpacity(0);screenFrame->setOpacity(0);}
            screenFrame->runAction(CCEaseSineOut::create(CCFadeTo::create(.42f,255)));
            canvas->runAction(CCSpawn::create(
                CCEaseSineOut::create(CCFadeTo::create(.36f,255)),
                CCEaseExponentialOut::create(CCMoveTo::create(.55f,dest)),
                CCEaseOut::create(CCScaleTo::create(.54f,restScale),3.f),nullptr));
        }
        return true;
    }
public:
    void update(float dt)override{
        if(closing)return;
        lab.runEvents(nowSeconds());
        if(active&&!railDragging&&!interrupted){
            int id=longPress.take(nowSeconds());
            if(id>=0){
                liftControl(true);active=nullptr;
                if(railGesture){railGesture=false;rail.resume(reduced);}
                invoke(id,true);returnId=-1;return;
            }
        }
        tickPreviews(dt);updateFpsReadout();
        if(refreshSearch&&!active&&searchResults)drawSearch();
        if(completionCounter&&nameInput){
            if(completionCaret!=nameInput->getCursorPos())refreshCompletions(true);
            if(auto face=nameInput->getContentLabel()){
                if(face->isQuadsDirty()||face->isTextDirty()||paintOpacity!=canvas->getOpacity()){
                    paintSyntax(face,fieldDraft,true,formatLabelField());paintOpacity=canvas->getOpacity();
                }
            }
        }
        if(rail.advance(dt))layoutRail();
        if(page==3)tickProject();
        if(codeInput&&page==3&&sourceOpen){
            auto face=codeInput->getContentLabel();
            if(!face)return;
            if(face->isQuadsDirty()||face->isTextDirty()||canvas->getOpacity()!=paintOpacity){paintProjectSource();paintOpacity=canvas->getOpacity();}
        }else if(codeInput)syncEditor();
    }
    void onEnter()override{
        CCLayer::onEnter();
        lab.menuOpen=!closing;
        if(rebuildOnEnter&&!closing){rebuildOnEnter=false;render();}
    }
    void onExit()override{
        clearCubeTouch();active=nullptr;lab.menuOpen=false;rebuildOnEnter=true;
        outlineSpoke=-1;
        pickingFile=pickingAvatar=false;
        releaseInputs();
        CCLayer::onExit();
    }
    bool inTouchStudio(CCTouch* touch){
        return touchPreview&&touchPreview->inside(touchPreview->convertToNodeSpace(touch->getLocation()));
    }
    void previewKey(int code,bool down){if(touchPreview&&!closing)touchPreview->keyEvent(code,down);}
    static HyperPanel* create(CCPoint origin){auto p=new HyperPanel;if(p->init(origin)){p->autorelease();return p;}delete p;return nullptr;}
    void registerWithTouchDispatcher()override{CCDirector::sharedDirector()->getTouchDispatcher()->addTargetedDelegate(this,-2000,true);}
    bool ccTouchBegan(CCTouch* touch,CCEvent*)override{
        if(closing)return true;
        if(cubeFinger)return true;
        if(!active&&drawCubeAt(touch)){cubeFinger=touch;return true;}
        if(!active&&!laneFinger&&moveProbe(touch,true))return true;
        if(laneFinger)return true;
        if(touchPreview&&touchPreview->pointer(touch,0))return true;
        if(active)return true;
        const auto p=canvas->convertToNodeSpace(touch->getLocation());
        for(auto const& bounds:editorInputs)if(bounds.containsPoint(p))return false;
        active=touch;start=p;pressed=std::chrono::steady_clock::now();
        railDragging=false;interrupted=false;returnId=-1;
        int id=hit(p);
        bool pressable=(id>=2000&&id<2000+hx::Tools)||(id>=2600&&id<2600+hx::Tools)||(id>=300&&id<304);
        longPress.begin(pressable?id:-1,nowSeconds());
        if(safetyPrompt.open()){railGesture=false;pressControl(p);return true;}
        if(editOutline(p,true)){railGesture=false;return true;}
        if(colourStart(p)||projectStart(p))return true;
        pressControl(p);
        if(hit(p)==1184){sliderDrag=true;adjustSlider(p.x);return true;}
        windowGesture=!expanded&&hit(p)<0&&p.x>=0&&p.x<=fullWidth&&p.y>=height-31&&p.y<=height;
        windowMoved=false;
        if(windowGesture){
            pointerStart=convertToNodeSpace(touch->getLocation());
            windowStart=canvas->getPosition();
            return true;
        }
        const auto& g=railGeometry;
        railGesture=hasRail()&&p.x>=g.leftX&&p.x<=g.rightX+g.rightPeek&&
            p.y>=g.cardY&&p.y<=g.cardY+g.cardHeight;
        if(railGesture){
            interrupted=rail.moving();
            rail.hold();
        }
        return true;
    }
    void ccTouchMoved(CCTouch* touch,CCEvent*)override{
        if(cubeFinger==touch){drawCubeAt(touch);return;}
        if(moveProbe(touch,false))return;
        if(touchPreview&&touchPreview->pointer(touch,1))return;
        if(active!=touch)return;
        if(outlineSpoke>=0){editOutline(canvas->convertToNodeSpace(touch->getLocation()),false);return;}
        if(picker.drag){colourMove(canvas->convertToNodeSpace(touch->getLocation()));return;}
        if(longPress.id>=0){
            auto point=canvas->convertToNodeSpace(touch->getLocation());
            longPress.move(hit(point),point.x-start.x,point.y-start.y);
        }
        if(heldControl&&hit(canvas->convertToNodeSpace(touch->getLocation()))!=heldId)liftControl();
        if(dragging>=0||divider){moveProject(canvas->convertToNodeSpace(touch->getLocation()),false);return;}
        if(sliderDrag){adjustSlider(canvas->convertToNodeSpace(touch->getLocation()).x);return;}
        if(windowGesture){dragWindow(touch);return;}
        if(!railGesture)return;
        const auto p=canvas->convertToNodeSpace(touch->getLocation());
        const float dx=p.x-start.x,dy=p.y-start.y;
        if(!railDragging&&std::abs(dx)>5.f&&std::abs(dx)>std::abs(dy)*1.2f)
            railDragging=true;
        if(railDragging&&!reduced){
            rail.drag(dx,railTravel,reduced);
            layoutRail();
        }
    }
    void ccTouchEnded(CCTouch* touch,CCEvent*)override{
        if(cubeFinger==touch){finishCubeStroke(touch,false);return;}
        if(laneFinger==touch){laneFinger=nullptr;lane.dragging=false;return;}
        if(touchPreview&&touchPreview->pointer(touch,2))return;
        if(active!=touch)return;
        if(outlineSpoke>=0){outlineSpoke=-1;active=nullptr;drawOutline();return;}
        if(picker.drag){picker.drag=0;active=nullptr;return;}
        ccTouchMoved(touch,nullptr);
        liftControl(true);
        active=nullptr;
        if(dragging>=0||divider){moveProject(canvas->convertToNodeSpace(touch->getLocation()),true);return;}
        if(sliderDrag){sliderDrag=false;return;}
        if(windowGesture){finishWindowDrag();return;}
        const auto end=canvas->convertToNodeSpace(touch->getLocation());
        const float dx=end.x-start.x,dy=end.y-start.y;
        const float elapsed=std::chrono::duration<float>(std::chrono::steady_clock::now()-pressed).count();
        if(railGesture&&(railDragging||interrupted)){
            if(railDragging)rail.release(dx,dy,elapsed,railTravel,reduced);
            else rail.resume(reduced);
            railGesture=false;railDragging=false;interrupted=false;
            layoutRail();
            return;
        }
        railGesture=false;
        if(page==3&&fieldIndex<0&&drawer&&selectedItem()&&selectedItem()->drawable()&&previewRoot&&
           start.x>paneLeft+paneWidth&&std::abs(dx)>26&&std::abs(dx)>std::abs(dy)*1.5f){
            tab=(tab+(dx<0?1:3))%4;propertyPage=0;revealPage=true;render();return;
        }
        if(!safetyPrompt.open()&&fieldIndex<0&&start.y<184&&std::abs(dx)>36&&std::abs(dx)>1.6f*std::abs(dy)){
            if(page==7){manualAction(dx<0?3202:3201);render();return;}
            if(page==8&&!layoutDraft.ready()){editSection((editorTab+(dx<0?1:7))%8);render();return;}
            if(page==6){settingsTab=(settingsTab+(dx<0?1:4))%5;revealPage=true;render();return;}
            if(page==1&&tool==hx::TouchDots&&lab.opt(tool).yes("advancedTouch")){
                touchTab=(touchTab+(dx<0?1:6))%7;propertyPage=0;revealPage=true;render();return;
            }
            if(page==1&&tool==hx::Noclip){propertyPage=(propertyPage+(dx<0?1:2))%3;revealPage=true;render();return;}
        }
        if(longPress.lost||std::abs(dx)>12||std::abs(dy)>12)return;
        const int id=hit(start);
        if(id!=hit(end))return;
        if(safetyPrompt.open()){invoke(id,false);returnId=-1;return;}
        if(id>=0){invoke(id,elapsed>=.45f);returnId=-1;}
        else if(start.x<0||start.y<0||start.x>fullWidth||start.y>height)close();
    }
    void ccTouchCancelled(CCTouch* touch,CCEvent*)override{
        if(cubeFinger==touch){finishCubeStroke(touch,true);return;}
        if(laneFinger==touch){laneFinger=nullptr;lane.dragging=false;return;}
        if(touchPreview&&touchPreview->pointer(touch,3))return;
        if(active!=touch)return;
        if(outlineSpoke>=0){outlineSpoke=-1;drawOutline();}
        active=nullptr;picker.drag=0;liftControl();
        if(windowGesture)finishWindowDrag();
        sliderDrag=false;
        if(dragging>=0||divider){dragging=-1;divider=0;render();return;}
        if(railGesture){rail.resume(reduced);layoutRail();}
        railGesture=false;railDragging=false;interrupted=false;
    }
    void keyBackClicked()override{
        auto scene=CCDirector::sharedDirector()->getRunningScene();
        if(closing||(scene&&scene->getChildByID(GUIDE_ID)))return;
        if(safetyPrompt.open()){safetyPrompt.finish(false);render();return;}
        if(fieldIndex>=0){fieldIndex=-1;render();return;}
        if(page==3&&eventOrigin&&kind==hx::Event&&!sourceOpen&&!classic&&!librarian&&templateChoice<0){
            formatAction(1576);render();return;
        }
        if(page==8&&layoutDraft.ready()){layoutDraft={};render();return;}
        if(page==7&&manualBack()){render();return;}
        if(page==1&&tool>=0){tool=-1;render();return;}
        if(page==1&&group==15){cubeAction(cubeSharing?3706:3701);render();return;}
        if(page==1&&group==11){previewAction(3541);return;}
        if(page==1&&group==12){previewAction(3551);return;}
        if(page==1&&(group==13||group==14)){group=7;revealPage=true;render();return;}
        if(page==1&&(searching||group==7||group==9||group==10)){searching=false;group=0;render();return;}
        if(page==3&&(sourceOpen||classic||librarian||templateChoice>=0||drawer||previewOnly)){
            sourceOpen=false;classic=false;librarian=false;templateChoice=-1;drawer=false;previewOnly=false;render();return;
        }
        if(page==4&&pane!=StudioPane::Editor){pane=StudioPane::Editor;render();return;}
        close();
    }
};
bool insideTouchStudio(CCTouch* touch){
    auto scene=CCDirector::sharedDirector()->getRunningScene();
    auto panel=scene?static_cast<HyperPanel*>(scene->getChildByID(PANEL_ID)):nullptr;
    return panel&&panel->inTouchStudio(touch);
}
void openHyper(CCPoint origin){
    auto scene=CCDirector::sharedDirector()->getRunningScene();if(!scene||scene->getChildByID(PANEL_ID)||scene->getChildByID(GUIDE_ID))return;
    if(mod()->isUninstalled())return;
    if(!flag("welcome-risk-acknowledged")){WelcomeGuide::show(scene);return;}
    if(auto p=HyperPanel::create(origin))scene->addChild(p,10000);
}
class HyperOrb final:public CCLayer{
    std::string context;
    CCNodeRGBA* art=nullptr;CCPoint center{},start{},original{};CCTouch* active=nullptr;bool moved=false;float radius=21;int lastAccent=-1;
    unsigned seenRevision=0;
    CCSize lastScreen{};
    static inline std::vector<HyperOrb*> mounted;
#include "wheel.inc"
    // Some navigation layers coexist in a single scene. Only its newest
    // visible launcher may draw or accept input. Unregister before teardown.
    CCNode* visibleScene(){
        if(!art||!art->isVisible())return nullptr;
        CCNode* node=this;
        while(node->getParent()){
            if(!node->isVisible())return nullptr;
            node=node->getParent();
        }
        return node;
    }
    bool frontmost(){
        auto owner=visibleScene();
        if(!owner)return false;
        for(auto it=mounted.rbegin();it!=mounted.rend();++it){
            if(*it==this)return true;
            if((*it)->visibleScene()==owner)return false;
        }
        return false;
    }
    void unmount(){std::erase(mounted,this);}
    CCPoint bounded(CCPoint p){
        auto s=CCDirector::sharedDirector()->getWinSize();
        auto q=hypermenu::clampOrb({p.x,p.y},s.width,s.height,radius+3);return CCPoint(q.x,q.y);
    }
    CCPoint displayed{};
    bool tracking=false,smooth=true,locked=false;
    void displayAt(CCPoint p){
        displayed=p;
        auto at=convertToNodeSpace(p);
        if(std::isfinite(at.x+at.y))art->setPosition(at);
    }
    void place(CCPoint p,bool follow=false){
        center=bounded(p);
        if(follow&&smooth){
            if(!tracking&&context!="editor")scheduleUpdate();
            tracking=true;
        }else{
            if(tracking)stopFollowing();
            displayAt(center);
        }
    }
    void stopFollowing(){
        tracking=false;
        if(context!="editor")unscheduleUpdate();
    }
    void hold(bool down){
        art->stopActionByTag(406);
        if(quietMotion()||!lab.menu.yes("pop",true)){art->setScale(1);return;}
        auto scale=CCScaleTo::create(down?.21f:.17f,down?1.17f:1.f);
        CCActionInterval* tween=down?static_cast<CCActionInterval*>(CCEaseBackOut::create(scale)):static_cast<CCActionInterval*>(CCEaseSineOut::create(scale));
        tween->setTag(406);art->runAction(tween);
    }
    void savePosition(){
        if(lastScreen.width<=0||lastScreen.height<=0||seenRevision!=orbRevision)return;
        setOrbAnchor(hypermenu::orbFraction({center.x,center.y},lastScreen.width,lastScreen.height));
        seenRevision=orbRevision;
    }
    void restore(){
        auto s=CCDirector::sharedDirector()->getWinSize();
        if(s.width<=0||s.height<=0)return;
        auto a=hypermenu::orbPosition(orbAnchor(),s.width,s.height,radius);
        seenRevision=orbRevision;lastScreen=s;
        place({a.x,a.y});
    }
    void restyle(){
        lastAccent=mod()->getSavedValue<int>("accent-index",0);
        smooth=lab.menu.yes("follow",true)&&!quietMotion();locked=flag("orb-lock");
        art->removeAllChildrenWithCleanup(true);
        art->stopAllActions();art->setScale(1);
        radius=(flag("orb-small")?14.f:21.f)*float(lab.menu.n("orbScale",1,.65,1.6));
        art->setOpacity(GLubyte(255*lab.menu.n("orbAlpha",1,.2,1)));
        auto show=lab.menu.get("orbShow","Everywhere");
        art->setVisible(context=="main"||show=="Everywhere"||(show=="Main and pause"&&context=="pause"));
        asset(art,"hm-orb-halo.png"_spr,0,-2.5f,radius*3.05f,radius*3.05f,{0,0,0},146,-3);
        asset(art,"hm-dot.png"_spr,0,0,radius*2,radius*2,{16,10,26},248,0);
        brand(art,0,0,radius*.061f);
    }
    bool init(std::string const& ctx){
        if(!CCLayer::init())return false;context=ctx;setID(ORB_ID);setTouchEnabled(true);
        lab.load();art=CCNodeRGBA::create();art->setCascadeOpacityEnabled(true);addChild(art);restyle();
        if(context=="editor"){editorPreview.load();editorAt=nowSeconds();nextBackup=editorAt+120;scheduleUpdate();}
        return true;
    }
public:
    void update(float dt)override{
        if(tracking){
            auto q=hypermenu::followOrb({displayed.x,displayed.y},{center.x,center.y},dt,active!=nullptr);
            displayAt({q.x,q.y});
            if(q.x==center.x&&q.y==center.y)stopFollowing();
        }
        if(context!="editor")return;
        editorFPS=lab.frames.rate;
        editorPreview.update(LevelEditorLayer::get());
        if(nowSeconds()<nextBackup)return;
        nextBackup=nowSeconds()+120;
        auto l=LevelEditorLayer::get();
        if(l&&l->m_playbackMode!=PlaybackMode::Not){nextBackup=nowSeconds()+2;return;}
        if(l&&flag("lab-backup")&&snapshot(l)>=0)toast("Local backup saved",Notice::Info);
    }
    static HyperOrb* create(std::string const& ctx){auto p=new HyperOrb;if(p->init(ctx)){p->autorelease();return p;}delete p;return nullptr;}
    void visit()override{
        auto scene=CCDirector::sharedDirector()->getRunningScene();
        if(mod()->isUninstalled()||lab.capturing||(scene&&(scene->getChildByID(PANEL_ID)||scene->getChildByID(GUIDE_ID)))){lastAccent=-1;return;}
        if(lastAccent<0){restyle();restore();}
        if(!frontmost())return;
        auto s=CCDirector::sharedDirector()->getWinSize();
        if(seenRevision!=orbRevision||s.width!=lastScreen.width||s.height!=lastScreen.height){
            if(active&&moved&&!locked)savePosition();
            dismissWheel();active=nullptr;art->stopAllActions();art->setScale(1);restore();
        }
        // A transitioning parent can move after onEnter. Reproject the same
        // screen point whenever we draw, even when no drag is scheduled.
        displayAt(displayed);
        if(active)tryWheel();
        CCLayer::visit();
    }
    ~HyperOrb()override{unmount();}
    void onEnter()override{CCLayer::onEnter();unmount();mounted.push_back(this);restyle();restore();}
    void onExit()override{dismissWheel();unmount();if(active&&moved&&!locked)savePosition();active=nullptr;stopFollowing();art->stopAllActions();art->setScale(1);CCLayer::onExit();}
    void registerWithTouchDispatcher()override{CCDirector::sharedDirector()->getTouchDispatcher()->addTargetedDelegate(this,-1000,true);}
    bool ccTouchBegan(CCTouch* t,CCEvent*)override{
        auto scene=CCDirector::sharedDirector()->getRunningScene();if(active||mod()->isUninstalled()||!frontmost()||(scene&&(scene->getChildByID(PANEL_ID)||scene->getChildByID(GUIDE_ID))))return false;
        auto p=t->getLocation();
        auto shown=displayed;
        if(std::hypot(p.x-shown.x,p.y-shown.y)>radius+5)return false;
        stopFollowing();center=displayed=original=shown;
        active=t;start=p;moved=false;pressTime=nowSeconds();hold(true);return true;
    }
    void ccTouchMoved(CCTouch* t,CCEvent*)override{
        if(active!=t)return;auto p=t->getLocation();float dx=p.x-start.x,dy=p.y-start.y;
        if(!std::isfinite(dx)||!std::isfinite(dy))return;
        if(wheel){pointWheel(p);return;}
        if(std::hypot(dx,dy)>2.5f)moved=true;
        if(moved&&!locked)place({original.x+dx,original.y+dy},true);
    }
    void ccTouchEnded(CCTouch* t,CCEvent*)override{
        if(active!=t)return;
        // The pointer-up location can be stale or zero on Android.
        active=nullptr;hold(false);
        if(wheel){activateWheel();return;}
        if(moved&&!locked){
            auto s=CCDirector::sharedDirector()->getWinSize();
            auto q=hypermenu::finishOrb({center.x,center.y},s.width,s.height,radius+3,flag("orb-snap"));
            bool snap=q.x!=center.x;
            if(snap&&!quietMotion()){
                center=CCPoint(q.x,q.y);if(!tracking&&context!="editor")scheduleUpdate();tracking=true;
            }
            else place({q.x,q.y});
            savePosition();
        }else if(!moved)openHyper(center);
    }
    void ccTouchCancelled(CCTouch* t,CCEvent*)override{if(active==t){dismissWheel();if(moved&&!locked){place(center);savePosition();}active=nullptr;hold(false);}}
};
void addOrb(CCNode* layer,std::string const& context){
    if(!layer||layer->getChildByID(ORB_ID))return;
    if(auto orb=HyperOrb::create(context)){orb->setPosition({0,0});layer->addChild(orb,1000);}
}
}
// Each menu scene gets one launcher, while gameplay uses its pause layer.
class $modify(HyperCreatorLayer,CreatorLayer){
    bool init(){if(!CreatorLayer::init())return false;addOrb(this,"browse");return true;}
};
class $modify(HyperLevelSearchLayer,LevelSearchLayer){
    bool init(int type){if(!LevelSearchLayer::init(type))return false;addOrb(this,"browse");return true;}
};
class $modify(HyperLevelBrowserLayer,LevelBrowserLayer){
    bool init(GJSearchObject* object){if(!LevelBrowserLayer::init(object))return false;addOrb(this,"browse");return true;}
};
class $modify(HyperEditLevelLayer,EditLevelLayer){
    bool init(GJGameLevel* level){if(!EditLevelLayer::init(level))return false;addOrb(this,"browse");return true;}
};
class $modify(HyperLevelInfoLayer,LevelInfoLayer){
    bool init(GJGameLevel* level, bool challenge){if(!LevelInfoLayer::init(level, challenge))return false;addOrb(this,"browse");return true;}
};
class $modify(HyperLevelSelectLayer,LevelSelectLayer){
    bool init(int page){if(!LevelSelectLayer::init(page))return false;addOrb(this,"browse");return true;}
};
class $modify(HyperMainDemonPage,LevelPage){
    bool init(GJGameLevel* level){
        MainDemonScope scope(level);
        return LevelPage::init(level);
    }
    void updateDynamicPage(GJGameLevel* level){
        MainDemonScope scope(level);
        LevelPage::updateDynamicPage(level);
    }
    void onPlay(CCObject* sender){
        MainDemonScope scope(m_level);
        LevelPage::onPlay(sender);
    }
    void playStep2(){
        MainDemonScope scope(m_level);
        LevelPage::playStep2();
    }
    void playStep3(){
        MainDemonScope scope(m_level);
        LevelPage::playStep3();
    }
};
class $modify(HyperLevelListLayer,LevelListLayer){
    bool init(GJLevelList* list){if(!LevelListLayer::init(list))return false;addOrb(this,"browse");return true;}
};
#include "garage.inc"
class $modify(HyperLevelAreaLayer,LevelAreaLayer){
    bool init(){if(!LevelAreaLayer::init())return false;addOrb(this,"browse");return true;}
};
class $modify(HyperGauntletSelectLayer,GauntletSelectLayer){
    bool init(int unused){if(!GauntletSelectLayer::init(unused))return false;addOrb(this,"browse");return true;}
};
class $modify(HyperGauntletLayer,GauntletLayer){
    bool init(GauntletType type){if(!GauntletLayer::init(type))return false;addOrb(this,"browse");return true;}
};
class $modify(HyperLeaderboardsLayer,LeaderboardsLayer){
    bool init(LeaderboardType type, LeaderboardStat stat){if(!LeaderboardsLayer::init(type, stat))return false;addOrb(this,"browse");return true;}
};
class $modify(HyperMainMenu,MenuLayer){
    bool init(){
        auto gm=GameManager::sharedState();
        restoreSelections(gm);
        if(!MenuLayer::init())return false;
        restoreSelections(gm);iconShelf.load();lab.load();lab.resolve(nullptr);lab.musicSync=true;musicSettings(nullptr);frameLimit(false);addOrb(this,"main");WelcomeDelay::offer(this);return true;}
};
class $modify(HyperPause,PauseLayer){
    void customSetup(){PauseLayer::customSetup();addOrb(this,"pause");PauseAppearance::mount(this);}
    void onRestart(CCObject* p){if(confirmAction(Quick::Restart))PauseLayer::onRestart(p);}
    void onRestartFull(CCObject* p){if(confirmAction(Quick::Full))PauseLayer::onRestartFull(p);}
    void onPracticeMode(CCObject* p){if(confirmAction(Quick::Practice))PauseLayer::onPracticeMode(p);}
    void onNormalMode(CCObject* p){if(confirmAction(Quick::Practice))PauseLayer::onNormalMode(p);}
};
class $modify(HyperEditor,EditorUI){
    bool init(LevelEditorLayer* editor){if(!EditorUI::init(editor))return false;lab.load();addOrb(this,"editor");HyperOverlay::mount(this,nullptr);return true;}
};
#include "audio_hooks.inc"
#include "hooks.inc"
#include "particle_hooks.inc"
$execute {log::info("Hyper Menu v1.00 development build loaded");}
