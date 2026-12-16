    int qualityTab=0,bankIndex=0,collection=0,historyPage=0;
    std::string noteKey,noteName;
    std::vector<std::pair<std::string,std::string>> favouriteLevels;
    static constexpr char const* collections[]={"Learning","Favourites","Completed"};
    std::string collectionKey()const{return "qol-collection-"+std::to_string(collection);}
    hx::Bag readCollection()const{
        hx::Bag rows;hx::unpackFields(mod()->getSavedValue<std::string>(collectionKey(),""),rows);return rows;
    }
    void qualityPage(){
        float x=22,w=width-34;
        iconButton("hm-back.png"_spr,x,186,22,22,3605);
        heading("Utilities",x+30,198,12,white,w-150);
        command("hm-activity.png"_spr,"Hyper Analytics",x+w-105,186,105,22,2200+hx::Analytics,true);
        constexpr char const* tabs[]={"Profiles","Hyper Themes","Level notes","Attempt history"};
        for(int i=0;i<4;++i)button(tabs[i],x+i*(w+4)/4,156,(w-12)/4,21,3601+i,qualityTab==i);
        surface(x,17,w,132);
        float left=x+9,room=w-18;
        if(qualityTab<=1){
            float b=(room+4)/4;
            for(int i=0;i<4;++i)button(std::string(qualityTab?"Theme ":"Profile ")+std::to_string(i+1)+
                (qualityTab==0&&lab.contextSlot==i?"   /   Active":""),left+b*i,122,b-4,19,3612+i,bankIndex==i);
            if(!qualityTab){
                auto& rule=lab.rules[bankIndex];bool saved=!lab.profiles[bankIndex].empty();
                button("Save tools",left,94,b-4,21,3620,true);
                button("Load tools",left+b,94,b-4,21,3621);
                button("Clear rule",left+2*b,94,b-4,21,3625);
                button("Access wheel",left+3*b,94,b-4,21,2200+hx::Wheel);
                label(saved?"Auto switch when all filters match. Lowest profile number wins.":"Save your current tools first, then set optional filters.",left,83,7.6f,purple,room);
                float col=(room+4)/3;
                auto level=rule.level.empty()?"Any level":mod()->getSavedValue<std::string>(lab.slotKey(bankIndex)+"-name","This level");
                button(level,left,52,col-4,21,3622,!rule.level.empty());
                button(rule.mode<0?"Any mode":modeNames[rule.mode],left+col,52,col-4,21,3623,rule.mode>=0);
                button(rule.practice<0?"Any run":rule.practice?"Practice":"Normal",left+2*col,52,col-4,21,3624,rule.practice>=0);
                label(lab.contextSlot<0?"Tap Any level to use your current or last level. All filters off means manual.":"Edits save to the active profile. Clear its rule to restore your original tools.",left,34,7.4f,muted,room);
            }else{
                button("Save theme",left,90,b-4,23,3630,true);
                button("Apply theme",left+b,90,b-4,23,3631);
                button("Import",left+2*b,90,b-4,23,3632);
                button("Export current",left+3*b,90,b-4,23,3633);
                heading(lab.menu.get("theme")+"   /   Current theme",left,72,9.6f,white,room);
                label("Includes background art, colours, sizing, motion and button style.",left,56,7.5f,muted,room);
                command("hm-palette.png"_spr,"Customise theme",left,24,123,23,3634,true);
                label("Share a .hmtheme file",left+133,35,7.4f,purple,room-135);
            }
        }else if(qualityTab==2){
            float col=room*.55f;
            heading(noteKey.empty()?"Play a level first":noteName,left,133,9,white,col-76);
            button("Last level",left+col-70,123,65,18,3642);
            if(!noteKey.empty()){
                plate(left,54,col-5,63);
                nameInput=inputAt(left+2,56,col-9,59,"Write a local note",mod()->getSavedValue<std::string>(noteKey+"note",""),true);
                if(nameInput){nameInput->setWrap(true);nameInput->setMaxCharCount(512);
                    nameInput->setCallback([key=noteKey](std::string const& value){
                        if(hx::validText(value))mod()->setSavedValue(key+"note",value);
                    });
                }
                label("Saves as you type",left,36,7.4f,muted,col-98);
            }
            auto levels=readCollection();bool pinned=levels.data.count(noteKey);
            if(!noteKey.empty())button(pinned?"Remove":"Add to list",left+col-92,25,87,21,3641,!pinned);
            float right=left+col+5,rw=room-col-5;
            button(std::string(collections[collection])+"   /   Switch",right,122,rw,20,3640,true);
            favouriteLevels.assign(levels.data.begin(),levels.data.end());
            int pages=std::max(1,(int(favouriteLevels.size())+3)/4);
            historyPage=std::clamp(historyPage,0,pages-1);
            for(int i=0;i<4&&historyPage*4+i<int(favouriteLevels.size());++i){
                auto& entry=favouriteLevels[historyPage*4+i];button(entry.second,right,99-i*19,rw,17,3643+i,entry.first==noteKey);
            }
            if(favouriteLevels.empty())label("No levels in this list",right,95,7.6f,muted,rw);
            pager(right,30,rw,historyPage,pages,3650,3651);
        }else{
            auto& runs=lab.history.entries;
            auto pages=std::max(1,(int(runs.size())+4)/5);historyPage=std::clamp(historyPage,0,pages-1);
            heading(lab.key.empty()?"Play a level first":lab.levelName,left,135,9.5f,white,room-100);
            pager(x+w-94,135,85,historyPage,pages,3650,3651);
            label("Newest first     /     Progress     /     Time     /     CPS     /     Collision accuracy",left,117,7.5f,purple,room);
            if(runs.empty())label("Finish or restart an attempt to add it here.",left,83,8,muted,room);
            for(int i=0;i<5&&historyPage*5+i<int(runs.size());++i){
                auto& r=runs[runs.size()-1-historyPage*5-i];
                label(std::string(r.practice?"Practice":"Normal")+(r.assisted?"   /   Assist":"")+(r.deaths?"   /   Death":""),left,99-i*17,7.6f,r.assisted?ccColor3B{255,108,124}:white,room*.37f);
                label(hx::decimal(r.progress,1)+"%      "+hx::clockText(r.seconds,true)+"      "+hx::decimal(r.cps,1)+" CPS      "+hx::decimal(r.accuracy,2)+"%",left+room*.39f,99-i*17,7.6f,white,room*.61f);
            }
        }
    }
    void qualityAction(int id){
        auto& rule=lab.rules[bankIndex];
        if(id>=3600&&id<=3604){
            group=14;tool=-1;page=1;starsOnly=searching=false;qualityTab=std::max(0,id-3601);
            historyPage=0;noteKey=lab.key;noteName=lab.levelName;revealPage=true;
        }else if(id==3605){group=7;tool=-1;revealPage=true;}
        else if(id==3609){
            page=3;kind=hx::Animation;drawer=fold=sourceOpen=classic=librarian=previewOnly=false;
            templateChoice=-1;selectProject(0);revealPage=true;
        }else if(id==3610){
            int p=lab.history.recommend(lab.stats);if(p<0)return;
            auto& a=lab.cfg.opt[hx::Section];auto& coach=lab.opt(hx::Coach);
            a.set("start",std::max(0.,p-coach.n("lead",2)));a.set("end",std::min(100,p+5));a.set("goal",coach.n("goal",3));
            lab.stats.sections=0;lab.sectionStarted=false;
            lab.persist(hx::Section);tool=hx::Section;propertyPage=0;showReport=false;
            toast("Section set. Start practice and enable Section Practice.",Notice::Info);
        }else if(id>=3612&&id<=3615)bankIndex=id-3612;
        else if(id==3620){lab.saveSlot(bankIndex);applySettings(lab.owner);toast("Tool profile saved",Notice::Success);}
        else if(id==3621){
            if(lab.contextSlot>=0){toast("Clear the active rule before loading manually",Notice::Info);return;}
            if(!hx::unpackTools(lab.profiles[bankIndex],lab.cfg)){toast("Save a profile first",Notice::Info);return;}
            for(int i=0;i<hx::Tools;++i)lab.persist(i);
            applySettings(lab.owner);toast("Profile loaded",Notice::Success);
        }else if(id>=3622&&id<=3625){
            if(id==3622){
                if(rule.level.empty()&&lab.key.empty()){toast("Play a level first",Notice::Info);return;}
                rule.level=rule.level.empty()?lab.key:"";
                mod()->setSavedValue(lab.slotKey(bankIndex)+"-name",lab.levelName);
            }else if(id==3623)rule.mode=rule.mode==7?-1:rule.mode+1;
            else if(id==3624)rule.practice=rule.practice==1?-1:rule.practice+1;
            else rule={};
            lab.suspendRules=false;lab.storeRule(bankIndex);applySettings(lab.owner);
        }else if(id==3630||id==3631){
            auto path=mod()->getSaveDir()/("theme-"+std::to_string(bankIndex)+".hmtheme");
            auto ok=id==3630?writeTheme(path):readTheme(path);
            toast(ok?(id==3630?"Theme saved":"Theme applied"):"Theme missing or invalid",ok?Notice::Success:Notice::Error);
        }else if(id==3634){page=6;settingsTab=propertyPage=0;revealPage=true;}
        else if(id==3640){collection=(collection+1)%3;historyPage=0;}
        else if(id==3641&&!noteKey.empty()){
            auto levels=readCollection();
            if(!levels.data.erase(noteKey)){
                if(levels.data.size()>=48){toast("This list has 48 levels",Notice::Info);return;}
                levels.put(noteKey,noteName);
            }
            mod()->setSavedValue(collectionKey(),hx::packFields(levels));
        }else if(id==3642){noteKey=lab.key;noteName=lab.levelName;}
        else if(id>=3643&&id<3647){
            int i=historyPage*4+id-3643;if(i>=int(favouriteLevels.size()))return;
            noteKey=favouriteLevels[i].first;noteName=favouriteLevels[i].second;
        }else if(id==3650||id==3651)historyPage+=id==3650?-1:1;
    }
