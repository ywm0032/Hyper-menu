    // Only IDs and coordinates survive a render. Re-read the live selection before
    // applying a plan so closing the editor cannot leave dangling object pointers.
    int editorTab=0,backupSlot=0,matchCursor=-1,heatCursor=0;
    hx::Bag editorFields;
    std::string editorResult;
    wb::Plan layoutDraft;
    wb::Density heat;
    int decorations=0,triggersFound=0,highDetail=0;
    inline static constexpr char const* sectionNames[]={"Select","Align","Patterns","Grid & view","Groups","Analysis","Versions","Playtest"};
    void editorChanged(){
        matchCursor=-1;editorResult.clear();layoutDraft={};
    }
    void editSection(int index){
        editorTab=std::clamp(index,0,7);editorChanged();revealPage=true;
    }
    bool objectLocked(LevelEditorLayer* level,GameObject* o){
        auto locked=[&](int index){
            return index>=0&&size_t(index)<level->m_lockedLayers.size()&&level->isLayerLocked(index);
        };
        return locked(o->m_editorLayer)||(o->m_editorLayer2>0&&locked(o->m_editorLayer2));
    }
    CCArray* editorSelection(EditorUI* ui){
        auto picked=ui->getSelectedObjects();
        if(!picked||!picked->count()){
            picked=CCArray::create();
            if(ui->m_selectedObject)picked->addObject(ui->m_selectedObject);
        }
        return picked;
    }
    void scanEditor(LevelEditorLayer* level,int commandID){
        auto ui=level->m_editorUI;
        auto objects=level->m_objects;
        if(!objects||!objects->count()){editorResult="This level has no objects";return;}
        wb::Search query(editorFields);
        std::vector<GameObject*> matches;
        int locked=0;
        for(auto obj:CCArrayExt<GameObject>(objects)){
            if(!obj)continue;
            wb::Object o;
            o.p={obj->getPositionX(),obj->getPositionY()};o.id=obj->m_objectID;
            o.angle=obj->getRotation();o.selected=obj->m_isSelected||obj==ui->m_selectedObject;
            o.layer=obj->m_editorLayer;o.layer2=obj->m_editorLayer2;
            o.trigger=obj->m_isTrigger;o.decoration=obj->m_isDecoration||obj->m_isDecoration2;
            o.high=obj->m_isHighDetail;o.noTouch=obj->m_isNoTouch;o.invisible=obj->m_isInvisible||obj->m_isInvisibleBlock;
            o.noFade=obj->m_isDontFade;o.noEffects=obj->m_hasNoEffects;o.link=obj->m_linkedGroup;
            o.grouped=obj->m_groups&&obj->m_groupCount>0;
            if(obj->m_baseColor)o.base=obj->m_baseColor->m_colorID;
            if(obj->m_detailColor)o.detail=obj->m_detailColor->m_colorID;
            if(query.mode=="Group"&&o.grouped)for(int j=0;j<obj->m_groupCount&&j<10;++j)
                if(obj->getGroupID(j)==query.number){o.inGroup=true;break;}
            if(query.mode=="Target group")if(auto effect=typeinfo_cast<EffectGameObject*>(obj))o.target=effect->m_targetGroupID;
            if(query.mode=="Start position")o.start=typeinfo_cast<StartPosObject*>(obj)!=nullptr;
            if(!query.matches(o))continue;
            if(objectLocked(level,obj)){++locked;continue;}
            matches.push_back(obj);
        }
        editorResult=std::to_string(matches.size())+" matches";
        if(locked)editorResult+="   /   "+std::to_string(locked)+" locked";
        if(matches.empty())return;
        if(commandID==3012||commandID==3013){
            int count=int(matches.size());
            matchCursor=matchCursor<0?(commandID==3012?count-1:0):(matchCursor+(commandID==3012?-1:1)+count)%count;
            auto obj=matches[matchCursor];ui->centerCameraOnPoint(obj->getPosition());
            editorResult=std::to_string(matchCursor+1)+" of "+std::to_string(count)+"    /    ID "+std::to_string(obj->m_objectID)
                +"    /    X "+hx::decimal(obj->getPositionX(),1)+"    Y "+hx::decimal(obj->getPositionY(),1);
        }else if(commandID==3011){
            if(matches.size()>wb::selectionLimit){editorResult="Over 2,000 matches. Narrow the filter.";return;}
            auto found=CCArray::create();
            for(auto obj:matches)found->addObject(obj);
            ui->deselectAll();ui->selectObjects(found,true);ui->updateSelectionUI();
            editorResult=std::to_string(editorSelection(ui)->count())+" selected";matchCursor=-1;
        }
    }
    void inspectDensity(LevelEditorLayer* level){
        heat={};decorations=triggersFound=highDetail=0;
        if(!level->m_objects)return;
        for(auto o:CCArrayExt<GameObject>(level->m_objects))if(o){
            wb::Point p{o->getPositionX(),o->getPositionY()};if(!p.valid())continue;
            heat.bounds.add(p);decorations+=o->m_isDecoration||o->m_isDecoration2;
            triggersFound+=o->m_isTrigger;highDetail+=o->m_isHighDetail;
        }
        for(auto o:CCArrayExt<GameObject>(level->m_objects))if(o){
            wb::Point p{o->getPositionX(),o->getPositionY()};if(p.valid())heat.add(p);
        }
        heatCursor=heat.peak;
        editorResult=heat.total?"Peak density in section "+std::to_string(heat.peak+1):"No objects to analyse";
    }
    void inspectGroup(LevelEditorLayer* level){
        int id=int(editorFields.n("groupID",1,1,9999)),members=0,links=0;
        if(level->m_objects)for(auto o:CCArrayExt<GameObject>(level->m_objects))if(o){
            if(o->m_groups)for(int i=0;i<o->m_groupCount&&i<10;++i)
                if(o->getGroupID(i)==id){++members;break;}
            if(auto effect=typeinfo_cast<EffectGameObject*>(o);effect&&effect->m_targetGroupID==id)++links;
        }
        editorResult="Group "+std::to_string(id)+"    /    "+std::to_string(members)+" members    /    "+std::to_string(links)+" targets";
        if(links&&!members)editorResult+="    /    Check missing members";
    }
    void editObjects(LevelEditorLayer* level,int move,bool apply){
        auto ui=level->m_editorUI;auto picked=editorSelection(ui);
        if(!picked->count()||picked->count()>wb::selectionLimit){
            editorResult="Select 1 to 2,000 objects first";layoutDraft={};return;
        }
        std::vector<int> ids;std::vector<wb::Point> points;
        for(auto obj:CCArrayExt<GameObject>(picked)){
            if(!obj||objectLocked(level,obj)){
                editorResult="Remove locked objects from the selection";layoutDraft={};return;
            }
            ids.push_back(obj->m_uniqueID);points.push_back({obj->getPositionX(),obj->getPositionY()});
        }
        if(!apply){
            layoutDraft=wb::arrange(points,move,editorFields);
            layoutDraft.ids=std::move(ids);
            editorResult=layoutDraft.error;return;
        }
        if(!layoutDraft.ready()||layoutDraft.ids!=ids||layoutDraft.before!=points){
            editorResult="Selection changed. Preview the layout again.";layoutDraft={};return;
        }
        // Snapshot the selection before any native undo or move callback runs.
        auto objects=CCArray::create();objects->addObjectsFromArray(picked);
        auto backup=UndoObject::createWithTransformObjects(objects,UndoCommand::Transform);
        if(!backup){editorResult="Unable to record undo. Nothing moved.";layoutDraft={};return;}
        level->addToUndoList(backup,false);
        size_t i=0;
        for(auto obj:CCArrayExt<GameObject>(objects)){
            auto from=points[i],to=layoutDraft.after[i];++i;
            if(from==to)continue;
            ui->moveObject(obj,{to.x-from.x,to.y-from.y});
            level->updateObjectSection(obj);
        }
        ui->updateSelectionUI();ui->updateObjectInfoLabel();
        editorResult="Moved "+std::to_string(layoutDraft.moved)+" objects    /    Undo available";
        layoutDraft={};heat={};matchCursor=-1;
        if(level->m_objectLayer)if(auto map=level->m_objectLayer->getChildByID(connectionID))map->removeFromParent();
    }
    static constexpr char const* connectionID="ywm0032.hyper-menu/group-links";
    void showLinks(LevelEditorLayer* level){
        auto layer=level->m_objectLayer;if(!layer||!level->m_objects)return;
        if(auto existing=layer->getChildByID(connectionID)){
            existing->removeFromParent();toast("Connection map cleared",Notice::Info);return;
        }
        auto group=int(editorFields.n("groupID",1,1,9999));
        if(group<1){toast("Choose a positive group number",Notice::Warning);return;}
        std::vector<CCPoint> targets,sources;
        for(auto obj:CCArrayExt<GameObject>(level->m_objects)){
            if(!obj||!wb::Point{obj->getPositionX(),obj->getPositionY()}.valid())continue;
            if(obj->m_groups)for(int j=0;j<obj->m_groupCount&&j<10;++j)
                if(obj->getGroupID(j)==group){targets.push_back(obj->getPosition());break;}
            if(auto effect=typeinfo_cast<EffectGameObject*>(obj);effect&&effect->m_targetGroupID==group)sources.push_back(effect->getPosition());
        }
        if(targets.empty()||sources.empty()){toast("No trigger links for this group",Notice::Info);return;}
        auto d=canvasFor(layer,connectionID,9900);int count=0;
        // Coincident trigger centres also consume work, even if no line is drawn.
        int pairs=0;
        for(auto a:sources){
            if(count>=256||pairs>=4096)break;
            for(auto b:targets){
                if(count>=256||pairs>=4096)break;
                ++pairs;
                if(a.x==b.x&&a.y==b.y)continue;
                d->drawSegment(a,b,.6f,ink(0xbe82ff,.64));
                d->drawDot(b,2.5f,ink(0x54e8bf));++count;
            }
            d->drawDot(a,3.5f,ink(0xda9eff));
        }
        toast(std::to_string(count)+" links   /   Tap Links to clear",Notice::Info);
    }

    void drawLayoutDraft(float x,float w){
        auto& plan=layoutDraft;
        heading(plan.title+"    /    "+std::to_string(plan.moved)+" moving",x,166,10,white,w);
        label("Grey shows original centres. Purple shows the result.",x,151,7.3f,muted,w);
        wb::Bounds bounds;
        for(auto p:plan.before)bounds.add(p);
        for(auto p:plan.after)bounds.add(p);
        auto mid=bounds.centre();
        float scale=std::min((w-12)/std::max(1.f,bounds.width()),68/std::max(1.f,bounds.height()));
        auto at=[&](wb::Point p){return CCPoint(x+w*.5f+(p.x-mid.x)*scale,103+(p.y-mid.y)*scale);};
        rect(draw,x,63,w,80,5,rgba(.015f,.01f,.025f,.81f));
        auto stride=(plan.before.size()+399)/400;
        for(size_t i=0;i<plan.before.size();i+=stride){
            auto a=at(plan.before[i]),b=at(plan.after[i]);
            if(std::hypot(a.x-b.x,a.y-b.y)>1&&plan.moved<=70)draw->drawSegment(a,b,.26f,ink(0xd7b9ff,.24));
            draw->drawDot(a,1.65f,ink(0x94919e,.8));
        }
        for(size_t i=0;i<plan.after.size();i+=stride)draw->drawDot(at(plan.after[i]),1.65f,ink(0xc57bff));
        label(stride>1?"Sample view. Apply moves the entire selection.":"Positions only. Shapes keep their own rotation.",x,54,7,muted,w);
        command("hm-close.png"_spr,"Cancel",x,24,(w-5)/2,21,3070);
        command("hm-check.png"_spr,"Apply layout",x+(w+5)/2,24,(w-5)/2,21,3071,true);
    }
    void editorTools(){
        float startX=22,totalW=width-34,side=std::min(112.f,totalW*.24f);
        float x=startX+side+13,w=totalW-side-20;
        auto l=LevelEditorLayer::get();
        auto ui=l&&l->m_level?l->m_editorUI:nullptr;
        int count=l&&l->m_objects?int(l->m_objects->count()):0;
        int picked=ui?int(editorSelection(ui)->count()):0;
        pageHeading("hm-ruler.png"_spr,"Editor Tools",ui?std::to_string(count)+" objects    /    "+std::to_string(picked)+" selected":"Build, inspect and organise local levels");
        iconButton("hm-book.png"_spr,startX+totalW-21,186,21,21,3080);
        surface(startX,18,side,161);
        surface(x-7,18,w+14,161);
        static const char* images[]={"hm-search.png"_spr,"hm-columns.png"_spr,"hm-design.png"_spr,
            "hm-ruler.png"_spr,"hm-logic.png"_spr,"hm-activity.png"_spr,"hm-save.png"_spr,"hm-play.png"_spr};
        for(int i=0;i<8;++i)
            command(images[i],sectionNames[i],startX+4,157-i*19.25f,side-8,18,3000+i,editorTab==i,7.7f);
        if(!ui){
            heading(sectionNames[editorTab],x+4,151,13,white,w-8);
            static constexpr char const* help[]={
                "Find objects by ID, colour, layer, group or property.",
                "Space centres, mirror positions or line up an edge.",
                "Turn a selection into rows, grids, stairs or rings.",
                "Adjust zoom, move precisely and snap to a grid.",
                "Check group members and trace trigger targets.",
                "Find dense sections and focus the busiest area.",
                "Save local versions and restore a separate copy.",
                "Preview wave and ghost trails during a playtest."};
            label(help[editorTab],x+4,128,8.4f,purple,w-8);
            label("Open a local level in Create and enter the editor.",x+4,103,8.2f,white,w-8);
            label("Tap H, then the ruler. Editing tools use that level.",x+4,90,8.2f,muted,w-8);
            command("hm-book.png"_spr,"Read editor guide",x+4,43,std::min(134.f,w-8),24,3080,true,8.2f);
            return;
        }
        bool live=l->m_playbackMode!=PlaybackMode::Not;
        if(live)layoutDraft={};
        if(layoutDraft.ready()){drawLayoutDraft(x,w);return;}
        if(live&&editorTab!=7){
            heading("Playtest in progress",x,147,11,white,w);
            label("Stop playtesting to edit this level safely.",x,125,8.4f,muted,w);
            command("hm-play.png"_spr,"Playtest settings",x,80,130,22,3007,true);return;
        }
        if(!live){
            iconButton("hm-undo.png"_spr,startX+totalW-73,186,21,21,3072);
            iconButton("hm-redo.png"_spr,startX+totalW-47,186,21,21,3073);
        }
        auto cell=[&](int row,int col,int cols,std::string const& title,int id,bool on=false){
            float cw=(w+4)/cols;
            auto node=control(x+col*cw,133-row*23,cw-4,20,id);
            roundedAsset(node,buttonTexture(on),0,0,cw-4,20,5,on?tint(accent()):white);
            caption(node,nullptr,title,cw-4,20,8.1f);
        };
        auto fieldPair=[&](int row,int index){
            for(int k=0;k<2;++k)fieldCell(x+k*(w+4)/2,133-row*23,(w-4)/2,20,index+k);
        };
        auto move=[&](int row,int col,int cols,int action){
            cell(row,col,cols,wb::moves[action],3030+action);
        };
        fields.clear();
        if(editorTab==0){
            heading("Find objects",x,166,10,white,w);
            fields={{"find","Filter","Object ID",wb::filters},{"id","Number",1,0,99999},hx::flagField("scope","Selection only")};
            fieldCell(x,133,w,20,0);fieldPair(1,1);
            cell(2,0,3,"Count",3010);cell(2,1,3,"Select all",3011,true);cell(2,2,3,"Clear",3014);
            cell(3,0,3,"Previous",3012);cell(3,1,3,"Next",3013);cell(3,2,3,"Match ID",3015);
            cell(4,0,2,"Measure selection",3016);cell(4,1,2,"Focus selection",3017);
        }else if(editorTab==1){
            heading("Align object centres",x,166,10,white,w);
            for(int i=0;i<6;++i)move(i/3,i%3,3,i);
            move(2,0,2,wb::SpreadX);move(2,1,2,wb::SpreadY);
            move(3,0,2,wb::FlipX);move(3,1,2,wb::FlipY);
            cell(4,0,2,"Measure",3016);cell(4,1,2,"Focus",3017);
        }else if(editorTab==2){
            heading("Arrange selected objects",x,166,10,white,w);
            fields={{"across","X gap",30,1,600},{"up","Y gap",30,1,600},{"columns","Columns",4,1,100},
                    {"radius","Radius",90,1,3000},{"angle","Degrees",90,-360,360}};
            fieldPair(0,0);fieldPair(1,2);
            fieldCell(x,87,(w-4)/2,20,4);move(2,1,2,wb::Turn);
            for(int i=0;i<6;++i)move(3+i/3,i%3,3,wb::Row+i);
        }else if(editorTab==3){
            heading("Precision & camera",x,166,10,white,w);
            fields={{"grid","Grid size",30,1,120},{"zoom","Zoom",1,.05,12,.05},{"step","Nudge",5,.1,500,.1},hx::flagField("half","Half-cell origin",true)};
            fieldPair(0,0);fieldPair(1,2);
            cell(2,0,3,"Set grid",3018);cell(2,1,3,"Set zoom",3019);cell(2,2,3,"Focus",3017);
            move(3,0,3,wb::SnapX);move(3,1,3,wb::SnapY);move(3,2,3,wb::Snap);
            for(int i=0;i<4;++i)move(4,i,4,wb::NudgeLeft+i);
        }else if(editorTab==4){
            heading("Groups & trigger links",x,166,10,white,w);
            fields={{"groupID","Group ID",1,1,9999}};
            fieldCell(x,133,(w-4)/2,20,0);cell(0,1,2,"Next free ID",3020);
            cell(1,0,2,"Inspect group",3021);cell(1,1,2,"Copy ID",3022);
            cell(2,0,2,"Select members",3023);cell(2,1,2,"Select triggers",3024);
            cell(3,0,2,"Toggle links",3025,true);cell(3,1,2,"Focus",3017);
            label("Links are a snapshot. Toggle again to clear.",x,50,7.5f,muted,w);
        }else if(editorTab==5){
            heading("Object density",x,166,10,white,w*.52f);
            label(hx::decimal(editorFPS,1)+" FPS   /   "+hx::decimal(nowSeconds()-editorAt,0)+" s",x+w*.55f,166,7.3f,muted,w*.45f);
            if(!heat.total)inspectDensity(l);
            label(std::to_string(triggersFound)+" triggers    /    "+std::to_string(decorations)+" decorations    /    "+std::to_string(highDetail)+" high detail",x,147,7.6f,white,w);
            for(int i=0;i<wb::bins;++i){
                float bar=w/wb::bins;
                float amp=float(heat.counts[i])/std::max(1,heat.counts[heat.peak]);
                rect(draw,x+i*bar,98,bar-1,2+amp*34,1,ink(i==heatCursor?0xffffff:hx::blend(0x692ca1,0xff4168,amp)));
            }
            label("Section "+std::to_string(heatCursor+1)+" / 32    "+std::to_string(heat.counts[heatCursor])+" objects",x,88,7.4f,purple,w);
            cell(3,0,3,"Previous",3056);cell(3,1,3,"Next",3057);cell(3,2,3,"Focus",3058,true);
            cell(4,0,2,"Rescan",3059);cell(4,1,2,"Busiest section",3060);
        }else if(editorTab==6){
            heading("Local versions",x,166,10,white,w);
            for(int i=0;i<5;++i)cell(0,i,5,std::to_string(i+1),3081+i,backupSlot==i);
            auto key=editorKey(l)+std::to_string(backupSlot);
            label(mod()->getSavedValue<std::string>(key+"-title","Empty slot"),x,119,8,purple,w);
            preference("Auto backup every two minutes",x-3,97,w,1166,flag("lab-backup"));
            cell(3,0,2,"Back up now",1164,true);cell(3,1,2,"Restore copy",1165);
            label("Five rolling slots. Restore creates a new local level.",x,49,7.6f,muted,w);
        }else{
            heading("Playtest display",x,166,10,white,w);
            preference("Editor wave trail",x,143,w,1170,editorPreview.wave);
            preference("Editor ghost trail",x,120,w,1171,editorPreview.ghost);
            preference("Smooth trail",x,97,w,1172,editorPreview.smooth);
            cell(3,0,2,ui->m_uiHidden?"Show editor UI":"Hide editor UI",1173);
            cell(3,1,2,"Clear trail",3061);
            label("The effects follow your test player.",x,50,7.6f,muted,w);
        }
        label(editorResult.empty()?"Swipe to switch tools. Tap the book for help.":editorResult,x,29,7.35f,purple,w);
    }

    void editorAction(int id){
        if(id>=3000&&id<3008){editSection(id-3000);return;}
        if(id==3080){openChapter("Editor Tools");return;}
        if(id==3070){layoutDraft={};return;}
        auto l=LevelEditorLayer::get();
        if(!l||!l->m_level||!l->m_editorUI){layoutDraft={};return;}
        auto ui=l->m_editorUI;
        if(l->m_playbackMode!=PlaybackMode::Not&&id!=3061&&(id<1170||id>1173)){layoutDraft={};return;}
        editorResult.clear();
        if(id>=3081&&id<=3085){backupSlot=id-3081;return;}
        if(id>=3030&&id<3030+wb::MoveCount){editObjects(l,id-3030,false);return;}
        if(id==3071){editObjects(l,0,true);return;}
        if(id==3072||id==3073){
            if(!l->hasAction(id==3072)){editorResult=id==3072?"Nothing to undo":"Nothing to redo";return;}
            if(id==3072)ui->undoLastAction(nullptr);else ui->redoLastAction(nullptr);
            if(l->m_objectLayer)if(auto map=l->m_objectLayer->getChildByID(connectionID))map->removeFromParent();
            heat={};matchCursor=-1;editorResult=id==3072?"Undone":"Redone";return;
        }
        if(id>=3010&&id<=3013){scanEditor(l,id);return;}
        if(id==3014){ui->deselectAll();ui->updateSelectionUI();editorChanged();return;}
        if(id==3015||id==3016||id==3017){
            auto selectedObjects=editorSelection(ui);
            if(!selectedObjects->count()){editorResult="Select objects in the editor first";return;}
            if(id==3015){
                auto first=static_cast<GameObject*>(selectedObjects->objectAtIndex(0));
                editorFields.set("id",first->m_objectID);editorFields.put("find","Object ID");editorFields.set("scope",0);
                matchCursor=-1;scanEditor(l,3010);return;
            }
            wb::Bounds b;
            for(auto obj:CCArrayExt<GameObject>(selectedObjects))if(obj)b.add({obj->getPositionX(),obj->getPositionY()});
            auto c=b.centre();if(!c.valid()||b.width()<0)return;
            if(id==3017)ui->centerCameraOnPoint({c.x,c.y});
            editorResult=hx::decimal(b.width(),1)+" x "+hx::decimal(b.height(),1)+" centre span    /    X "+hx::decimal(c.x,1)+"    Y "+hx::decimal(c.y,1);
            return;
        }
        if(id==3018){ui->setCustomGridEnabled(true);ui->setCustomGridNodeSize(float(editorFields.n("grid",30,1,120)));editorResult="Editor grid updated";return;}
        if(id==3019){ui->updateZoom(float(editorFields.n("zoom",1,.05,12)));editorResult="Zoom applied";return;}
        if(id==3020){
            int groupID=l->getNextFreeGroupID({});
            if(groupID<=0||groupID>9999){editorResult="No free group ID";return;}
            editorFields.set("groupID",groupID);editorResult="Available ID. Assign it in the editor.";return;
        }
        if(id==3021){inspectGroup(l);return;}
        if(id==3022){
            editorResult=geode::utils::clipboard::write(std::to_string(int(editorFields.n("groupID",1,1,9999))))?"Group ID copied":"Copy failed";return;
        }
        if(id==3023||id==3024){
            auto saved=editorFields;editorFields.put("find",id==3023?"Group":"Target group");
            editorFields.set("id",saved.n("groupID",1,1,9999));editorFields.set("scope",0);
            scanEditor(l,3011);editorFields=std::move(saved);return;
        }
        if(id==3025){showLinks(l);return;}
        if(id==3056||id==3057){heatCursor=(heatCursor+(id==3056?31:1))%wb::bins;return;}
        if(id==3059){inspectDensity(l);return;}
        if(id==3058||id==3060){
            if(id==3060)heatCursor=heat.peak;
            if(!heat.counts[heatCursor]){editorResult="No objects in this section";return;}
            auto p=heat.focus(heatCursor);ui->centerCameraOnPoint({p.x,p.y});
            editorResult="Centred on section "+std::to_string(heatCursor+1);return;
        }
        if(id==3061){
            editorPreview.load();
            if(l->m_objectLayer)if(auto pen=l->m_objectLayer->getChildByID(EditorPreview::id))pen->removeFromParent();
            editorResult="Preview trail cleared";return;
        }
        if(id==1166){toggle("lab-backup");return;}
        if(id>=1170&&id<=1172){
            const char* keys[]={"editor-wave","editor-ghost","editor-smooth"};
            toggle(keys[id-1170]);editorPreview.load();return;
        }
        if(id==1173){ui->showUI(ui->m_uiHidden);return;}
        if(id==1164){backupSlot=snapshot(l);toast(backupSlot>=0?"Local backup saved":"Backup failed",backupSlot>=0?Notice::Success:Notice::Error);backupSlot=std::max(0,backupSlot);return;}
        if(id==1165){
            auto key=editorKey(l)+std::to_string(backupSlot);
            auto path=mod()->getSaveDir()/(key+".level");
            auto size=asp::fs::fileSize(path);
            if(!size.isOk()){toast("No saved version",Notice::Info);return;}
            if(std::move(size).unwrap()>8000000){toast("Snapshot too large",Notice::Error);return;}
            auto result=geode::utils::file::readString(path);
            if(!result.isOk()){toast("No saved version",Notice::Info);return;}
            auto raw=std::move(result).unwrap();
            if(raw.empty()||raw.size()>8000000||raw.find(';')==std::string::npos){toast("Invalid snapshot",Notice::Error);return;}
            auto levels=GameLevelManager::sharedState();
            auto copy=levels?levels->createNewLevel():nullptr;
            if(!copy){toast("Could not create a copy",Notice::Error);return;}
            copy->m_levelName=hx::prefixBytes(std::string(l->m_level->m_levelName),13)+" copy";
            copy->m_levelString=ZipUtils::compressString(raw,false,0,0);
            toast("Restored to a new local level");return;
        }
    }
