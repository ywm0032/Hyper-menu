    hypermenu::manual::Reader reader;
    void startReading(){
        if(!reader.loaded)reader.restore(mod()->getSavedValue<std::string>("guide-place",""),
                                         mod()->getSavedValue<std::string>("guide-saved",""));
    }
    void rememberPage(){
        if(auto a=reader.article())mod()->setSavedValue("guide-place",a->key());
    }
    void openChapter(std::string const& name){
        startReading();reader.filter(name,"");rememberPage();
        page=7;detail=-1;fieldIndex=-1;revealPage=true;
    }
    bool manualBack(){
        if(reader.contents){reader.contents=false;return true;}
        if(reader.savedOnly||!reader.query.empty()||!reader.chapter.empty()){
            auto prev=reader.article();
            reader.filter("","");
            if(prev)reader.select(int(prev-hypermenu::manual::articles().data()));
            return true;
        }
        return false;
    }
    void manualAction(int id){
        using namespace hypermenu::manual;
        if(id==3211){toggle("guide-full");return;}
        if(id==3200){reader.contents=!reader.contents;revealPage=true;return;}
        if(id==3201||id==3202){
            if(reader.contents){reader.contents=false;return;}
            reader.select(reader.current+(id==3201?-1:1));
        }else if(id==3203||id==3204){
            int pages=std::max(1,(int(reader.rows.size())+Reader::perPage-1)/Reader::perPage);
            reader.list=std::clamp(reader.list+(id==3203?-1:1),0,pages-1);return;
        }else if(id==3205)reader.filter("",reader.draft);
        else if(id==3206)reader.filter("","");
        else if(id==3207)reader.filter("","",!reader.savedOnly);
        else if(id==3208){mod()->setSavedValue("guide-saved",reader.toggle());rememberPage();return;}
        else if(id>=3220&&id<3220+Reader::perPage)reader.select(reader.list*Reader::perPage+id-3220);
        else if(id>=3240&&id<3240+int(chapters.size()))reader.filter(chapters[id-3240],"");
        else if(auto a=reader.article()){
            if(id==3209&&!a->code.empty()){
                bool ok=geode::utils::clipboard::write(a->code);
                toast(ok?"Example copied":"Copy unavailable",ok?Notice::Success:Notice::Warning);return;
            }
            if(id==3210){
                if(a->tool>=0){
                    page=1;tool=a->tool;group=hx::category(tool);speedTab=propertyPage=0;
                    showReport=tool>=hx::Collision&&tool<hx::Challenge;loadBookmark();
                }else if(a->chapter=="Editor Tools"){page=8;editSection(0);}
                else if(a->chapter=="Settings"){page=6;settingsTab=0;}
                else if(a->chapter=="Studio files"){page=4;studio=2;pane=StudioPane::Editor;}
                else{
                    page=3;drawer=fold=sourceOpen=classic=librarian=previewOnly=false;templateChoice=-1;
                    kind=(a->sample>=0&&a->sample<hx::Kinds)?a->sample:hx::Label;
                    auto items=lab.journal.project.list(kind);
                    selectProject(items.empty()?0:items.front());
                }
            }
        }
        rememberPage();revealPage=true;
    }
    void manualPage(){
        using namespace hypermenu::manual;
        startReading();
        float x=22,w=width-34,side=std::min(151.f,w*.30f);
        heading("Guide",x,197,12,white,41);
        command("hm-book.png"_spr,"Contents",x+42,186,69,22,3200,reader.contents);
        plate(x+116,186,w-168,22);
        searchInput=inputAt(x+118,186,w-193,22,"Search guide",reader.draft);
        if(searchInput){
            searchInput->setMaxCharCount(64);
            searchInput->setCallback([this](std::string const& s){reader.draft=s;});
        }
        plainIcon("hm-close.png"_spr,x+w-63,197,10,3206,19,muted);
        iconButton("hm-search.png"_spr,x+w-47,186,21,22,3205,!reader.query.empty());
        iconButton("hm-bookmark.png"_spr,x+w-21,186,21,22,3207,reader.savedOnly);
        if(reader.contents){
            surface(x,18,w,161);
            heading("Chapters",x+10,165,10,white,w-120);
            label(std::to_string(articles().size())+" articles",x+w-86,165,7.6f,purple,78);
            auto cw=(w-12)/3;
            for(int i=0;i<int(chapters.size());++i){
                auto node=control(x+8+(i%3)*cw,130-(i/3)*26,cw-4,23,3240+i);
                bool on=reader.chapter==chapters[i];
                roundedAsset(node,buttonTexture(on),0,0,cw-4,23,6,on?tint(accent()):white);
                caption(node,nullptr,chapters[i],cw-4,23,8.7f);
            }
            return;
        }
        surface(x,18,side,161);
        std::string scope=reader.savedOnly?"Bookmarks":!reader.query.empty()?"Results":reader.chapter.empty()?"All articles":reader.chapter;
        label(scope+"   "+std::to_string(reader.rows.size()),x+6,167,7.5f,purple,side-12);
        int n=0;
        for(int j=0;j<Reader::perPage;++j){
            int at=reader.list*Reader::perPage+j;if(at>=int(reader.rows.size()))break;
            auto const& article=articles()[reader.rows[at]];
            auto node=control(x+4,140-j*19.5f,side-8,18,3220+j);
            bool on=reader.current==at;
            roundedAsset(node,buttonTexture(on),0,0,side-8,18,5,on?tint(accent()):white);
            text(node,article.title,-side*.5f+9,0,7.9f,white,true,side-18,on);
            ++n;
        }
        if(n)pager(x+5,30,side-10,reader.list,std::max(1,(int(reader.rows.size())+Reader::perPage-1)/Reader::perPage),3203,3204);
        float right=x+side+6,room=w-side-6;
        surface(right,18,room,161);
        float tx=right+9,tw=room-18;
        auto a=reader.article();
        if(!a){
            heading(reader.savedOnly?"Your reading list":"No matches",tx,146,12,white,tw);
            label(reader.savedOnly?"Use the bookmark on an article to save it here.":"Try a shorter search such as FPS, events or grid.",tx,124,8.4f,muted,tw);
            command("hm-book.png"_spr,"All articles",tx,84,94,22,3206,true);
            return;
        }
        bool marked=reader.marks.count(a->key());
        bool full=flag("guide-full");
        label(a->chapter,tx,167,7.3f,purple,tw-85);
        button(full?"Compact":"Full text",tx+tw-76,161,48,14,3211,full);
        heading(a->title,tx,153,11.4f,white,tw-29);
        iconButton("hm-bookmark.png"_spr,right+room-28,150,21,21,3208,marked);
        separator(tx,143,tw);
        auto code=a->code.empty()?std::vector<std::string>{}:hx::split(a->code,'\n');
        float floorY=47;
        if(!code.empty()){
            float h=17+float(code.size())*9.7f;
            rect(draw,tx-2,46,tw+4,h,5,rgba(.05f,.032f,.081f,.96f));
            label(a->destination(),tx+4,46+h-7,7.2f,purple,tw-8);
            for(int i=0;i<int(code.size());++i){
                auto bm=menuFont(code[i].c_str(),"studio-mono.fnt"_spr);
                if(!bm)continue;
                auto size=bm->getContentSize();
                bm->setScale(std::min(hypermenu::fontScale(8.4f,size.height),(tw-9)/std::max(1.f,size.width)));
                bm->setAnchorPoint({0,.5f});bm->setPosition({tx+4,46+h-18-i*9.7f});bm->setColor(white);
                canvas->addChild(bm,3);
            }
            floorY=49+h;
        }
        auto body=a->body;
        if(!full){
            auto end=body.find(". ");
            if(end!=body.npos){
                if(end<65)end=body.find(". ",end+2);
                if(end!=body.npos)body.resize(end+1);
            }
        }
        auto lines=wrap(body,std::clamp(int(tw/4.2f),46,94));
        float pitch=std::min(11.f,(139-floorY)/std::max(1.f,float(lines.size())));
        for(int i=0;i<int(lines.size());++i)
            text(canvas,lines[i],tx,139-(i+.5f)*pitch,std::min(8.8f,pitch*.85f),white,true,tw);
        iconButton("hm-left.png"_spr,tx,22,21,20,3201,false,reader.current>0?white:muted);
        iconButton("hm-right.png"_spr,tx+tw-21,22,21,20,3202,false,reader.current+1<int(reader.rows.size())?white:muted);
        bool jump=a->tool>=0||!code.empty()||a->chapter=="Editor Tools"||a->chapter=="Studio files"||a->chapter=="Settings";
        float end=tx+tw-25;
        if(jump){
            end-=56;
            command("hm-right.png"_spr,a->tool>=0?"Settings":"Open",end,22,56,20,3210,true,7.1f);
        }
        if(!code.empty()){end-=56;command("hm-copy.png"_spr,"Copy",end,22,52,20,3209,false,7.1f);}
        text(canvas,std::to_string(reader.current+1)+" / "+std::to_string(reader.rows.size()),(tx+24+end)*.5f,32,7.7f,muted,false,end-tx-28);
    }
