constexpr char PLAY_INK[]="ywm0032.hyper-menu/play-ink";
constexpr char WORLD_INK[]="ywm0032.hyper-menu/world-ink";
constexpr char PLAY_REPORT[]="ywm0032.hyper-menu/readout";
inline bool enabled(int t){return lab.owner&&lab.on(t)&&!(lab.menuOpen&&lab.menu.yes("suspend",true));}
void applySettings(PlayLayer* l){
    lab.resolve(l);updateProtection(l);lab.musicSync=true;
    frameLimit(l!=nullptr);musicSettings(l);
    if(!l||!l->m_player1)return;
    if(lab.on(hx::Freeze))lab.frozen=l->m_player1->getPosition();
    if(lab.deadAt<0&&!lab.on(hx::AutoRestart)&&!lab.on(hx::Section)&&!lab.on(hx::Noclip)&&!lab.restartFull)lab.restartAt=-1;
    if(!enabled(hx::Step))lab.frameSteps=0;
    if(!enabled(hx::Speed))lab.speed=1;
    if(!enabled(hx::ClockRate))lab.clock={};
}
void syncMode(PlayLayer* l){
    auto p=l->m_player1;
    if(gameMode(p)!=lab.mode){
        lab.resolve(l);updateProtection(l);lab.fire("onGamemodeChange");
    }
    if(p->m_isUpsideDown!=lab.lastUpsideDown){lab.lastUpsideDown=p->m_isUpsideDown;lab.fire("onGravityChange");}
    if(p->m_playerSpeed!=lab.lastSpeed){lab.lastSpeed=p->m_playerSpeed;lab.fire("onSpeedChange");}
}
CCDrawNode* canvasFor(CCNode* parent,const char* key,int z){
    auto d=static_cast<CCDrawNode*>(parent->getChildByID(key));
    if(!d){d=CCDrawNode::create();d->setID(key);parent->addChild(d,z);}
    d->clear();return d;
}
void plotBox(CCDrawNode* d,CCPoint p,float w,float h,float angle,int color,float opacity,float stroke){
    if(!std::isfinite(w)||!std::isfinite(h)||!std::isfinite(angle)||w<.1f||h<.1f||w>5000||h>5000)return;
    float c=std::cos(angle),s=std::sin(angle);
    CCPoint q[4];int i=0;
    for(auto v:{CCPoint(-w/2,-h/2),CCPoint(w/2,-h/2),CCPoint(w/2,h/2),CCPoint(-w/2,h/2)})
        q[i++]=CCPoint(p.x+v.x*c-v.y*s,p.y+v.x*s+v.y*c);
    d->drawPolygon(q,4,ink(color,opacity),stroke*.5f,ink(color));
}
void worldFeatures(PlayLayer* l,double now){
    using namespace hx;
    auto p=l->m_player1;auto parent=l->m_objectLayer;
    if(!parent||!p)return;
    auto& r=lab.stats.current;auto point=p->getPosition();
    bool pause=enabled(PauseDeath)&&lab.deadAt>=0;
    bool wave=enabled(WaveTrail)&&p->m_isDart;
    bool boxes=enabled(Boxes)||enabled(TestBox);
    bool death=enabled(DeathFX)&&lab.deadAt>=0;
    if(!boxes&&!pause&&!enabled(BoxTrail)&&!enabled(Trail)&&!wave&&!enabled(Ghost)&&!death){
        if(auto old=parent->getChildByID(WORLD_INK))old->removeFromParent();
        return;
    }
    auto d=canvasFor(parent,WORLD_INK,9999);
    if(boxes){
        auto& a=lab.opt(Boxes);auto& b=lab.opt(TestBox);
        float size=30*p->m_vehicleSize*float(enabled(TestBox)?b.n("player",1):1);
        float stroke=float(a.n("stroke",1)),fill=float(a.n("fill",.12));
        bool rotate=a.yes("rotated");
        plotBox(d,point,size,size,rotate?-p->getRotation()*.017453f:0,a.color("player",0x69ff89),fill,stroke);
        if(lab.nearby.empty()&&l->m_objects){
            for(auto obj:CCArrayExt<GameObject>(l->m_objects)){
                if(!obj||obj->m_isDecoration||obj->m_isTrigger||!std::isfinite(obj->getPositionX()))continue;
                lab.nearby.emplace_back(obj->getPositionX(),obj);
            }
            std::sort(lab.nearby.begin(),lab.nearby.end(),[](auto& x,auto& y){return x.first<y.first;});
        }
        float range=a.yes("near",true)?180.f:700.f;
        int count=0;
        auto first=std::lower_bound(lab.nearby.begin(),lab.nearby.end(),point.x-range,[](auto& x,float y){return x.first<y;});
        for(auto it=first;it!=lab.nearby.end()&&it->first<=point.x+range&&count<180;++it){
            auto obj=it->second.data();auto pos=obj->getPosition();
            if(std::abs(pos.y-point.y)>range||obj->m_isDisabled||!obj->isVisible())continue;
            auto kind=int(obj->m_objectType);
            int c=kind==2||obj->m_slopeIsHazard?a.color("hazard"):kind==0||kind==25||kind==21?a.color("solid"):
                (kind>=11&&kind<=13)||kind==29||kind==32||(kind>=35&&kind<=38)?a.color("orb"):a.color("portal");
            auto bounds=obj->getObjectRect();
            float scale=float(enabled(TestBox)?b.n("object",1):1);
            float w=scale*bounds.size.width,h=scale*bounds.size.height;
            if(enabled(TestBox)&&b.yes("test",true)&&std::abs(pos.x-point.x)<(w+size)/2&&std::abs(pos.y-point.y)<(h+size)/2)c=0xffb133;
            plotBox(d,pos,w,h,rotate?-obj->getRotation()*.017453f:0,c,fill,stroke);++count;
        }
    }
    if(enabled(Trail)||wave||enabled(BoxTrail)||(pause&&lab.opt(PauseDeath).yes("trail",true))){
        int n=wave?WaveTrail:enabled(BoxTrail)||pause?BoxTrail:Trail;
        auto& a=lab.opt(n);int length=int(a.n("length",wave?70:20,1,100));
        CCPoint prev=point;
        for(int i=0;i<std::min<int>(int(r.path.size()),length);++i){
            auto& q=r.path[r.path.size()-1-i];CCPoint next{float(q.x),float(q.y)};
            float alpha=1-i/float(length);
            if(n==BoxTrail){
                int c=q.state==2?a.color("collision"):q.state?a.color("click"):a.color("release");
                float alpha2=float(a.n("opacity",.5))*(a.yes("fade",true)?alpha:1);
                rect(d,next.x-10,next.y-10,20,20,1,ink(c,alpha2*.15),ink(c,alpha2));
            }else if(prev.x!=next.x||prev.y!=next.y){
                int c=a.color("color");float thick=1.8f;
                if(wave){
                    double phase=(lab.reduced?0:now*a.n("speed",1))+i*.08;
                    if(a.yes("rainbow")){
                        auto channel=[&](double v){return int(128+126*std::sin(phase+v));};
                        c=channel(0)*65536+channel(2.094)*256+channel(4.189);
                    }else c=blend(c,a.color("second"),.5+.5*std::sin(phase));
                    thick=float(a.n("thickness",2));if(a.yes("solid",true))alpha=1;
                }else alpha*=float(std::max(0.,1-(r.time-q.t)/a.n("fade",.6,.01,10)));
                d->drawSegment(prev,next,thick,ink(c,alpha));
            }
            prev=next;
        }
    }
    if(enabled(Ghost))if(auto ghost=lab.stats.best.at(r.time)){
        auto& a=lab.opt(Ghost);rect(d,float(ghost->x)-12,float(ghost->y)-12,24,24,4,ink(a.color("color"),a.n("opacity",.45)));
    }
    if(death&&!lab.reduced){
        auto& a=lab.opt(DeathFX);float t=float((now-lab.deadAt)*1000/a.n("duration",400,100,2000));
        int count=int(a.n("amount",16,2,48));
        if(t<=1)for(int i=0;i<count;++i){
            float angle=i*6.28318f/count,radius=t*(32+8*(i%4));
            d->drawDot({lab.collision.x+radius*std::cos(angle),lab.collision.y+radius*std::sin(angle)-20*t*t},2.5f,ink(a.color("color"),1-t));
        }
    }
}
void readout(PlayLayer* l,double now){
    using namespace hx;
    auto size=CCDirector::sharedDirector()->getWinSize();auto& s=lab.stats;
    auto& a=lab.opt(Noclip);double elapsed=now-lab.contactAt,duration=a.n("duration",320)/1000;
    bool tintOn=enabled(Noclip)&&a.yes("tint",true)&&elapsed<duration;
    bool burst=enabled(Restart)&&lab.opt(Restart).yes("animate")&&!lab.reduced&&now-lab.flashAt<.22;
    if(tintOn||burst||enabled(Progress)||enabled(Stability)||enabled(FrameTime)){
        auto d=canvasFor(l,PLAY_INK,94);
        if(tintOn||burst){
            double alpha=tintOn?a.n("opacity",.32)*(a.yes("fade",true)&&!lab.reduced?1-elapsed/duration:1):.45*(1-(now-lab.flashAt)/.22);
            rect(d,0,0,size.width,size.height,0,ink(tintOn?a.color("color"):0,alpha));
        }
        if(enabled(Progress)){
            auto& v=lab.opt(Progress);float w=float(std::min<double>(size.width,v.n("width",220)));
            float h=float(v.n("height",7)),r=float(v.n("radius",3));
            float x=std::clamp(float((size.width-w)/2+v.n("x")),0.f,size.width-w);
            float y=std::clamp(size.height-h/2-float(v.n("y",14)),0.f,size.height-h);
            rect(d,x,y,w,h,r,ink(v.color("bg"),v.n("opacity")));
            rect(d,x,y,w*float(lab.previousProgress/100),h,r,ink(v.color("color"),v.n("opacity")));
        }
        if(enabled(Stability))chart(d,s.rates,9,12,110,32,0xbb83ff,{});
        if(enabled(FrameTime))chart(d,s.frames,enabled(Stability)?125:9,12,110,32,0x64e3ff,{});
    }else if(auto d=l->getChildByID(PLAY_INK))d->removeFromParent();
    if(lab.events.until>now){toast(lab.events.notice,Notice::Info);lab.events.until=0;}
    if(now<lab.nextReport)return;
    lab.nextReport=now+.12;
    if(auto old=l->getChildByID(PLAY_REPORT))old->removeFromParent();
    if(!lab.cfg.count)return;
    bool display=lab.restartAt>=0||(enabled(PauseDeath)&&lab.deadAt>=0)||(enabled(Adaptive)&&lab.budget);
    for(int t:{Noclip,Section,Stability,FrameTime,Memory,Profiler,Progress})display|=enabled(t);
    for(int t=Collision;t<=Challenge;++t)display|=enabled(t);
    display|=enabled(Speed)&&lab.opt(Speed).yes("meter",true);
    if(!display)return;
    auto root=CCNode::create();root->setID(PLAY_REPORT);l->addChild(root,103);
    float y=size.height-33;
    auto row=[&](std::string const& v){
        if(y<34)return;
        text(root,v,size.width-129,y,8,white,true,124,true);y-=11;
    };
    if(enabled(Noclip)){
        if(a.yes("counter",true))row("Noclip deaths   "+decimal(s.current.clips));
        if(a.yes("accuracy",true))row("Accuracy   "+decimal(s.current.accuracy(),2)+"%");
    }
    if(enabled(Speed)&&lab.opt(Speed).yes("meter",true))row("Speed   "+decimal(lab.speed,2)+"x");
    if(enabled(Section))row("Section   "+decimal(s.sections)+" / "+lab.opt(Section).get("goal"));
    if(enabled(Challenge))row("Streak   "+decimal(s.successes)+" / "+lab.opt(Challenge).get("goal"));
    if(enabled(Stability))row("FPS   "+decimal(s.low,0)+" / "+decimal(s.average,0)+" / "+decimal(s.maximum,0));
    if(enabled(FrameTime))row(decimal(s.ms,2)+" ms    Spikes   "+decimal(s.spikes));
    if(enabled(Memory))row("Memory   "+decimal(lab.memory,1)+" MB");
    if(enabled(Profiler))row("Update   "+decimal(lab.updateCost,2)+" ms");
    if(enabled(PauseDeath)&&lab.deadAt>=0&&lab.opt(PauseDeath).yes("show",true))row("Object   "+decimal(s.collisionID));
    if(enabled(Progress)&&lab.opt(Progress).yes("percent",true))row(decimal(lab.previousProgress,2)+"%");
    if(lab.restartAt>=0&&lab.restartAt>now)row("Restart   "+decimal(lab.restartAt-now,1)+" s");
    if(enabled(Adaptive)&&lab.budget)row("Reduced detail");
    if(enabled(Collision))row("Hit #"+decimal(s.collisionID)+"    "+decimal(s.gap,0)+" ms");
    if(enabled(Coach))row(s.report(Coach).front());
    auto bucket=s.bucket(lab.previousProgress);
    if(enabled(Heat))row("Heat   "+decimal(bucket*5)+"%     "+decimal(lab.opt(Heat).get("mode")=="Any"?s.deaths[bucket]:lab.modeDeaths[lab.mode][bucket])+" hits");
    if(enabled(Timeline))row("Held   "+decimal(s.current.held(),3)+" s    "+decimal(s.current.cps())+" CPS");
    if(enabled(Timing)){
        auto timing=s.compare();
        row(timing[2]?"Timing   "+decimal(timing[0],1)+" +/- "+decimal(timing[1],1)+" ms":"Timing   Record two runs");
    }
    if(enabled(Compare))row("Previous   "+decimal(s.previous.progress,1)+"%   Now   "+decimal(lab.previousProgress,1)+"%");
    if(enabled(Modes))row(modeNames[lab.mode]+"    "+decimal(s.hits[lab.mode])+" hits    "+decimal(s.seconds[lab.mode],1)+" s");
    if(enabled(Difficulty))row("Section density   "+decimal(s.density[bucket]+4*s.deaths[bucket]));
    if(enabled(SessionInfo))row("Record   "+decimal(lab.record,2)+"%   Runs   "+decimal(s.attempts));
}
void practiceUpdate(PlayLayer* l,double now){
    using namespace hx;
    auto& s=lab.stats;auto& r=s.current;auto p=l->m_player1;auto pos=p->getPosition();
    if(enabled(Noclip)&&r.clips){
        auto& n=lab.opt(Noclip);
        bool over=(n.n("limit")>0&&r.clips>=n.n("limit"))||r.accuracy()<n.n("minimum");
        if(over&&n.yes("auto",true)&&lab.restartAt<0)lab.restartAt=now;
    }
    if(enabled(AutoRestart)&&lab.restartAt<0){
        auto& a=lab.opt(AutoRestart);
        if((a.n("percent")>0&&lab.previousProgress>=a.n("percent"))||(a.n("seconds")>0&&r.time>=a.n("seconds"))||(a.yes("collision")&&s.touched))
            lab.restartAt=now+a.n("countdown");
    }
    if(p->m_isDead||!l->m_isPracticeMode)return;
    auto& section=lab.opt(Section);
    if(enabled(Section)&&s.sections<section.n("goal",3)&&section.n("end")>section.n("start")){
        if(!lab.sectionStarted&&lab.previousProgress>=section.n("start")&&!lab.cpPending){
            l->queueCheckpoint();lab.cpPending=true;lab.cpTime=r.time;
        }else if(lab.sectionStarted&&lab.previousProgress>=section.n("end")&&lab.restartAt<0){
            ++s.sections;
            if(s.sections<section.n("goal",3))lab.restartAt=now;
            else{lab.events.notice="Section complete";lab.events.until=now+2;}
        }
        if(lab.cpPending&&r.time-lab.cpTime>1)lab.cpPending=false;
    }else if(enabled(AutoCP)){
        auto& a=lab.opt(AutoCP);
        if(r.time-lab.cpTime>=a.n("interval")&&std::hypot(pos.x-lab.checkpoint.x,pos.y-lab.checkpoint.y)>=a.n("spacing")){
            lab.cpTime=r.time;lab.checkpoint=pos;l->queueCheckpoint();
        }
    }
}
// Apply overrides only while visiting the play layer. Restore node properties
// before GD's next simulation step, including properties controlled by triggers.
struct RenderState {
    std::vector<std::pair<CCNode*,bool>> hidden;
    std::vector<std::pair<CCSprite*,ccColor3B>> tints;
    PlayLayer* l;
    unsigned char alpha=255,alpha2=255;bool changed=false;
    float pulse=0;HardStreak* wave=nullptr;
    CCNode* zoomLayer=nullptr;CCPoint savedOrigin{};float zoomX=1,zoomY=1;
    void hide(CCNode* n){if(n&&n->isVisible()){hidden.emplace_back(n,true);n->setVisible(false);}}
    void color(CCSprite* n,ccColor3B c){if(n){tints.emplace_back(n,n->getColor());n->setColor(c);}}
    explicit RenderState(PlayLayer* game):l(game){
        using namespace hx;
        if(!game||game!=lab.owner||!game->m_player1)return;
        auto p=l->m_player1;
        if(enabled(PauseDeath)&&lab.deadAt>=0&&l->m_objectLayer&&!lab.reduced){
            zoomLayer=l->m_objectLayer;savedOrigin=zoomLayer->getPosition();
            zoomX=zoomLayer->getScaleX();zoomY=zoomLayer->getScaleY();
            auto focus=zoomLayer->convertToWorldSpace(lab.collision);
            auto z=float(lab.opt(PauseDeath).n("zoom",1.2,1,2));
            zoomLayer->setScaleX(zoomX*z);zoomLayer->setScaleY(zoomY*z);
            auto after=zoomLayer->convertToWorldSpace(lab.collision);
            if(auto parent=zoomLayer->getParent()){
                auto a=parent->convertToNodeSpace(focus),b=parent->convertToNodeSpace(after);
                zoomLayer->setPosition({savedOrigin.x+a.x-b.x,savedOrigin.y+a.y-b.y});
            }
        }
        if(enabled(Flash)||(enabled(Performance)&&lab.opt(Performance).yes("effects",true)))hide(l->m_flashNode);
        if(enabled(Background))hide(l->m_background);
        if(enabled(Ground)){hide(l->m_groundLayer);hide(l->m_groundLayer2);}
        if(enabled(HideAttempt))hide(l->m_attemptLabel);
        if(enabled(HideBar)){hide(l->m_progressBar);hide(l->m_percentageLabel);}
        if(l->m_uiLayer){
            if(enabled(HidePause))hide(l->m_uiLayer->m_pauseBtn);
            if(enabled(HidePractice))hide(l->m_uiLayer->m_checkpointMenu);
        }
        if(enabled(HidePlayer)){hide(p);hide(l->m_player2);}
        if(enabled(Opacity)||enabled(Transparent)){
            changed=true;alpha=p->getOpacity();if(l->m_player2)alpha2=l->m_player2->getOpacity();
            auto value=GLubyte(enabled(Transparent)?77:lab.opt(Opacity).n("opacity",.65)*255);
            p->setOpacity(value);if(l->m_player2)l->m_player2->setOpacity(value);
        }
        if(enabled(BgTint))color(l->m_background,colour(lab.opt(BgTint).color("color")));
        if(enabled(FloorTint))for(auto g:{l->m_groundLayer,l->m_groundLayer2})if(g){
            auto c=colour(lab.opt(FloorTint).color("color"));color(g->m_ground1Sprite,c);color(g->m_ground2Sprite,c);
        }
        if(enabled(WavePulse)&&p->m_waveTrail){wave=p->m_waveTrail;pulse=wave->m_pulseSize;wave->m_pulseSize=1;}
        if(enabled(Particles)||lab.budget||(enabled(Performance)&&lab.opt(Performance).yes("particles",true))){
            if(p->m_particleSystems)for(auto node:CCArrayExt<CCNode>(p->m_particleSystems))hide(node);
            if(l->m_temporaryParticles)for(auto node:CCArrayExt<CCNode>(l->m_temporaryParticles))hide(node);
        }
    }
    ~RenderState(){
        for(auto& pair:hidden)pair.first->setVisible(pair.second);
        for(auto& pair:tints)pair.first->setColor(pair.second);
        if(changed){l->m_player1->setOpacity(alpha);if(l->m_player2)l->m_player2->setOpacity(alpha2);}
        if(wave)wave->m_pulseSize=pulse;
        if(zoomLayer){zoomLayer->setScaleX(zoomX);zoomLayer->setScaleY(zoomY);zoomLayer->setPosition(savedOrigin);}
    }
};
inline bool suppressDetail(){return enabled(hx::Detail)||lab.budget||(enabled(hx::Performance)&&lab.opt(hx::Performance).yes("deco",true));}
inline bool skipShake(){return enabled(hx::Shake)||lab.budget||(enabled(hx::NoDeath)&&lab.opt(hx::NoDeath).yes("shake")&&lab.deadAt>=0);}
void afterPhysics(PlayLayer* l,double dt,double now){
    using namespace hx;
    if(!l->m_player1||l!=lab.owner||l->m_isPaused)return;
    auto p=l->m_player1;auto& s=lab.stats;
    syncMode(l);
    if(enabled(Freeze)&&!p->m_isDead){
        auto pos=p->getPosition();auto& a=lab.opt(Freeze);
        if(a.yes("x"))pos.x=lab.frozen.x;
        if(a.yes("y")){pos.y=lab.frozen.y;p->m_yVelocity=0;}
        p->setPosition(pos);
    }
    if(!p->m_isDead&&!s.recorded){
        auto raw=double(l->getCurrentPercent());
        double pct=std::isfinite(raw)?std::clamp(raw,0.,100.):0;
        auto pos=p->getPosition();s.current.sample(dt,pct,pos.x,pos.y,s.touched);
        s.seconds[lab.mode]+=dt;if(s.touched)s.inContact[lab.mode]+=dt;
        if(pct>lab.previousProgress)lab.fire("onProgressReached",lab.previousProgress,pct);
        lab.previousProgress=pct;
    }
    practiceUpdate(l,now);s.touched=false;
    if(enabled(Adaptive)){
        auto& cfg=lab.opt(Adaptive);
        bool drop=s.average<cfg.n("target",60)*.92;
        if(drop==lab.budget)lab.adaptiveTime=0;
        else if((lab.adaptiveTime+=dt)>=(drop?.6:cfg.n("recovery",3))){lab.budget=drop;lab.adaptiveTime=0;}
    }else lab.budget=false;
    bool low=s.average<lab.opt(Adaptive).n("target",60)*.9;
    if(!lab.slow&&low)lab.fire("onFPSDrop");
    lab.slow=low;
    if(enabled(Memory)&&now-lab.lastSample>=1){lab.memory=processMemory();lab.peak=std::max(lab.peak,lab.memory);lab.lastSample=now;}
    worldFeatures(l,now);readout(l,now);
}
