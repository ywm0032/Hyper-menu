    // Shared chrome for the pages reached from the floating navigation.
    void glyph(char const* file,float x,float y,float size,ccColor3B color=white){
        asset(canvas,file,x,y,size,size,color,255,3);
    }
    void plainIcon(char const* file,float x,float y,float size,int id,float target,ccColor3B color=white){
        auto item=control(x-target/2,y-target/2,target,target,id);
        asset(item,file,0,0,size,size,color,255,3);
    }
    void plate(float x,float y,float w,float h,bool active=false,float radius=5){
        roundedAsset(canvas,buttonTexture(active),x+w/2,y+h/2,w,h,radius,
                     active?tint(accent()):ccColor3B{255,255,255},1);
    }
    void command(char const* iconFile,std::string const& title,float x,float y,float w,float h,
                 int id,bool selected=false,float size=7.6f){
        auto node=control(x,y,w,h,id);
        roundedAsset(node,buttonTexture(selected),0,0,w,h,std::min(h*.32f,6.f),selected?tint(accent()):white);
        caption(node,iconFile,title,w,h,size);
    }
    void separator(float x,float y,float w){
        draw->drawSegment({x,y},{x+w,y},.16f,rgba(.43f,.40f,.51f,.34f));
    }
    void pageHeading(char const* file,std::string const& title,std::string const& subtitle){
        roundedAsset(canvas,"hm-accent.png"_spr,34,197,23,23,7,tint(accent()));
        if(page!=1)glyph(file,34,197,14);
        heading(title,52,202,12,white,width-145);
        label(subtitle,52,190,7.2f,muted,width-145);
    }
    void preference(std::string const& title,float x,float y,float w,int id,bool value){
        label(title,x+9,y,8.2f,white,w-49);
        actions.push_back({CCRect(x+2,y-10,w-4,20),id});
        switcher(x+w-32,y-6,id,value);
    }
    void tools(float){
        const float left=22.5f,w=width-left-12,card=(w-6)/2;
        const auto state=safetySettings();
        const bool latched=markedAttempt(PlayLayer::get());
        const auto protectedNow=state.requested()||latched;
        pageHeading("hm-bolt.png"_spr,"Cheats","Tap a utility for details or use its switch.");
        command("hm-star.png"_spr,favourites?"Show all":"Favourites",left+w-77,188,77,18,180,favourites);
        static const std::array<char const*,4> icons={"hm-type.png"_spr,"hm-layers.png"_spr,"hm-gauge.png"_spr,"hm-settings.png"_spr};
        static constexpr std::array<char const*,4> desc={"Show local retries","Use smaller HUD labels","Show frame statistics","Skip menu animations"};
        int shown=0;
        for(int i=0;i<4;++i){
            if(favourites&&!favourite(i))continue;
            const float x=left+(shown%2)*(card+6),y=133.f-(shown/2)*50.f;
            ++shown;
            const bool enabled=flag(featureKey(i)),linked=(state.triggers&(1u<<i))!=0;
            surface(x,y,card,44);
            actions.push_back({CCRect(x,y,card,44),200+i});
            roundedAsset(canvas,"hm-accent.png"_spr,x+17,y+29,19,19,6,tint(accent()));
            glyph(icons[i],x+17,y+29,12);
            heading(std::string(hypermenu::nativeFeatures[i].name),x+32,y+33,9.4f,white,card-60);
            label(desc[i],x+32,y+22,6.9f,muted,card-60);
            star(canvas,x+card-12,y+32,4.3f,favourite(i));
            actions.push_back({CCRect(x+card-23,y+21,22,22),400+i});
            const ccColor3B col=linked?purple:muted;
            glyph("hm-shield.png"_spr,x+12,y+9,9,col);
            label(linked?"Auto trigger on":"Auto trigger off",x+20,y+9,6.5f,col,card-64);
            actions.push_back({CCRect(x+3,y+1,card-44,16),640+i});
            switcher(x+card-32,y+4,300+i,enabled);
        }
        if(!shown){
            surface(left,83,w,94);
            glyph("hm-star.png"_spr,left+w/2,145,16,purple);
            text(canvas,"Star a utility to keep it here",left+w/2,122,10,white,false,w-26,true);
            text(canvas,"Choose Show all to return to the full list.",left+w/2,108,7.5f,muted,false,w-26);
        }
        surface(left,19,w,57);
        const float half=w/2;
        glyph("hm-shield.png"_spr,left+14,62,12,purple);
        heading("Safe Mode",left+25,62,9,white,half-64);
        switcher(left+half-35,56,630,state.manual);
        glyph("hm-auto.png"_spr,left+half+12,62,12,purple);
        heading("Auto Safe Mode",left+half+23,62,9,white,half-64);
        switcher(left+w-32,56,631,state.automatic);
        label("Block new level percentages.",left+9,47,6.8f,muted,half-16);
        label("Use the triggers selected above.",left+half+6,47,6.8f,muted,half-14);
        separator(left+9,39,w-18);
        dot(left+12,29,3.5f,protectedNow?ccColor3B{105,227,153}:muted);
        std::string status="Normal progress";
        if(state.manual)status="Manual protection on";
        else if(state.requested())status="Auto protection on";
        else if(latched)status="Protected until restart";
        else if(state.automatic)status=state.triggers?"Auto ready":"Choose a trigger";
        label(status,left+19,29,7.1f,protectedNow?ccColor3B{155,239,190}:white,half-20);
        label("Protection lasts until the next attempt.",left+half+6,29,6.7f,muted,half-15);
    }
    void catalogue(float){
        const float x=22.5f,w=width-x-12,c=x+w/2;
        pageHeading("hm-bag.png"_spr,"Catalogue","Community cheats and extensions");
        surface(x,21,w,154);
        roundedAsset(canvas,"hm-accent.png"_spr,c,145,28,28,8,tint(accent()));
        glyph("hm-layers.png"_spr,c,145,17);
        text(canvas,"Coming in v1.50",c,113,14,white,false,w-22,true);
        text(canvas,"The community catalogue is scheduled for v1.50.",c,93,8,muted,false,w-25);
        text(canvas,"Create and preview a local HUD in Hyper Studio today.",c,80,8,muted,false,w-25);
        command("hm-code.png"_spr,"Open Hyper Studio",c-56,40,112,22,104,true,8.5f);
    }
    void formatting(float){
        const float x=22.5f,w=width-x-12,c=(w-7)/2,rx=x+c+7;
        pageHeading("hm-type.png"_spr,"Formatting","Choose what the built-in attempt counter displays.");
        const auto pattern=mod()->getSavedValue<std::string>("native-label-format","Retries: {resets}");
        surface(x,21,c,154);surface(rx,21,c,154);
        heading("Label format",x+10,157,10);
        label("Counter presets",x+10,142,7,muted);
        for(int i=0;i<2;++i){
            const std::string option=i?"Session resets: {resets}":"Retries: {resets}";
            command("hm-type.png"_spr,option,x+9,112-i*26,c-18,21,600+i,option==pattern);
        }
        separator(x+9,77,c-18);
        preference("Attempt HUD",x,62,c,300,flag("hud"));
        preference("Compact HUD",x,37,c,301,flag("compact"));
        glyph("hm-eye.png"_spr,rx+15,157,11,purple);
        heading("Live preview",rx+26,157,10);
        plate(rx+9,83,c-18,56,false,7);
        text(canvas,hypermenu::formatLabel(pattern,{0,static_cast<std::uint64_t>(retries()),0}),rx+c/2,111,
             flag("compact")?9:13,purple,false,c-33,true);
        label("Counts resets observed on this device.",rx+10,64,7,muted,c-20);
        command("hm-code.png"_spr,flag("studio-hud")?"Studio HUD active":"Customise in Studio",rx+9,32,c-18,21,104);
    }
    void changes(float){
        const float x=22.5f,w=width-x-12;
        pageHeading("hm-document.png"_spr,"Changelog","Development release");
        plate(x+w-42,188,42,18,true);
        text(canvas,"v1.00",x+w-21,197,8,white,false,34,true);
        surface(x,55,w,121);
        auto row=[&](float y,char const* file,char const* name,char const* description){
            roundedAsset(canvas,"hm-accent.png"_spr,x+20,y,20,20,6,tint(accent()));
            glyph(file,x+20,y,12);
            heading(name,x+38,y+5,9,white,w-51);
            label(description,x+38,y-7,7.3f,muted,w-51);
        };
        row(156,"hm-code.png"_spr,"Formatting and Studio","Design HUDs with labels, images, variables, events and animations.");
        separator(x+10,136,w-20);
        row(116,"hm-shield.png"_spr,"Cheats","Noclip mode status, speed presets, touch feedback and Safe Mode reasons.");
        separator(x+10,96,w-20);
        row(76,"hm-move.png"_spr,"Interface","Hold to expand controls. Switch pages without a flash. Choose a theme in Settings.");
        command("hm-bag.png"_spr,"Community Cheat and Extension Catalogue   /   v1.50",x,21,w,26,102);
    }
    void settings(float){
        const float x=22.5f,w=width-x-12,c=(w-7)/2,rx=x+c+7;
        pageHeading("hm-settings.png"_spr,"Settings","Personalise Hyper Menu on this device.");
        command("hm-palette.png"_spr,"Customise",x+w-84,187,84,20,1700,true);
        surface(x,61,c,114);surface(rx,61,c,114);
        glyph("hm-palette.png"_spr,x+15,160,11,purple);
        heading("Appearance",x+26,160,10);
        label("Accent",x+10,137,7.5f,muted);
        static const std::array<ccColor3B,4> colours={ccColor3B{140,24,226},{64,153,224},{56,171,138},{212,87,145}};
        for(int i=0;i<4;++i){
            const float cx=x+c-84+i*22;
            dot(cx,137,15,colours[i]);
            if(mod()->getSavedValue<int>("accent-index",0)==i)glyph("hm-check.png"_spr,cx,137,10);
            actions.push_back({CCRect(cx-10,127,20,20),840+i});
        }
        separator(x+9,123,c-18);
        preference("Screen glow",x,109,c,613,!flag("no-glow"));
        preference("Reduced Motion",x,85,c,303,flag("motion"));
        glyph("hm-move.png"_spr,rx+15,160,12,purple);
        heading("Floating orb",rx+26,160,10);
        preference("Lock position",rx,138,c,610,flag("orb-lock"));
        preference("Compact size",rx,116,c,611,flag("orb-small"));
        preference("Snap to edge",rx,94,c,614,flag("orb-snap"));
        plainIcon("hm-reset.png"_spr,rx+14,73,10,615,17,purple);
        label("Reset orb position",rx+24,73,7,purple,c-32);
        actions.push_back({CCRect(rx+22,64,c-27,18),615});
        command("hm-edit.png"_spr,"Change profile PNG",x,33,c,21,620);
        command("hm-reset.png"_spr,"Reset profile image",rx,33,c,21,621);
        label(profileNotice.empty()?"Drag the compact menu by its title bar. The launcher updates when you close the menu.":profileNotice,
              x+2,21,6.8f,profileNotice.empty()?muted:purple,w-4);
    }
    void details(float){
        if(detail<0||detail>=4)return;
        const auto& f=hypermenu::nativeFeatures[detail];
        const float x=22.5f,w=width-x-12;
        iconButton("hm-back.png"_spr,x,185,23,23,192);
        heading(std::string(f.name),x+31,202,12,white,w-40);
        label(std::string(f.description),x+31,189,7.6f,muted,w-40);
        surface(x,78,w,98);
        preference("Enable utility",x,159,w,300+detail,flag(featureKey(detail)));
        separator(x+9,144,w-18);
        preference("Save to favourites",x,128,w,400+detail,favourite(detail));
        separator(x+9,112,w-18);
        preference("Trigger Auto Safe Mode",x,95,w,640+detail,flag("protect-"+featureKey(detail)));
        surface(x,21,w,50);
        glyph("hm-shield.png"_spr,x+16,55,12,purple);
        heading("Progress protection",x+27,55,9);
        label("Enable Auto Safe Mode in Cheats to use this trigger.",x+10,39,7.1f,muted,w-21);
        label("Protected runs skip new percentages until the next attempt.",x+10,29,7.1f,muted,w-21);
    }
