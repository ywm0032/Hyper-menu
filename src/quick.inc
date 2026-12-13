void applySettings(PlayLayer*);
enum class Quick { Restart, Practice, Pause, Speed, Step, Faster, Slower, Finish, Full };
std::string flipTool(int i){
    auto& cfg=lab.cfg;
    auto prev=cfg.enabled;auto paused=cfg.suspended;
    auto note=cfg.toggle(i);
    if(i==hx::InputMarks)for(auto& h:lab.overlays.marks)h.clear();
    if(i==hx::BoxTrail)for(auto& h:lab.overlays.boxes)h.reset();
    for(int j=0;j<hx::Tools;++j)if(cfg.enabled[j]!=prev[j]||cfg.suspended[j]!=paused[j])lab.persist(j);
    applySettings(lab.owner);
    lab.cheat=hx::specs[i].title;lab.fire(cfg.enabled[i]?"onCheatEnabled":"onCheatDisabled");
    return note;
}
bool confirmAction(Quick action){
    if(!lab.owner)return true;
    bool practice=action==Quick::Practice;
    if(!practice&&action!=Quick::Restart&&action!=Quick::Full)return true;
    auto tool=practice?hx::ConfirmPractice:hx::ConfirmRestart;
    if(!lab.on(tool))return true;
    double now=nowSeconds();
    if(lab.confirm==int(action)&&now<=lab.deadline){lab.confirm=-1;return true;}
    lab.confirm=int(action);lab.deadline=now+lab.opt(tool).n("window",2,1,5);
    toast(practice?"Repeat to switch practice":"Repeat to restart",Notice::Warning);
    return false;
}
void queueQuick(Quick action){
    auto l=lab.owner;if(!l)return;
    if(!confirmAction(action))return;
    if(action==Quick::Speed){
        auto note=flipTool(hx::Speed);
        toast(note.empty()?lab.cfg.enabled[hx::Speed]?"Speedhack enabled":"Speedhack disabled":note,Notice::Info);return;
    }
    if(action==Quick::Slower||action==Quick::Faster){
        auto& opt=lab.cfg.opt[hx::Speed];double step=opt.n("step",.05,.01,1);
        double factor=std::clamp(opt.n("factor",1)+(action==Quick::Faster?step:-step),.1,4.);
        opt.set("factor",factor);lab.persist(hx::Speed);toast("Speed   "+hx::decimal(factor,2)+"x",Notice::Info);return;
    }
    if(action==Quick::Step){
        if(lab.on(hx::Step))lab.frameSteps=int(lab.opt(hx::Step).n("count",1,1,60));
        else toast("Enable Frame Stepper in practice",Notice::Info);
        return;
    }
    lab.shortcutAction=int(action);
    if(l->m_isPaused)toast("Runs when you resume",Notice::Info);
}
void releaseSpeed(){
    if(!lab.speedHeld)return;
    lab.speedHeld=false;
    applySettings(lab.owner);
}
struct FloatingControls {
    struct Slot {CCNodeRGBA* face;Quick action;CCRect bounds;};
    std::vector<Slot> slots;
    CCTouch* touch=nullptr;int held=-1,revision=-1;
    double start=0;bool fired=false;
    void clear(){
        for(auto const& s:slots)s.face->removeFromParent();
        slots.clear();held=-1;touch=nullptr;
    }
    void update(CCNode* area,bool reset){
        if(reset||revision!=appearanceRevision){
            if(reset){slots.clear();touch=nullptr;held=-1;}else clear();
            revision=appearanceRevision;
            auto& a=lab.shortcuts;if(!a.yes("float"))return;
            std::array<const char*,4> keys={"restartOn","practiceOn","pauseOn","speedOn"};
            std::array<const char*,4> icons={"hm-reset.png"_spr,"hm-shield.png"_spr,"hm-stop.png"_spr,"hm-gauge.png"_spr};
            float side=float(24*a.n("size",1,.65,1.65)),gap=side+.18f*side;
            int count=0;for(auto key:keys)if(a.yes(key,true))++count;
            float total=std::max(0,count-1)*gap;
            float x=side/2+4+(440-side-8)*float(a.n("x",3,0,100)/100);
            float y=side/2+4+total+(245-side-8-total)*float(a.n("y",50,0,100)/100);
            for(int i=0;i<4;++i)if(a.yes(keys[i],true)){
                auto face=CCNodeRGBA::create();face->setCascadeOpacityEnabled(true);
                face->setPosition({x,y});area->addChild(face,95);
                roundedAsset(face,"hm-accent.png"_spr,0,0,side,side,side*.28f,colour(a.color("back",0x8822c8)));
                asset(face,icons[i],0,0,side*.58f,side*.58f,colour(a.color("tint")),255,2);
                face->setOpacity(GLubyte(255*a.n("alpha",.9,.2,1)));
                slots.push_back({face,Quick(i),CCRect(x-side/2,y-side/2,side,side)});y-=gap;
            }
        }
        if(held>=0&&!fired&&lab.owner&&!lab.owner->m_isPaused&&lab.shortcuts.yes("hold")&&nowSeconds()-start>=.45){
            fired=true;queueQuick(slots[held].action);
        }
    }
    bool begin(CCTouch* t,CCPoint p){
        if(touch)return false;
        for(int i=0;i<int(slots.size());++i)if(slots[i].bounds.containsPoint(p)){
            touch=t;held=i;start=nowSeconds();fired=false;
            if(!lab.reduced&&lab.menu.yes("pop",true)){
                auto face=slots[i].face;face->stopAllActions();
                face->runAction(CCEaseBackOut::create(CCScaleTo::create(.18f,1.16f)));
            }
            return true;
        }
        return false;
    }
    void lift(bool cancel){
        if(held<0)return;
        auto s=slots[held];held=-1;touch=nullptr;
        s.face->stopAllActions();s.face->runAction(CCScaleTo::create(lab.reduced?0.f:.14f,1));
        if(!cancel&&!fired&&(!lab.shortcuts.yes("hold")||nowSeconds()-start>=.45))queueQuick(s.action);
    }
};
