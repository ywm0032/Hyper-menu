namespace hx=hypermenu::hx;
using Clock=std::chrono::steady_clock;
double nowSeconds(){return std::chrono::duration<double>(Clock::now().time_since_epoch()).count();}
ccColor3B colour(int c){return scriptColor(static_cast<unsigned>(c));}
int gameMode(PlayerObject* p){
    return !p?0:p->m_isShip?1:p->m_isBall?2:p->m_isBird?3:p->m_isDart?4:p->m_isRobot?5:p->m_isSpider?6:p->m_isSwing?7:0;
}
const auto modeNames=hx::split("Cube|Ship|Ball|UFO|Wave|Robot|Spider|Swing");
std::string toolKey(int i){return "lab-"+std::to_string(i)+"-";}
bool quietMotion(){return flag("motion")||flag("lab-quiet");}
unsigned touchRevision=1;
struct Workspace {
    hx::Config cfg;
    hypermenu::AttemptSafety attempt;
    bool attached=false,demonTrial=false;
    int secondMode=-1;
    hx::Bag menu,shortcuts;
    hx::FixedClock clock;
    std::array<hx::ClickCycle,2> clicks{};
    bool injecting=false,platformOverride=false;
    bool originalPlatform=false,originalFirst=false,originalSecond=false;
    bool stopping=false;
    bool speedHeld=false,menuOpen=false,capturing=false;
    int confirm=-1;
    double deadline=0;
    bool previewFinish=false;
    int shortcutAction=-1;
    void preferences(bool save){
        auto io=[&](hx::Bag& bag,hx::Fields const& fields,std::string prefix){
            for(auto const& f:fields){
                auto key=prefix+f.key;
                if(save)mod()->setSavedValue(key,f.read(bag));
                else{
                    auto val=mod()->getSavedValue<std::string>(key,f.initial);
                    bag.put(f.key,f.restored(val));
                }
            }
        };
        io(menu,hx::menuOptions,"appearance-");io(shortcuts,hx::shortcuts,"shortcut-");
        overrideAccent=menu.yes("accentOn")?menu.color("accent"):-1;
        menuLanguage=menu.get("language");
        noticeDuration=float(menu.n("notice",2.5,1,6));++appearanceRevision;
    }
    hx::Journal journal;
    hx::EventBus events;
    hx::Stats stats;
    hx::OverlayHistory overlays;
    hx::FrameTarget cap;
    hx::FrameMeter frames;
    bool showFps=false;
    double nextFrameCheck=0,nextFpsLabel=0,frameWarn=25;
    hx::Bag vars;
    PlayLayer* owner=nullptr;
    double elapsed=0,played=0,lastClock=0,speed=1,adaptiveTime=0,lastSample=-1;
    double attemptAt=0,contactAt=-10,deadAt=-10,cpTime=0,restartAt=-1,stepTime=0;
    double nextReport=0,inputAt=-1,inputDelay=0,tickTime=0;
    double updateCost=0,memory=0,peak=0,originalMusic=-1,lastPitch=1;
    double record=0,previousProgress=0,flashAt=-10;
    int ticks=0,tps=0,mode=0,frameSteps=0,selectedStart=-1;
    bool autoSafe=false,budget=false,dirty=true,loaded=false,inPractice=false;
    bool cpPending=false,sectionStarted=false,needReset=false,lastUpsideDown=false;
    bool musicSync=false,restartFull=false,reduced=false,slow=false;
    float lastSpeed=0;
    CCPoint checkpoint{},frozen{},collision{};
    std::string key,cheat,warning;
    bool nativeBoxesVisible=false;
    std::map<int,std::string> checkpointNames;
    std::vector<std::string> cpHistory;
    std::array<std::array<int,20>,8> modeDeaths{};
    int autoHud=0;
    void resetEvents(){
        events={};autoHud=0;
        auto& doc=journal.project;
        vars.put("hyper.preset","Default");
        auto p=doc.find(mod()->getSavedValue<int>("selected-preset",0));
        if(p&&p->kind==hx::Preset&&p->visible()){
            auto h=doc.find(p->link("hud"));
            if(h&&h->kind==hx::Hud){events.hud=h->id;vars.put("hyper.preset",p->title());}
        }
    }
    void runEvents(double now){
        if(!events.pending.empty()){
            auto count=events.pending.size();
            events.tick(journal.project,vars,now);
            dirty|=count!=events.pending.size();
        }
        if(!events.sound.empty()){
            if(auto audio=FMODAudioEngine::get())audio->playEffect(events.sound=="click"?"clickSound.ogg":"achievement_01.ogg");
            events.sound.clear();
        }
        if(events.until>now){toast(events.notice,Notice::Info);events.until=0;}
    }
    auto const& opt(int i)const{return cfg.opt[i];}
    bool on(int i)const{return cfg.active[i];}
    void persist(int i){
        if(i==hx::TouchDots||i==hx::PaintInput||i==hx::Performance)++touchRevision;
        const auto prefix=toolKey(i);mod()->setSavedValue(prefix+"enabled",cfg.enabled[i]);
        mod()->setSavedValue(prefix+"paused",cfg.suspended[i]);
        for(auto const& f:hx::options(i))mod()->setSavedValue(prefix+f.key,f.read(opt(i)));
        if(i==hx::Performance)mod()->setSavedValue("lab-quiet",cfg.enabled[i]&&opt(i).yes("menu",true));
    }
    void load(){
        if(loaded)return;
        // Read the old profile before getSavedValue fills in missing defaults.
        if(!mod()->hasSavedValue("welcome-finished")){
            bool returning=mod()->hasSavedValue("format-project")||mod()->hasSavedValue("play-seconds")||
                mod()->hasSavedValue("orb-main-x")||mod()->hasSavedValue("fullscreen-dashboard");
            mod()->setSavedValue("welcome-finished",returning);
        }
        loaded=true;preferences(false);showFps=flag("fps-display");
        for(int i=0;i<hx::Tools;++i){
            auto k=toolKey(i);cfg.enabled[i]=flag(k+"enabled");cfg.suspended[i]=mod()->getSavedValue<int>(k+"paused",-1);
            for(auto const& f:hx::options(i)){
                auto v=mod()->getSavedValue<std::string>(k+f.key,f.initial);
                cfg.opt[i].put(f.key,f.restored(v));
            }
        }
        if(!mod()->hasSavedValue("dense-paired-trails")){
            // Only migrate values that still match a shipped default.
            auto migrate=[&](int tool,std::string key,std::string prior){
                auto& bag=cfg.opt[tool];
                if(bag.get(key)!=prior)return;
                for(auto const& f:hx::specs[tool].fields)if(f.key==key){
                    bag.put(key,f.initial);mod()->setSavedValue(toolKey(tool)+key,f.initial);
                }
            };
            if(!mod()->hasSavedValue("paired-player-rects"))migrate(hx::Boxes,"player","#69FF89");
            migrate(hx::Boxes,"player","#FF384E");migrate(hx::Boxes,"inner","#3988FF");
            migrate(hx::Boxes,"stroke","1");migrate(hx::Boxes,"fill","0.12");
            migrate(hx::BoxTrail,"outer","#FF384E");migrate(hx::BoxTrail,"inner","#3988FF");
            migrate(hx::BoxTrail,"stroke","0.8");migrate(hx::BoxTrail,"length","16");
            migrate(hx::BoxTrail,"opacity","0.55");migrate(hx::BoxTrail,"spacing","17");
            migrate(hx::BoxTrail,"fade","1");
            mod()->setSavedValue("dense-paired-trails",true);
        }
        // Old builds had only custom hitboxes. Keep explicit style changes.
        auto renderer=toolKey(hx::Boxes)+"renderer";
        if(mod()->getSavedValue<std::string>(renderer,"").empty()){
            for(auto const& f:hx::specs[hx::Boxes].fields)
                if(hx::boxAppearance(f.key)&&f.read(opt(hx::Boxes))!=f.initial)cfg.opt[hx::Boxes].put("renderer","Custom");
        }
        played=std::max(0.,mod()->getSavedValue<double>("play-seconds",0));
        auto source=mod()->getSavedValue<std::string>("format-project","");
        if(!source.empty()){
            warning=journal.project.load(source);
            if(warning.empty())journal.saved=journal.project.save();
            else{
                // Keep the original available before a later autosave can replace it.
                auto path=mod()->getSaveDir()/"hyper-workspace-recovery.hui";
                bool saved=geode::utils::file::writeString(path,source).isOk();
                warning=saved?"Workspace invalid. Original saved as hyper-workspace-recovery.hui":
                    "Workspace invalid. Could not save a recovery copy.";
                log::warn("{}",warning);
            }
        }
        for(auto const& v:hx::variables)vars.put(v,"0");
        for(auto const& p:hx::specs)if(p.title.empty())log::warn("Missing tool description");
        vars.put("hyper.version","v1.00");vars.put("hyper.preset","Default");vars.put("gamemode","Cube");resetEvents();
    }
    void save(){
        mod()->setSavedValue("format-project",journal.saved);dirty=true;resetEvents();
    }
    void resolve(PlayLayer* l){
        load();autoSafe=flag("auto-safe",true);reduced=quietMotion();
        mode=gameMode(l?l->m_player1:nullptr);
        secondMode=l&&l->m_gameState.m_isDualMode&&l->m_player2?gameMode(l->m_player2):-1;
        inPractice=l&&l->m_isPracticeMode;
        // Holding a key is transient. Never write a temporary switch or its
        // compatibility changes into the next session's preferences.
        auto savedSpeed=cfg.enabled[hx::Speed];
        if(speedHeld&&!cfg.enabled[hx::Step])cfg.enabled[hx::Speed]=true;
        cfg.resolve(inPractice,modeNames[mode],autoSafe,secondMode<0?hx::View{}:hx::View(modeNames[secondMode]));
        cfg.enabled[hx::Speed]=savedSpeed;
        dirty=true;
    }
    void fire(hx::View name,double from=0,double to=0){
        if(std::none_of(journal.project.items.begin(),journal.project.items.end(),[&](auto const& e){
            return e.kind==hx::Event&&e.visible()&&e.get("trigger","onDeath")==name;
        }))return;
        vars.set("progress",to>0?to:previousProgress);
        vars.set("clicks",stats.current.clicks);vars.set("releases",stats.current.releases);
        vars.set("deaths",stats.realDeaths);vars.set("noclip.deaths",stats.current.clips);
        vars.set("attempt",owner?owner->m_attempts:stats.attempts);
        vars.put("gamemode",modeNames[mode]);vars.put("cheat.name",cheat);
        vars.set("practice",owner&&owner->m_isPracticeMode);
        vars.set("noclip.enabled",on(hx::Noclip));vars.set("hyper.activeCheats",cfg.count);
        events.resolve(journal.project,vars);
        auto before=events.pending.size();
        events.fire(journal.project,name,vars,nowSeconds(),from,to);
        dirty|=before!=events.pending.size();
        if(before!=events.pending.size())runEvents(nowSeconds());
    }
    void finish(){
        if(previewFinish||stats.recorded||stats.current.time<=0)return;
        stats.finish(opt(hx::Challenge).n("progress",75),opt(hx::Challenge).n("accuracy",98));
        if(stats.best.progress>record){
            record=stats.best.progress;mod()->setSavedValue(key+"best",record);fire("onNewBest");
        }
        if(selectedStart>=0){
            auto id=key+"sp-best-"+std::to_string(selectedStart);
            mod()->setSavedValue(id,std::max(stats.current.progress,mod()->getSavedValue<double>(id,0)));
        }
        if(on(hx::Challenge)&&stats.successes>=opt(hx::Challenge).n("goal",3)){
            events.notice="Challenge complete";events.until=nowSeconds()+2;
            mod()->setSavedValue(key+"wins",mod()->getSavedValue<int>(key+"wins",0)+1);stats.successes=0;
        }
    }
    void remember(){
        mod()->setSavedValue("play-seconds",played+elapsed);
        if(!key.empty()){
            std::string cells;
            for(int x:stats.deaths)cells+=std::to_string(x)+"|";
            mod()->setSavedValue(key+"heat",cells);
        }
    }
    void forget(PlayLayer* l){
        if(owner!=l)return;
        owner=nullptr;attached=false;demonTrial=false;speedHeld=false;budget=false;
        shortcutAction=confirm=-1;attempt={};clicks={};clock={};
        stopping=restartFull=previewFinish=platformOverride=false;
        restartAt=-1;deadAt=-10;inputAt=-1;frameSteps=0;
        overlays.reset();
    }
    void open(PlayLayer* l){
        load();owner=l;attempt={};attached=false;stats={};platformOverride=false;speedHeld=false;shortcutAction=confirm=-1;resetEvents();nativeBoxesVisible=false;selectedStart=-1;
        checkpointNames.clear();cpHistory.clear();modeDeaths={};
        auto level=l->m_level;
        key="session-"+std::to_string(level?int(level->m_levelID):0)+"-"+
            std::to_string(std::hash<std::string>{}(level?std::string(level->m_levelName):""))+"-";
        record=mod()->getSavedValue<double>(key+"best",0);
        auto heat=hx::split(mod()->getSavedValue<std::string>(key+"heat",""));
        for(size_t i=0;i<std::min<size_t>(20,heat.size());++i)stats.lastDeaths[i]=int(std::clamp(hx::number(heat[i]),0.,1000000.));
        speed=1;budget=false;adaptiveTime=0;cpPending=false;sectionStarted=false;lastClock=0;
        lastSample=-1;nextReport=0;previousProgress=0;restartAt=-1;deadAt=-10;contactAt=-10;tickTime=0;ticks=0;
        resolve(l);fire("onLevelStart");
    }
    void restart(PlayLayer* l){
        overlays.reset();stats.reset();resolve(l);clock={};clicks={};stopping=false;previewFinish=false;confirm=shortcutAction=-1;
        cpTime=0;attemptAt=nowSeconds();deadAt=-10;contactAt=-10;needReset=false;restartFull=false;restartAt=-1;
        frameSteps=0;inputAt=-1;previousProgress=0;musicSync=true;lastClock=0;cpPending=false;
        if(l->m_player1){checkpoint=frozen=l->m_player1->getPosition();lastUpsideDown=l->m_player1->m_isUpsideDown;lastSpeed=l->m_player1->m_playerSpeed;}
        if(!l->m_isPracticeMode||!l->m_checkpointArray||!l->m_checkpointArray->count())sectionStarted=false;
        fire("onAttempt");if(stats.attempts>1)fire("onRestart");
    }
    void resetAll(){
        for(int i=0;i<hx::Tools;++i){
            cfg.enabled[i]=false;cfg.suspended[i]=-1;cfg.opt[i].data.clear();
            for(auto const& f:hx::options(i))cfg.opt[i].put(f.key,f.initial);
            persist(i);
        }
        // A suppressed native respawn still needs one reset after an emergency stop.
        if(!restartFull)restartAt=stopping&&deadAt>=0?nowSeconds():-1;
        stopping=false;budget=false;frameSteps=0;speed=1;clock={};speedHeld=false;shortcutAction=-1;resolve(owner);
    }
} lab;
double processMemory(){
#ifdef GEODE_IS_WINDOWS
    PROCESS_MEMORY_COUNTERS info{};
    if(GetProcessMemoryInfo(GetCurrentProcess(),&info,sizeof(info)))return double(info.WorkingSetSize)/1048576.;
#elif defined(GEODE_IS_ANDROID)
    std::ifstream f("/proc/self/statm");long pages=0,rss=0;
    if(f>>pages>>rss)return double(rss)*sysconf(_SC_PAGESIZE)/1048576.;
#endif
    return 0;
}
void frameLimit(bool game){
    lab.load();auto d=CCDirector::sharedDirector();if(!d)return;
    lab.frameWarn=lab.opt(hx::FrameTime).n("threshold",25);
    const double fps=lab.cfg.enabled[hx::Fps]?lab.opt(hx::Fps).n(game?"fps":"menu",game?120:60,30,1000):0;
    const double interval=lab.cap.select(d->getAnimationInterval(),fps);
    if(interval>0&&!d->isPaused())d->setAnimationInterval(interval);
    lab.nextFrameCheck=0;
#ifdef GEODE_IS_WINDOWS
    using SetSwap=BOOL(WINAPI*)(int);
    using GetSwap=int(WINAPI*)();
    static int saved=-1;
    if(lab.cfg.enabled[hx::Vsync]||saved>=0){
        auto setSwap=reinterpret_cast<SetSwap>(wglGetProcAddress("wglSwapIntervalEXT"));
        auto getSwap=reinterpret_cast<GetSwap>(wglGetProcAddress("wglGetSwapIntervalEXT"));
        // Some Windows OpenGL drivers return non-callable sentinel values.
        auto callable=[](auto proc){
            auto address=reinterpret_cast<std::uintptr_t>(proc);
            return address>3&&address!=std::numeric_limits<std::uintptr_t>::max();
        };
        if(wglGetCurrentContext()&&callable(setSwap)&&callable(getSwap)){
            if(saved<0)saved=getSwap();
            setSwap(lab.cfg.enabled[hx::Vsync]?int(lab.opt(hx::Vsync).yes("on",true)):saved);
            if(!lab.cfg.enabled[hx::Vsync])saved=-1;
        }
    }
#endif
}
void musicSettings(PlayLayer* l){
    auto audio=FMODAudioEngine::get();if(!audio)return;
    bool use=l&&lab.on(hx::Music)&&l->m_isPracticeMode;
    if(use&&lab.originalMusic<0)lab.originalMusic=audio->getBackgroundMusicVolume();
    if(use&&lab.musicSync){
        audio->setBackgroundMusicVolume(float(lab.opt(hx::Music).n("volume",.8)));
        if(lab.opt(hx::Music).yes("sync",true)){
            double pos=1000*l->m_gameState.m_levelTime+lab.opt(hx::Music).n("offset");
            if(std::isfinite(pos))audio->setMusicTimeMS(unsigned(std::clamp(pos,0.,36000000.)),false,0);
        }
    }
    lab.musicSync=false;
    if(!use&&lab.originalMusic>=0){audio->setBackgroundMusicVolume(float(lab.originalMusic));lab.originalMusic=-1;}
    double pitch=l&&lab.on(hx::Speed)&&lab.opt(hx::Speed).yes("sync",true)?lab.speed:1;
    if(l&&lab.on(hx::Pitch))pitch*=std::exp2(lab.opt(hx::Pitch).n("shift",0,-12,12)/12);
    pitch=std::clamp(pitch,.05,6.);
    if(std::abs(lab.lastPitch-pitch)>.004||(pitch==1&&lab.lastPitch!=1)){
        audio->setChannelPitch(0,AudioTargetType::MusicChannel,float(pitch));lab.lastPitch=pitch;
    }
}
void sampleVariables(PlayLayer* l,bool slow){
    auto& v=lab.vars;auto& s=lab.stats;auto& r=s.current;
    auto p=l?l->m_player1:nullptr;auto level=l?l->m_level:nullptr;
    v.set("fps",lab.frames.rate);v.set("fps.average",s.average);v.set("fps.minimum",s.low);v.set("fps.maximum",s.maximum);
    v.set("fps.limit",1./std::max(.0001,CCDirector::sharedDirector()->getAnimationInterval()));
    v.set("frameTime",s.frame);v.set("frameSpikes",s.spikes);v.set("tps",lab.tps);v.set("inputDelay",lab.inputDelay);
    v.set("cps",r.cps());v.set("cps.maximum",r.peak);v.set("cps.average",r.clicks/std::max(1.,r.time));
    v.set("cps.peak",r.peak);v.put("input.state",r.state());
    v.set("input.held",r.heldInputs()>0);v.set("input.count",r.heldInputs());
    v.set("input.p1",r.heldBy(false));v.set("input.p2",r.heldBy(true));
    v.set("clicks",r.clicks);v.set("releases",r.releases);v.set("holdTime",r.held());v.set("framePerfects",r.shortTaps);
    v.set("attempt",l?l->m_attempts:s.attempts);v.set("attempts.session",s.attempts);v.set("deaths",s.realDeaths);
    v.set("progress",lab.previousProgress);v.set("bestRun",std::max(r.progress,s.best.progress));v.set("previousRun",s.previous.progress);
    v.put("gamemode",modeNames[lab.mode]);v.set("speed",lab.speed*(p?p->m_playerSpeed:1));
    v.set("gravity",p&&p->m_isUpsideDown?-1:1);
    v.set("player.x",p?p->getPositionX():0);v.set("player.y",p?p->getPositionY():0);
    v.set("player.rotation",p?p->getRotation():0);v.set("player.velocity",p?p->m_yVelocity:0);
    v.set("player.dual",l&&l->m_gameState.m_isDualMode);v.set("practice",l&&l->m_isPracticeMode);
    v.set("noclip.enabled",lab.on(hx::Noclip));v.set("noclip.accuracy",r.accuracy());v.set("noclipAccuracy",r.accuracy());
    v.set("noclip.deaths",r.clips);v.set("noclip.lastDeath",r.lastClip);v.put("noclip.tintColor",lab.opt(hx::Noclip).get("color"));
    v.set("collision.object",s.collisionID);v.set("collision.gap",s.gap);
    v.set("practice.completions",s.completed);v.set("section.runs",s.sections);v.set("currentBest",lab.record);
    v.set("runTime",r.time);v.set("sessionTime",lab.elapsed);v.set("totalPlaytime",lab.played+lab.elapsed);
    v.set("hyper.activeCheats",lab.cfg.count);v.set("hyper.safeMode",l&&lab.owner==l?lab.attempt.safe:(safetySettings().requested()||(lab.autoSafe&&lab.cfg.protect)));v.put("cheat.name",lab.cheat);
    if(slow){
        lab.memory=processMemory();lab.peak=std::max(lab.peak,lab.memory);
        v.set("memoryUsage",lab.memory);v.set("memoryPeak",lab.peak);
        auto totals=liveValues();v.set("attempts.total",totals.attempts);v.set("attempts",totals.attempts);
        v.set("resets",totals.resets);v.set("completions",totals.completions);
        v.put("level.name",level?std::string(level->m_levelName):"No level");
        v.put("level.creator",level?std::string(level->m_creatorName):"");
        v.set("level.id",level?int(level->m_levelID):0);v.set("level.difficulty",level?int(level->m_difficulty):0);
        v.set("level.length",level?level->m_levelLength:0);v.set("level.objects",l&&l->m_objects?l->m_objects->count():0);
        v.put("player.name",gdUsername());
        if(auto stats=GameStatsManager::sharedState()){
            v.set("player.stars",stats->getStat("6"));v.set("player.moons",stats->getStat("28"));
            v.set("player.diamonds",stats->getStat("13"));v.set("player.demons",stats->getStat("5"));
        }
        auto c=tint(accent());v.put("hyper.accent",hx::hex(c.r*65536+c.g*256+c.b));
        auto t=std::time(nullptr);std::tm local{};
#ifdef GEODE_IS_WINDOWS
        localtime_s(&local,&t);
#else
        localtime_r(&t,&local);
#endif
        char str[40]{};std::strftime(str,40,"%H:%M:%S",&local);v.put("time",str);
        std::strftime(str,40,"%Y-%m-%d",&local);v.put("date",str);
    }
    lab.events.resolve(lab.journal.project,v);
}
