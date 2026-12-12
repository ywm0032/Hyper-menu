    int editorTab=0;
    static constexpr char const* connectionID="ywm0032.hyper-menu/group-links";
    void showLinks(LevelEditorLayer* level){
        auto layer=level->m_objectLayer;if(!layer||!level->m_objects)return;
        if(auto existing=layer->getChildByID(connectionID)){
            existing->removeFromParent();toast("Connection map cleared",Notice::Info);return;
        }
        auto group=int(editorFields.n("id",1));
        if(group<1){toast("Choose a positive group number",Notice::Warning);return;}
        std::vector<CCPoint> targets,sources;
        for(auto obj:CCArrayExt<GameObject>(level->m_objects)){
            if(!obj)continue;
            if(obj->m_groups)for(int j=0;j<obj->m_groupCount&&j<9999;++j)
                if(obj->getGroupID(j)==group){targets.push_back(obj->getPosition());break;}
            if(auto effect=typeinfo_cast<EffectGameObject*>(obj);effect&&effect->m_targetGroupID==group)sources.push_back(effect->getPosition());
        }
        if(targets.empty()||sources.empty()){toast("No trigger links for this group",Notice::Info);return;}
        auto d=canvasFor(layer,connectionID,9900);int count=0;
        for(auto a:sources){
            if(count>=256)break;
            for(auto b:targets){
                if(count>=256)break;
                if(a.x==b.x&&a.y==b.y)continue;
                d->drawSegment(a,b,.6f,ink(0xbe82ff,.64));
                d->drawDot(b,2.5f,ink(0x54e8bf));++count;
            }
            d->drawDot(a,3.5f,ink(0xda9eff));
        }
        toast(std::to_string(count)+" links   /   Tap Links to clear",Notice::Info);
    }
    void editorTools(float x,float w){
        auto l=LevelEditorLayer::get();
        const char* tabs[]={"Search","Layout","Versions","Stats","Playtest"};
        for(int i=0;i<5;++i)button(tabs[i],x+i*(w+3)/5,118,(w-12)/5,18,i==4?1169:1150+i,editorTab==i);
        if(!l||!l->m_editorUI){label("Open Hyper Menu from the level editor to use these tools.",x+10,85,8,muted,w-15);return;}
        int n=l->m_objects?int(l->m_objects->count()):0;
        auto row=[&](int i,std::string const& title,int id){float bw=editorTab<2?(w-12)/5:(w-9)/4;button(title,x+i*(bw+3),68,bw,19,id);};
        if(editorTab==0){
            fields={{"find","Search by","Object ID","Object ID|Triggers|Group|Colour|Duplicates|Target group|Layer|Unused group"},{"id","Number",1,0,99999}};
            fieldCell(x,92,w*.49f,20,0);fieldCell(x+w*.51f,92,w*.49f,20,1);
            row(0,"Inspect",1154);row(1,"Select",1155);row(2,"Deselect",1156);row(3,"Density",1157);row(4,"Links",1167);
        }else if(editorTab==1){
            fields={{"grid","Grid",30,1,120},{"zoom","Zoom",1,.05,12,.05}};
            fieldCell(x,92,w*.49f,20,0);fieldCell(x+w*.51f,92,w*.49f,20,1);
            row(0,"Set grid",1158);row(1,"Set zoom",1159);row(2,"Align X",1160);row(3,"Align Y",1161);row(4,"Focus",1168);
        }else if(editorTab==2){
            auto k=editorKey(l);auto s=mod()->getSavedValue<std::string>(k+std::to_string(backupSlot)+"-title","Empty slot");
            label("Version "+std::to_string(backupSlot+1)+"   /   "+s,x+5,102,7.4f,white,w-105);
            preference("Auto",x+w-96,103,96,1166,flag("lab-backup"));
            row(0,"Previous",1162);row(1,"Next",1163);row(2,"Back up",1164);row(3,"Restore copy",1165);
        }else if(editorTab==4){
            preference("Editor wave trail",x,102,w*.5f,1170,editorPreview.wave);
            preference("Editor ghost trail",x+w*.5f,102,w*.5f,1171,editorPreview.ghost);
            preference("Smooth trail",x,77,w*.5f,1172,editorPreview.smooth);
            button(l->m_editorUI->m_uiHidden?"Show editor UI":"Hide editor UI",x+w*.5f+4,67,w*.5f-8,20,1173);
            if(editorResult.empty())editorResult="Playtest to preview your trail. Use the eye to restore controls.";
        }else{
            label("Objects   "+std::to_string(n)+"   /   Session   "+hx::decimal(nowSeconds()-editorAt,0)+" s   /   FPS   "+hx::decimal(editorFPS,1),x+6,102,8,white,w-15);
            if(!editorHeat.empty()){hx::Bag a;a.put("graph","Heatmap");chart(draw,editorHeat,x+6,70,w-12,19,0xfa4e78,a);}
            else row(0,"Density",1157);
        }
        label(editorResult.empty()?"Choose an action above.":editorResult,x+4,55,7.2f,purple,w-9);
    }
    void editorAction(int id){
        if(id<=1153){editorTab=id-1150;editorResult.clear();return;}
        auto l=LevelEditorLayer::get();if(!l||!l->m_editorUI)return;
        auto ui=l->m_editorUI;editorResult="";
        if(id==1166){toggle("lab-backup");return;}
        if(id==1169){editorTab=4;return;}
        if(id>=1170&&id<=1172){
            const char* keys[]={"editor-wave","editor-ghost","editor-smooth"};
            toggle(keys[id-1170]);editorPreview.load();return;
        }
        if(id==1173){ui->showUI(ui->m_uiHidden);return;}
        if(id==1167){showLinks(l);return;}
        if(id==1168){
            auto selection=ui->getSelectedObjects();
            if(!selection||!selection->count()){toast("Select objects to focus",Notice::Info);return;}
            double x=0,y=0;int count=0;
            for(auto obj:CCArrayExt<GameObject>(selection))if(obj){
                x+=obj->getPositionX();y+=obj->getPositionY();++count;
            }
            if(count)ui->centerCameraOnPoint({float(x/count),float(y/count)});
            return;
        }
        if(id==1162||id==1163){backupSlot=(backupSlot+(id==1162?4:1))%5;return;}
        if(id==1164){backupSlot=snapshot(l);toast(backupSlot>=0?"Local backup saved":"Backup failed",backupSlot>=0?Notice::Success:Notice::Error);backupSlot=std::max(0,backupSlot);return;}
        if(id==1165){
            auto key=editorKey(l)+std::to_string(backupSlot);
            auto result=geode::utils::file::readString(mod()->getSaveDir()/(key+".level"));
            if(!result.isOk()){toast("No saved version",Notice::Info);return;}
            auto raw=std::move(result).unwrap();
            if(raw.empty()||raw.size()>8000000||raw.find(';')==std::string::npos){toast("Invalid snapshot",Notice::Error);return;}
            auto copy=GameLevelManager::sharedState()->createNewLevel();
            if(!copy){toast("Could not create a copy",Notice::Error);return;}
            copy->m_levelName=std::string(l->m_level->m_levelName).substr(0,13)+" copy";
            copy->m_levelString=ZipUtils::compressString(raw,false,0,0);
            toast("Restored to a new local level");return;
        }
        if(id==1156){ui->deselectAll();return;}
        if(id==1158){ui->setCustomGridEnabled(true);ui->setCustomGridNodeSize(float(editorFields.n("grid",30)));return;}
        if(id==1159){ui->updateZoom(float(editorFields.n("zoom",1)));return;}
        if(id==1160||id==1161){
            auto a=ui->getSelectedObjects();
            if(!a||a->count()<2){toast("Select at least two objects",Notice::Info);return;}
            ui->alignObjects(a,id==1161);return;
        }
        if(!l->m_objects)return;
        int target=int(editorFields.n("id",1)),refs=0;
        auto filter=editorFields.get("find","Object ID");
        auto found=CCArray::create();
        std::set<std::tuple<int,int,int,int>> seen;
        std::set<int> used;
        std::vector<double> positions;
        for(auto obj:CCArrayExt<GameObject>(l->m_objects)){
            bool match=false;
            if(id==1157){positions.push_back(obj->getPositionX());continue;}
            if(filter=="Object ID")match=obj->m_objectID==target;
            if(filter=="Triggers")match=obj->m_isTrigger;
            if(filter=="Layer")match=obj->m_editorLayer==target;
            if(filter=="Colour")match=(obj->m_baseColor&&obj->m_baseColor->m_colorID==target)||(obj->m_detailColor&&obj->m_detailColor->m_colorID==target);
            if(filter=="Group"||filter=="Unused group"||filter=="Target group"){
                if(obj->m_groups)for(int j=0;j<obj->m_groupCount&&j<9999;++j){
                    int groupID=obj->getGroupID(j);used.insert(groupID);
                    if(filter=="Group"&&groupID==target)match=true;
                }
                if(auto trigger=typeinfo_cast<EffectGameObject*>(obj)){
                    if(trigger->m_targetGroupID==target){++refs;if(filter=="Target group")match=true;}
                    used.insert(trigger->m_targetGroupID);
                }
            }
            if(filter=="Duplicates")match=!seen.emplace(obj->m_objectID,int(std::round(obj->getPositionX()*10)),int(std::round(obj->getPositionY()*10)),int(obj->getRotation())).second;
            if(match)found->addObject(obj);
        }
        if(id==1157){
            editorTab=3;editorHeat.assign(32,0);
            if(!positions.empty()){
                auto mm=std::minmax_element(positions.begin(),positions.end());
                for(auto x:positions)editorHeat[size_t(std::clamp((x-*mm.first)*32/std::max(1.,*mm.second-*mm.first),0.,31.))]++;
            }
            editorResult="Object density across 32 horizontal sections";return;
        }
        if(filter=="Unused group"){
            int i=1;while(i<10000&&used.count(i))++i;
            editorResult=i<10000?"First free group in scan   "+std::to_string(i):"No free group";return;
        }
        editorResult=std::to_string(found->count())+" matches";
        if(filter=="Group"||filter=="Target group")editorResult+="    /    "+std::to_string(refs)+" trigger references";
        if(id==1155&&found->count()){
            if(found->count()>2000){toast("Narrow the selection below 2,000 objects",Notice::Warning);return;}
            ui->deselectAll();ui->selectObjects(found,true);
        }
    }
