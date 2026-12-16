struct WidgetState{
    CCNodeRGBA* node=nullptr;
    double next=0,born=0;
    std::deque<double> history;
    int lastPhase=-1;
    std::optional<hx::Item> embedded;
    std::optional<hx::TextFrame> textFrame;
    bool painted=false;
    double sample=0;
    bool sampled=false;
    bool visible=false;
};
class HyperOverlay final:public CCLayer {
    int revision=-1,touchID=-1,scrollID=-1;
    FloatingControls floating;
    hx::Layout layout;
    CCTouch* tracked=nullptr;
    float scrollY=0;
    PlayLayer* game=nullptr;
    std::map<int,WidgetState> views;
    CCNodeRGBA *area=nullptr,*screen=nullptr;
    CCNode* stepButton=nullptr;
    double refresh=0;
    bool lastStep=false;
public:
    static HyperOverlay* mount(CCNode* parent,PlayLayer* l){
        auto v=new HyperOverlay;
        if(!v->init()){delete v;return nullptr;}
        v->autorelease();v->game=l;
        v->setID("ywm0032.hyper-menu/overlay");v->setTouchEnabled(true);
        v->area=CCNodeRGBA::create();v->screen=CCNodeRGBA::create();
        v->addChild(v->screen);v->addChild(v->area,1);parent->addChild(v,97);v->scheduleUpdate();return v;
    }
    void onExit()override{
        floating.lift(true);touchID=scrollID=-1;tracked=nullptr;
        CCLayer::onExit();
    }
    void registerWithTouchDispatcher()override{CCDirector::sharedDirector()->getTouchDispatcher()->addTargetedDelegate(this,-510,true);}
    bool ccTouchBegan(CCTouch* touch,CCEvent*)override{
        auto scene=CCDirector::sharedDirector()->getRunningScene();
        if(tracked||!game||game!=lab.owner||game->m_isPaused||!scene||scene->getChildByID(PANEL_ID)||
           revision!=lab.journal.revision)return false;
        auto pos=area->convertToNodeSpace(touch->getLocation());
        if(floating.begin(touch,pos))return true;
        if(lastStep&&CCRect(390,36,44,36).containsPoint(pos)){lab.frameSteps=int(lab.opt(hx::Step).n("count",1,1,60));return true;}
        pos=screen->convertToNodeSpace(touch->getLocation());
        hx::Item const* top=nullptr;int z=-51;
        for(auto const& it:lab.journal.project.items){
            auto match=views.find(it.id);
            if(match==views.end()||!match->second.visible||it.kind!=hx::Component)continue;
            auto type=it.type();if(type!="Button"&&type!="Toggle"&&type!="Slider")continue;
            auto b=layout.at(it.id);
            if(!match->second.node||!match->second.node->getScale()||match->second.node->getOpacity()==0)continue;
            if(b.clip&&!layout.at(b.clip).contains(pos.x,pos.y))continue;
            auto local=match->second.node->convertToNodeSpace(touch->getLocation());
            if(CCRect(0,0,b.w,b.h).containsPoint(local)&&int(it.n("z"))>=z){z=int(it.n("z"));top=&it;}
        }
        if(top){
            auto& it=*top;auto type=it.type();auto b=layout.at(it.id);
            auto local=views.at(it.id).node->convertToNodeSpace(touch->getLocation());
            if(auto var=lab.journal.project.find(it.link("variable"));var&&var->kind==hx::Variable){
                auto name=var->title();
                double val=type=="Slider"?std::lerp(it.n("min"),it.n("max",100),double(local.x/b.w)):!lab.vars.yes(name);
                lab.events.overrides.set(name,val);lab.vars.set(name,val);lab.dirty=true;
            }
            if(auto event=lab.journal.project.find(it.link("event")))lab.events.queue(*event,lab.vars,nowSeconds());
            touchID=type=="Slider"?it.id:-1;tracked=touch;return true;
        }
        for(auto const& [id,offset]:layout.scroll){
            auto b=layout.at(id);
            if(b.extent>0&&views.contains(id)&&views.at(id).visible&&b.contains(pos.x,pos.y)){
                tracked=touch;scrollID=id;scrollY=pos.y;return true;
            }
        }
        return false;
    }
    void ccTouchMoved(CCTouch* t,CCEvent*)override{
        if(!t)return;
        if(t==floating.touch){
            if(floating.held>=0&&floating.held<int(floating.slots.size())&&
               !floating.slots[floating.held].bounds.containsPoint(area->convertToNodeSpace(t->getLocation())))floating.lift(true);
            return;
        }
        if(t!=tracked||revision!=lab.journal.revision||!game||game!=lab.owner||game->m_isPaused)return;
        if(scrollID>=0){
            float y=screen->convertToNodeSpace(t->getLocation()).y;
            layout.shift(scrollID,y-scrollY);scrollY=y;return;
        }
        auto item=lab.journal.project.find(touchID);if(!item||!views.contains(touchID))return;
        auto var=lab.journal.project.find(item->link("variable"));if(!var||var->kind!=hx::Variable)return;
        auto node=views.at(touchID).node;if(!node||!node->getScale())return;
        auto b=layout.at(touchID);if(!(b.w>0))return;
        double p=node->convertToNodeSpace(t->getLocation()).x/b.w;lab.dirty=true;
        lab.events.overrides.set(var->title(),std::lerp(item->n("min"),item->n("max",100),std::clamp(p,0.,1.)));
    }
    void ccTouchEnded(CCTouch* t,CCEvent*)override{if(t==floating.touch)floating.lift(false);if(t==tracked){touchID=scrollID=-1;tracked=nullptr;}}
    void ccTouchCancelled(CCTouch* t,CCEvent* e)override{if(t==floating.touch)floating.lift(true);else ccTouchEnded(t,e);}
    void update(float)override{
        if(game&&lab.owner!=game)return;
        // Completion effects can stop the game's physics ticks. Keep the
        // protected reset available on this independently scheduled layer.
        if(game&&lab.restartFull&&lab.restartAt>=0&&!game->m_isPaused&&nowSeconds()>=lab.restartAt){
            lab.restartAt=-1;lab.restartFull=false;game->resetLevelFromStart();return;
        }
        auto& doc=lab.journal.project;auto now=nowSeconds();
        auto view=displayGeometry();
        bool change=revision!=lab.journal.revision||view.w!=layout.view.w||view.h!=layout.view.h||view.scale!=layout.view.scale;
        if(change){
            floating.lift(true);floating.clear();tracked=nullptr;touchID=scrollID=-1;
            area->removeAllChildrenWithCleanup(true);screen->removeAllChildrenWithCleanup(true);
            area->setScale(view.scale);area->setPosition({(view.w-440)*view.scale*.5f,(view.h-245)*view.scale*.5f});
            screen->setScale(view.scale);layout.build(doc,view);
            views.clear();stepButton=nullptr;revision=lab.journal.revision;
        }
        if(game){
            if(!change&&game->m_isPaused)floating.lift(true);
            floating.update(area,change);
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
                auto q=doc.find(item.link("parent"));
                for(int depth=0;show&&q&&depth<8;++depth){
                    auto copy=*q;
                    if(auto p=lab.events.state.find(q->id);p!=lab.events.state.end())
                        for(auto const& [k,value]:p->second.props.data)copy.put(k,value);
                    show=shouldShow(copy,game);q=doc.find(q->link("parent"));
                }
                if(show&&!v.visible)v.born=now;
                v.visible=show;
                v.next=now+obj.n("interval",150,50,5000)/1000;
                if(v.node)v.node->setVisible(show);
            }
            if(!v.visible)continue;
            if(!v.node)v.embedded=hx::inlineAnimation(item);
            auto animation=doc.find(patch.animation?patch.animation:item.link("animation"));
            bool waitForEvent=item.link("event")!=0;
            if(!animation)if(auto h=doc.find(item.link("hud"))){
                animation=doc.find(h->link("animation"));
                if(animation&&h->link("event"))waitForEvent=true;
            }
            if(!animation&&v.embedded)animation=&*v.embedded;
            hx::Pose pose;
            if(animation&&animation->kind==hx::Animation&&animation->visible()&&!patch.stopped&&(!waitForEvent||patch.start>=0))
                pose=hx::pose(*animation,now-(patch.start>=0?patch.start:v.born),lab.reduced);
            auto phase=pose.type||pose.count||pose.tint>=0?int(pose.progress*30):0;
            due|=v.lastPhase!=phase;v.lastPhase=phase;
            auto b=layout.at(item.id);
            if(!v.node){
                v.node=CCNodeRGBA::create();v.node->setCascadeOpacityEnabled(true);
                v.node->setContentSize({b.w,b.h});v.node->setAnchorPoint({.5,.5});v.node->ignoreAnchorPointForPosition(false);
                int z=int(item.n("z",0,-50,50));
                if(b.clip){
                    auto clip=layout.at(b.clip);
                    auto frame=RailViewport::create(CCRect(clip.x,clip.y,clip.w,clip.h));
                    screen->addChild(frame,z);frame->addChild(v.node);
                }else screen->addChild(v.node,z);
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
                if(obj.type()=="Progress bar"&&obj.yes("smooth")&&!lab.reduced){
                    auto source=obj.get("value","progress");
                    if(source.starts_with('{')&&source.ends_with('}'))source=source.substr(1,source.size()-2);
                    hx::Expression expr(lab.vars,source);double target=hx::number(expr.evaluate());
                    v.sample=v.sampled?std::lerp(v.sample,target,.56):target;
                    v.sampled=true;obj.set("value",v.sample);
                }
                // A static image, icon, or panel should retain its native nodes throughout an attempt.
                bool dynamic=obj.type()=="Graph"||obj.type()=="Progress bar"||obj.type()=="Toggle"||obj.type()=="Slider"||
                    obj.type()=="Text"||obj.type()=="Button"||pose.tint>=0;
                bool repaint=dynamic||!v.painted||lab.dirty;
                if(obj.type()=="Text"||obj.type()=="Button"){
                    hx::TextFrame current(formatWidget(obj,lab.vars),pose);
                    repaint=!v.textFrame||!current.sameAs(*v.textFrame);
                    if(repaint)v.textFrame=std::move(current);
                }
                if(repaint){
                    v.node->removeAllChildrenWithCleanup(true);
                    paintWidget(v.node,obj,lab.vars,pose,v.history,v.textFrame?&v.textFrame->rich:nullptr);
                    v.painted=true;
                }
            }
            v.node->setPosition({b.x+b.w/2+float(pose.x+patch.props.n("dx")),b.y+b.h/2+float(pose.y+patch.props.n("dy"))});
            v.node->setOpacity(GLubyte(pose.alpha*255));v.node->setScale(float(pose.scale*patch.props.n("scale",item.n("scale",1,.1,4),.1,4)));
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
