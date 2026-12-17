    // The property editor is shared by cheat settings and the eight project managers.
    hx::Fields fields;
    hx::Field editing{"",""};
    int fieldIndex=-1,propertyPage=0;
    bool sliderDrag=false;
    CCNode* sliderKnob=nullptr;
    CCNode* sliderPreview=nullptr;
    float sliderLeft=0,sliderSpan=0;
    std::string fieldDraft,newLabelName;
    int eventOrigin=0;
    std::vector<std::pair<std::string,std::string>> choices;
    std::vector<std::string> suggestions;
    hx::Completion completion;
    std::array<CCNodeRGBA*,3> completionCells{};
    CCNodeRGBA* completionCounter=nullptr;
    int completionCaret=-1;
    float completionWidth=0;
    bool formatLabelField()const{
        return editing.key=="text"||editing.key=="newFormat"||editing.key.starts_with("argument");
    }
    void refreshCompletions(bool reset){
        if(!completionCounter||!nameInput)return;
        completionCaret=nameInput->getCursorPos();
        completion=hx::completeFormat(fieldDraft,completionCaret,formatLabelField(),suggestions);
        int total=int(completion.list.size()),pages=std::max(1,(total+2)/3);
        suggestionPage=reset?0:std::clamp(suggestionPage,0,pages-1);
        completionCounter->removeAllChildrenWithCleanup(true);
        text(completionCounter,total?std::to_string(suggestionPage+1)+" / "+std::to_string(pages):"0",0,0,6.8f,white,false,33);
        for(int i=0;i<3;++i)if(auto cell=completionCells[i]){
            auto index=suggestionPage*3+i;
            cell->removeAllChildrenWithCleanup(true);cell->setVisible(index<total);
            if(index<total){
                roundedAsset(cell,buttonTexture(false),0,0,completionWidth,16,4,white);
                caption(cell,nullptr,completion.list[index],completionWidth,16,7);
            }
        }
        if(auto face=nameInput->getContentLabel())paintSyntax(face,fieldDraft,true,formatLabelField());
    }
    int tool=-1,group=0,toolPage=0;
    bool starsOnly=false;
    int selected=0,kind=0,listPage=0,tab=0;
    int confirmDelete=-1;
    bool drawer=false,fold=false,previewOnly=false;
    int dragging=-1;
    CCPoint dragOffset{};
    float stageScale=1;CCRect stage{};
    CCNode* stageNode=nullptr;
    std::map<int,CCNode*> placed;
    bool resizing=false;
    double previewClock=0,pausedAt=0;
    bool playing=true;
    int editSource=0,suggestionPage=0;
    std::string filter;
    hx::Item* selectedItem(){return lab.journal.project.find(selected);}
    hx::Bag* inspectBag(){
        if(page==8)return &editorFields;
        if(page==6)return &lab.menu;
        if(page==1&&tool<0&&group==15)return &cubeFields;
        if(page==1&&tool<0&&group==11)return &look;
        if(page==1&&tool<0&&group==12)return &exercise;
        if(page==1&&tool<0&&group==9)return &lab.shortcuts;
        if(page==1&&tool>=0&&tool<hx::Tools)return &lab.cfg.opt[tool];
        if(page==1)return &editorFields;
        return selectedItem();
    }
    bool changed(){
        if(page==8){editorChanged();return true;}
        if(page==1&&tool<0&&group==15){updateInk();return true;}
        if(page==1&&tool<0&&(group==11||group==12)){previewOptions(true);return true;}
        if(page==6||(page==1&&tool<0&&group==9)){
            lab.preferences(true);
            if(page==6&&lab.menu.yes("blur")&&!softScene){
                setVisible(false);captureBackground();setVisible(true);
            }
            return true;
        }
        if(page==1){
            if(tool>=0&&tool<hx::Tools){
                lab.persist(tool);applySettings(lab.owner);
                if(tool==hx::Start||tool==hx::Checkpoints)saveBookmark();
            }
        }else{
            auto error=lab.journal.commit();
            if(!error.empty()){toast(error,Notice::Error);return false;}
            lab.save();
        }
        return true;
    }
    void pager(float x,float y,float w,int pageNo,int count,int prev,int next){
        plainIcon("hm-left.png"_spr,x+10,y,10,prev,18,pageNo>0?white:muted);
        text(canvas,std::to_string(pageNo+1)+" / "+std::to_string(count),x+w/2,y,6.8f,muted,false,w-38);
        plainIcon("hm-right.png"_spr,x+w-10,y,10,next,18,pageNo+1<count?white:muted);
    }
    std::string fieldValue(hx::Field const& f,hx::Bag const& bag){
        if(f.options=="touch-outline")return "Edit outline";
        auto v=f.read(bag);
        if(f.options=="bool")return bag.yes(f.key,f.initial=="1")?"On":"Off";
        if(f.options.starts_with("@")){
            auto link=lab.journal.project.find(int(bag.n(f.key)));
            return link?link->title():"None";
        }
        if(f.options=="anchor")return hx::split(hx::anchors)[int(bag.n("anchor",0,0,8))];
        auto nl=v.find('\n');if(nl!=v.npos)v=v.substr(0,nl);
        if(v.size()>32)v=hx::prefixBytes(v,29)+"...";
        return v.empty()?"Edit":v;
    }
    void fieldCell(float x,float y,float w,float h,int index,bool dense=false){
        if(index<0||index>=int(fields.size()))return;
        auto bag=inspectBag();if(!bag)return;
        auto& f=fields[index];auto v=fieldValue(f,*bag);bool state=f.options=="bool";
        auto item=control(x,y,w,h,1200+index);
        if(page!=3||kind!=hx::Label||(f.key!="name"&&f.key!="text"))
            roundedAsset(item,buttonTexture(false),0,0,w,h,4,white,1);
        auto start=-w*.5f;
        if(state){
            text(item,localised(f.name),start+5,0,dense?6.6f:7.3f,white,true,w-34);
            bool on=v=="On";
            asset(item,on?"hm-switch-on.png"_spr:"hm-switch-off.png"_spr,w*.5f-15,0,19,10,on?tint(accent()):white);
            asset(item,"hm-dot.png"_spr,w*.5f-15+(on?4:-4),0,7,7,white,255,3);
        }else{
            text(item,localised(f.name),start+5,0,dense?6.5f:7.2f,muted,true,w*.47f-5);
            if(f.options=="color")asset(item,"hm-dot.png"_spr,w*.02f,0,7,7,colour(bag->color(f.key,hx::rgb(f.initial))),255,3);
            float pad=f.options=="color"?w*.58f:w*.51f;
            text(item,v,start+pad,0,dense?6.5f:7.2f,white,true,w-pad-5,true);
        }
    }
    void applyField(hx::Bag& bag,hx::Field const& field,std::string const& value){
        bag.put(field.key,value);
        if(field.options=="touch-outline")bag.put("shape","Custom shape");
        if(page==1&&tool==hx::Boxes&&hx::boxAppearance(field.key))bag.put("renderer","Custom");
    }
    void fieldSelect(int index){
        if(index<0||index>=int(fields.size()))return;
        auto bag=inspectBag();if(!bag)return;
        auto f=fields[index];auto v=f.read(*bag);
        if(f.options=="touch-outline")outlineDraft=inputfx::TouchOutline(v);
        if(f.options=="bool"){applyField(*bag,f,v!="1"?"1":"0");changed();return;}
        choices.clear();
        if(f.options.starts_with("@")){
            choices.emplace_back("0","None");
            if(f.options=="@event"){
                choices.emplace_back("+event","New event");
                if(lab.journal.project.find(int(bag->n(f.key))))choices.emplace_back("editEvent","Edit linked");
            }
            for(auto& it:lab.journal.project.items)if(it.id!=selected&&
               (f.options=="@any"?(it.drawable()||it.kind==hx::Hud):hx::keyword[it.kind]==f.options.substr(1)))
                choices.emplace_back(std::to_string(it.id),it.title());
            if(choices.size()==1&&v=="0"){toast("Create a matching item first",Notice::Info);return;}
        }else if(f.options.find('|')!=std::string::npos){
            for(auto const& t:hx::split(f.options))choices.emplace_back(t,t);
        }
        suggestions=hx::variables;
        for(auto& it:lab.journal.project.items)if(it.kind==hx::Variable&&it.visible())suggestions.push_back(it.title());
        editing=f;fieldDraft=v;fieldIndex=index;suggestionPage=0;revealPage=true;
    }
    void adjustSlider(float x){
        if(!nameInput||!sliderKnob||sliderSpan<=0)return;
        auto ratio=std::clamp((x-sliderLeft)/sliderSpan,0.f,1.f);
        double step=editing.step;
        if(page==1&&tool==hx::Speed&&editing.key=="factor")step=lab.opt(tool).n("step",.05,.01,1);
        double val=std::lerp(editing.lo,editing.hi,double(ratio));
        val=std::clamp(std::round(val/step)*step,editing.lo,editing.hi);
        fieldDraft=hx::decimal(val);nameInput->setString(fieldDraft);
        sliderKnob->setPositionX(sliderLeft+float((val-editing.lo)/(editing.hi-editing.lo))*sliderSpan);
    }
    void fieldEditor(){
        if(editing.options=="touch-outline"){outlineEditor();return;}
        if(choosingColour()){colourDialog();return;}
        const float x=23,w=width-x-12;
        surface(x,18,w,191);
        bool creating=editing.key=="newFormat";
        heading(editing.name,x+13,192,11,white,creating?w*.34f:w-45);
        if(creating){
            float left=x+w*.38f;
            separator(left,182,w*.62f-30);
            searchInput=inputAt(left+2,183,w*.62f-34,18,"Label name",newLabelName);
            if(searchInput)searchInput->setCallback([this](std::string const& s){newLabelName=s;});
        }
        plainIcon("hm-close.png"_spr,x+w-14,192,11,1181,20);
        if(!choices.empty()){
            int count=(int(choices.size())+11)/12;
            suggestionPage=std::clamp(suggestionPage,0,count-1);
            float cell=(w-32)/3;
            for(int i=0;i<12&&suggestionPage*12+i<int(choices.size());++i){
                auto const& choice=choices[suggestionPage*12+i];
                float xx=x+12+(cell+4)*(i%3),yy=148-29*(i/3);
                bool chosen=fieldDraft==choice.first;
                if(editing.key=="font"){
                    auto card=control(xx,yy,cell,24,1220+i);
                    roundedAsset(card,buttonTexture(chosen),0,0,cell,24,6,chosen?tint(accent()):white);
                    auto sample=CCNodeRGBA::create();sample->setPosition({-cell/2,-12});
                    sample->setCascadeOpacityEnabled(true);card->addChild(sample,2);
                    hx::Bag style;style.put("font",choice.first);style.put("align","Centre");style.set("size",11);
                    style.set("padding",6);richText(sample,hx::format(choice.second,{},style),cell,24,{});
                }else button(choice.second,xx,yy,cell,24,1220+i,chosen);
            }
            if(count>1)pager(x+w-109,41,93,suggestionPage,count,1185,1186);
            command("hm-close.png"_spr,"Cancel",x+12,30,76,21,1181);
            return;
        }
        if(editing.options=="anchor"){
            label("Changing anchor resets the offsets and text alignment.",x+13,63,7.4f,muted,w-26);
            auto names=hx::split(hx::anchors);float cell=(w-32)/3;
            for(int i=0;i<9;++i)button(names[i],x+12+(cell+4)*(i%3),139-34*(i/3),cell,28,1210+i,fieldDraft==std::to_string(i));
        }else{
            bool multi=creating||editing.key=="text"||editing.key=="condition"||editing.key=="value"||editing.key.starts_with("argument");
            const float bottom=multi?114:148;
            if(creating||(page==3&&editing.key=="text"&&selectedItem()&&selectedItem()->textLabel()))
                separator(x+12,bottom,w-24);
            else plate(x+12,bottom,w-24,177-bottom);
            editorPitch=10;
            nameInput=inputAt(x+14,bottom+1,w-28,175-bottom,creating?"Your format, e.g. FPS: {fps:0}":"Enter a value",fieldDraft,multi);
            if(nameInput){
                nameInput->setMaxCharCount(multi?1024:48);
                nameInput->setCallback([this](std::string const& s){fieldDraft=s;updateFieldPreview();});
            }
            sliderPreview=CCNodeRGBA::create();canvas->addChild(sliderPreview,6);
            if(editing.options=="number"){
                sliderLeft=x+43;sliderSpan=w-86;
                plainIcon("hm-left.png"_spr,x+23,117,12,1182,22);
                plainIcon("hm-right.png"_spr,x+w-23,117,12,1183,22);
                rect(draw,sliderLeft,115,sliderSpan,4,2,rgba(.39,.24,.60));
                auto t=float((hx::number(fieldDraft)-editing.lo)/(editing.hi-editing.lo));
                sliderKnob=asset(canvas,"hm-dot.png"_spr,sliderLeft+std::clamp(t,0.f,1.f)*sliderSpan,117,13,13,purple,255,4);
                actions.push_back({CCRect(sliderLeft-6,105,sliderSpan+12,24),1184});
                label(hx::decimal(editing.lo),sliderLeft,97,7,muted);
                label(hx::decimal(editing.hi),sliderLeft+sliderSpan-10,97,7,muted);
            }else if(multi){
                plainIcon("hm-left.png"_spr,x+21,97,10,1185,18);
                plainIcon("hm-right.png"_spr,x+69,97,10,1186,18);
                completionCounter=CCNodeRGBA::create();
                completionCounter->setCascadeOpacityEnabled(true);completionCounter->setPosition({x+45,97});
                canvas->addChild(completionCounter,3);
                completionWidth=(w-98)/3;
                for(int i=0;i<3;++i)completionCells[i]=control(x+84+(completionWidth+2)*i,89,completionWidth,16,1187+i);
                refreshCompletions(false);
            }
            updateFieldPreview();
        }
        command("hm-check.png"_spr,"Apply",x+12,30,78,21,1180,true);
        command("hm-close.png"_spr,"Cancel",x+96,30,76,21,1181);
    }
    void updateFieldPreview(){
        if(!sliderPreview)return;
        if(completionCounter)refreshCompletions(true);
        sliderPreview->removeAllChildrenWithCleanup(true);
        auto vars=lab.vars;lab.events.resolve(lab.journal.project,vars);
        std::string result=fieldDraft,error;
        if(editing.key=="text"||editing.key=="newFormat"){
            hx::Bag style;if(editing.key=="text"&&selectedItem())style=*selectedItem();
            auto value=hx::format(fieldDraft,vars,style);
            auto preview=CCNodeRGBA::create();preview->setPosition({36,55});sliderPreview->addChild(preview);
            richText(preview,value,width-64,29,{});
            return;
        }else if(editing.key.starts_with("argument")){
            auto fmt=hx::format(fieldDraft,vars);result=fmt.plain;error=fmt.error;
        }else if((editing.key=="value"||editing.key=="condition")&&!fieldDraft.empty()){
            hx::Expression e(vars,fieldDraft);result=e.evaluate();error=e.error;
        }else if(editing.options=="number"&&editing.checked(fieldDraft).empty())error="Enter a number";
        text(sliderPreview,error.empty()?hx::prefixBytes(result,100):error,38,69,8,error.empty()?purple:ccColor3B{255,130,145},true,width-68);
    }
    bool fieldAction(int id){
        if(fieldIndex<0){
            if(id>=1200&&id<1290){fieldSelect(id-1200);return true;}
            return false;
        }
        if(!choices.empty()&&id>=1220&&id<1232){
            size_t i=size_t(suggestionPage*12+id-1220);auto bag=inspectBag();
            if(!bag||i>=choices.size())return false;
            auto value=choices[i].first;
            if(editing.options=="@event"&&(value=="+event"||value=="editEvent")){
                int origin=selected;
                int dest=value=="+event"?lab.journal.project.attachEvent(origin):int(bag->n("event"));
                if(!dest){toast("Cannot create event",Notice::Warning);return false;}
                if(value=="+event"&&!changed())return false;
                selectProject(dest);eventOrigin=origin;
                drawer=fold=mobileStudio();revealPage=true;return true;
            }
            if(page==1&&tool==hx::TouchDots&&editing.key=="shape"&&value=="Custom image"&&!TouchStorage::slot()){
                touchTab=2;propertyPage=0;fieldIndex=-1;
                toast("Import a PNG, JPEG or WebP first",Notice::Info);return true;
            }
            applyField(*bag,editing,value);
            if(page==1&&tool==hx::TouchDots&&editing.key=="shape"&&value=="Custom shape"){
                touchTab=2;propertyPage=0;
            }
            if(editing.key=="variable"&&kind==hx::Label&&page==3&&value!="0"){
                auto token="{"+choices[i].second+"}";auto source=bag->get("text");
                if(source.find(token)==source.npos)bag->put("text",source+" "+token);
            }
            if(editing.key=="parent"&&value!="0"){
                auto parent=lab.journal.project.find(int(hx::number(value)));
                if(parent){
                    bag->set("hud",parent->link("hud"));bag->set("x",0);bag->set("y",0);
                    bag->set("z",std::min(50.,parent->n("z")+1));
                    bag->data.erase("anchor");
                }
            }
            fieldIndex=-1;changed();return true;
        }
        if(id==1180&&editing.key=="newFormat"){
            auto& doc=lab.journal.project;
            auto vars=lab.vars;lab.events.resolve(doc,vars);
            auto preview=hx::format(fieldDraft,vars);
            if(hx::clean(fieldDraft).empty()){toast("Enter some label text",Notice::Warning);return false;}
            if(!preview.error.empty()){toast(preview.error,Notice::Error);return false;}
            auto prior=selectedItem();int hud=prior?(prior->kind==hx::Hud?prior->id:prior->link("hud")):0;
            if(hx::clean(newLabelName).size()>48){toast("Label names can use up to 48 UTF-8 bytes",Notice::Warning);return false;}
            int label=doc.addLabel(newLabelName,fieldDraft,hud);
            if(!label){toast("Cannot add label",Notice::Warning);return false;}
            if(!changed())return false;
            selectProject(label);templateChoice=-1;drawer=fold=mobileStudio();
            toast("Label created");return true;
        }
        if(id==1180){
            auto value=editing.checked(choosingColour()?hx::clean(fieldDraft):fieldDraft);auto bag=inspectBag();
            if(!bag)return true;
            if(value.empty()&&(editing.options=="number"||editing.options=="color"||editing.key=="name")){
                toast("Check the value",Notice::Error);return false;
            }
            if(tool==hx::Speed&&page==1&&((editing.key=="to"&&hx::number(value)<=bag->n("from"))||
                (editing.key=="from"&&hx::number(value)>=bag->n("to",100)))){toast("End must follow start",Notice::Warning);return false;}
            if((tool==hx::Section||tool==hx::RepeatInput)&&page==1&&((editing.key=="end"&&hx::number(value)<=bag->n("start"))||
                (editing.key=="start"&&hx::number(value)>=bag->n("end",100)))){toast("End must follow start",Notice::Warning);return false;}
            if(editing.options=="anchor"&&page==3&&selectedItem()){
                if(value!=editing.read(*bag)||!bag->data.contains("anchor"))hx::anchorItem(*selectedItem(),int(hx::number(value)));
            }else applyField(*bag,editing,value);
            if(page==6&&editing.key=="accent")lab.menu.set("accentOn",1);
            if(!changed())return false;
            fieldIndex=-1;return true;
        }
        if(id==1181){fieldIndex=-1;return true;}
        if(id==1182||id==1183){
            auto range=editing.hi-editing.lo;
            auto step=(page==1&&tool==hx::Speed&&editing.key=="factor")?lab.opt(tool).n("step",.05):editing.step;
            adjustSlider(sliderLeft+float((hx::number(fieldDraft)+(id==1183?step:-step)-editing.lo)/range)*sliderSpan);
        }
        if(id==1185||id==1186){
            if(completionCounter){suggestionPage+=id==1185?-1:1;refreshCompletions(false);return false;}
            suggestionPage=std::clamp(suggestionPage+(id==1185?-1:1),0,std::max(0,(int(choices.size())-1)/12));
            return true;
        }
        if(id>=1187&&id<=1189&&nameInput){
            auto index=size_t(suggestionPage*3+id-1187);
            if(!completionCounter||index>=completion.list.size())return false;
            int caret=completion.insert(fieldDraft,completion.list[index]);
            if(caret<0){toast("Label text is too long",Notice::Warning);return false;}
            nameInput->setString(fieldDraft);nameInput->setCursorPos(caret);updateFieldPreview();
        }
        if(id>=1210&&id<=1218&&editing.options=="anchor"){fieldDraft=std::to_string(id-1210);return true;}
        if(id>=1290&&id<=1298&&choosingColour()){
            auto bag=inspectBag();
            auto col=id==1298&&bag?hx::rgb(editing.read(*bag),0xffffff):hx::swatches[std::min(7,id-1290)];
            picker.hsv.load(col);paintChoice(true);
        }
        return false;
    }
