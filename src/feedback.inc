// Observe touches without swallowing them. The gameplay dispatcher and
// floating controls receive exactly the same touches with this layer installed.
class HyperTouchFeedback final:public CCLayer {
    struct Stroke {CCPoint a,b;double time;};
    CCDrawNode* drawing=nullptr;
    std::map<CCTouch*,CCPoint> points;
    std::deque<Stroke> strokes;
    bool drawn=false;
    bool accepting()const{
        return lab.owner==getParent()&&lab.owner&&!lab.owner->m_isPaused&&!lab.menuOpen&&
               (lab.on(hx::TouchDots)||lab.on(hx::PaintInput));
    }
public:
    static void mount(PlayLayer* game){
        auto v=new HyperTouchFeedback;
        if(!v->init()){delete v;return;}
        v->autorelease();v->setTouchEnabled(true);v->drawing=CCDrawNode::create();v->addChild(v->drawing);
        game->addChild(v,96);v->scheduleUpdate();
    }
    void registerWithTouchDispatcher()override{
        CCDirector::sharedDirector()->getTouchDispatcher()->addTargetedDelegate(this,-511,false);
    }
    bool ccTouchBegan(CCTouch* t,CCEvent*)override{
        if(!accepting()||points.size()>=10)return false;
        points[t]=convertToNodeSpace(t->getLocation());return true;
    }
    void ccTouchMoved(CCTouch* t,CCEvent*)override{
        auto it=points.find(t);if(it==points.end())return;
        auto pos=convertToNodeSpace(t->getLocation());
        if(std::hypot(pos.x-it->second.x,pos.y-it->second.y)<.75f)return;
        if(lab.on(hx::PaintInput)){
            if(strokes.size()>=192)strokes.pop_front();
            strokes.push_back({it->second,pos,nowSeconds()});
        }
        it->second=pos;
    }
    void ccTouchEnded(CCTouch* t,CCEvent*)override{points.erase(t);}
    void ccTouchCancelled(CCTouch* t,CCEvent*)override{points.erase(t);}
    void update(float)override{
        if(points.empty()&&strokes.empty()&&!drawn)return;
        drawing->clear();drawn=false;
        if(!accepting()){points.clear();strokes.clear();return;}
        auto now=nowSeconds();auto& a=lab.opt(hx::PaintInput);double fade=a.n("fade",1,.2,5);
        while(!strokes.empty()&&now-strokes.front().time>=fade)strokes.pop_front();
        if(lab.on(hx::PaintInput)){
            auto width=float(a.n("size",3));auto c=a.color("color");
            for(auto& line:strokes)drawing->drawSegment(line.a,line.b,width*.5f,ink(c,lab.reduced?1:1-(now-line.time)/fade));
        }else strokes.clear();
        auto& b=lab.opt(hx::TouchDots);
        if(lab.on(hx::TouchDots))for(auto& entry:points)
            drawing->drawDot(entry.second,float(b.n("size",8)),ink(b.color("color"),b.n("alpha",.65)));
        drawn=!strokes.empty()||!points.empty();
    }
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
