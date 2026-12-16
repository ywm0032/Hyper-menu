    hx::RunLog history;
    hx::Attempt personal;
    bool ghostDirty=false,summaryShown=false;
    double practiceElapsed=0,practiceBest=0;
    int practiceDeaths=0,practiceRuns=0;
    std::string levelName;
    hx::Budget detailBudget,performanceBudget;
    int contextSlot=-1;
    bool suspendRules=false;
    std::optional<hx::Config> base;
    std::array<hx::ProfileRule,4> rules{};
    std::array<std::string,4> profiles{};
    static std::string slotKey(int i){return "qol-slot-"+std::to_string(i);}
    void initQuality(){
        for(int i=0;i<4;++i){
            auto k=slotKey(i);
            profiles[i]=mod()->getSavedValue<std::string>(k,"");
            rules[i]={mod()->getSavedValue<std::string>(k+"-level",""),
                std::clamp(mod()->getSavedValue<int>(k+"-mode",-1),-1,7),
                std::clamp(mod()->getSavedValue<int>(k+"-practice",-1),-1,1)};
        }
        key=mod()->getSavedValue<std::string>("qol-last-key","");
        levelName=mod()->getSavedValue<std::string>("qol-last-level","");
        if(!key.empty())history.load(mod()->getSavedValue<std::string>(key+"runs",""));
    }
    void saveSlot(int i){
        profiles[i]=hx::captureTools(cfg);mod()->setSavedValue(slotKey(i),profiles[i]);
    }
    void storeRule(int i){
        auto k=slotKey(i);
        mod()->setSavedValue(k+"-level",rules[i].level);
        mod()->setSavedValue(k+"-mode",rules[i].mode);
        mod()->setSavedValue(k+"-practice",rules[i].practice);
    }
    void context(bool playing){
        int pick=-1;
        if(playing&&!suspendRules)for(int i=0;i<4;++i)if(!profiles[i].empty()&&rules[i].matches(key,mode,inPractice)){pick=i;break;}
        if(pick==contextSlot)return;
        if(base){cfg=std::move(*base);base.reset();}
        contextSlot=-1;
        if(pick>=0){
            hx::Config next;
            if(hx::unpackTools(profiles[pick],next)){
                base=std::move(cfg);cfg=std::move(next);contextSlot=pick;
            }
        }
        ++touchRevision;clock={};nextFrameCheck=nextFpsLabel=0;musicSync=true;
        budget=false;performanceBudget={};detailBudget={};
    }
    void beginQuality(){
        suspendRules=false;
        levelName=owner&&owner->m_level?std::string(owner->m_level->m_levelName):"Untitled";
        mod()->setSavedValue("qol-last-key",key);mod()->setSavedValue("qol-last-level",levelName);
        history.load(mod()->getSavedValue<std::string>(key+"runs",""));
        personal=hx::loadPath(mod()->getSavedValue<std::string>(key+"path",""));ghostDirty=false;
        practiceElapsed=practiceBest=0;practiceRuns=practiceDeaths=0;summaryShown=false;
        performanceBudget={};detailBudget={};
    }
    void recordQuality(){
        auto& r=stats.current;
        history.add({r.progress,r.time,r.accuracy(),r.clicks/std::max(.001,r.time),int(deadAt>=0),inPractice,attempt.restricted});
        if(inPractice){++practiceRuns;practiceBest=std::max(practiceBest,r.progress);}
        if(!r.path.empty()&&(personal.path.empty()||r.progress>personal.progress||
           (r.progress==personal.progress&&r.time<personal.time))){
            personal=r;ghostDirty=true;
        }
    }
    void summary(bool pause=false){
        if(!on(hx::Summary)||!inPractice||practiceElapsed<=0||summaryShown||(pause&&!opt(hx::Summary).yes("pause")))return;
        auto& r=stats.current;
        auto line="Practice   "+hx::clockText(practiceElapsed,false)+"   /   "+std::to_string(practiceRuns+int(!stats.recorded&&r.time>0))+
            " runs   /   "+hx::decimal(std::max(practiceBest,r.progress),1)+"% best";
        if(opt(hx::Summary).yes("deaths",true))line+="   /   "+std::to_string(practiceDeaths)+" deaths";
        toast(line,Notice::Info);summaryShown=!pause;
    }
    hx::Attempt const& ghost()const{
        auto source=opt(hx::Ghost).get("source");
        return source=="Previous"?stats.previous:source=="Session best"?stats.best:personal;
    }
    void adapt(double dt){
        auto sample=[&](hx::Budget& b,int id,bool use){
            if(!use){b={};return;}
            auto& a=opt(id);
            double target=a.n("target",60);
            if(cap.target>0)target=std::min(target,1./cap.target);
            b.sample(frames.rate,target,a.n("recovery",3),dt);
        };
        sample(performanceBudget,hx::Adaptive,on(hx::Adaptive));budget=performanceBudget.low;
        sample(detailBudget,hx::Detail,on(hx::Detail)&&opt(hx::Detail).yes("auto"));
    }
