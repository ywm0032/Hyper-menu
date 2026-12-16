    CCNodeRGBA* wheel=nullptr;
    std::vector<int> wheelItems;
    int selectedSlot=-1;
    float orbit=0;
    double pressTime=0;
    CCPoint wheelCentre{};
    void dismissWheel(){
        if(wheel)wheel->removeFromParent();
        wheel=nullptr;selectedSlot=-1;wheelItems.clear();pressTime=0;
    }
    void drawWheel(){
        if(!wheel)return;
        wheel->removeAllChildrenWithCleanup(true);
        float disc=orbit*2+45;
        asset(wheel,"hm-dot.png"_spr,0,0,disc,disc,{6,4,10},222,0);
        auto n=int(wheelItems.size());
        for(int i=0;i<n;++i){
            auto t=wheelItems[i];double angle=6.283185307179586*i/n;
            float x=orbit*float(std::sin(angle)),y=orbit*float(std::cos(angle));
            bool selected=i==selectedSlot;
            auto c=selected?colour(lab.opt(hx::Wheel).color("color")):lab.cfg.enabled[t]?tint(accent()):ccColor3B{42,35,50};
            float w=n>6?51:61;
            roundedAsset(wheel,"hm-accent.png"_spr,x,y,w,23,8,c);
            auto title=hx::specs[t].title;
            auto cut=title.find(' ',title.size()/3);
            if(title.size()>12&&cut!=title.npos){
                text(wheel,title.substr(0,cut),x,y+4,7.3f,white,false,w-5,true);
                text(wheel,title.substr(cut+1),x,y-4,7.3f,white,false,w-5,true);
            }else text(wheel,title,x,y,7.5f,white,false,w-5,true);
        }
        text(wheel,selectedSlot<0?"Drag to select":lab.cfg.enabled[wheelItems[selectedSlot]]?"Turn off":"Turn on",0,4,8,white,false,68,true);
        text(wheel,"Centre to cancel",0,-7,6.6f,muted,false,66);
    }
    void tryWheel(){
        if(!active||pressTime<=0||wheel||moved||!lab.cfg.enabled[hx::Wheel]||!flag("welcome-risk-acknowledged"))return;
        auto& prefs=lab.opt(hx::Wheel);
        if((nowSeconds()-pressTime)*1000<prefs.n("delay",400))return;
        pressTime=0;
        for(int i=0;i<hx::Tools&&int(wheelItems.size())<int(prefs.n("slots",6));++i){
#ifndef GEODE_IS_WINDOWS
            if(i==hx::Vsync)continue;
#endif
            if(flag(toolKey(i)+"star"))wheelItems.push_back(i);
        }
        if(wheelItems.empty()){toast("Star tools in Cheats to fill your wheel",Notice::Info);return;}
        auto s=CCDirector::sharedDirector()->getWinSize();
        orbit=std::min(float(prefs.n("radius",74)),std::min(s.width,s.height)*.5f-33);
        if(orbit<40){dismissWheel();return;}
        wheelCentre=CCPoint(std::clamp(center.x,orbit+32,s.width-orbit-32),std::clamp(center.y,orbit+25,s.height-orbit-25));
        wheel=CCNodeRGBA::create();wheel->setCascadeOpacityEnabled(true);
        wheel->setPosition(convertToNodeSpace(wheelCentre));addChild(wheel,15);drawWheel();
        if(!quietMotion()){
            wheel->setScale(.88f);wheel->setOpacity(0);
            wheel->runAction(CCEaseSineOut::create(CCScaleTo::create(.16f,1)));
            wheel->runAction(CCFadeTo::create(.13f,255));
        }
    }
    void pointWheel(CCPoint p){
        int slot=hx::wheelSlot(p.x-wheelCentre.x,p.y-wheelCentre.y,orbit,int(wheelItems.size()));
        if(slot!=selectedSlot){selectedSlot=slot;drawWheel();}
    }
    void activateWheel(){
        auto tool=selectedSlot>=0?wheelItems[selectedSlot]:-1;
        dismissWheel();
        if(tool<0)return;
        auto note=flipTool(tool);
        if(note.empty())note=hx::specs[tool].title+(lab.cfg.enabled[tool]?lab.on(tool)?" enabled":"   /   "+lab.cfg.reason(tool):" disabled");
        toast(note,Notice::Info);
    }
