    int bookmarkPage=0,safetyTab=0;
    std::vector<int> groupedTools(){
        std::vector<int> out;
        for(int i=0;i<hx::Tools;++i){
#ifndef GEODE_IS_WINDOWS
            if(i==hx::Vsync)continue;
#endif
            if(searching){
                auto& spec=hx::specs[i];
                static const auto groups=hx::split("Gameplay|Practice|Performance|Visuals|Analytics|Editor Tools|Safety|Utilities|Universal|Shortcuts");
                if(hx::matchScore(spec.title,findTool)>=0||
                   hx::matchScore(groups[hx::category(i)],findTool)>=0||
                   hx::matchScore(spec.description,findTool)>=4000||
                   (i==hx::Mixer&&hx::matchScore("music speed volume pause audio offset fades",findTool)>=0)||
                   (i==hx::Music&&hx::matchScore("Custom Practice Music",findTool)>=0)||
                   (i==hx::Detail&&hx::matchScore("Automatic Low Detail Mode LDM",findTool)>=0)||
                   (i==hx::Checkpoints&&hx::matchScore("Checkpoint history naming",findTool)>=0)||
                   (i==hx::Timing&&hx::matchScore("Click timing visualiser",findTool)>=0)||
                   (i==hx::SessionInfo&&hx::matchScore("Session Intelligence",findTool)>=0)||
                   (i==hx::Photo&&hx::matchScore("Hide Interface",findTool)>=0)||
                   (i==hx::DeathFX&&hx::matchScore("Custom death particles",findTool)>=0)||
                   (i==hx::TouchDots&&hx::matchScore("Show Taps",findTool)>=0)||
                   (i==hx::WaveStyle&&hx::matchScore("Wave Trail Size",findTool)>=0)||
                   (i==hx::Fps&&hx::matchScore("FPS Limit",findTool)>=0))out.push_back(i);
                else for(auto const& f:spec.fields)if(hx::matchScore(spec.title+" "+f.name,findTool)>=0){out.push_back(i);break;}
            }else if(starsOnly?flag(toolKey(i)+"star"):hx::category(i)==group)out.push_back(i);
        }
        if(searching)std::stable_sort(out.begin(),out.end(),[&](int a,int b){
            return hx::matchScore(hx::specs[a].title,findTool)>hx::matchScore(hx::specs[b].title,findTool);
        });
        return out;
    }
    void toggleTool(int i){
        auto& cfg=lab.cfg;
        auto note=flipTool(i);
        if(cfg.enabled[i]&&!cfg.active[i]){
            auto why=cfg.reason(i);
            if(cfg.block[i]==hx::Block::Practice&&!hx::practiceLocked(i))why+=". Hold to change";
            toast(lab.cheat+"   /   "+why,Notice::Warning);
        }else if(note.empty())toast(lab.cheat+(cfg.enabled[i]?" enabled":" disabled"),cfg.enabled[i]?Notice::Success:Notice::Info);
        else toast(note,Notice::Warning);
    }
    std::vector<StartPosObject*> starts(){
        std::vector<StartPosObject*> out;
        auto l=lab.owner;if(!l||!l->m_startPosObjects)return out;
        for(auto p:CCArrayExt<StartPosObject>(l->m_startPosObjects))if(p)out.push_back(p);
        if(lab.opt(hx::Start).yes("smart",true))std::stable_sort(out.begin(),out.end(),[](auto a,auto b){return a->getPositionX()<b->getPositionX();});
        return out;
    }
    std::string bookmarkKey(){
        if(tool==hx::Start)return lab.key+"sp-"+std::to_string(lab.selectedStart);
        auto l=lab.owner;return lab.key+"cp-"+std::to_string(l&&l->m_checkpointArray?l->m_checkpointArray->count():0);
    }
    void saveBookmark(){
        if(!lab.owner||(tool!=hx::Start&&tool!=hx::Checkpoints))return;
        auto key=bookmarkKey();auto& a=lab.opt(tool);
        mod()->setSavedValue(key,a.get("name"));mod()->setSavedValue(key+"-star",a.yes("favourite"));
        if(tool==hx::Checkpoints&&!lab.cpHistory.empty()){
            auto& line=lab.cpHistory.back();auto pos=line.rfind("   ");
            line=(a.yes("favourite")?"* ":"")+a.get("name")+(pos==std::string::npos?"":line.substr(pos));
        }
    }
    void loadBookmark(){
        bookmarkPage=0;
        if(!lab.owner||(tool!=hx::Start&&tool!=hx::Checkpoints))return;
        auto key=bookmarkKey();auto& a=lab.cfg.opt[tool];
        a.put("name",mod()->getSavedValue<std::string>(key,tool==hx::Start?"Start":"Checkpoint"));
        a.set("favourite",flag(key+"-star"));
    }
    void analytics(float x,float w){
        using namespace hx;
        auto& s=lab.stats;auto& r=s.current;
        auto lines=s.report(tool);
        std::deque<double> graph;
        Bag style;style.put("graph","Bar");
        if(tool==Analytics){
            auto& a=lab.opt(tool);auto metric=a.get("metric","Progress");
            graph=lab.history.graph(metric);style.put("graph",a.get("view","Line"));
            bool bins=metric=="Deaths"||metric=="Attempts";
            lines={metric+"   /   "+decimal(lab.history.entries.size())+" runs",
                bins?"By 5% section":"Oldest to newest",
                graph.empty()?"Play a run to start":"Peak   "+decimal(*std::max_element(graph.begin(),graph.end()),2)};
            if(metric=="Accuracy")lines.push_back("Time clear of collisions");
            button("Attempt history",x+8,54,105,18,3604);
        }else if(tool==Coach){
            int p=lab.history.recommend(s);
            for(int i=0;i<20;++i)graph.push_back(s.deaths[i]+s.lastDeaths[i]);
            lines={p<0?"Play more attempts":"Practise "+decimal(p)+" - "+decimal(p+5)+"%",
                "From this and previous sessions","Local practice only"};
            if(p>=0)button("Use section",x+8,55,98,20,3610,true);
        }else if(tool==Heat||tool==Difficulty){
            for(int i=0;i<20;++i)graph.push_back(tool==Difficulty?s.density[i]+s.deaths[i]*4:s.deaths[i]);
            if(tool==Heat){
                style.put("graph","Heatmap");style.put("low",lab.opt(tool).get("low"));
                lines={"20 sections  /  5% each","Mode filter in Settings","Brighter cells show more collisions."};
                for(size_t m=0;m<modeNames.size();++m)if(lab.opt(tool).get("mode","Any")==modeNames[m])
                    graph.assign(lab.modeDeaths[m].begin(),lab.modeDeaths[m].end());
            }
            if(tool==Difficulty)lines={"Input presses + 4 per collision","Highest density at "+decimal(std::distance(graph.begin(),std::max_element(graph.begin(),graph.end()))*5)+"%","Based on this session"};
        }else if(tool==Modes){
            for(int i=0;i<8;++i){
                auto x0=x+11+(i%2)*w/2;auto y=137-(i/2)*20;
                auto sec=s.seconds[i];auto v=sec?decimal(100*(1-s.inContact[i]/sec),1)+"%":"--";
                label(modeNames[i]+"    "+v+"    "+decimal(s.hits[i])+" hits",x0,y,7.4f,white,w/2-16);
            }
            label("Estimated contact-free time per mode",x+11,56,6.8f,muted,w-22);return;
        }else if(tool==Timeline){
            double window=10/lab.opt(tool).n("zoom",1,1,16);
            auto track=[&](Attempt const& a,float y,int col){
                double start=std::max(0.,a.time-window);
                separator(x+10,y,w-20);
                for(auto const& q:a.inputs)if(q.t>=start){
                    float at=x+10+(w-20)*float((q.t-start)/window);
                    draw->drawSegment({at,y},{at,y+(q.down?8.f:-8.f)},.65f,ink(col));
                }
            };
            track(r,126,0xcf90ff);track(s.previous,101,0x53ddcb);
            label("Current and previous    /    "+decimal(window,1)+" seconds",x+10,76,7.4f,white,w-18);
            label("Held   "+decimal(r.held(),3)+" s     Last press   "+decimal(std::max(0.,r.time-r.lastInput),2)+" s ago",x+10,60,7.1f,muted,w-18);return;
        }else if(tool==Timing||tool==Compare){
            auto& other=s.previous.inputs;
            for(size_t i=0;i<std::min({r.inputs.size(),other.size(),size_t(60)});++i)
                graph.push_back(std::abs(r.inputs[i].t-other[i].t)*1000);
        }else if(tool==Collision){
            for(auto const& q:r.path)if(q.t>=r.time-2)graph.push_back(q.y);
            style.put("graph","Line");style.set("min",graph.empty()?0:*std::min_element(graph.begin(),graph.end())-1);
        }
        if(!graph.empty())chart(draw,graph,x+w*.53f,67,w*.43f,68,tool==Heat||tool==Analytics?lab.opt(tool).color("color"):0xb558ff,style);
        for(size_t i=0;i<lines.size();++i)label(lines[i],x+10,135-i*20,7.6f,i?muted:white,w*.47f);
        if(tool==SessionInfo)label("Personal best   "+decimal(lab.record,2)+"%",x+10,55,7.5f,purple);
    }
    CCLabelBMFont* fpsReadout=nullptr;
    double nextReadout=0;
    void updateFpsReadout(){
        if(!fpsReadout||nowSeconds()<nextReadout)return;
        nextReadout=nowSeconds()+.2;
        std::string value=lab.frames.rate>0?measuredRate():"Measuring...";
        if(lab.cap.target>0)value+=(gameplayFrames()?"   /   Game ":"   /   Menu ")+hx::decimal(1./lab.cap.target,0);
        fpsReadout->setString(value.c_str());
    }
    bool showReport=false;
    void advancedTool(){
        const float x=22,w=width-34;
        auto& spec=hx::specs[tool];auto const& a=lab.opt(tool);
        iconButton("hm-back.png"_spr,x,186,22,22,1100);
        heading(spec.title,x+30,202,10.8f,white,w-135);
        label(spec.description,x+30,190,6.9f,muted,w-134);
        bool saved=flag(toolKey(tool)+"star");
        plainIcon(saved?"hm-star-fill.png"_spr:"hm-star.png"_spr,x+w-84,198,12,1101,20,saved?ccColor3B{255,208,74}:muted);
        switcher(x+w-32,191,2000+tool,lab.cfg.enabled[tool]);
        surface(x,48,w,131);
        std::string status=spec.assist?"Assisted runs stay local":a.yes("protect")?"Auto Safe trigger":"Standard";
        if(lab.cfg.enabled[tool])status+=lab.on(tool)?"   /   Active":"   /   "+lab.cfg.reason(tool);
        else if(hx::practiceLocked(tool))status+="   /   Practice only";
        label(status,x+9,166,7,purple,w-110);
        if(tool==hx::Noclip){
            static const char* tabs[]={"Players","Flash","Limits & sound"};
            propertyPage=std::clamp(propertyPage,0,2);
            fields=hx::noclipFields(propertyPage);
            float tw=(w-24)/3;
            for(int i=0;i<3;++i)button(tabs[i],x+8+i*(tw+4),136,tw,20,1143+i,propertyPage==i);
            for(int j=0;j<int(fields.size());++j)
                fieldCell(x+8+(j%2)*(w-10)/2,109-j/2*27,(w-22)/2,23,j);
            if(propertyPage==0){
                auto p1=a.yes("p1",true),p2=a.yes("p2",true);
                label(p1&&p2?"Full Noclip":p1?"Player 1 only":p2?"Player 2 only":"Select a player",x+w-102,166,7,white,94);
            }
            if(propertyPage==1){
                float cx=x+w*.75f-2;
                auto sample=roundedAsset(canvas,"hm-accent.png"_spr,cx,66.5f,(w-22)/2,23,5,colour(a.color("color",0xff365e)));
                if(sample)sample->setOpacity(GLubyte(255*a.n("opacity",.32,0,1)));
                text(canvas,a.yes("tint",true)?"Tint preview":"Tint off",cx,66.5f,7.6f,white,false,w*.42f,true);
            }else if(propertyPage==2){
                label("Set either limit to 0 to ignore it.",x+9,66,7.3f,muted,w-18);
            }
            toolFooter(x,w);return;
        }
        fields=hx::options(tool);
        if(tool==hx::Speed)for(auto& f:fields)if(f.key=="factor")f.step=a.n("step",.05);
        bool report=(tool>=hx::Collision&&tool<hx::Challenge)||tool==hx::Analytics;
        if(tool==hx::Music||tool==hx::DeathAudio||tool==hx::MenuMusic)
            button("Import audio",x+w-90,157,81,17,3611,true);
        if(report&&!fields.empty())button(showReport?"Settings":"Report",x+w-78,157,69,17,1108,showReport);
        if(report&&(showReport||fields.empty()))analytics(x,w);
        else{
            bool extra=tool==hx::Start||tool==hx::Checkpoints||tool==hx::Challenge||tool==hx::Fps;
            int per=extra?4:6;int pages=std::max(1,(int(fields.size())+per-1)/per);
            propertyPage=std::clamp(propertyPage,0,pages-1);
            for(int j=0;j<per;++j)fieldCell(x+8+(j%2)*(w-10)/2,131-j/2*26,(w-22)/2,22,propertyPage*per+j);
            if(pages>1)pager(extra?x+w-88:x+w/2-40,60,80,propertyPage,pages,1102,1103);
            if(tool==hx::Start){
                command("hm-left.png"_spr,"Previous",x+8,79,75,18,1109);
                command("hm-right.png"_spr,"Next",x+88,79,64,18,1110);
                auto best=mod()->getSavedValue<double>(lab.key+"sp-best-"+std::to_string(lab.selectedStart),0);
                label(lab.owner?std::to_string(lab.selectedStart+1)+" / "+std::to_string(starts().size())+"   Best "+hx::decimal(best,1)+"%":"Open from pause",x+161,88,7,white,w-174);
            }
            if(tool==hx::Checkpoints){
                auto l=lab.owner;int n=l&&l->m_checkpointArray?int(l->m_checkpointArray->count()):0;
                command("hm-trash.png"_spr,"Remove latest",x+8,85,102,18,1111);
                label(std::to_string(n)+" checkpoints",x+116,94,7.3f,white);
                auto total=int(lab.cpHistory.size()),historyPages=std::max(1,(total+1)/2);
                bookmarkPage=std::clamp(bookmarkPage,0,historyPages-1);
                for(int j=0;j<2&&bookmarkPage*2+j<total;++j)
                    label(lab.cpHistory[total-1-bookmarkPage*2-j],x+9,76-12*j,7,muted,w-104);
                if(historyPages>1)pager(x+w-91,69,82,bookmarkPage,historyPages,1147,1148);
            }
            if(tool==hx::Challenge)label("Consecutive runs   "+std::to_string(lab.stats.successes)+"      Wins   "+std::to_string(mod()->getSavedValue<int>(lab.key+"wins",0)),x+10,83,8,purple,w-20);
            if(tool==hx::Fps){
                button(lab.showFps?"FPS display on":"FPS display off",x+8,76,104,21,1146,lab.showFps);
                fpsReadout=menuFont("Measuring...","hm-ui-bold.fnt"_spr);
                if(fpsReadout){
                    fpsReadout->setAnchorPoint({0,.5f});fpsReadout->setPosition({x+122,86});
                    fpsReadout->setScale(hypermenu::fontScale(8,fpsReadout->getContentSize().height));
                    canvas->addChild(fpsReadout,2);nextReadout=0;updateFpsReadout();
                }
                label("Menu FPS applies while paused. Resume to measure Gameplay FPS.",x+9,60,7.1f,muted,w-96);
            }else if(!extra&&pages==1)label(lab.cfg.suspended[tool]>=0?"Suspended by a conflicting tool":lab.cfg.enabled[tool]&&!lab.cfg.active[tool]?"Waiting for the selected mode":"Tap a value to change it.",x+9,60,7.1f,muted,w-20);
        }
        toolFooter(x,w);
    }
    void toolFooter(float x,float w){
        float bw=(w-10)/3;
        command("hm-reset.png"_spr,"Defaults",x,20,bw,20,1104);
        command("hm-save.png"_spr,"Save preset",x+bw+5,20,bw,20,1105);
        command("hm-folder.png"_spr,"Load preset",x+2*(bw+5),20,bw,20,1106);
    }
    void cosmeticGrid(){
        loadCosmetics();
        const float x=22,w=width-34;
        bool utilities=group==13;
        iconButton("hm-back.png"_spr,x,186,22,22,utilities?1127:1120);
        heading(utilities?"Unlocks":"Cosmetics",x+29,200,11.5f);
        label("Local choices",x+29,188,7.4f,muted,w-298);
        command("hm-palette.png"_spr,"Icon Studio",x+w-262,186,77,22,3700,true);
        if(utilities)command("hm-check.png"_spr,"Unlock all",x+w-181,186,96,22,3562,true);
        else command("hm-eye.png"_spr,"Preview Studio",x+w-181,186,96,22,3540,true);
        command("hm-reset.png"_spr,"Reset All",x+w-80,186,80,22,3501+Cosmetics::Count);
        auto pick=[&](int i,float xx,float y,float size){
            bool direct=cosmetics.direct(i);
            auto title=utilities&&i==Cosmetics::Everything?"All cosmetics":Cosmetics::names[i];
            if(cosmetics.includes(i)&&!direct){
                roundedAsset(canvas,buttonTexture(false),xx+size/2,y+13,size,26,5,white);
                text(canvas,title,xx+size/2,y+13,8.2f,purple,false,size-10,true);
            }else button(title,xx,y,size,26,3501+i,direct);
        };
        const int columns=utilities?4:3;
        const float col=(w-5*(columns-1))/columns;
        if(utilities)button("Unlock Demons",x,150,col,26,3560,flag(DEMON_OPTION));
        pick(Cosmetics::Everything,x+(columns-3)*(col+5),150,col);
        pick(Cosmetics::Icons,x+(columns-2)*(col+5),150,col);
        pick(Cosmetics::Fire,x+(columns-1)*(col+5),150,col);
        for(int i=0;i<12;++i)pick(i,x+i%columns*(col+5),119-i/columns*30,col);
        if(utilities){
            glyph("hm-shield.png"_spr,x+7,43,11,purple);
            label("Clubstep, Theory of Everything 2 and Deadlocked",x+17,43,8.4f,white,w-18);
            label("Runs opened early stay local. Earned levels play normally.",x+17,30,7.7f,muted,w-18);
        }
        label(cosmetics.direct(Cosmetics::Icons)||cosmetics.direct(Cosmetics::Everything)?
            "Purple text follows a master switch. Turn it off to edit those choices.":
            "Choose a style in the garage. Turning it off restores your earned selection.",x+2,utilities?16:18,7.3f,muted,w-4);
    }
    void unlockAction(int id){
        loadCosmetics();
        if(id==3500||id==3561){
            group=id==3500?10:13;starsOnly=searching=false;toolPage=0;revealPage=true;
        }else if(id==3560){
            bool enable=!flag(DEMON_OPTION);
            setDemonAccess(enable);
            toast(enable?"Main Demons enabled for local play":"Main Demon access restored",Notice::Info);
        }else if(id==3562&&group==13){
            if(!cosmetics.direct(Cosmetics::Everything))changeCosmetics(Cosmetics::Everything);
            setDemonAccess(true);
            toast("All local unlocks enabled",Notice::Success);
        }else if(id==3501+Cosmetics::Count){
            changeCosmetics(Cosmetics::Count);
            if(group==13)setDemonAccess(false);
            toast(group==13?"Local unlocks reset":"Original cosmetics restored",Notice::Success);
        }else if(id>=3501&&id<3501+Cosmetics::Count){
            int item=id-3501;
            if(group==7&&cosmetics.direct(Cosmetics::Everything)){
                group=13;revealPage=true;
                toast("Turn off All cosmetics to adjust individual icons",Notice::Info);
            }else changeCosmetics(item);
        }
    }
    CCNodeRGBA* searchResults=nullptr;
    bool refreshSearch=false;
    size_t searchActionCount=0,searchPressCount=0;
    void drawSearch(){
        if(refreshSearch){toolPage=0;findTool=queryTool;}
        refreshSearch=false;
        actions.resize(searchActionCount);pressTargets.resize(searchPressCount);
        auto saved=canvas;canvas=searchResults;canvas->removeAllChildrenWithCleanup(true);
        drawTools(22,width-34);canvas=saved;
    }
    void drawTools(float x,float w){
            auto ids=groupedTools();
            static const std::array<std::pair<char const*,int>,9> links={{{"Icon Studio",3700},{"Settings Profiles",3601},{"Contextual Settings",3601},{"Hyper Themes",3602},{"Level Notes",3603},{"Favourite Level Collections",3603},{"Attempt History",3604},{"Animation Studio",3609},{"Smart Safe Mode",1126}}};
            if(searching&&!findTool.empty())for(int i=int(links.size())-1;i>=0;--i)
                if(hx::matchScore(links[i].first,findTool)>=0)ids.insert(ids.begin(),-1-i);
            int pages=std::max(1,(int(ids.size())+7)/8);toolPage=std::clamp(toolPage,0,pages-1);
            for(int i=0;i<8&&toolPage*8+i<int(ids.size());++i){
                auto t=ids[toolPage*8+i];float cw=(w-5)/2,xx=x+i%2*(cw+5),yy=116-i/2*24;
                if(t<0){
                    auto& link=links[-1-t];command("hm-right.png"_spr,link.first,xx,yy,cw,21,link.second,true);continue;
                }
                bool on=lab.cfg.enabled[t],waiting=on&&!lab.on(t);
                bool saved=flag(toolKey(t)+"star");
                auto tile=control(xx+22,yy,cw-70,21,2000+t);
                roundedAsset(tile,buttonTexture(on),0,0,cw-70,21,5,on?(waiting?ccColor3B{110,76,42}:tint(accent())):white);
                auto title=hx::specs[t].title;
                if(waiting)title+="   /   "+lab.cfg.reason(t);
                caption(tile,hx::specs[t].assist?"hm-shield.png"_spr:nullptr,title,cw-70,21,7.5f);
                plainIcon(saved?"hm-star-fill.png"_spr:"hm-star.png"_spr,xx+10,yy+10.5f,12,2400+t,20,saved?ccColor3B{255,208,74}:muted);
                switcher(xx+cw-45,yy+4.5f,2600+t,on);
                plainIcon("hm-settings.png"_spr,xx+cw-9,yy+10.5f,11,2200+t,18,white);
            }
            if(ids.empty())label(searching?"No matching tools":"Tap a star beside a tool to save it here.",x+9,97,8,muted,w-16);
            pager(x+w-82,29,82,toolPage,pages,1114,1115);
    }
    void toolGrid(){
        if(tool==hx::Speed){speedDeck();return;}
        if(tool==hx::TouchDots){touchDeck();return;}
        if(tool>=0){advancedTool();return;}
        const float x=22,w=width-34;
        static const auto groups=hx::split("Gameplay|Practice|Performance|Visuals|Analytics|Editor Tools|Safety|Utilities|Universal|Shortcuts");
        heading("Cheats",x,199,12);
        button("Cosmetics",x+48,188,std::min(92.f,w-270),21,3500);
        command("hm-gauge.png"_spr,"Speedhack",x+w-218,188,78,21,1742,true,7.1f);
        iconButton("hm-search.png"_spr,x+w-135,188,21,21,1740,searching);
        iconButton("hm-star.png"_spr,x+w-109,188,21,21,1112,starsOnly);
        command("hm-power.png"_spr,"Reset assists",x+w-83,188,83,21,1113,false,7);
        if(searching){
            plate(x,151,w-66,24);
            searchInput=inputAt(x+6,152,w-78,22,"Search features, settings or categories",queryTool);
            if(searchInput){searchInput->setMaxCharCount(48);searchInput->setCallback([this](std::string const& value){queryTool=value;refreshSearch=true;});}
            button("Find",x+w-61,151,61,24,1741,true);
        }else for(int i=0;i<10;++i){
            float bw=(w-12)/5;
            button(groups[i],x+(i%5)*(bw+3),163-(i/5)*20,bw,17,1120+i,group==i&&!starsOnly);
        }
        if(group==6&&!starsOnly&&!searching){
            surface(x,46,w,91);
            preference("Safe Mode",x,123,w/2,630,flag("safe-mode"));
            preference("Smart Safe Mode",x+w/2,123,w/2,631,flag("auto-safe",true));
            static const std::array<std::string,3> names={"Safe Mode reasons","Active tools","Waiting & conflicts"};
            for(int i=0;i<3;++i)button(names[i],x+6+i*(w-9)/3,95,(w-18)/3,18,1140+i,safetyTab==i);
            auto protection=safetySettings();
            std::vector<std::pair<int,std::string>> rows;
            auto row=[&](std::string text,int id=-1){rows.emplace_back(id,std::move(text));};
            if(safetyTab==0){
                if(protection.manual)row("Manual Safe Mode");
                if(protection.automatic)for(unsigned i=0;i<hypermenu::nativeFeatures.size();++i)
                    if((protection.triggers&protection.enabled)&(1u<<i))row(std::string(hypermenu::nativeFeatures[i].name)+"   /   Auto Safe");
            }
            for(int i=0;i<hx::Tools;++i){
                auto& s=hx::specs[i];
                if(safetyTab==0&&lab.on(i)&&(s.assist||(protection.automatic&&lab.opt(i).yes("protect"))))
                    row(s.title+(s.assist&&!protection.automatic?"   /   Local only":"   /   Auto Safe"),i);
                if(safetyTab==1&&lab.on(i))row(s.title,i);
                if(safetyTab==2){
                    int blocker=lab.cfg.suspended[i];
                    if(blocker>=0&&blocker<hx::Tools)row(s.title+"   /   Paused by "+hx::specs[blocker].title,i);
                    else if(lab.cfg.enabled[i]&&!lab.on(i))row(s.title+"   /   "+lab.cfg.reason(i),i);
                }
            }
            if(safetyTab==0&&lab.previewFinish&&lab.owner)row("Practice finish preview");
            if(rows.empty()){
                if(safetyTab==0)row(markedAttempt(lab.owner)?"Earlier assist   /   Protected until restart":"No protection triggers active");
                else row(safetyTab==1?"No active tools":"No tools waiting or suspended");
            }
            int pages=(int(rows.size())+3)/4;
            toolPage=std::clamp(toolPage,0,pages-1);
            for(int i=0;i<4&&toolPage*4+i<int(rows.size());++i){
                auto& [id,line]=rows[toolPage*4+i];
                float bw=(w-15)/2,xx=x+6+i%2*(bw+3),yy=72-i/2*21;
                if(id>=0)button(line,xx,yy,bw,18,2200+id);
                else label(line,xx+3,yy+9,7.2f,muted,bw-6);
            }
            pager(x+w-82,29,82,toolPage,pages,1114,1115);
        }else{
            if(searching){
                searchResults=CCNodeRGBA::create();canvas->addChild(searchResults,2);
                searchActionCount=actions.size();searchPressCount=pressTargets.size();drawSearch();
            }else drawTools(x,w);
        }
        auto prefs=safetySettings();
        bool safe=prefs.requested()||(prefs.automatic&&lab.cfg.protect);
        bool local=markedAttempt(lab.owner)||lab.cfg.assisted;
        glyph("hm-shield.png"_spr,x+6,29,11,safe?ccColor3B{116,241,180}:local?ccColor3B{255,204,130}:muted);
        label(safe?"Safe Mode on":local?"Local only":"Normal progress",x+16,29,7.1f,white,88);
        if(searching)return;
        if(group==1&&!starsOnly&&!searching)
            command("hm-play.png"_spr,"Collision Sandbox",x+104,18,std::min(139.f,w-194),22,3550,true);
        else if(lab.cfg.block[hx::Noclip]==hx::Block::Practice)
            button("Noclip in both modes",x+104,18,std::min(139.f,w-194),22,1117,true);
        else command("hm-type.png"_spr,"HUD labels",x+112,19,85,19,1116,false,7);
    }
    bool toolAction(int id,bool held){
        if(id>=2400&&id<2400+hx::Tools){
            auto key=toolKey(id-2400)+"star";toggle(key);
            toast(flag(key)?"Added to favourites":"Removed from favourites",Notice::Info);
        }
        else if(id>=2600&&id<2600+hx::Tools)toggleTool(id-2600);
        else if(id>=2000&&id<2000+hx::Tools&&(!held||tool>=0))toggleTool(id-2000);
        else if(id>=2000&&id<2400){tool=(id-2000)%200;if(tool>=hx::Tools){tool=-1;return false;}speedTab=0;propertyPage=0;showReport=(tool>=hx::Collision&&tool<hx::Challenge)||tool==hx::Analytics;loadBookmark();revealPage=true;}
        else if(id==1125){page=8;tool=-1;group=0;searching=starsOnly=false;editorChanged();revealPage=true;}
        else if(id>=1120&&id<1130){group=id-1120;gadgetPage=0;searching=false;starsOnly=false;toolPage=0;tool=-1;if(group==7)favourites=false;}
        else if(id==1100){tool=-1;propertyPage=0;revealPage=true;}
        else if(id>=1140&&id<=1142){safetyTab=id-1140;toolPage=0;}
        else if(id==1146&&tool==hx::Fps)applyFeature(2);
        else if((id==1147||id==1148)&&tool==hx::Checkpoints)bookmarkPage+=id==1147?-1:1;
        else if(id>=1143&&id<=1145&&tool==hx::Noclip){propertyPage=id-1143;revealPage=true;}
        else if(id==1112){searching=false;starsOnly=!starsOnly;toolPage=0;}
        else if(id==1113){lab.resetAll();applySettings(lab.owner);toast("Gameplay tools reset",Notice::Warning);}
        else if(id==1114||id==1115)toolPage+=id==1114?-1:1;
        else if(id==1117){
            lab.cfg.opt[hx::Noclip].set("practice",0);lab.persist(hx::Noclip);applySettings(lab.owner);
            toast(lab.on(hx::Noclip)?"Noclip active in both modes":lab.cfg.reason(hx::Noclip),Notice::Info);
        }
        else if(id==1116){page=3;kind=0;selected=0;revealPage=true;}
        else if(tool>=0){
            auto prefix=toolKey(tool);
            if(id==1101)toggle(prefix+"star");
            if(id==1102||id==1103)propertyPage+=id==1102?-1:1;
            if(id==1108)showReport=!showReport;
            if(id>=1104&&id<=1106){
                int bank=tool==hx::TouchDots?TouchStorage::selected():0;
                if(bank)prefix=inputfx::presetPrefix(prefix,bank);
                if(id==1106&&!flag(prefix+"preset")){toast("Save a preset first",Notice::Info);return false;}
                auto& a=lab.cfg.opt[tool];
                if(tool==hx::TouchDots){
                    if(id==1104)TouchStorage::setSlot(0,0);
                    else if(!TouchStorage::copy(id==1105,bank)){
                        toast("Could not copy the touch image",Notice::Error);return false;
                    }
                }
                for(auto const& f:hx::options(tool)){
                    if(id==1105)mod()->setSavedValue(prefix+"preset-"+f.key,f.read(a));
                    else{
                        // Presets from before the simple circle used the full editor.
                        auto fallback=tool==hx::TouchDots&&f.key=="advancedTouch"?std::string("1"):f.initial;
                        a.put(f.key,id==1104?f.initial:f.restored(mod()->getSavedValue<std::string>(prefix+"preset-"+f.key,fallback)));
                    }
                }
                if(id==1105)mod()->setSavedValue(prefix+"preset",true);else changed();
                toast(id==1104?"Defaults restored":id==1105?"Preset saved":"Preset loaded");
            }
            if(id>=1109&&id<=1111){
                auto l=lab.owner;
                if(!l||!lab.on(tool)){toast("Enable this tool and pause a level first",Notice::Info);return false;}
                if(id==1111){
                    if(l->m_isPracticeMode&&l->m_checkpointArray&&l->m_checkpointArray->count()){
                        l->removeCheckpoint(false);if(!lab.cpHistory.empty())lab.cpHistory.pop_back();lab.sectionStarted=false;loadBookmark();toast("Last checkpoint removed",Notice::Info);
                    }else toast("No practice checkpoints",Notice::Info);
                }else{
                    auto all=starts();int n=int(all.size());
                    if(!n){toast("This level has no StartPos",Notice::Info);return false;}
                    lab.finish();
                    lab.selectedStart=(lab.selectedStart+(id==1109?-1:1)+n+1)%(n+1);
                    if(lab.selectedStart==n)lab.selectedStart=-1;
                    l->switchToStartPosObject(lab.selectedStart>=0?all[lab.selectedStart]:nullptr);
                    loadBookmark();toast(lab.opt(tool).get("name","Start"));
                }
            }
        }
        return true;
    }
