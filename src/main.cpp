#include <Geode/Geode.hpp>
#include <Geode/modify/MenuLayer.hpp>
#include <Geode/modify/PauseLayer.hpp>
#include <Geode/modify/PlayLayer.hpp>
#include <Geode/ui/Popup.hpp>
#include "runtime.hpp"
using namespace geode::prelude;
namespace {
constexpr char HUD_ID[] = "ywm0032.hyper-menu/attempt-hud";
Mod* mod() { return Mod::get(); }
bool flag(std::string const& key, bool def=false){return mod()->getSavedValue<bool>(key,def);}
int retries(){return std::max(0,mod()->getSavedValue<int>("observed-retries",0));}
void refreshHUD(PlayLayer* layer){
    if(!layer)return;
    if(auto old=layer->getChildByID(HUD_ID)) old->removeFromParent();
    if(!flag("hud"))return;
    auto text=hypermenu::formatLabel("Hyper retries: {resets}",{0,static_cast<std::uint64_t>(retries()),0});
    auto label=CCLabelBMFont::create(text.c_str(),"chatFont.fnt");
    if(!label)return;
    label->setID(HUD_ID);label->setScale(flag("compact")?.45f:.65f);
    label->setAnchorPoint({0.f,1.f});label->setPosition({8.f,CCDirector::sharedDirector()->getWinSize().height-8.f});
    label->setColor({220,198,255});layer->addChild(label,100);
}
class HyperPopup : public Popup {
    CCMenu* controls=nullptr; CCLabelBMFont* heading=nullptr; int page=0;
    bool init(){
        if(!Popup::init(340.f,240.f))return false;
        setTitle("Hyper Menu");m_noElasticity=flag("motion");
        controls=CCMenu::create();controls->setPosition({0,0});m_mainLayer->addChild(controls,3);
        heading=CCLabelBMFont::create("", "chatFont.fnt");heading->setScale(.75f);heading->setPosition({170,193});m_mainLayer->addChild(heading,3);
        render();return true;
    }
    void button(std::string const& text,float x,float y,int tag){
        auto label=CCLabelBMFont::create(text.c_str(),"bigFont.fnt");if(!label)return;label->setScale(.42f);
        auto item=CCMenuItemSpriteExtra::create(label,nullptr,this,menu_selector(HyperPopup::onAction));
        item->setTag(tag);item->setPosition({x,y});controls->addChild(item);
    }
    void render(){
        controls->removeAllChildren();
        button("Home",55,218,100);button("Tools",125,218,101);button("Info",220,218,102);
        if(page==0){
            heading->setString("Free practice and customization tools");
            button("Observed retries: "+std::to_string(retries()),170,150,103);
            button("Open native tools",170,105,101);
            button("Favourites / extensions: preview only",170,65,102);
        }else if(page==1){
            heading->setString("Tap a feature to change its setting");
            int i=0;for(auto const& f:hypermenu::nativeFeatures){std::string key(f.id);button(std::string(f.name)+(flag(key)?" : ON":" : OFF"),170,156-i*34,i);++i;}
        }else{
            heading->setString("v0.2.0 - Development build");
            button("Browser design is a separate prototype",170,145,104);
            button("No game physics modifications active",170,105,104);
            button("Reset local retry counter",170,65,105);
        }
    }
    void onAction(CCObject* sender){
        int tag=static_cast<CCNode*>(sender)->getTag();
        if(tag>=100&&tag<=102){page=tag-100;render();return;}
        if(tag==105){mod()->setSavedValue("observed-retries",0);refreshHUD(PlayLayer::get());render();return;}
        if(tag<0||tag>=static_cast<int>(hypermenu::nativeFeatures.size()))return;
        std::string key(hypermenu::nativeFeatures[tag].id);bool value=!flag(key);mod()->setSavedValue(key,value);
        if(key=="fps-display")CCDirector::sharedDirector()->setDisplayStats(value);
        refreshHUD(PlayLayer::get());render();
    }
public:
    static HyperPopup* create(){auto p=new HyperPopup;if(p->init()){p->autorelease();return p;}delete p;return nullptr;}
};
void openHyper(){if(auto p=HyperPopup::create())p->show();}
void addLauncher(CCNode* layer,CCObject* target,SEL_MenuHandler callback){
    auto menu=CCMenu::create();menu->setID("hyper-menu-launcher"_spr);menu->setPosition({0,0});
    auto text=CCLabelBMFont::create("H", "bigFont.fnt");text->setColor({190,144,250});text->setScale(.8f);
    auto button=CCMenuItemSpriteExtra::create(text,nullptr,target,callback);
    auto size=CCDirector::sharedDirector()->getWinSize();button->setPosition({size.width-24.f,size.height-54.f});
    menu->addChild(button);layer->addChild(menu,20);
}
}
class $modify(HyperMainMenu,MenuLayer){
    bool init(){if(!MenuLayer::init())return false;addLauncher(this,this,menu_selector(HyperMainMenu::onHyper));return true;}
    void onHyper(CCObject*){openHyper();}
};
class $modify(HyperPause,PauseLayer){
    void customSetup(){PauseLayer::customSetup();addLauncher(this,this,menu_selector(HyperPause::onHyper));}
    void onHyper(CCObject*){openHyper();}
};
class $modify(HyperPlay,PlayLayer){
    void resetLevel(){PlayLayer::resetLevel();int n=retries();if(n<std::numeric_limits<int>::max())mod()->setSavedValue("observed-retries",n+1);refreshHUD(this);}
};
$execute { log::info("Hyper Menu development build loaded"); }
