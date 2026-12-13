#include "touch_render.inc"
// The observer is non-swallowing. Overlay nodes do not register delegates.
class HyperTouchFeedback final:public CCLayer {
    static constexpr char id[]="ywm0032.hyper-menu/touch-feedback";
    TouchCanvas* view=nullptr;
public:
    static HyperTouchFeedback* find(PlayLayer* game){
        return game?static_cast<HyperTouchFeedback*>(game->getChildByID(id)):nullptr;
    }
    static void clearFor(PlayLayer* game){
        if(auto layer=find(game))layer->view->clear();
    }
    static void key(PlayLayer* game,int code,bool down){
        if(auto layer=find(game))layer->view->keyEvent(code,down);
    }
    static void mount(PlayLayer* game){
        if(!game||find(game))return;
        auto v=new HyperTouchFeedback;
        if(!v->init()){delete v;return;}
        v->autorelease();v->setID(id);
        v->view=TouchCanvas::make(v,CCDirector::sharedDirector()->getWinSize(),false);
        if(!v->view)return;
        v->setTouchEnabled(true);game->addChild(v,96);
    }
    void registerWithTouchDispatcher()override{
        CCDirector::sharedDirector()->getTouchDispatcher()->addTargetedDelegate(this,-2100,false);
    }
    bool ccTouchBegan(CCTouch* t,CCEvent*)override{return view->pointer(t,0);}
    void ccTouchMoved(CCTouch* t,CCEvent*)override{view->pointer(t,1);}
    void ccTouchEnded(CCTouch* t,CCEvent*)override{view->pointer(t,2);}
    void ccTouchCancelled(CCTouch* t,CCEvent*)override{view->pointer(t,3);}
    void onExit()override{view->clear();CCLayer::onExit();}
};

// Apply pause preferences once per change. Leave GD's own show-UI toggle
// available for recovering the controls even when the launcher is hidden.
class PauseAppearance final:public CCNode {
    float factor=1;
    bool hidden=false;
public:
    static void mount(PauseLayer* pause){
        auto v=new PauseAppearance;
        if(!v->init()){delete v;return;}
        v->autorelease();pause->addChild(v);v->scheduleUpdate();v->update(0);
    }
    void update(float)override{
        auto p=static_cast<PauseLayer*>(getParent());
        if(!p||!lab.owner||!p->m_mainLayer)return;
        auto target=lab.on(hx::PauseScale)?float(lab.opt(hx::PauseScale).n("scale",.9,.6,1.4)):1.f;
        if(std::abs(target-factor)>.001f){
            auto layer=p->m_mainLayer;auto size=CCDirector::sharedDirector()->getWinSize();
            auto pos=layer->getPosition();auto ratio=target/factor;
            layer->setScaleX(layer->getScaleX()*ratio);layer->setScaleY(layer->getScaleY()*ratio);
            layer->setPosition({size.width*.5f+(pos.x-size.width*.5f)*ratio,size.height*.5f+(pos.y-size.height*.5f)*ratio});
            factor=target;
        }
        if(hidden!=lab.on(hx::HidePauseScreen)){
            hidden=!hidden;
            if(p->m_uiHidden!=hidden)p->onToggleUI(nullptr);
        }
    }
};
