    bool classic=false,librarian=false,sourceOpen=false,pickingFile=false;
    int templatePage=0,templateChoice=-1,divider=0,sourceReturn=3;
    float listWidth=86,inspectorWidth=137,splitOrigin=0;
    float paneLeft=0,paneWidth=0;
    double nextPreview=0;
    CCNodeRGBA* previewRoot=nullptr;
    CCDrawNode* stageGuides=nullptr;
    CCNode* playhead=nullptr;
    std::string query,scriptText,searchNeedle,replaceWith,activeDraft;
    std::deque<std::string> draftUndo,draftRedo;
    std::map<int,hx::Item> previewItems;
    hx::Layout previewLayout;
    int sampleFrame=-1;
    std::vector<int> variableMatches;
    static char const* formatIcon(int i){
        static const std::array<char const*,8> files={"hm-type.png"_spr,"hm-design.png"_spr,"hm-logic.png"_spr,"hm-activity.png"_spr,
            "hm-image.png"_spr,"hm-layers.png"_spr,"hm-variable.png"_spr,"hm-bookmark.png"_spr};
        return files[std::clamp(i,0,7)];
    }
    void selectProject(int id){
        eventOrigin=0;
        auto& doc=lab.journal.project;
        auto p=doc.find(id);selected=p?id:0;if(p)kind=p->kind;
        fieldIndex=-1;propertyPage=0;confirmDelete=-1;tab=0;filter.clear();
        previewClock=nowSeconds();pausedAt=0;playing=true;classic=false;
        if(p){
            auto ids=doc.list(kind);auto pos=std::find(ids.begin(),ids.end(),id);
            listPage=pos==ids.end()?0:int(pos-ids.begin())/5;
        }else listPage=0;
    }
    void newProjectItem(int k,int sample=0){
        auto& doc=lab.journal.project;
        int prior=selected;auto parent=selectedItem();int hud=parent?(parent->kind==hx::Hud?prior:parent->link("hud")):0;
        int id=doc.add(k,sample);
        if(!id){toast("Workspace full",Notice::Warning);return;}
        auto p=doc.find(id);
        if(p&&p->drawable()&&hud)p->set("hud",hud);
        if(k==hx::Component&&sample>0){
            auto types=hx::split(hx::types);p->put("type",types[std::min<int>(sample-1,int(types.size())-1)]);
            if(p->type()=="Text")p->put("text","FPS: {fps:0}");
            if(p->type()=="Graph")p->put("value","fps");
        }
        if(!changed())return;
        selectProject(id);drawer=false;fold=mobileStudio();templateChoice=-1;librarian=false;
        toast("Created "+hx::keyword[k]);
    }
    void itemList(float x,float w,int per=5){
        auto& doc=lab.journal.project;
        auto ids=doc.list(kind);int n=int(ids.size()),pages=std::max(1,(n+per-1)/per);
        listPage=std::clamp(listPage,0,pages-1);
        if(kind!=hx::Label)surface(x,14,w,193);
        heading(hx::pages[kind],x+6,196,7.6f,white,w-26);
        plainIcon("hm-plus.png"_spr,x+w-10,196,11,1520,18);
        for(int i=0;i<per&&listPage*per+i<n;++i){
            int id=ids[listPage*per+i];auto p=doc.find(id);
            float y=166-i*21;
            if(!p->textLabel())plate(x+3,y,w-6,18,id==selected,4);
            dot(x+10,y+9,4,p->visible()?ccColor3B{130,248,187}:muted);
            text(canvas,p->title(),x+16,y+9,6.6f,p->textLabel()&&id==selected?purple:white,true,w-24,true);
            actions.push_back({CCRect(x+3,y,w-6,18),1530+i});
        }
        if(ids.empty())label("No items yet",x+7,166,6.8f,muted,w-14);
        pager(x+2,71,w-4,listPage,pages,1521,1522);
        separator(x+5,61,w-10);
        static const std::array<char const*,4> icons={"hm-copy.png"_spr,"hm-up.png"_spr,"hm-down.png"_spr,"hm-trash.png"_spr};
        for(int i=0;i<4;++i)plainIcon(icons[i],x+(i+.5f)*w/4,49,9,1523+i,std::min(17.f,w/4),i==3&&confirmDelete==selected?ccColor3B{255,97,116}:white);
        if(kind==hx::Variable)button("Library",x+4,20,w-8,18,1527,true);
        else if(kind==hx::Image)button("Import PNG",x+4,20,w-8,18,1528,true);
        else if(kind==hx::Preset)button("Activate",x+4,20,w-8,18,1529,true);
        else if(auto p=selectedItem())button(p->visible()?"Enabled":"Disabled",x+4,20,w-8,18,1518,p->visible());
    }
    void propsPanel(float x,float w){
        auto p=selectedItem();if(!p)return;
        surface(x,14,w,193);
        heading(p->title(),x+8,196,8.1f,white,w-45);
        plainIcon("hm-code.png"_spr,x+w-12,196,11,1544,19,purple);
        const bool full=p->drawable();
        if(full){
            for(int i=0;i<4;++i){
                float bw=(w-13)/2;
                button(hx::sections[i],x+5+i%2*(bw+3),173-i/2*17,bw,15,1540+i,i==tab);
            }
        }else if(kind==hx::Hud||kind==hx::Event){
            button("General",x+5,164,w*.46f,18,1540,tab==0);
            button(kind==hx::Hud?"Connections":"More actions",x+w*.51f,164,w*.45f,18,1543,tab==3);
        }
        if(!full&&tab!=0&&tab!=3)tab=0;
        fields=hx::properties(*p,tab);
        const int per=full?5:6;
        int pages=std::max(1,(int(fields.size())+per-1)/per);
        propertyPage=std::clamp(propertyPage,0,pages-1);
        for(int i=0;i<per;++i)fieldCell(x+5,(full?131:145)-i*19,w-10,17,propertyPage*per+i,true);
        if(pages>1)pager(x+w/2-32,41,64,propertyPage,pages,1545,1546);
        if(kind==hx::Event&&lab.journal.project.find(eventOrigin))
            command("hm-back.png"_spr,"Back to item",x+5,18,w-10,15,1576,true);
        else if(kind==hx::Label||kind==hx::Component){
            button("Import",x+5,18,(w-13)/2,16,1573);
            button("Export",x+(w+3)/2,18,(w-13)/2,16,1574);
        }
        else if(kind==hx::Hud)button("Add component",x+5,18,w-10,15,1548,true);
        else if(kind==hx::Image)button("Import PNG",x+5,18,w-10,15,1528,true);
        else if(kind==hx::Preset)button("Activate",x+5,18,w-10,15,1529,true);
        else if(kind==hx::Variable)button("Variable library",x+5,18,w-10,15,1527,true);
        else if(mobileStudio())button("Preview",x+5,18,w-10,15,1514,true);
        else label("Tap to edit",x+7,26,6.1f,muted,w-14);
    }
    void templateScreen(){
        const float x=22,w=width-34;bool label=templateChoice==hx::Label;
        auto names=label?hx::labelNames:hx::split(hx::types);
        int count=int(names.size()),pages=(count+11)/12;
        templatePage=std::clamp(templatePage,0,pages-1);
        surface(x,15,w,193);
        heading(label?"New label":"New component",x+12,192,11);
        if(label)command("hm-edit.png"_spr,"Custom label",x+w-134,181,104,21,1575,true);
        plainIcon("hm-close.png"_spr,x+w-14,192,11,1560,20);
        for(int i=0;i<12&&templatePage*12+i<count;++i){
            float bw=(w-29)/3,xx=x+10+(bw+4)*(i%3),yy=147-(i/3)*29;
            if(label){
                auto item=control(xx,yy,bw,24,1600+i);
                caption(item,formatIcon(templateChoice),names[templatePage*12+i],bw,24,7.3f);
            }else command(formatIcon(templateChoice),names[templatePage*12+i],xx,yy,bw,24,1600+i,false,7.3f);
        }
        pager(x+w/2-45,37,90,templatePage,pages,1561,1562);
    }
    void variableScreen(){
        const float x=22,w=width-34;
        surface(x,15,w,193);heading("Variable library",x+10,193,10);
        plainIcon("hm-close.png"_spr,x+w-13,193,11,1560,20);
        plate(x+9,158,w-76,21);
        searchInput=inputAt(x+11,158,w-80,21,"Search variables",query);
        if(searchInput)searchInput->setCallback([this](std::string const& s){query=s;templatePage=0;});
        command("hm-search.png"_spr,"Find",x+w-62,158,54,21,1563,true);
        variableMatches.clear();
        for(int i=0;i<int(hx::variables.size());++i)
            if(hypermenu::studio::lower(hx::variables[i]).find(hypermenu::studio::lower(query))!=std::string::npos)variableMatches.push_back(i);
        int pages=std::max(1,(int(variableMatches.size())+9)/10);templatePage=std::clamp(templatePage,0,pages-1);
        for(int i=0;i<10&&templatePage*10+i<int(variableMatches.size());++i){
            auto name=hx::variables[variableMatches[templatePage*10+i]];
            float bw=(w-23)/2,xx=x+9+(bw+5)*(i%2),yy=132-(i/2)*20;
            plate(xx,yy,bw,17);label("{"+name+"}",xx+5,yy+8.5f,7,white,bw*.68f);
            label(lab.vars.get(name),xx+bw*.72f,yy+8.5f,6.8f,purple,bw*.25f);
            actions.push_back({CCRect(xx,yy,bw,17),1612+i});
        }
        if(variableMatches.empty())label("No matching variables",x+12,137,8,muted);
        label("Tap a variable to create a live label.",x+12,32,7,muted,w-112);
        pager(x+w-97,32,85,templatePage,pages,1561,1562);
    }
    void refreshPreview(){
        if(!previewRoot)return;
        auto& doc=lab.journal.project;auto p=selectedItem();if(!p)return;
        stageGuides=nullptr;previewRoot->removeAllChildrenWithCleanup(true);placed.clear();previewItems.clear();
        float cx=paneLeft,w=paneWidth;
        if(p->kind==hx::Animation){
            stageNode=CCNodeRGBA::create();previewRoot->addChild(stageNode,3);
            sampleFrame=-1;
            return;
        }
        if(p->kind==hx::Event||p->kind==hx::Variable||p->kind==hx::Preset){
            bool event=p->kind==hx::Event;
            std::array<std::string,3> keys;
            if(event)keys={p->get("trigger","onDeath"),p->get("condition").empty()?"Always":p->get("condition"),p->get("action","Play")};
            else if(p->kind==hx::Variable){
                hx::Expression e(lab.vars,p->get("value","1"));auto result=e.evaluate();
                keys={p->title(),p->get("value","1"),e.error.empty()?result:e.error};
            }else{
                auto h=doc.find(p->link("hud"));
                keys={p->title(),p->yes("auto")?p->get("condition","practice == 1"):"Manual",h?h->title():"Select a HUD"};
            }
            for(int i=0;i<3;++i){
                float cy=154-i*38;
                roundedAsset(previewRoot,buttonTexture(i==2),cx+w/2,cy,w-22,24,6,i==2?tint(accent()):white);
                text(previewRoot,keys[i],cx+w/2,cy,8,white,false,w-30,true);
                if(i<2)asset(previewRoot,"hm-down.png"_spr,cx+w/2,cy-19,9,9,purple);
            }
            return;
        }
        auto root=RailViewport::create(stage);previewRoot->addChild(root,2);
        auto area=CCNode::create();area->setPosition(stage.origin);area->setScale(stageScale);root->addChild(area);
        auto grid=CCDrawNode::create();area->addChild(grid,-70);
        auto view=displayGeometry();
        if(p->textLabel()){
            // The canvas stays transparent while reading a label. Show only
            // alignment guides while dragging, never a bounding rectangle.
            stageGuides=grid;grid->setVisible(false);
        }else rect(grid,0,0,view.w,view.h,9,rgba(.04,.03,.065,.93));
        for(int i=1;i<12;++i){
            auto guide=rgba(.60,.42,.86,i==6?.58f:.19f);
            float x=view.w*i/12;grid->drawSegment({x,0},{x,view.h},.52f,guide);
            if(i%2==0){float y=view.h*i/12;grid->drawSegment({0,y},{view.w,y},.52f,guide);}
        }
        int hud=p->kind==hx::Hud?p->id:p->link("hud");
        int count=0;previewLayout.build(doc,view);
        for(auto const& base:doc.items){
            if(!base.drawable()||base.link("hud")!=hud||count++>=40)continue;
            auto item=base;
            if(auto patch=lab.events.state.find(item.id);patch!=lab.events.state.end())
                for(auto const& [key,value]:patch->second.props.data)item.put(key,value);
            if(!item.visible()&&item.id!=selected)continue;
            if(item.type()=="Slider"||item.type()=="Toggle")
                if(auto ref=doc.find(item.link("variable"));ref&&ref->kind==hx::Variable)item.put("value",ref->title());
            auto b=previewLayout.at(item.id);
            auto node=CCNodeRGBA::create();node->setContentSize({b.w,b.h});node->setAnchorPoint({.5,.5});
            node->ignoreAnchorPointForPosition(false);node->setPosition({b.x+b.w/2,b.y+b.h/2});
            node->setScale(float(item.n("scale",1,.1,4)));node->setRotation(float(item.n("rotation")));
            auto depth=int(item.n("z",0,-50,50));
            if(b.clip){
                auto clip=previewLayout.at(b.clip);auto frame=RailViewport::create(CCRect(clip.x,clip.y,clip.w,clip.h));
                area->addChild(frame,depth);frame->addChild(node);
            }else area->addChild(node,depth);
            placed[item.id]=node;previewItems[item.id]=item;
            // Label selection lives in the list. Keep the canvas clear without
            // changing any user-authored in-game backdrop or touch bounds.
            if(item.textLabel())richText(node,formatWidget(item,lab.vars),b.w,b.h,{});
            else paintWidget(node,item,lab.vars,{},lab.stats.rates);
            if(item.id==selected&&!item.textLabel()){
                auto ring=CCDrawNode::create();node->addChild(ring,15);
                rect(ring,-2,-2,b.w+4,b.h+4,4,rgba(.3,.1,.5,.08),ink(0xcd9aff));
                ring->drawDot({b.w,0},5,ink(0xe1baff));
            }
        }
    }
    void stagePanel(float x,float w){
        paneLeft=x;paneWidth=w;
        auto p=selectedItem();
        if(!p||!p->textLabel())surface(x,14,w,193);
        heading(p?(p->kind==hx::Event?"Event flow":"Live preview"):"Workspace",x+8,196,8,white,w-43);
        plainIcon("hm-columns.png"_spr,x+w-13,196,10,1515,18,previewOnly?purple:white);
        if(!p){
            glyph(formatIcon(kind),x+w/2,139,18,purple);
            text(canvas,"Create a "+hx::keyword[kind],x+w/2,112,9,white,false,w-16,true);
            command("hm-plus.png"_spr,"New",x+w/2-32,73,64,22,1520,true);
            if(kind==hx::Variable)button("Variable library",x+7,35,w-14,18,1527);
            return;
        }
        auto view=displayGeometry();
        stageScale=std::min((w-14)/view.w,117.f/view.h);
        stage=CCRect(x+(w-stageScale*view.w)/2,118-stageScale*view.h/2,stageScale*view.w,stageScale*view.h);
        previewRoot=CCNodeRGBA::create();previewRoot->setCascadeOpacityEnabled(true);canvas->addChild(previewRoot,4);
        if(p->kind==hx::Animation){
            iconButton(playing?"hm-stop.png"_spr:"hm-play.png"_spr,x+7,46,18,18,1564,true);
            iconButton("hm-reset.png"_spr,x+29,46,18,18,1565);
            label(hx::decimal(p->n("duration",300))+" ms",x+52,55,7,muted,w-56);
            rect(draw,x+8,34,w-16,2,1,rgba(.25,.18,.32));
            if(p->yes("keyframe"))dot(x+8+(w-16)*float(p->n("at",.5,.01,.99)),35,6,purple);
            playhead=asset(canvas,"hm-dot.png"_spr,x+8,35,7,7,white,255,4);
            actions.push_back({CCRect(x+5,24,w-10,19),1566});
        }else if(p->drawable()){
            label("Drag to move   /   Corner to resize",x+7,53,6.5f,muted,w-14);
            button("Centre",x+6,22,(w-16)/2,19,1567);
            button("Layer +",x+w/2+2,22,(w-16)/2,19,1568);
        }else if(p->kind==hx::Hud)button("Add component",x+7,22,w-14,18,1548,true);
        else if(p->kind==hx::Event)button("Test event",x+7,22,w-14,18,1569,true);
        else if(p->kind==hx::Preset)button("Activate",x+7,22,w-14,18,1529,true);
        else button("Browse variables",x+7,22,w-14,18,1527,true);
        refreshPreview();
    }
    void tickProject(){
        if(page!=3||closing||fieldIndex>=0||!previewRoot||dragging>=0)return;
        auto now=nowSeconds();auto p=selectedItem();if(!p)return;
        if(p->kind==hx::Animation&&stageNode){
            double elapsed=playing?now-previewClock:pausedAt;
            auto pose=hx::pose(*p,elapsed,reduced);
            int sample=(pose.type||pose.count||pose.tint>=0)?int(pose.progress*60):0;
            if(sample!=sampleFrame){
                sampleFrame=sample;stageNode->removeAllChildrenWithCleanup(true);
                roundedAsset(stageNode,"hm-accent.png"_spr,0,0,std::min(92.f,paneWidth-24),26,7,pose.tint>=0?colour(pose.tint):tint(accent()));
                auto title=pose.count?"FPS  "+hx::decimal(pose.progress*120,0):std::string("Hyper Menu");
                if(pose.type)title.resize(size_t(pose.progress*title.size()));
                if(!title.empty())text(stageNode,title,0,0,9,white,false,paneWidth-32,true);
            }
            stageNode->setPosition({paneLeft+paneWidth/2+float(pose.x),124+float(pose.y)});
            stageNode->setScale(float(pose.scale));stageNode->setRotation(float(pose.angle));
            static_cast<CCNodeRGBA*>(stageNode)->setCascadeOpacityEnabled(true);
            static_cast<CCNodeRGBA*>(stageNode)->setOpacity(GLubyte(pose.alpha*255));
            if(playhead)playhead->setPositionX(paneLeft+8+(paneWidth-16)*float(pose.progress));return;
        }
        for(auto const& [id,node]:placed){
            auto& it=previewItems.at(id);
            auto patch=lab.events.state.find(id);
            if(patch!=lab.events.state.end()&&patch->second.stopped)continue;
            auto a=lab.journal.project.find(it.link("animation"));
            if(!a)if(auto h=lab.journal.project.find(it.link("hud")))a=lab.journal.project.find(h->link("animation"));
            double from=previewClock;
            if(patch!=lab.events.state.end()&&patch->second.start>=0){
                from=patch->second.start;
                if(patch->second.animation)a=lab.journal.project.find(patch->second.animation);
            }
            auto embedded=a?std::optional<hx::Item>{}:hx::inlineAnimation(it);
            if(embedded)a=&*embedded;
            if(!a||a->kind!=hx::Animation||!a->visible())continue;
            auto pose=hx::pose(*a,now-from,reduced);
            auto b=previewLayout.at(id);
            node->setPosition({b.x+b.w/2+float(pose.x),b.y+b.h/2+float(pose.y)});
            node->setScale(float(it.n("scale",1,.1,4)*pose.scale));node->setRotation(float(it.n("rotation")+pose.angle));
            auto rgbaNode=static_cast<CCNodeRGBA*>(node);rgbaNode->setCascadeOpacityEnabled(true);
            rgbaNode->setOpacity(GLubyte(pose.alpha*255));
        }
        if(now<nextPreview)return;
        nextPreview=now+.4;sampleVariables(lab.owner,false);refreshPreview();
    }
    void formatScreen(){
        if(!lab.warning.empty()){toast(lab.warning,Notice::Warning,6);lab.warning.clear();}
        if(sourceOpen){workspaceCode();return;}
        if(templateChoice>=0){templateScreen();return;}
        if(librarian){variableScreen();return;}
        if(classic){formatting(242);plainIcon("hm-back.png"_spr,width-26,197,13,1519,22);return;}
        bool mobile=mobileStudio();auto& doc=lab.journal.project;
        auto ids=doc.list(kind);
        if(!selectedItem()||selectedItem()->kind!=kind)selectProject(ids.empty()?0:ids.front());
        fields.clear();
        const float x=12,w=width-x-6,nav=mobile?27:78;
        if(mobile)plainIcon("hm-folder.png"_spr,x+11,219,12,1513,18,fold?muted:white);
        heading("Formatting",x+(mobile?26:1),219,9.6f,white,80);
        float right=x+w-24;
        if(mobile)command("hm-settings.png"_spr,drawer?"Close":"Edit",right-62,210,62,17,1514,drawer,7);
        float end=right-(mobile?69:4);
        static const std::array<char const*,7> icons={"hm-plus.png"_spr,"hm-undo.png"_spr,"hm-redo.png"_spr,"hm-import.png"_spr,"hm-download.png"_spr,"hm-code.png"_spr,"hm-type.png"_spr};
        static constexpr int idsBar[]={1520,1508,1509,1510,1511,1544,1519};
        for(int i=0;i<7;++i)plainIcon(icons[i],end-9-(6-i)*22,219,11,idsBar[i],19,i==0?purple:white);
        right=x+w;
        surface(x,14,nav,193);
        for(int i=0;i<8;++i){
            float y=181-i*23;
            if(i==kind&&i!=hx::Label)plate(x+3,y,nav-6,20,true,5);
            auto selectedInk=i==hx::Label?purple:white;
            glyph(formatIcon(i),x+13,y+10,mobile?12:10,i==kind?selectedInk:muted);
            if(!mobile)text(canvas,hx::pages[i],x+23,y+10,7.2f,i==kind?selectedInk:muted,true,nav-27,i==kind);
            actions.push_back({CCRect(x+1,y,nav-2,20),1500+i});
        }
        float start=x+nav+4;
        bool showList=!previewOnly&&(!mobile||!fold);
        bool showProps=!previewOnly&&selectedItem()&&(!mobile||drawer);
        float available=x+w-start;
        float iw=showProps?(mobile?std::min(159.f,available*.51f):std::clamp(inspectorWidth,112.f,std::max(112.f,available-175.f))):0;
        float lw=showList?(mobile?84.f:std::clamp(listWidth,68.f,std::max(68.f,available-iw-109.f))):0;
        if(mobile&&drawer&&showProps)lw=0;
        if(lw){
            itemList(start,lw);
            if(!mobile){
                glyph("hm-move.png"_spr,start+lw+2.5f,110,5,muted);
                actions.push_back({CCRect(start+lw-1,75,7,70),1571});
            }
            start+=lw+5;
        }
        if(iw){
            propsPanel(right-iw,iw);
            if(!mobile){
                glyph("hm-move.png"_spr,right-iw-2.5f,110,5,muted);
                actions.push_back({CCRect(right-iw-6,75,7,70),1572});
            }
        }
        sampleVariables(lab.owner,true);nextPreview=nowSeconds()+.35;
        stagePanel(start,right-start-(iw?iw+5:0));
    }
    void sourceEdit(){
        if(!selectedItem()){toast("Create an item first",Notice::Info);return;}
        auto content=hx::document(*selectedItem());
        if(content.size()>8192){toast("Use project export for this large item",Notice::Info);return;}
        scriptText=content;
        auto key=std::to_string(selected)+"-"+std::to_string(std::hash<std::string>{}(content));
        if(mod()->getSavedValue<std::string>("draft-item","")==key){
            auto draft=mod()->getSavedValue<std::string>("draft-code","");
            if(!draft.empty()&&draft.size()<=8192&&draft!=content){scriptText=draft;toast("Draft recovered",Notice::Info);}
        }
        activeDraft=key;sourceOpen=true;sourceReturn=page;page=3;draftUndo.clear();draftRedo.clear();
        filter.clear();revealPage=true;
    }
    void workspaceCode(){
        const float x=16,w=width-x-7;
        surface(x,14,w,194);
        heading("Hyper Studio",x+9,195,9.2f,white,86);
        command("hm-design.png"_spr,"Design",x+w-159,186,49,17,1650,false,6.8f);
        command("hm-logic.png"_spr,"Logic",x+w-106,186,46,17,1651,false,6.8f);
        command("hm-code.png"_spr,"Code",x+w-56,186,50,17,1652,true,6.8f);
        plate(x+7,158,w*.36f,20);plate(x+w*.38f,158,w*.35f,20);
        searchInput=inputAt(x+8,159,w*.36f-2,18,"Find",searchNeedle);
        if(searchInput)searchInput->setCallback([this](std::string const& v){searchNeedle=v;});
        nameInput=inputAt(x+w*.38f+1,159,w*.35f-2,18,"Replace",replaceWith);
        if(nameInput)nameInput->setCallback([this](std::string const& v){replaceWith=v;});
        button("Replace all",x+w*.75f,158,w*.25f-6,20,1653);
        editorPitch=mobileStudio()?9.6f:8.f;
        float bottom=58;
        plate(x+7,bottom,w-14,94);
        codeInput=inputAt(x+10,bottom,w-20,94,"HyperScript project item",scriptText,true);
        if(codeInput){
            codeInput->setMaxCharCount(8192);codeInput->setString(scriptText);
            codeInput->setCallback([this](std::string const& src){recordScript(src);paintProjectSource();});
            paintProjectSource();
        }
        plainIcon("hm-undo.png"_spr,x+17,33,11,1654,19);
        plainIcon("hm-redo.png"_spr,x+40,33,11,1655,19);
        button("Format",x+57,23,49,20,1656);
        button("Check",x+111,23,51,20,1657);
        button("Cancel",x+w-131,23,56,20,1658);
        button("Apply",x+w-69,23,62,20,1659,true);
    }
    void paintProjectSource(){
        if(!codeInput)return;
        auto face=codeInput->getContentLabel();if(!face)return;
        face->validate();std::vector<int> colours;
        bool key=true,comment=false,expression=false;
        for(unsigned char c:scriptText){
            if((c&0xc0)==0x80)continue;
            if(c=='#'&&key)comment=true;
            if(c=='{')expression=true;
            colours.push_back(comment?0x98959f:expression?0x64ccff:key?0xdc87ff:std::isdigit(c)?0xffca67:0xfaf7ff);
            if(c=='}')expression=false;
            if(c==' ')key=false;
            if(c=='\n'){key=true;comment=false;}
        }
        int n=0;for(auto& g:face->getGlyphInfos())if(g.kind==geode::Label::GlyphKind::Glyph){
            auto c=colour(g.stringIndex<colours.size()?colours[g.stringIndex]:0xffffff);
            face->setCharColor(n++,{c.r,c.g,c.b,face->getDisplayedOpacity()});
        }
    }
    void keepDraft(){
        mod()->setSavedValue("draft-item",activeDraft);
        mod()->setSavedValue("draft-code",scriptText);
    }
    void recordScript(std::string const& src){
        if(src==scriptText)return;
        if(draftUndo.size()>=24)draftUndo.pop_front();
        draftUndo.push_back(scriptText);draftRedo.clear();scriptText=src;keepDraft();
    }
    std::string parseScript(hx::Project& result){
        std::string err;
        if(hx::clean(scriptText).starts_with('<')){
            if(!selectedItem())return "Item no longer available";
            auto item=*selectedItem();err=hx::tagItem(scriptText,item);
            if(err.empty())err=result.load(hx::document(item));
        }else err=result.load(scriptText);
        if(!err.empty())return err;
        if(result.items.size()!=1||result.items.front().id!=selected||result.items.front().kind!=kind)return "Keep the item type and ID";
        auto& item=result.items.front();
        if(item.type()=="Text"){
            auto rich=hx::format(item.get("text"),lab.vars);
            if(!rich.error.empty())return rich.error;
        }
        auto full=lab.journal.project;
        if(!full.find(selected))return "Item no longer available";
        *full.find(selected)=item;return full.load(full.save());
    }
    bool sourceAction(int id){
        if(id==1658){mod()->setSavedValue("draft-item",std::string{});sourceOpen=false;page=sourceReturn;return true;}
        if(id==1652){if(codeInput)codeInput->focus();return false;}
        if(id==1653){
            if(searchNeedle.empty()){toast("Enter search text",Notice::Info);return false;}
            auto s=scriptText;size_t i=0;int count=0;
            while((i=s.find(searchNeedle,i))!=s.npos){
                s.replace(i,searchNeedle.size(),replaceWith);i+=replaceWith.size();++count;
                if(s.size()>8192){toast("Text too large",Notice::Warning);return false;}
            }
            recordScript(s);toast(std::to_string(count)+" matches replaced",Notice::Info);return true;
        }
        if(id==1654||id==1655){
            auto& from=id==1654?draftUndo:draftRedo;auto& to=id==1654?draftRedo:draftUndo;
            if(!from.empty()){to.push_back(scriptText);scriptText=std::move(from.back());from.pop_back();keepDraft();}
            return true;
        }
        hx::Project parsed;auto error=parseScript(parsed);
        if(!error.empty()){toast(error,Notice::Error);return false;}
        if(id==1657){toast("HyperScript validated");return false;}
        if(id==1656){recordScript(hx::document(parsed.items.front()));return true;}
        *selectedItem()=parsed.items.front();
        if(!changed())return false;
        mod()->setSavedValue("draft-item",std::string{});sourceOpen=false;page=3;revealPage=true;
        if(id==1651){
            auto p=selectedItem();auto link=p->link("event");
            if(p->kind!=hx::Event&&link&&lab.journal.project.find(link))selectProject(link);
            else if(p->kind!=hx::Event)selectProject(lab.journal.project.list(hx::Event).empty()?0:lab.journal.project.list(hx::Event).front());
            kind=hx::Event;
        }
        if(id==1650){if(kind==hx::Event){kind=hx::Hud;selected=0;}else{tab=0;propertyPage=0;}}
        toast("Workspace saved");return true;
    }
    void chooseFile(bool png,bool merge=false){
        if(pickingFile||pickingAvatar)return;
        if(png&&(!selectedItem()||kind!=hx::Image)){toast("Create an image first",Notice::Info);return;}
        pickingFile=true;auto request=++pickerSerial;auto id=selected;auto revision=lab.journal.revision;
        geode::utils::file::FilePickOptions options;
        if(png)options.filters.push_back({"PNG image",{"*.png"}});
        else options.filters.push_back({"HyperScript workspace",{"*.hui"}});
        geode::async::spawn(geode::utils::file::pick(geode::utils::file::PickMode::OpenFile,std::move(options)),
            [request,id,revision,png,merge](geode::utils::file::PickResult result){
                auto scene=CCDirector::sharedDirector()->getRunningScene();
                if(!scene||request!=pickerSerial)return;
                auto panel=static_cast<HyperPanel*>(scene->getChildByID(PANEL_ID));
                if(!panel||!panel->pickingFile||panel->closing)return;
                panel->pickingFile=false;
                if(!result.isOk()){toast("File picker unavailable",Notice::Error);return;}
                auto chosen=std::move(result).unwrap();if(!chosen)return;
                if(panel->page!=3||panel->selected!=id||panel->fieldIndex>=0||panel->sourceOpen||panel->dragging>=0||lab.journal.revision!=revision){toast("Workspace changed. Choose the file again.",Notice::Warning);return;}
                auto size=asp::fs::fileSize(*chosen);
                if(!size.isOk()||std::move(size).unwrap()>(png?hypermenu::maxAvatarBytes:hx::Project::maxSize)){toast("File too large",Notice::Error);return;}
                if(png){
                    auto bytes=geode::utils::file::readBinary(*chosen);
                    if(!bytes.isOk()){toast("Cannot read image",Notice::Error);return;}
                    auto data=std::move(bytes).unwrap();
                    if(!hypermenu::validAvatarPng(data)){toast("Use a PNG up to 1024 pixels",Notice::Error);return;}
                    auto image=lab.journal.project.find(id);if(!image||image->kind!=hx::Image)return;
                    int serial=std::clamp(mod()->getSavedValue<int>("image-seq",0),0,999999)+1;
                    auto path=mod()->getSaveDir()/("hud-"+std::to_string(serial)+".png");
                    if(path==*chosen||!geode::utils::file::writeBinary(path,data).isOk()||!CCSprite::create(path.string().c_str())){
                        toast("Image import failed",Notice::Error);return;
                    }
                    mod()->setSavedValue("image-seq",serial);
                    image->put("asset",std::to_string(serial));
                }else{
                    auto bytes=geode::utils::file::readString(*chosen);
                    if(!bytes.isOk()){toast("Cannot read project",Notice::Error);return;}
                    auto source=std::move(bytes).unwrap();
                    if(merge||source.starts_with("# HyperScript item v1")){
                        int next=0;
                        auto err=lab.journal.project.merge(source,next);
                        if(!err.empty()){toast(err,Notice::Error);return;}
                        if(!panel->changed())return;
                        panel->selectProject(next);panel->render();
                        toast("Imported with connections");return;
                    }
                    hx::Project imported;auto err=imported.load(source);
                    if(!err.empty()){toast(err,Notice::Error);return;}
                    lab.journal.project=std::move(imported);panel->selectProject(0);
                }
                if(!panel->changed())return;
                panel->render();
                toast(png?"Image imported":"Project imported. Undo to return.");
            });
    }
    bool formatAction(int id){
        auto& doc=lab.journal.project;auto p=selectedItem();
        if(id!=1526)confirmDelete=-1;
        if(id>=1650&&id<=1659)return sourceAction(id);
        if(id>=1500&&id<1508){
            kind=id-1500;templateChoice=-1;librarian=false;selectProject(0);
            previewOnly=false;drawer=false;fold=false;revealPage=true;
        }else if(id==1508||id==1509){
            lab.journal.step(id==1509);lab.save();selectProject(selected);
        }else if(id==1510||id==1528){chooseFile(id==1528);return false;}
        else if(id==1573){chooseFile(false,true);return false;}
        else if(id==1575&&templateChoice==hx::Label){
            editing=hx::Field{"newFormat","Custom label"};fieldDraft.clear();newLabelName.clear();
            fieldIndex=0;suggestionPage=0;choices.clear();suggestions=hx::variables;
            for(auto const& item:doc.items)if(item.kind==hx::Variable&&item.visible())suggestions.push_back(item.title());
            revealPage=true;
        }else if(id==1576&&eventOrigin){
            selectProject(eventOrigin);drawer=fold=mobileStudio();revealPage=true;
        }
        else if(id==1574&&p){
            auto name="hyper-"+hx::keyword[kind]+"-"+std::to_string(selected)+".hui";
            auto source=doc.bundle(selected);
            bool saved=!source.empty()&&geode::utils::file::writeString(mod()->getSaveDir()/name,source).isOk();
            toast(saved?"Exported "+name:"Export failed",saved?Notice::Success:Notice::Error);return false;
        }
        else if(id==1511){
            auto path=mod()->getSaveDir()/"hyper-workspace.hui";
            bool saved=geode::utils::file::writeString(path,doc.save()).isOk();
            toast(saved?"Exported hyper-workspace.hui":"Export failed",saved?Notice::Success:Notice::Error);return false;
        }else if(id==1513){fold=!fold;drawer=false;previewOnly=false;}
        else if(id==1514){drawer=!drawer;previewOnly=false;}
        else if(id==1515){previewOnly=!previewOnly;drawer=false;}
        else if(id==1518&&p){p->set("enabled",!p->visible());changed();}
        else if(id==1519)classic=!classic;
        else if(id==1520||id==1548){
            auto k=id==1548?int(hx::Component):kind;
            if(k==hx::Component||k==hx::Label){templateChoice=k;templatePage=0;}
            else newProjectItem(k);
        }else if(id==1521||id==1522)listPage+=id==1521?-1:1;
        else if(id==1523&&p){
            auto next=doc.copy(selected);if(next){if(!changed())return false;selectProject(next);toast("Item duplicated");}
            else toast("Workspace full",Notice::Warning);
        }else if((id==1524||id==1525)&&p){
            doc.move(selected,id==1524?-1:1);selectProject(selected);changed();
        }else if(id==1526&&p){
            if(confirmDelete!=selected){confirmDelete=selected;toast("Tap again to delete "+p->title(),Notice::Warning);}
            else{doc.erase(selected);selectProject(0);changed();toast("Deleted. Undo to restore.",Notice::Info);}
        }else if(id==1527){librarian=true;templatePage=0;}
        else if(id==1529&&p){
            auto h=doc.find(p->link("hud"));
            if(!h||h->kind!=hx::Hud){toast("Connect a HUD first",Notice::Info);return false;}
            lab.events.hud=h->id;lab.vars.put("hyper.preset",p->title());lab.dirty=true;
            mod()->setSavedValue("selected-preset",p->id);toast("Activated "+p->title());
        }else if(id>=1530&&id<1535){
            auto ids=doc.list(kind);int i=listPage*5+id-1530;
            if(i<int(ids.size())){selectProject(ids[i]);drawer=mobileStudio();}
        }else if(id>=1540&&id<1544){tab=id-1540;propertyPage=0;}
        else if(id==1544)sourceEdit();
        else if(id==1545||id==1546)propertyPage+=id==1545?-1:1;
        else if(id==1560){templateChoice=-1;librarian=false;}
        else if(id==1561||id==1562)templatePage+=id==1561?-1:1;
        else if(id==1563)templatePage=0;
        else if(id==1564){if(playing)pausedAt=nowSeconds()-previewClock;else previewClock=nowSeconds()-pausedAt;playing=!playing;}
        else if(id==1565){previewClock=nowSeconds();pausedAt=0;playing=true;}
        else if(id==1567&&p){hx::anchorItem(*p,4);changed();}
        else if(id==1568&&p){p->set("z",std::min(50.,p->n("z")+1));changed();}
        else if(id==1569&&p){
            auto& bus=lab.events;
            if(!p->visible()||!hx::condition(lab.vars,p->get("condition"))){toast("Disabled or condition false",Notice::Info);return false;}
            if(!bus.queue(*p,lab.vars,nowSeconds())){toast("Cooldown or event limit reached",Notice::Info);return false;}
            lab.dirty=true;toast("Event queued",Notice::Info);lab.runEvents(nowSeconds());
        }else if(id>=1600&&id<1612&&templateChoice>=0)newProjectItem(templateChoice,templatePage*12+id-1600+(templateChoice==hx::Component));
        else if(id>=1612&&id<1622){
            int i=templatePage*10+id-1612;
            if(i<int(variableMatches.size())){
                auto name=hx::variables[variableMatches[i]];
                if(doc.items.size()>=hx::Project::capacity){toast("Workspace full",Notice::Info);return false;}
                int k=doc.add(hx::Label);
                auto label=doc.find(k);if(!label)return false;
                label->put("name",name);label->put("text",name+"  {"+name+"}");
                if(!changed())return false;
                selectProject(k);librarian=false;
            }
        }
        return true;
    }
    bool projectStart(CCPoint p){
        if(page!=3||fieldIndex>=0||sourceOpen||librarian||classic||templateChoice>=0)return false;
        auto id=hit(p);
        if(id==1571||id==1572){divider=id;splitOrigin=id==1571?listWidth:inspectorWidth;return true;}
        if(id==1566){divider=id;return true;}
        if(id>=0||!previewRoot||!stage.containsPoint(p))return false;
        auto point=CCPoint((p.x-stage.origin.x)/stageScale,(p.y-stage.origin.y)/stageScale);
        int best=-1,z=-100;
        for(auto const& [key,n]:placed){
            auto const& q=previewItems.at(key);auto b=hudBox(q);
            if(n->getScaleX()<=.001f||n->getScaleY()<=.001f)continue;
            auto local=n->convertToNodeSpace(canvas->convertToWorldSpace(p));
            float pad=std::max(3.f,2.f/(stageScale*n->getScaleX()));
            if(q.yes("locked"))continue;
            auto clip=previewLayout.at(key).clip;if(clip&&!previewLayout.at(clip).contains(point.x,point.y))continue;
            if(CCRect(-pad,-pad,b.w+pad*2,b.h+pad*2).containsPoint(local)){
                int depth=key==selected?99:int(q.n("z",0,-50,50));
                if(depth>=z){best=key;z=depth;}
            }
        }
        if(best<0)return false;
        auto n=placed.at(best);auto b=hudBox(previewItems.at(best));
        dragging=best;dragOffset=n->getPosition();
        auto local=n->convertToNodeSpace(canvas->convertToWorldSpace(p));
        float grab=std::min(b.w*.30f,5.f/(stageScale*n->getScaleX()));
        resizing=best==selected&&std::abs(local.x-b.w)<grab&&std::abs(local.y)<std::min(b.h*.48f,grab);
        return true;
    }
    bool moveProject(CCPoint p,bool finish){
        if(divider){
            if(divider==1566){
                auto item=selectedItem();playing=false;
                if(item)pausedAt=std::clamp((p.x-paneLeft-8)/(paneWidth-16),0.f,1.f)*item->n("duration",300)/1000;
            }else if(divider==1571)listWidth=std::clamp(splitOrigin+p.x-start.x,68.f,150.f);
            else inspectorWidth=std::clamp(splitOrigin-p.x+start.x,112.f,225.f);
            if(finish){divider=0;render();}
            return true;
        }
        if(dragging<0)return false;
        auto it=previewItems.find(dragging);auto native=lab.journal.project.find(dragging);
        if(it==previewItems.end()||!native){dragging=-1;return true;}
        auto const& original=it->second;auto b=hudBox(original);
        float dx=(p.x-start.x)/stageScale,dy=(p.y-start.y)/stageScale;
        auto node=placed.at(dragging);
        if(stageGuides)stageGuides->setVisible(!finish);
        bool moved=std::hypot(p.x-start.x,p.y-start.y)>2;
        const float scale=float(original.n("scale",1,.1,4)),angle=float(original.n("rotation"));
        const auto view=previewLayout.view;
        const float step=original.yes("snap")?float(original.n("gridSize",5,1,30)):0;
        auto centre=hx::Vec{dragOffset.x,dragOffset.y};
        float w=b.w,h=b.h;
        if(resizing){
            auto delta=hx::rotatePoint({dx/scale,dy/scale},-angle);
            auto snap=[&](float v){return step>0?std::round(v/step)*step:v;};
            w=std::clamp(snap(b.w+delta.x),8.f,440.f);h=std::clamp(snap(b.h-delta.y),4.f,245.f);
            auto shift=hx::rotatePoint({(w-b.w)*scale*.5f,(b.h-h)*scale*.5f},angle);
            centre.x+=shift.x;centre.y+=shift.y;
            node->setScaleX(w/b.w*scale);node->setScaleY(h/b.h*scale);
        }else{
            auto extent=hx::halfExtent(w,h,scale,angle);
            float tolerance=step>0?std::max(step*.5f,1.5f/stageScale):.001f;
            centre.x=hx::dragAxis(centre.x+dx,extent.x,view.w,step,tolerance);
            centre.y=hx::dragAxis(centre.y+dy,extent.y,view.h,step,tolerance);
        }
        node->setPosition({centre.x,centre.y});
        if(finish&&moved)previewLayout.place(lab.journal.project,*native,centre,w,h);
        if(finish){
            if(!moved||selected!=dragging)selectProject(dragging);
            if(moved)changed();
            dragging=-1;render();
        }
        return true;
    }
