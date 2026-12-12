    int speedTab=0,gadgetPage=0;
    bool extended=false,searching=false;
    std::string findTool,queryTool;
    void preferencesGrid(bool appearance){
        const float x=22,w=width-34;
        pageHeading("hm-settings.png"_spr,appearance?"Personalisation":"Shortcuts",appearance?"Motion, themes and launcher controls":"Actions while playing. Hold mode runs an action after 0.45 seconds.");
        if(!appearance)glyph("hm-settings.png"_spr,34,197,14);
        command("hm-back.png"_spr,"Back",x+w-60,187,60,20,1702);
        fields=appearance?hx::menuOptions:hx::shortcuts;
        auto& bag=appearance?lab.menu:lab.shortcuts;
        if(!appearance&&gadgetPage==2){
            std::array<std::string,7> actions={"Restart attempt","Toggle practice","Game settings","Graphics","Clone local level","Back","Instant Complete"};
            for(int i=0;i<7;++i){
#ifndef GEODE_IS_WINDOWS
                if(i==3)continue;
#endif
                auto w0=(w-6)/2;
                button(actions[i],x+i%2*(w0+6),146-i/2*30,w0,25,1750+i);
            }
            label("Instant Complete is a protected practice preview. No records or rewards.",x+2,45,7.1f,muted,w-7);
            command("hm-settings.png"_spr,"Shortcut settings",x,16,113,21,1701,true);return;
        }
        int per=10,pages=(int(fields.size())+per-1)/per;
        gadgetPage=std::clamp(gadgetPage,0,pages-1);
        surface(x,49,w,130);
        for(int i=0;i<per;++i)fieldCell(x+6+(w-6)/2*(i%2),152-i/2*24,(w-18)/2,21,gadgetPage*per+i);
        pager(x+w-86,29,86,gadgetPage,pages,1703,1704);
        command("hm-reset.png"_spr,"Defaults",x,19,72,20,1705);
        if(appearance)command("hm-image.png"_spr,"Choose image",x+78,19,95,20,1706);
        else{
            command("hm-settings.png"_spr,"Actions",x+78,19,72,20,1707);
            label(bag.yes("float")?"Visible in play":"Keys still work",x+155,29,7,muted,w-246);
        }
    }
    void speedDeck(){
        const float x=22,w=width-34,split=w*.34f,rx=x+split+6,rw=w-split-6;
        auto& opt=lab.opt(hx::Speed);
        iconButton("hm-back.png"_spr,x,186,22,22,1100);
        heading("Speedhack",x+29,201,11.5f,white,w-156);
        label("Automatic Safe Mode",x+29,189,7.1f,purple,w-164);
        plainIcon("hm-star.png"_spr,x+w-111,197,11,1101,20,flag(toolKey(hx::Speed)+"star")?ccColor3B{255,210,100}:muted);
        command("hm-type.png"_spr,"Keys",x+w-94,187,52,20,1712,speedTab==2);
        switcher(x+w-30,191,2000+hx::Speed,lab.cfg.enabled[hx::Speed]);
        surface(x,45,split,132);surface(rx,45,rw,132);
        text(canvas,hx::decimal(opt.n("factor",1),2)+"x",x+split*.5f,151,20,white,false,split-10,true);
        std::string state=!lab.cfg.enabled[hx::Speed]?"Off":!lab.on(hx::Speed)?lab.cfg.reason(hx::Speed):
            !hx::inSpeedRange(opt,lab.previousProgress)?"Outside range":"Active";
        text(canvas,state,x+split*.5f,130,7.4f,purple,false,split-10);
        float k=(split-17)/3;
        button("-",x+5,100,k,21,1714);button("1x",x+8+k,100,k,21,1715);button("+",x+11+2*k,100,k,21,1716);
        static constexpr double quick[]={.25,.5,.75,1.25,1.5,2};
        for(int i=0;i<6;++i)button(hx::decimal(quick[i])+"x",x+5+i%3*(k+3),74-i/3*22,k,19,1720+i,std::abs(opt.n("factor",1)-quick[i])<.001);
        static const std::array<std::string,4> names={"Speed","Range","Keys","Presets"};
        for(int i=0;i<4;++i)button(names[i],rx+5+i*(rw-7)/4,152,(rw-19)/4,19,1710+i,speedTab==i);
        if(speedTab==3){
            label("Tap to load. Hold a slot to save.",rx+8,138,7,muted,rw-16);
            for(int i=0;i<3;++i){
                auto key="speed-slot-"+std::to_string(i)+"-";
                auto saved=mod()->getSavedValue<std::string>(key+"factor","");
                button("Slot "+std::to_string(i+1)+"    "+(saved.empty()?"Empty":saved+"x"),rx+7,107-i*26,rw-14,22,1730+i);
            }
        }else{
            fields.clear();auto all=hx::options(hx::Speed);
            static const std::array<std::string,3> parts={"factor|step|sync|smooth|practice|meter","range|from|to|mode","key|hold|slower|faster"};
            for(auto& key:hx::split(parts[speedTab]))for(auto& field:all)if(field.key==key)fields.push_back(field);
            for(int i=0;i<int(fields.size());++i)fieldCell(rx+6+(rw-8)*.5f*(i%2),122-i/2*27,(rw-16)*.5f,23,i,true);
            if(speedTab==1){
                bool bad=opt.n("from")>=opt.n("to",100);
                label(bad?"End must be higher than Start.":"Only active between Start and End.",rx+9,71,7.3f,bad?ccColor3B{255,165,114}:muted,rw-18);
            }
            if(speedTab==2)label("Hold to apply speed until key release.",rx+9,71,7.1f,muted,rw-18);
        }
        const float bw=(w-12)/4;
        button("Reset",x,18,bw,21,1104);
        button("Frame Stepper",x+bw+4,18,bw,21,2200+hx::Step,lab.cfg.enabled[hx::Step]);
        button("Pitch Shifter",x+2*(bw+4),18,bw,21,2200+hx::Pitch,lab.cfg.enabled[hx::Pitch]);
        button("Fixed steps",x+3*(bw+4),18,bw,21,2200+hx::ClockRate,lab.cfg.enabled[hx::ClockRate]);
    }
    void deckAction(int id,bool held){
        if(id>=1710&&id<=1713){speedTab=id-1710;revealPage=true;return;}
        if(id>=1714&&id<=1725){
            auto& a=lab.cfg.opt[hx::Speed];double speed=a.n("factor",1),step=a.n("step",.05,.01,1);
            if(id==1715)speed=1;
            else if(id==1714||id==1716)speed+=id==1714?-step:step;
            else if(id>=1720){static constexpr double speeds[]={.25,.5,.75,1.25,1.5,2};speed=speeds[id-1720];}
            a.set("factor",std::clamp(speed,.1,4.));changed();return;
        }
        if(id>=1730&&id<1733){
            auto key="speed-slot-"+std::to_string(id-1730)+"-";auto& a=lab.cfg.opt[hx::Speed];
            if(!held&&mod()->getSavedValue<std::string>(key+"factor","").empty()){toast("Hold this slot to save",Notice::Info);return;}
            for(auto const& f:hx::options(hx::Speed)){
                if(held)mod()->setSavedValue(key+f.key,f.read(a));
                else a.put(f.key,mod()->getSavedValue<std::string>(key+f.key,f.initial));
            }
            if(!held)changed();
            toast(held?"Speed preset saved":"Speed preset loaded");return;
        }
        if(id==1707){gadgetPage=2;}
        if(id==1700){extended=true;gadgetPage=0;}
        if(id==1701){group=9;gadgetPage=0;tool=-1;starsOnly=false;searching=false;}
        if(id==1702){extended=false;group=0;gadgetPage=0;toolPage=0;}
        if(id==1703||id==1704)gadgetPage+=id==1703?-1:1;
        if(id==1705){
            if(page==6)hx::setDefaults(lab.menu,hx::menuOptions);else hx::setDefaults(lab.shortcuts,hx::shortcuts);
            lab.preferences(true);toast("Defaults restored");
        }
        if(id==1740){searching=!searching;toolPage=0;tool=-1;findTool.clear();queryTool.clear();group=0;starsOnly=false;}
        if(id==1741){findTool=queryTool;toolPage=0;}
        if(id==1742){tool=hx::Speed;speedTab=0;propertyPage=0;}
        if(id==1743){group=6;tool=-1;searching=false;starsOnly=false;}
        if(id==1744||id==1745)toolPage+=id==1744?-1:1;
        revealPage=id!=1703&&id!=1704&&id!=1741;
    }
    void shortcutCommand(int id){
        auto l=lab.owner;
        if(id==1755){close();return;}
        if(id==1752){
#ifdef GEODE_IS_WINDOWS
            auto scene=CCDirector::sharedDirector()->getRunningScene();
            auto menu=scene?scene->getChildByType<MenuLayer>(0):nullptr;
            if(menu){closeNow();menu->onOptions(nullptr);}
            else toast("Open Game settings from the main menu",Notice::Info);
#else
            if(auto screen=MoreOptionsLayer::create()){closeNow();screen->show();}
#endif
            return;
        }
#ifdef GEODE_IS_WINDOWS
        if(id==1753){
            if(auto screen=VideoOptionsLayer::create()){closeNow();screen->show();}return;
        }
#endif
        if(id==1754){
            auto editor=LevelEditorLayer::get();
            if(!editor||!editor->m_level){toast("Open your local level editor",Notice::Info);return;}
            auto data=editor->getLevelString();
            if(data.empty()||data.size()>8000000){toast("Cannot copy the current level",Notice::Error);return;}
            auto copy=GameLevelManager::sharedState()->createNewLevel();
            if(!copy){toast("Local copy failed",Notice::Error);return;}
            copy->m_levelName=std::string(editor->m_level->m_levelName)+" copy";
            copy->m_audioTrack=editor->m_level->m_audioTrack;copy->m_songID=editor->m_level->m_songID;
            copy->m_levelString=ZipUtils::compressString(data,false,0,0);toast("Local copy saved");return;
        }
        if(!l){toast("Open from pause during a level",Notice::Info);return;}
        if(id==1756&&!l->m_isPracticeMode){toast("Practice mode required",Notice::Warning);return;}
        queueQuick(id==1750?Quick::Restart:id==1751?Quick::Practice:Quick::Finish);
    }
