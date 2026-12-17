constexpr char PLAY_INK[]="ywm0032.hyper-menu/play-ink";
constexpr char WORLD_INK[]="ywm0032.hyper-menu/world-ink";
constexpr char PLAY_REPORT[]="ywm0032.hyper-menu/readout";
inline bool enabled(int t){return lab.owner&&lab.on(t)&&!(lab.menuOpen&&lab.menu.yes("suspend",true));}
#include "particles.inc"
void sendClicks(PlayLayer* l,double dt,bool allow){
    auto& a=lab.opt(hx::RepeatInput);
    bool on=allow&&enabled(hx::RepeatInput)&&l->m_isPracticeMode&&markedAttempt(l)&&
        lab.previousProgress>=a.n("start")&&lab.previousProgress<a.n("end",100);
    for(int i=0;i<2;++i){
        auto& cycle=lab.clicks[i];
        if(!on&&!cycle.held)continue;
        auto p=i?l->m_player2:l->m_player1;
        bool active=on&&p&&!p->m_isDead&&(i==0||l->m_gameState.m_isDualMode)&&a.yes(i?"p2":"p1",!i)&&
            hx::Config::modeMatches(a,modeNames[gameMode(p)]);
        cycle.tick(active,dt,a.n("rate",8),a.n("duty",50)/100.,[&](bool down){
            if(!p)return;
            lab.injecting=true;l->handleButton(down,1,i==0);lab.injecting=false;
        });
    }
}
void platformControls(PlayLayer* l){
    bool use=enabled(hx::Platformer)&&l->m_isPracticeMode&&markedAttempt(l)&&
        (lab.opt(hx::Platformer).yes("all",true)||gameMode(l->m_player1)==0);
    if(use==lab.platformOverride)return;
    if(use){
        lab.originalPlatform=l->m_isPlatformer;
        lab.originalFirst=l->m_player1->m_isPlatformer;
        lab.originalSecond=l->m_player2&&l->m_player2->m_isPlatformer;
    }
    lab.platformOverride=use;
    l->m_isPlatformer=use||lab.originalPlatform;
    l->m_player1->m_isPlatformer=use||lab.originalFirst;
    if(l->m_player2)l->m_player2->m_isPlatformer=use||lab.originalSecond;
    if(l->m_uiLayer)l->m_uiLayer->togglePlatformerMode(l->m_isPlatformer);
}
void applySettings(PlayLayer* l){
    lab.resolve(l);updateProtection(l);lab.musicSync=true;
    lab.nextFrameCheck=lab.nextFpsLabel=0;frameLimit(l&&!l->m_isPaused);musicSettings(l);
    if(!l||!l->m_player1)return;
    if(!lab.on(hx::RepeatInput))sendClicks(l,0,false);
    if(!lab.on(hx::Platformer)&&lab.platformOverride)platformControls(l);
    if(lab.on(hx::Freeze))lab.frozen=l->m_player1->getPosition();
    if(lab.stopping&&lab.deadAt>=0&&!lab.restartFull&&!lab.on(hx::PauseDeath)&&
       !lab.on(hx::StopTriggers)&&!lab.on(hx::Respawn)&&!lab.on(hx::AutoRestart)){
        lab.stopping=false;lab.restartAt=nowSeconds();
    }
    if(lab.deadAt<0&&!lab.on(hx::AutoRestart)&&!lab.on(hx::Section)&&!lab.on(hx::Noclip)&&!lab.restartFull)lab.restartAt=-1;
    if(!lab.on(hx::Step))lab.frameSteps=0;
    if(!lab.on(hx::Speed))lab.speed=1;
    if(!lab.on(hx::ClockRate))lab.clock={};
}
void syncMode(PlayLayer* l){
    auto p=l->m_player1;
    if(!p)return;
    const bool changed=gameMode(p)!=lab.mode;
    int second=l->m_gameState.m_isDualMode&&l->m_player2?gameMode(l->m_player2):-1;
    if(changed||second!=lab.secondMode||lab.inPractice!=l->m_isPracticeMode){
        bool wasFrozen=lab.on(hx::Freeze);
        bool hadMusic=lab.on(hx::Music);
        lab.resolve(l);updateProtection(l);
        if(hadMusic!=lab.on(hx::Music))lab.musicSync=true;
        if(!wasFrozen&&lab.on(hx::Freeze))lab.frozen=p->getPosition();
        if(!lab.on(hx::ClockRate))lab.clock={};
        if(!lab.on(hx::Step))lab.frameSteps=0;
        if(changed)lab.fire("onGamemodeChange");
    }
    if(p->m_isUpsideDown!=lab.lastUpsideDown){lab.lastUpsideDown=p->m_isUpsideDown;lab.fire("onGravityChange");}
    if(p->m_playerSpeed!=lab.lastSpeed){lab.lastSpeed=p->m_playerSpeed;lab.fire("onSpeedChange");}
}
CCDrawNode* canvasFor(CCNode* parent,const char* key,int z){
    auto d=static_cast<CCDrawNode*>(parent->getChildByID(key));
    if(!d){d=CCDrawNode::create();d->setID(key);parent->addChild(d,z);}
    d->clear();return d;
}
void plotBox(CCDrawNode* d,CCPoint p,float w,float h,float angle,int color,float opacity,float stroke,float alpha=1){
    if(!std::isfinite(p.x)||!std::isfinite(p.y)||!std::isfinite(w)||!std::isfinite(h)||!std::isfinite(angle)||w<.1f||h<.1f||w>5000||h>5000)return;
    float c=std::cos(angle),s=std::sin(angle);
    CCPoint q[4];int i=0;
    for(auto v:{CCPoint(-w/2,-h/2),CCPoint(w/2,-h/2),CCPoint(w/2,h/2),CCPoint(-w/2,h/2)})
        q[i++]=CCPoint(p.x+v.x*c-v.y*s,p.y+v.x*s+v.y*c);
    d->drawPolygon(q,4,ink(color,opacity),stroke*.5f,ink(color,alpha));
}
bool wantsBoxes(){
    return enabled(hx::Boxes)||(lab.deadAt>=0&&enabled(hx::DeathBoxes));
}
bool nativeBoxes(){
    return wantsBoxes()&&!enabled(hx::TestBox)&&lab.opt(hx::Boxes).get("renderer","Game")=="Game";
}
bool syncDebugDraw(PlayLayer* l){
    const bool show=nativeBoxes();
    if(show!=lab.nativeBoxesVisible){
        lab.nativeBoxesVisible=show;
        // Restore GD's own practice/debug preference on the same frame that
        // our overlay is switched off. No account settings are written.
        l->updateDebugDrawSettings();
        if(!show&&!l->m_isDebugDrawEnabled){
            if(l->m_debugDrawNode)l->m_debugDrawNode->clear();
            if(l->m_debugDrawNode2)l->m_debugDrawNode2->clear();
        }
    }
    if(!show||!l->m_debugDrawNode)return false;
    if(!l->m_isDebugDrawEnabled||!l->m_debugDrawNode->isVisible()||enabled(hx::Step)||lab.deadAt>=0){
        const bool wasEnabled=l->m_isDebugDrawEnabled;
        l->m_isDebugDrawEnabled=true;
        l->updateDebugDraw();
        l->m_isDebugDrawEnabled=wasEnabled;
        if(!l->m_debugDrawNode)return false;
        l->m_debugDrawNode->setVisible(true);
    }
    return true;
}
#include "player_overlays.inc"
void worldFeatures(PlayLayer* l,double now){
    using namespace hx;
    auto p=l->m_player1;auto parent=l->m_objectLayer;
    if(!parent||!p)return;
    auto& r=lab.stats.current;auto point=p->getPosition();
    if(!std::isfinite(point.x)||!std::isfinite(point.y)){
        if(auto old=parent->getChildByID(WORLD_INK))old->removeFromParent();
        return;
    }
    bool pause=enabled(PauseDeath)&&lab.deadAt>=0;
    bool wave=enabled(WaveTrail)&&p->m_isDart;
    const bool live=wantsBoxes()||enabled(TestBox);
    bool boxes=!syncDebugDraw(l)&&live;
    bool players=live||enabled(BoxTrail)||enabled(InputMarks)||enabled(Guides)||enabled(GroundState)||pause;
    bool guides=enabled(hx::GravityGuide)||enabled(hx::PathGuide)||enabled(hx::Coins)||enabled(hx::GhostOn)||enabled(hx::AlwaysTrail);
    bool death=enabled(DeathFX)&&lab.deadAt>=0&&!particleSettings().death;
    if(!guides&&!players&&!enabled(Trail)&&!wave&&!enabled(Ghost)&&!death){
        if(auto old=parent->getChildByID(WORLD_INK))old->removeFromParent();
        return;
    }
    auto d=canvasFor(parent,WORLD_INK,9999);
    if(enabled(hx::GravityGuide)){
        auto& a=lab.opt(hx::GravityGuide);auto tint=ink(a.color("color"));
        float sign=p->m_isUpsideDown?1.f:-1.f,span=float(a.n("size",16));
        auto offset=[&](float along,float side){return p->m_isSideways?
            CCPoint(point.x+sign*along,point.y+side):CCPoint(point.x+side,point.y+sign*along);};
        auto tip=offset(22+span,0);
        d->drawSegment(offset(22,0),tip,1.2f,tint);
        for(float side:{-.34f,.34f})d->drawSegment(tip,offset(22+span*.64f,span*side),1.2f,tint);
    }
    if(enabled(hx::Coins)&&l->m_coinArray){
        auto& a=lab.opt(hx::Coins);double range=a.n("range",900);
        auto tint=ink(a.color("color"),a.n("alpha",.65));
        for(unsigned i=0;i<std::min(32u,unsigned(l->m_coinArray->count()));++i){
            auto coin=typeinfo_cast<GameObject*>(l->m_coinArray->objectAtIndex(i));
            if(!coin||coin->m_isDisabled||!coin->isVisible())continue;
            auto pos=coin->getPosition();float dist=std::hypot(pos.x-point.x,pos.y-point.y);
            if(dist>1&&dist<range){d->drawSegment(point,pos,.75f,tint);d->drawDot(pos,3,tint);}
        }
    }
    if(enabled(hx::PathGuide)&&r.path.size()>=3&&!p->m_isDead){
        auto& a=lab.opt(hx::PathGuide);
        auto& end=r.path.back();auto& mid=r.path[r.path.size()-2];auto& begin=r.path[r.path.size()-3];
        auto dx=end.t-mid.t,dy=mid.t-begin.t;
        if(dx>.001&&dy>.001&&dx<.12&&dy<.12){
            auto vx=(end.x-mid.x)/dx,vy=(end.y-mid.y)/dx;
            auto ax=std::clamp((vx-(mid.x-begin.x)/dy)*2/(dx+dy),-2200.,2200.);
            auto ay=std::clamp((vy-(mid.y-begin.y)/dy)*2/(dx+dy),-2200.,2200.);
            if(std::hypot(vx,vy)<1800)for(int i=1;i<=15;++i){
                double t=i*a.n("ahead",280,60,600)/15000.;
                d->drawDot({float(point.x+t*(vx+.5*t*ax)),float(point.y+t*(vy+.5*t*ay))},
                           float(a.n("size",2)),ink(a.color("color"),1-i*.048f));
            }
        }
    }
    if(enabled(hx::GhostOn)){
        auto& a=lab.opt(hx::GhostOn);int count=int(a.n("copies",5,1,12)),gap=int(a.n("gap",4,1,10));
        float size=26*p->m_vehicleSize;
        for(int i=1;i<=count&&int(r.path.size())>gap*i;++i){
            auto& sample=r.path[r.path.size()-1-i*gap];
            float alpha=float(a.n("alpha",.45)*(1.-double(i)/(count+1)));
            rect(d,float(sample.x)-size/2,float(sample.y)-size/2,size,size,3,ink(a.color("color"),alpha*.4f),ink(a.color("color"),alpha));
        }
    }
    if(boxes){
        auto& a=lab.opt(Boxes);auto& b=lab.opt(TestBox);
        const bool test=enabled(TestBox),rotate=a.yes("rotated");
        const float stroke=float(a.n("stroke",1)),fill=float(a.n("fill",.12));
        const float playerScale=float(test?b.n("player",1):1),objectScale=float(test?b.n("object",1):1);
        auto centre=[](CCRect const& box){
            return CCPoint(box.origin.x+box.size.width*.5f,box.origin.y+box.size.height*.5f);
        };
        auto other=l->m_gameState.m_isDualMode?l->m_player2:nullptr;
        // Read live active objects. The positions in a start-of-level index
        // become stale as soon as a moving object or a teleport is involved.
        const float range=a.yes("near",true)?180.f:700.f;
        const float size=30*p->m_vehicleSize*playerScale;
        auto nearPlayer=[&](CCPoint pos,CCPoint player){
            return std::abs(pos.x-player.x)<=range&&std::abs(pos.y-player.y)<=range;
        };
        auto count=std::min(int(l->m_activeObjects.size()),std::max(0,l->m_activeObjectsCount));
        int drawn=0;
        for(int i=0;i<count&&drawn<360;++i){
            auto obj=l->m_activeObjects[i];
            if(!obj||obj==l->m_anticheatSpike||obj==p||obj==other||obj->m_isDecoration||obj->m_isTrigger||obj->m_isDisabled)continue;
            auto pos=obj->getPosition();
            if(!nearPlayer(pos,point)&&!(other&&nearPlayer(pos,other->getPosition())))continue;
            auto kind=int(obj->m_objectType);
            int c=kind==2||obj->m_slopeIsHazard?a.color("hazard"):kind==0||kind==25||kind==21?a.color("solid"):
                (kind>=11&&kind<=13)||kind==29||kind==32||(kind>=35&&kind<=38)?a.color("orb"):a.color("portal");
            auto bounds=obj->getObjectRect();
            pos=centre(bounds);
            float w=objectScale*bounds.size.width,h=objectScale*bounds.size.height;
            if(test&&b.yes("test",true)&&std::abs(pos.x-point.x)<(w+size)/2&&std::abs(pos.y-point.y)<(h+size)/2)c=0xffb133;
            plotBox(d,pos,w,h,rotate?-obj->getRotation()*.017453f:0,c,fill,stroke);++drawn;
        }
    }
    if(players)playerOverlays(d,l);
    if(enabled(Trail)||wave){
        int n=wave?WaveTrail:Trail;
        auto& a=lab.opt(n);int length=int(a.n("length",wave?70:20,1,100));
        CCPoint prev=point;
        for(int i=0;i<std::min<int>(int(r.path.size()),length);++i){
            auto& q=r.path[r.path.size()-1-i];CCPoint next{float(q.x),float(q.y)};
            float alpha=1-i/float(length);
            if(prev.x!=next.x||prev.y!=next.y){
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
    if(enabled(hx::AlwaysTrail)){
        auto& a=lab.opt(hx::AlwaysTrail);int length=int(a.n("length",55,2,100));CCPoint prev=point;
        auto width=float(a.n("width",2)),cut=float(a.n("cut",90));auto fade=a.n("fade",.9);int tint=a.color("color");
        for(int i=0;i<std::min(int(r.path.size()),length);++i){
            auto& sample=r.path[r.path.size()-1-i];CCPoint next{float(sample.x),float(sample.y)};
            float dist=std::hypot(next.x-prev.x,next.y-prev.y);double age=r.time-sample.t;
            if(age>=fade)break;
            if(dist>.01f&&dist<=cut)d->drawSegment(prev,next,width,ink(tint,1-age/fade));
            prev=next;
        }
    }
    if(enabled(Ghost))if(auto ghost=lab.ghost().at(r.time)){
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
        if(enabled(Progress)&&size.width>0&&size.height>0){
            auto& v=lab.opt(Progress);float w=float(std::min<double>(size.width,v.n("width",220)));
            float h=std::min(size.height,float(v.n("height",7))),r=float(v.n("radius",3));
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
    display|=enabled(hx::Analytics);
    display|=enabled(hx::PracticeTimer)&&l->m_isPracticeMode;
    display|=enabled(hx::LiveCheats)&&lab.opt(hx::LiveCheats).yes("names")&&lab.attempt.restricted;
    display|=enabled(hx::Speed)&&lab.opt(hx::Speed).yes("meter",true);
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
    if(enabled(hx::LiveCheats)&&lab.opt(hx::LiveCheats).yes("names")&&lab.attempt.restricted){
        int n=0;
        for(int i=0;i<hx::Tools&&n<4;++i)if(lab.on(i)&&hx::specs[i].assist){row(hx::specs[i].title);++n;}
        if(!n)row("Assisted until restart");
    }
    if(enabled(hx::Speed)&&lab.opt(hx::Speed).yes("meter",true))row("Speed   "+decimal(lab.speed,2)+"x");
    if(enabled(PracticeTimer)&&l->m_isPracticeMode){
        auto& tm=lab.opt(PracticeTimer);bool decimals=tm.yes("ms",true);
        row("Practice   "+clockText(lab.practiceElapsed,decimals));
        if(tm.yes("attempt",true))row("Attempt   "+clockText(s.current.time,decimals));
    }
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
    if(enabled(Coach)){
        int p=lab.history.recommend(s);
        row(p<0?"Coach   collecting runs":"Practise   "+decimal(p)+" - "+decimal(p+5)+"%");
    }
    if(enabled(Analytics))row("History   "+decimal(lab.history.entries.size())+" attempts");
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
        if((a.n("percent")>0&&lab.previousProgress>=a.n("percent"))||(a.n("seconds")>0&&r.time>=a.n("seconds"))||(a.yes("collision")&&s.touched)){
            lab.restartAt=now+a.n("countdown");
            if(lab.deadAt>=0)lab.stopping=true;
        }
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
    // Another visit hook can remove or replace a node before restoration.
    // Retain only touched nodes and restore the originals, including player two.
    std::vector<std::pair<Ref<CCNode>,bool>> hidden;
    std::vector<std::pair<Ref<CCSprite>,ccColor3B>> tints;
    Ref<PlayerObject> first,second;
    unsigned char alpha=255,alpha2=255;
    std::vector<std::pair<Ref<CCMotionStreak>,ccBlendFunc>> blends;
    std::vector<std::pair<Ref<PlayerObject>,float>> angles;
    void show(CCNode* n){if(n&&!n->isVisible()){hidden.emplace_back(n,false);n->setVisible(true);}}
    Ref<CCNode> zoomLayer;CCPoint savedOrigin{};float zoomX=1,zoomY=1;
    void hide(CCNode* n){if(n&&n->isVisible()){hidden.emplace_back(n,true);n->setVisible(false);}}
    void color(CCSprite* n,ccColor3B c){if(n){tints.emplace_back(n,n->getColor());n->setColor(c);}}
    RenderState(PlayLayer* game,hx::ParticleFilter const& filter){
        auto l=game;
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
        bool photo=cleanCapture();
        if(photo){
            hide(l->m_debugDrawNode);
            for(auto id:{PLAY_INK,PLAY_REPORT,HUD_ID,SAFE_ID,"ywm0032.hyper-menu/indicator","ywm0032.hyper-menu/overlay"})
                hide(l->getChildByID(id));
            if(l->m_objectLayer)hide(l->m_objectLayer->getChildByID(WORLD_INK));
            if(lab.opt(Photo).yes("markers",true)&&l->m_checkpointArray)
                for(auto cp:CCArrayExt<CheckpointObject>(l->m_checkpointArray))if(cp)hide(cp->m_physicalCheckpointObject);
        }
        if(enabled(hx::HideScreen)||photo){hide(l->m_uiLayer);hide(l->m_attemptLabel);hide(l->m_progressBar);hide(l->m_percentageLabel);}
        if(enabled(hx::HideFinish)&&l->m_hasCompletedLevel)hide(l->m_percentageLabel);
        if(enabled(hx::NoGlow)&&lab.opt(hx::NoGlow).yes("objects",true)){
            for(auto g:{l->m_glowLayerT4,l->m_glowLayerT3,l->m_glowLayerT2,l->m_glowLayerT1,l->m_glowLayerB1,
                l->m_glowLayerB2,l->m_glowLayerB3,l->m_glowLayerB4,l->m_glowLayerB5})hide(g);
        }
        bool blink=enabled(hx::NoBlink)&&(nowSeconds()-lab.attemptAt)*1000<lab.opt(hx::NoBlink).n("duration",1200);
        bool reveal=enabled(hx::VisiblePlayer)||blink;
        if(enabled(HidePlayer)){hide(p);hide(l->m_player2);reveal=false;}
        if(reveal||enabled(Opacity)||enabled(Transparent)){
            first=p;second=l->m_player2;
            alpha=first->getOpacity();if(second)alpha2=second->getOpacity();
            auto value=GLubyte(reveal?255:enabled(Transparent)?77:lab.opt(Opacity).n("opacity",.65)*255);
            first->setOpacity(value);if(second)second->setOpacity(value);
        }
        if(enabled(BgTint)&&l->m_background){
            auto& bg=lab.opt(BgTint);auto original=l->m_background->getColor();
            int c=bg.yes("tint",true)?bg.color("color"):(original.r<<16)|(original.g<<8)|original.b;
            color(l->m_background,colour(hx::blend(c,0,bg.n("dim",0,0,1))));
        }
        if(enabled(FloorTint))for(auto g:{l->m_groundLayer,l->m_groundLayer2})if(g){
            auto c=colour(lab.opt(FloorTint).color("color"));color(g->m_ground1Sprite,c);color(g->m_ground2Sprite,c);
        }
        // GD also renders particles through sprite batches which bypass
        // CCParticleSystemQuad::draw altogether.
        if(filter.level){
            for(auto layer:{l->m_particleLayerB5,l->m_particleLayerB4,l->m_particleLayerB3,
                l->m_particleLayerB2,l->m_particleLayerB1,l->m_particleLayerT1,l->m_particleLayerT2,
                l->m_particleLayerT3,l->m_particleLayerT4,l->m_particleBlendingLayerB5,
                l->m_particleBlendingLayerB4,l->m_particleBlendingLayerB3,l->m_particleBlendingLayerB2,
                l->m_particleBlendingLayerB1,l->m_particleBlendingLayerB0,l->m_particleBlendingLayerT1,
                l->m_particleBlendingLayerT2,l->m_particleBlendingLayerT3,l->m_particleBlendingLayerT4,
                l->m_particleBlendingLayerT5})hide(layer);
        }
        if(filter.temp){
            hide(l->m_glitterParticles);
            if(l->m_temporaryParticles)for(auto n:CCArrayExt<CCNode>(l->m_temporaryParticles))hide(n);
        }
        for(auto player:{p,l->m_player2}){
            if(!player||(player!=p&&!l->m_gameState.m_isDualMode))continue;
            if(reveal&&!player->m_isDead)show(player);
            if(iconShelf.worn&&!player->m_isDead&&gameMode(player)==0){
                if(auto art=wearableSprite(player)){
                    hide(player->m_iconSprite);hide(player->m_iconSpriteSecondary);
                    hide(player->m_iconSpriteWhitener);hide(player->m_iconGlow);show(art);
                }
            }
            if(enabled(hx::StillPlayer)||(enabled(hx::ShipTilt)&&player->m_isShip)){
                angles.emplace_back(player,player->getRotation());
                float angle=enabled(hx::StillPlayer)?float(lab.opt(hx::StillPlayer).n("angle")):
                    float(std::clamp(-player->m_yVelocity*lab.opt(hx::ShipTilt).n("tilt",5),-85.,85.));
                player->setRotation(angle);
            }
            if(enabled(hx::IconFX)){
                auto& a=lab.opt(hx::IconFX);
                int first=a.color("primary"),second=a.color("second");
                double fade=!lab.reduced&&a.yes("cycle")?.5-.5*std::cos(nowSeconds()*a.n("rate",2)):0;
                auto primary=colour(hx::blend(first,second,fade)),secondary=colour(hx::blend(second,first,fade));
                color(player->m_iconSprite,primary);color(player->m_vehicleSprite,primary);
                color(player->m_iconSpriteSecondary,secondary);color(player->m_vehicleSpriteSecondary,secondary);
            }
            if(enabled(hx::NoGlow)&&lab.opt(hx::NoGlow).yes("player",true)){hide(player->m_iconGlow);hide(player->m_vehicleGlow);}
            else if(enabled(hx::PlayerGlow)){
                auto& a=lab.opt(hx::PlayerGlow);
                double cycle=!lab.reduced&&a.yes("cycle")?.5-.5*std::cos(nowSeconds()*a.n("rate",2)):0;
                auto glow=colour(hx::blend(a.color("color"),0xffffff,cycle));
                color(player->m_iconGlow,glow);color(player->m_vehicleGlow,glow);
                if(player->m_isShip||player->m_isBird)show(player->m_vehicleGlow);
                else if(!player->m_isRobot&&!player->m_isSpider)show(player->m_iconGlow);
            }
            if(enabled(hx::NeverTrail)){hide(player->m_regularTrail);hide(player->m_shipStreak);}
            if(enabled(hx::GhostOff))hide(player->m_ghostTrail);
            if(enabled(hx::HideWave))hide(player->m_waveTrail);
            if(enabled(hx::NoBlend))for(auto streak:{player->m_regularTrail,player->m_shipStreak})if(streak){
                blends.emplace_back(streak,streak->getBlendFunc());
                streak->setBlendFunc({GL_SRC_ALPHA,GL_ONE_MINUS_SRC_ALPHA});
            }
            if(filter.all&&player->m_particleSystems)
                for(auto n:CCArrayExt<CCNode>(player->m_particleSystems))hide(n);
            if(filter.land){
                hide(player->m_playerGroundParticles);hide(player->m_vehicleGroundParticles);
                hide(player->m_landParticles0);hide(player->m_landParticles1);
            }
            if(filter.trailing(player->m_isShip))hide(player->m_trailingParticles);
            if(filter.robot){hide(player->m_robotBurstParticles);hide(player->m_robotFire);}
            if(filter.ship){
                hide(player->m_shipClickParticles);
                if(player->m_isShip){hide(player->m_shipStreak);hide(player->m_vehicleGroundParticles);}
            }
            if(filter.ufo)hide(player->m_ufoClickParticles);
            if(filter.swing){
                hide(player->m_swingBurstParticles1);hide(player->m_swingBurstParticles2);
                hide(player->m_swingFireTop);hide(player->m_swingFireMiddle);hide(player->m_swingFireBottom);
            }
            if(filter.dash){
                hide(player->m_dashParticles);hide(player->m_dashFireSprite);hide(player->m_dashSpritesContainer);
            }
        }
    }
    ~RenderState(){
        for(auto& pair:hidden)pair.first->setVisible(pair.second);
        for(auto& pair:tints)pair.first->setColor(pair.second);
        if(first)first->setOpacity(alpha);
        if(second)second->setOpacity(alpha2);
        for(auto& pair:blends)pair.first->setBlendFunc(pair.second);
        for(auto& pair:angles)pair.first->setRotation(pair.second);
        if(zoomLayer){zoomLayer->setScaleX(zoomX);zoomLayer->setScaleY(zoomY);zoomLayer->setPosition(savedOrigin);}
    }
};
inline bool suppressDetail(){return (enabled(hx::Detail)&&(!lab.opt(hx::Detail).yes("auto")||lab.detailBudget.low))||lab.budget||(enabled(hx::Performance)&&lab.opt(hx::Performance).yes("deco",true));}
inline bool skipShake(){return enabled(hx::Shake)||lab.budget||(enabled(hx::NoDeath)&&lab.opt(hx::NoDeath).yes("shake")&&lab.deadAt>=0);}
void afterPhysics(PlayLayer* l,double dt,double now){
    using namespace hx;
    if(!l||l!=lab.owner||!l->m_player1||l->m_isPaused)return;
    auto p=l->m_player1;auto& s=lab.stats;
    syncMode(l);
    if(enabled(Freeze)&&!p->m_isDead){
        auto pos=p->getPosition();auto& a=lab.opt(Freeze);
        if(a.yes("x"))pos.x=lab.frozen.x;
        if(a.yes("y")){pos.y=lab.frozen.y;p->m_yVelocity=0;}
        p->setPosition(pos);
    }
    if(!p->m_isDead&&!s.recorded&&!lab.previewFinish){
        auto raw=double(l->getCurrentPercent());
        double pct=std::isfinite(raw)?std::clamp(raw,0.,100.):0;
        auto pos=p->getPosition();s.current.sample(dt,pct,pos.x,pos.y,s.touched);
        s.seconds[lab.mode]+=dt;if(s.touched)s.inContact[lab.mode]+=dt;
        if(pct>lab.previousProgress){lab.fire("onProgressReached",lab.previousProgress,pct);progressAlert(pct);}
        lab.previousProgress=pct;
    }
    recordBoxes(l);practiceUpdate(l,now);s.touched=false;
    if(!enabled(Adaptive))lab.budget=false;
    bool low=s.average>0&&s.average<lab.opt(Adaptive).n("target",60)*.9;
    if(!lab.slow&&low)lab.fire("onFPSDrop");
    lab.slow=low;
    if(enabled(Memory)&&now-lab.lastSample>=1){lab.memory=processMemory();lab.peak=std::max(lab.peak,lab.memory);lab.lastSample=now;}
    worldFeatures(l,now);readout(l,now);
}
