struct WidgetState{
    CCNodeRGBA* node=nullptr;
    double next=0,born=0;
    std::deque<double> history;
    int lastPhase=-1;
    bool visible=false;
};
class HyperOverlay final:public CCLayer {
    int revision=-1,touchID=-1;
    PlayLayer* game=nullptr;
    std::map<int,WidgetState> views;
    CCNodeRGBA* area=nullptr;
    CCNode* stepButton=nullptr;
    double refresh=0;
    bool lastStep=false;
public:
    static HyperOverlay* mount(CCNode* parent,PlayLayer* l){
        auto v=new HyperOverlay;
        if(!v->init()){delete v;return nullptr;}
        v->autorelease();v->game=l;
        v->setID("ywm0032.hyper-menu/overlay");v->setTouchEnabled(true);
        auto s=CCDirector::sharedDirector()->getWinSize();
        v->area=CCNodeRGBA::create();v->area->setScale(std::min(s.width/440,s.height/245));
        v->area->setPosition({(s.width-440*v->area->getScale())/2,(s.height-245*v->area->getScale())/2});
        v->addChild(v->area);parent->addChild(v,97);v->scheduleUpdate();return v;
    }
    void onExit()override{
        touchID=-1;
        if(game&&lab.owner==game){
            lab.finish();lab.remember();musicSettings(nullptr);
            lab.nearby.clear();lab.owner=nullptr;lab.resolve(nullptr);frameLimit(false);
        }
        CCLayer::onExit();
    }
    void registerWithTouchDispatcher()override{CCDirector::sharedDirector()->getTouchDispatcher()->addTargetedDelegate(this,-510,true);}
    bool ccTouchBegan(CCTouch* touch,CCEvent*)override{
        if(!game||game!=lab.owner||game->m_isPaused||CCDirector::sharedDirector()->getRunningScene()->getChildByID(PANEL_ID))return false;
        auto pos=area->convertToNodeSpace(touch->getLocation());
        if(lastStep&&CCRect(390,36,44,36).containsPoint(pos)){lab.frameSteps=int(lab.opt(hx::Step).n("count",1,1,60));return true;}
        for(auto const& it:lab.journal.project.items){
            auto match=views.find(it.id);
            if(match==views.end()||!match->second.visible||it.kind!=hx::Component)continue;
            auto type=it.type();if(type!="Button"&&type!="Toggle"&&type!="Slider")continue;
            auto b=hudBox(it);
            if(!CCRect(b.x,b.y,b.w,b.h).containsPoint(pos))continue;
            if(auto var=lab.journal.project.find(it.link("variable"));var&&var->kind==hx::Variable){
                auto name=var->title();
                double val=type=="Slider"?std::lerp(it.n("min"),it.n("max",100),double((pos.x-b.x)/b.w)):!lab.vars.yes(name);
                lab.events.overrides.set(name,val);lab.vars.set(name,val);lab.dirty=true;
            }
            if(auto event=lab.journal.project.find(it.link("event")))lab.events.queue(*event,lab.vars,nowSeconds());
            touchID=type=="Slider"?it.id:-1;return true;
        }
        return false;
    }
    void ccTouchMoved(CCTouch* t,CCEvent*)override{
        auto item=lab.journal.project.find(touchID);if(!item)return;
        auto var=lab.journal.project.find(item->link("variable"));if(!var||var->kind!=hx::Variable)return;
        auto b=hudBox(*item);double p=(area->convertToNodeSpace(t->getLocation()).x-b.x)/b.w;
        lab.events.overrides.set(var->title(),std::lerp(item->n("min"),item->n("max",100),std::clamp(p,0.,1.)));
    }
    void ccTouchEnded(CCTouch*,CCEvent*)override{touchID=-1;}
    void ccTouchCancelled(CCTouch*,CCEvent*)override{touchID=-1;}
    void update(float)override{
        if(game&&lab.owner!=game)return;
        auto& doc=lab.journal.project;auto now=nowSeconds();
        bool change=revision!=lab.journal.revision;
        if(change){area->removeAllChildrenWithCleanup(true);views.clear();stepButton=nullptr;revision=lab.journal.revision;}
        if(game){
            lastStep=lab.on(hx::Step);
            if(!stepButton&&lastStep){
                stepButton=CCNode::create();addChildButton();
            }
            if(stepButton)stepButton->setVisible(lastStep);
        }
        if(doc.items.empty())return;
        if(now>=refresh||lab.dirty||change){
            auto slow=now-lab.lastSample>=1||change;
            sampleVariables(game,slow);if(slow)lab.lastSample=now;
            refresh=now+.05;
            auto old=lab.autoHud;lab.autoHud=0;
            for(auto const& p:doc.items)if(p.kind==hx::Preset&&p.visible()&&p.yes("auto")&&p.link("hud")&&
                hx::condition(lab.vars,p.get("condition","practice == 1"))){
                auto h=doc.find(p.link("hud"));if(!h||h->kind!=hx::Hud||!h->visible())continue;
                lab.autoHud=h->id;lab.vars.put("hyper.preset",p.title());break;
            }
            if(old!=lab.autoHud){
                lab.dirty=true;
                if(!lab.autoHud){
                    auto h=doc.find(lab.events.hud);lab.vars.put("hyper.preset",h?h->title():"Default");
                }
            }
        }
        lab.runEvents(now);
        int count=0;
        for(auto const& item:doc.items){
            if(!item.drawable()||(!game&&item.get("visibility")!="Editor"))continue;
            if(++count>40)break;
            auto& v=views[item.id];auto& patch=lab.events.state[item.id];
            bool due=now>=v.next||lab.dirty||change;
            if(due){
                auto obj=item;
                for(auto const& [k,value]:patch.props.data)obj.put(k,value);
                bool show=shouldShow(obj,game);
                if(show&&!v.visible)v.born=now;
                v.visible=show;
                v.next=now+obj.n("interval",150,50,5000)/1000;
                if(v.node)v.node->setVisible(show);
            }
            if(!v.visible)continue;
            auto animation=doc.find(patch.animation?patch.animation:item.link("animation"));
            if(!animation)if(auto h=doc.find(item.link("hud")))animation=doc.find(h->link("animation"));
            hx::Pose pose;
            if(animation&&animation->kind==hx::Animation&&animation->visible()&&!patch.stopped&&(!item.link("event")||patch.start>=0))
                pose=hx::pose(*animation,now-(patch.start>=0?patch.start:v.born),lab.reduced);
            auto b=hudBox(item);
            if(auto parent=doc.find(item.link("parent"));parent&&parent->drawable()){
                auto p=hudBox(*parent);b.x+=p.x;b.y=p.y+p.h-b.h-float(item.n("y",8));
            }
            if(!v.node){
                v.node=CCNodeRGBA::create();v.node->setCascadeOpacityEnabled(true);
                v.node->setContentSize({b.w,b.h});v.node->setAnchorPoint({.5,.5});v.node->ignoreAnchorPointForPosition(false);
                area->addChild(v.node,int(item.n("z",0,-50,50)));
            }
            if(due){
                auto obj=item;
                for(auto const& [k,value]:patch.props.data)obj.put(k,value);
                if(obj.type()=="Graph"){
                    hx::Expression expression(lab.vars,obj.get("value","fps"));
                    auto n=hx::number(expression.evaluate());
                    if(obj.yes("smooth")&&!v.history.empty())n=std::lerp(v.history.back(),n,.35);
                    v.history.push_back(n);
                    auto len=size_t(std::clamp(obj.n("history",10)*1000/obj.n("interval",150,50,5000),2.,300.));
                    while(v.history.size()>len)v.history.pop_front();
                }
                if(obj.type()=="Slider"||obj.type()=="Toggle")
                    if(auto ref=doc.find(item.link("variable"));ref&&ref->kind==hx::Variable)obj.put("value",ref->title());
                v.node->removeAllChildrenWithCleanup(true);paintWidget(v.node,obj,lab.vars,pose,v.history);
            }
            v.node->setPosition({b.x+b.w/2+float(pose.x),b.y+b.h/2+float(pose.y)});
            v.node->setOpacity(GLubyte(pose.alpha*255));v.node->setScale(float(pose.scale*item.n("scale",1,.1,4)));
            v.node->setRotation(float(item.n("rotation")+pose.angle));
        }
        lab.dirty=false;
    }
    void addChildButton(){
        area->addChild(stepButton,90);
        roundedAsset(stepButton,"hm-accent.png"_spr,412,54,36,26,7,tint(accent()));
        asset(stepButton,"hm-play.png"_spr,412,54,16,16);
    }
};
