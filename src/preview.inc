    // Both preview pages own their drawing nodes and never mount a game layer.
    hx::Bag look,exercise;
    bool presetsRead=false;
    std::array<int,9> formIds{};
    int formIndex=0,formCount=1;
    double effectAge=5,lookTime=0;
    int trailStyle=0,deathStyle=0,tailColour=0,burstColour=0;
    SimplePlayer* sampleIcon=nullptr;
    CCDrawNode* lookInk=nullptr;
    RailViewport* laneRoot=nullptr;
    CCDrawNode* laneInk=nullptr;
    CCLabelBMFont* laneInfo=nullptr;
    hx::PracticeLane lane;
    CCTouch* laneFinger=nullptr;
    void previewOptions(bool write){
        if(!write&&presetsRead)return;
        presetsRead=true;
        auto sync=[&](hx::Bag& bag,hx::Fields const& options,std::string prefix){
            for(auto const& f:options){
                auto k=prefix+f.key;
                if(write)mod()->setSavedValue(k,f.read(bag));
                else bag.put(f.key,f.restored(mod()->getSavedValue<std::string>(k,f.initial)));
            }
        };
        sync(look,hx::lookSettings,"try-");sync(exercise,hx::practiceSettings,"lane-");
        for(size_t i=0;i<formIds.size();++i){
            auto k="try-icon-"+std::to_string(i);
            if(write)mod()->setSavedValue(k,formIds[i]);
            else formIds[i]=std::max(1,mod()->getSavedValue<int>(k,1));
        }
        int choice=hx::selectionIndex(hx::practiceSettings[0],exercise);
        if(choice!=lane.mode)lane.reset(choice);
    }
    void clearPreviews(){
        sampleIcon=nullptr;lookInk=laneInk=nullptr;laneInfo=nullptr;laneRoot=nullptr;
        laneFinger=nullptr;lane.dragging=false;
    }
    void drawLook(float dt){
        if(!lookInk||!sampleIcon)return;
        using namespace touchart;
        lookTime+=dt;effectAge+=dt;
        float t=reduced?0.f:float(std::fmod(lookTime,6.283185));
        float y=44+std::sin(t*2)*3;
        sampleIcon->setPosition({111,y});
        lookInk->clear();
        for(int i=0;i<26&&trailStyle;++i){
            float a=1-i/26.f;
            auto at=[&](float j){
                return CCPoint{100-j*3.3f,y+(trailStyle==3?8:2)*std::sin(t*4-j*.39f)*(1-a*.65f)};
            };
            auto c=ink(trailStyle==4?inputfx::rainbow(float(i)/26+t*.18f):tailColour,a*.9f);
            if(trailStyle==2){if(!(i%2))shape(lookInk,inputfx::Shape::Circle,at(float(i)),2*a+.2f,0,c,{});}
            else lineTo(lookInk,at(float(i)),at(float(i+1)),1+5*a,c);
        }
        bool playing=deathStyle&&effectAge<.75;
        sampleIcon->setVisible(!playing||reduced);
        if(!playing)return;
        float f=reduced?.5f:float(effectAge/.75);
        CCPoint centre{111,y};
        float distance=8+34*(1-(1-f)*(1-f));
        if(deathStyle==2){
            arc(lookInk,centre,distance,2,1,ink(burstColour,1-f));
            arc(lookInk,centre,distance*.6f,1,1,ink(burstColour,1-f));
        }else for(int i=0;i<16;++i){
            float a=i*inputfx::pi/8;float end=distance*(i%2?.76f:1);
            auto point=polar(centre,end,a);
            if(deathStyle==1)lineTo(lookInk,polar(centre,end-7,a),point,1.8f,ink(burstColour,1-f));
            else shape(lookInk,inputfx::Shape::Diamond,point,4*(1-f),0,ink(burstColour,1-f),{});
        }
    }
    void previewStudio(){
        previewOptions(false);
        fields=hx::lookSettings;
        const float x=22,w=width-34,pw=w*.46f,rx=x+pw+6,rw=w-pw-6;
        iconButton("hm-back.png"_spr,x,186,22,22,3541);
        heading("Cosmetic Preview Studio",x+29,201,11,white,w-114);
        label("Local preview only. Your equipped items stay unchanged.",x+29,189,7,muted,w-117);
        command("hm-reset.png"_spr,"Defaults",x+w-78,186,78,22,3545);
        surface(x,49,pw,130);
        formIndex=hx::selectionIndex(fields.front(),look);
        auto type=outfitTypes[formIndex];
        auto gm=GameManager::sharedState();
        formCount=gm?std::max(1,gm->countForType(type)):1;
        int& which=formIds[formIndex];which=std::clamp(which,1,formCount);
        auto view=RailViewport::create(CCRect(0,0,172,88));
        if(view){
            float k=std::min(1.1f,(pw-6)/172);
            view->setScale(k);view->setPosition({x+pw/2-86*k,127-44*k});
            canvas->addChild(view,3);
            lookInk=CCDrawNode::create();if(lookInk)view->addChild(lookInk,0);
            sampleIcon=SimplePlayer::create(1);
            if(sampleIcon){
                view->addChild(sampleIcon,2);
                sampleIcon->updatePlayerFrame(which,type);
                sampleIcon->setColor(colour(look.color("primary")));
                sampleIcon->setSecondColor(colour(look.color("secondary")));
                if(look.yes("outline"))sampleIcon->setGlowOutline(colour(look.color("secondary")));
                else sampleIcon->disableGlowOutline();
                sampleIcon->updateColors();sampleIcon->setScale(float(look.n("size",1)));
            }
        }
        if(!sampleIcon)label("Preview unavailable",x+13,122,8,muted,pw-24);
        trailStyle=hx::selectionIndex(fields[3],look);deathStyle=hx::selectionIndex(fields[5],look);
        tailColour=look.color("tail");burstColour=look.color("particles");drawLook(0);
        iconButton("hm-left.png"_spr,x+7,55,23,22,3542);
        iconButton("hm-right.png"_spr,x+pw-30,55,23,22,3543);
        text(canvas,look.get("form")+"   "+std::to_string(which)+" / "+std::to_string(formCount),x+pw/2,66,8.3f,white,false,pw-66,true);
        for(int i=0;i<9;++i){
            auto xx=rx+(i%2)*(rw+4)/2;
            fieldCell(xx,154-i/2*26,i==8?rw:(rw-4)/2,23,i,true);
        }
        if(deathStyle)command("hm-play.png"_spr,"Test death effect",x,19,pw,22,3544,true);
        else label("Choose an effect to test it.",x+4,29,7,muted,pw-8);
        label("Changes save to this preview.",rx+4,29,7.5f,purple,rw-8);
    }
    void drawLane(){
        if(!laneInk)return;
        using K=hx::PracticeLane::Kind;
        auto d=laneInk;d->clear();
        auto o=lane.obstacle();
        auto color=exercise.color("hit",0xff506d);
        float fade=float(lane.since*1000/exercise.n("duration",250,50,1000));
        if(!reduced&&exercise.yes("flash")&&fade<1)
            rect(d,0,0,300,94,0,ink(color,exercise.n("opacity")*(1-fade)));
        auto fill=ink(lane.inside?color:0x8730da,.74),edge=ink(lane.inside?color:0xd6b1ff);
        auto x=o.x,y=o.y,w=o.w,h=o.h;
        rect(d,0,10,300,2,0,ink(0xb991ff,.55));
        for(int i=0;i<15;++i)rect(d,i*20,5,1,4,0,ink(0x9a89ac,.4));
        if(o.kind==K::Saw){
            CCPoint c{x+w/2,y+h/2};
            touchart::shape(d,inputfx::Shape::Circle,c,w/2,.65f,fill,edge);
            for(int i=0;i<9;++i){
                float a=i*.698132f+(reduced?0.f:float(std::fmod(lane.time*5,6.283185)));
                touchart::lineTo(d,touchart::polar(c,3,a),touchart::polar(c,10.8f,a+.42f),1.6f,edge);
            }
        }else if(o.kind==K::Spike||o.kind==K::Slope){
            CCPoint pts[]={{x,y},{x+w,y},{x+(o.kind==K::Slope?w:w/2),y+h}};
            d->drawPolygon(pts,3,fill,.38f,edge);
        }else{
            rect(d,x,y,w,h,0,fill,edge);
            if(o.kind==K::Moving)rect(d,x+w*.5f-.5f,y+2,1,h-4,0,edge);
        }
        rect(d,lane.px-6,lane.py-6,12,12,0,ink(lane.inside?color:0x82ddff),ink(0xffffff));
        rect(d,lane.px-2,lane.py-2,4,4,0,ink(0x141120));
        if(lane.inside)touchart::arc(d,{lane.px,lane.py},10,1,1,ink(color));
        if(laneInfo){
            static const char* names[]={"Spike","Saw","Block","Slope","Moving block"};
            char buff[144];
            std::snprintf(buff,sizeof(buff),"%s   /   %s      %d prevented      %.2f%% clear",names[int(o.kind)],lane.inside?"CONTACT":"Clear",lane.hits,lane.accuracy());
            if(std::strcmp(buff,laneInfo->getString()))laneInfo->setString(buff);
            laneInfo->setColor(lane.inside?colour(color):white);
        }
    }
    void sandboxPage(){
        previewOptions(false);fields=hx::practiceSettings;
        float x=22,w=width-34,lw=w*.66f,rx=x+lw+5,rw=w-lw-5;
        iconButton("hm-back.png"_spr,x,186,22,22,3551);
        heading("Practice Collision Sandbox",x+29,201,11,white,w-115);
        label("Drag the square or use Jump. Results stay in this preview.",x+29,189,7.2f,muted,w-120);
        command("hm-reset.png"_spr,"Reset",x+w-72,186,72,22,3552);
        surface(x,50,lw,129);
        for(int i=0;i<6;++i)fieldCell(rx,159-i*22,rw,20,i,true);
        float scale=std::min((lw-8)/300,1.f);
        laneRoot=RailViewport::create(CCRect(0,0,300,94));
        if(laneRoot){
            laneRoot->setPosition({x+lw/2-150*scale,104-47*scale});
            laneRoot->setScale(scale);canvas->addChild(laneRoot,4);
            laneInk=CCDrawNode::create();if(laneInk)laneRoot->addChild(laneInk);
        }
        laneInfo=CCLabelBMFont::create("Moving block   /   CONTACT      1000 prevented      100.00% clear","hm-ui-bold.fnt"_spr);
        if(laneInfo){
            auto bounds=laneInfo->getContentSize();
            laneInfo->setScale(std::min(hypermenu::fontScale(8.6f,bounds.height),(lw-9)/std::max(1.f,bounds.width)));
            laneInfo->setPosition({x+lw/2,165});canvas->addChild(laneInfo,4);
        }
        float cw=(lw-8)/3;
        button(lane.running?"Pause":"Play",x,18,cw,24,3553,lane.running);
        button("Step",x+cw+4,18,cw,24,3554);
        button("Jump",x+2*(cw+4),18,cw,24,3555,true);
        label("Local simulation",rx+3,30,7.7f,purple,rw-5);
        drawLane();
    }
    void previewAction(int id){
        if(id==3540){group=11;effectAge=5;}
        if(id==3541)group=10;
        if(id==3542||id==3543){
            auto& i=formIds[formIndex];i=1+(i-1+formCount+(id==3542?-1:1))%formCount;
            previewOptions(true);
        }
        if(id==3544){effectAge=0;drawLook(0);return;}
        if(id==3545){hx::setDefaults(look,hx::lookSettings);formIds.fill(1);previewOptions(true);}
        if(id==3550){group=12;lane.running=false;}
        if(id==3551){group=1;lane.running=false;}
        if(id==3552)lane.reset(lane.mode);
        if(id==3553)lane.running=!lane.running;
        if(id==3554){lane.running=false;for(int i=0;i<4;++i)lane.tick();}
        if(id==3555)lane.jump();
        revealPage=id==3540||id==3541||id==3550||id==3551;
        render();
    }
    bool moveProbe(CCTouch* finger,bool begin){
        if(!laneRoot||(!begin&&laneFinger!=finger))return false;
        auto at=laneRoot->convertToNodeSpace(finger->getLocation());
        if(begin&&!CCRect(0,0,300,94).containsPoint(at))return false;
        laneFinger=finger;lane.place(at.x,at.y);drawLane();return true;
    }
    void tickPreviews(float dt){
        if(lookInk&&std::isfinite(dt)&&dt>0&&(!reduced||effectAge<.8))drawLook(dt);
        if(laneInk&&(lane.running||lane.since<1)){
            lane.advance(dt,exercise.n("speed",1));
            drawLane();
        }
    }
