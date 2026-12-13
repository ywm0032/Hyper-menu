    hypermenu::SafetyPrompt safetyPrompt;
    void setSafety(hypermenu::SafetyChoice choice,bool enabledNow){
        if(choice==hypermenu::SafetyChoice::None)return;
        bool manual=choice==hypermenu::SafetyChoice::Manual;
        auto key=manual?"safe-mode":"auto-safe";
        mod()->setSavedValue(key,enabledNow);
        lab.resolve(lab.owner);updateProtection(lab.owner);
        toast(std::string(manual?"Safe Mode":"Auto Safe Mode")+(enabledNow?" on":" off"),
              enabledNow?Notice::Success:Notice::Warning);
    }
    void askSafety(int id){
        auto state=safetySettings();
        auto choice=id==630?hypermenu::SafetyChoice::Manual:hypermenu::SafetyChoice::Automatic;
        if(!safetyPrompt.ask(choice,id==630?state.manual:state.automatic))setSafety(choice,true);
        render();
    }
    void safetyDialog(){
        // Drop hit targets behind the modal. Back and a tap outside both cancel.
        actions.clear();pressTargets.clear();heldControl=nullptr;
        asset(canvas,"hm-dim.png"_spr,fullWidth/2,height/2,fullWidth,height,white,214,90);
        auto root=canvas;
        canvas=CCNodeRGBA::create();canvas->setCascadeOpacityEnabled(true);
        canvas->setPosition({fullWidth/2,height/2});root->addChild(canvas,91);
        const bool manual=safetyPrompt.pending==hypermenu::SafetyChoice::Manual;
        constexpr float w=308,h=134;
        roundedAsset(canvas,"hm-accent.png"_spr,0,0,w,h,12,{18,15,25},0);
        roundedAsset(canvas,"hm-accent.png"_spr,0,44,25,25,8,{62,43,22},1);
        glyph("hm-warning.png"_spr,0,44,15,{255,202,105});
        text(canvas,manual?"Turn off Safe Mode?":"Turn off Auto Safe Mode?",0,19,12.5f,white,false,w-26,true);
        text(canvas,"Submitting assisted scores could get your account banned.",0,0,8.4f,{255,208,138},false,w-24,true);
        text(canvas,"Assisted runs stay local. Changes apply to clean attempts.",0,-14,7.9f,muted,false,w-24);
        auto option=[&](float x,char const* title,int id,bool selected){
            auto item=control(x,-54,136,25,id);
            roundedAsset(item,buttonTexture(selected),0,0,136,25,6,selected?tint(accent()):white);
            caption(item,nullptr,title,136,25,9);
            auto box=CCRect(fullWidth/2+x,height/2-54,136,25);
            actions.back().bounds=box;pressTargets.back().bounds=box;
        };
        option(-140,"Turn off",635,false);
        option(4,"Keep on",636,true);
        if(!reduced&&lab.menu.yes("animate",true)){
            canvas->setScale(.94f);
            canvas->runAction(CCEaseSineOut::create(CCScaleTo::create(.2f,1)));
        }
        canvas=root;
    }
