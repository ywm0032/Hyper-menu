bool cleanCapture(){return lab.owner&&!lab.owner->m_isPaused&&!lab.menuOpen&&lab.on(hx::Photo);}
bool insideTouchStudio(CCTouch* touch);
#include "touch_render.inc"
// The display belongs to the running scene, outside the gameplay camera and
// its shaders. Create it lazily, even if the tool was enabled mid-attempt.
struct HyperTouchFeedback {
    static constexpr char id[]="ywm0032.hyper-menu/touch-feedback";
    static TouchCanvas* current(bool create){
        auto d=CCDirector::sharedDirector();
        auto scene=d?d->getRunningScene():nullptr;
        if(!scene)return nullptr;
        auto view=static_cast<TouchCanvas*>(scene->getChildByID(id));
        if(!view&&create){
            view=TouchCanvas::make(scene,d->getWinSize(),false);
            if(view)view->setID(id);
        }
        return view;
    }
    static void clearFor(PlayLayer* game){
        if(lab.owner==game)if(auto view=current(false))view->clear();
    }
    static void key(PlayLayer* game,int code,bool down){
        if(game==lab.owner&&!game->m_isPaused)if(auto view=current(down))view->keyEvent(code,down);
    }
    static TouchCanvas* input(unsigned phase){
        if(!lab.loaded||cleanCapture()||lab.capturing||phase>3)return nullptr;
        if(!lab.cfg.enabled[hx::TouchDots]&&!(lab.owner&&lab.on(hx::PaintInput)))return nullptr;
        auto d=CCDirector::sharedDirector();
        auto scene=d?d->getRunningScene():nullptr;
        if(!scene||d->isPaused()||scene->getChildByID(GUIDE_ID))return nullptr;
        return current(phase==0);
    }
};
// Observe the original batch before any targeted delegate swallows a pointer.
// Never change the set, return value, or delivery order of the game's events.
thread_local unsigned touchDispatchDepth=0;
struct TouchDispatchScope {
    TouchDispatchScope(){++touchDispatchDepth;}
    ~TouchDispatchScope(){--touchDispatchDepth;}
};
class $modify(HyperTouchDispatch,CCTouchDispatcher){
    static void onModify(auto& self){
        if(!self.setHookPriority("cocos2d::CCTouchDispatcher::touches",Priority::Early))
            log::warn("Could not set Show Touches input priority");
    }
    void touches(CCSet* points,CCEvent* event,unsigned int phase){
        TouchDispatchScope scope;
        if(points)if(auto view=HyperTouchFeedback::input(phase)){
            for(auto item:*points)if(item){
                auto touch=static_cast<CCTouch*>(item);
                if(phase||!lab.menuOpen||!insideTouchStudio(touch))view->pointer(touch,int(phase));
            }
        }
        CCTouchDispatcher::touches(points,event,phase);
    }
};
// Some gameplay controls deliver directly to UILayer. The ordinary dispatcher
// path already observed these events, including multi-touch batches.
void observeDirectTouch(CCTouch* point,unsigned phase){
    if(!touchDispatchDepth&&point)if(auto view=HyperTouchFeedback::input(phase))view->pointer(point,int(phase));
}
class $modify(HyperDirectTouch,UILayer){
    bool ccTouchBegan(CCTouch* t,CCEvent* e){
        observeDirectTouch(t,0);return UILayer::ccTouchBegan(t,e);
    }
    void ccTouchMoved(CCTouch* t,CCEvent* e){
        observeDirectTouch(t,1);UILayer::ccTouchMoved(t,e);
    }
    void ccTouchEnded(CCTouch* t,CCEvent* e){
        observeDirectTouch(t,2);UILayer::ccTouchEnded(t,e);
    }
    void ccTouchCancelled(CCTouch* t,CCEvent* e){
        observeDirectTouch(t,3);UILayer::ccTouchCancelled(t,e);
    }
};

// Apply pause preferences once per change. Leave GD's own show-UI toggle
// available for recovering the controls even when the launcher is hidden.
class PauseAppearance final:public CCNode {
    float factor=1;
    bool hidden=false;
    int cardColour=-1;bool atTop=false;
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
        auto& a=lab.opt(hx::PauseScale);
        int colourNow=lab.on(hx::PauseScale)&&a.yes("card",true)&&!lab.on(hx::HidePauseScreen)?a.color("color"):-1;
        if(cardColour!=colourNow||atTop!=a.yes("top",true)){
            cardColour=colourNow;atTop=a.yes("top",true);
            if(auto old=p->getChildByID("ywm0032.hyper-menu/pause-stats"))old->removeFromParent();
            if(cardColour>=0){
                auto node=CCNode::create();node->setID("ywm0032.hyper-menu/pause-stats");p->addChild(node,10);
                auto size=CCDirector::sharedDirector()->getWinSize();
                float cx=size.width*.5f,cy=atTop?size.height-14:14;
                roundedAsset(node,"hm-accent.png"_spr,cx,cy,254,20,7,{12,9,16});
                text(node,"Attempts  "+std::to_string(lab.stats.attempts)+"     Best  "+hx::decimal(lab.record,1)+"%     "+
                    (lab.inPractice?"Practice  "+hx::clockText(lab.practiceElapsed,true):"Run  "+hx::clockText(lab.stats.current.time,true)),
                    cx,cy,8,colour(cardColour),false,240,true);
            }
        }
        if(hidden!=lab.on(hx::HidePauseScreen)){
            hidden=!hidden;
            if(p->m_uiHidden!=hidden)p->onToggleUI(nullptr);
        }
    }
};
