    int settingsTab=0;
    void resetSettingsTab(){
        if(settingsTab<0||settingsTab>=4)return;
        hx::setDefaults(lab.menu,hx::menuFields(settingsTab));
        if(settingsTab==0){
            mod()->setSavedValue("no-glow",false);
            mod()->setSavedValue("accent-index",0);
        }else if(settingsTab==1)mod()->setSavedValue("motion",false);
        else if(settingsTab==2)for(auto key:{"orb-small","orb-lock","orb-snap"})mod()->setSavedValue(key,false);
        lab.preferences(true);
        toast("Tab defaults restored");
    }
    void settings(float){
        const float x=22,w=width-34,side=std::min(138.f,w*.29f),cx=x+side/2,rx=x+side+6,rw=w-side-6;
        static const char* names[]={"Theme","Motion","H button","Controls","Profile"};
        static const char* icons[]={"hm-palette.png"_spr,"hm-gauge.png"_spr,"hm-move.png"_spr,"hm-settings.png"_spr,"hm-image.png"_spr};
        static const char* tips[]={"Choose a background and accent colour.","Tune opening and page transitions.",
            "Drag H once to position it across all pages.","Set your keys, notifications and display.",
            "Your name comes from Geometry Dash."};
        pageHeading("hm-settings.png"_spr,"Customise",tips[settingsTab]);
        if(settingsTab<4)command("hm-reset.png"_spr,"Reset tab",x+w-78,187,78,20,1765);
        else command("hm-play.png"_spr,"Replay guide",x+w-88,187,88,20,1768);
        float bw=(w-12)/5;
        for(int i=0;i<5;++i)command(icons[i],names[i],x+i*(bw+3),155,bw,23,1760+i,settingsTab==i,7.5f);
        surface(x,44,side,104);surface(rx,44,rw,104);
        fields=hx::menuFields(settingsTab);
        bool gradient=lab.menu.get("theme")=="Gradient";
        int count=settingsTab==0&&!gradient?4:6;
        for(int i=0;i<count;++i)fieldCell(rx+6+(rw-8)*.5f*(i%2),115-i/2*30,(rw-16)*.5f,25,i,true);
        auto centre=[&](std::string const& value,float y,float size,ccColor3B color){
            text(canvas,localised(value),cx,y,size,color,false,side-12,true);
        };
        if(settingsTab==0){
            brand(canvas,cx,119,1.16f);
            centre("Hyper Menu",94,10,white);
            roundedAsset(canvas,buttonTexture(true),cx,68,side-20,21,6,tint(accent()));
            centre(lab.menu.get("theme","Transparent"),68,7.8f,white);
            if(!gradient){
                label("Accent",rx+11,67,8,white,rw-134);
                static const ccColor3B colors[]={{140,24,226},{64,153,224},{56,171,138},{212,87,145}};
                for(int i=0;i<4;++i){
                    float at=rx+rw-106+i*27;
                    dot(at,67,17,colors[i]);
                    if(!lab.menu.yes("accentOn")&&mod()->getSavedValue<int>("accent-index",0)==i){
                        asset(canvas,"hm-ring.png"_spr,at,67,23,23,white,255,4);
                        glyph("hm-check.png"_spr,at,67,10);
                    }
                    actions.push_back({CCRect(at-12,55,24,24),840+i});
                }
            }
            command("hm-image.png"_spr,"Choose image",x,16,side,22,1706);
            preference("Fullscreen glow",rx,27,rw,613,!flag("no-glow"));
        }else if(settingsTab==1){
            glyph(icons[1],cx,120,20,tint(accent()));
            bool motion=!quietMotion()&&lab.menu.yes("animate",true);
            centre(motion?lab.menu.get("slide","Left"):"Motion off",95,9,white);
            centre(hx::decimal(lab.menu.n("duration",230))+" ms",80,7.6f,muted);
            command("hm-play.png"_spr,"Replay",x+6,51,side-12,20,1761,true);
            preference("Reduced Motion",x,27,w*.5f,303,flag("motion"));
            fieldCell(x+w*.5f+3,16,w*.5f-3,22,6,true);
        }else if(settingsTab==2){
            float r=(flag("orb-small")?14.f:21.f)*float(lab.menu.n("orbScale",1,.65,1.6));
            auto preview=CCNodeRGBA::create();preview->setCascadeOpacityEnabled(true);
            preview->setPosition({cx,105});canvas->addChild(preview,2);
            asset(preview,"hm-dot.png"_spr,0,0,2*r,2*r,{16,10,26},248);
            brand(preview,0,0,r*.061f);preview->setOpacity(GLubyte(255*lab.menu.n("orbAlpha",1,.2,1)));
            centre(lab.menu.get("orbShow","Everywhere"),58,7.4f,white);
            preference("Compact size",rx,66,rw/2,611,flag("orb-small"));
            preference("Lock position",rx+rw/2,66,rw/2,610,flag("orb-lock"));
            command("hm-reset.png"_spr,"Reset position",x,16,side,22,615);
            preference("Snap to edge",rx,27,rw,614,flag("orb-snap"));
        }else if(settingsTab==3){
            glyph("hm-success.png"_spr,cx,121,19,{98,240,178});
            centre(hx::decimal(noticeDuration,2)+" s",96,10,white);
            command("hm-play.png"_spr,"Test notice",x+6,57,side-12,22,1766,true);
            command("hm-settings.png"_spr,"Shortcuts",x,16,side,22,1767);
            label("Drag the title bar to move a compact window.",rx+5,27,7.4f,muted,rw-8);
        }else{
            roundedAsset(canvas,"hm-avatar-frame.png"_spr,cx,106,50,50,11,white,1);
            auto path=mod()->getSavedValue<std::string>("avatar-path","");
            auto avatar=path.empty()?nullptr:CCSprite::create(path.c_str());
            if(avatar){
                auto size=avatar->getContentSize();
                avatar->setScale(43.f/std::max({1.f,size.width,size.height}));
                avatar->setPosition({cx,106});canvas->addChild(avatar,2);
            }else brand(canvas,cx,106,1.6f);
            text(canvas,gdUsername(),cx,65,9.5f,white,false,side-12,true);
            heading(gdSignedIn()?"GD Account":"Local GD profile",rx+11,130,10,white,rw-22);
            label("PNG up to 1024 px and 2 MB",rx+11,113,7.8f,muted,rw-22);
            command("hm-image.png"_spr,"Change image",rx+10,82,rw-20,22,620,true);
            command("hm-reset.png"_spr,"Reset profile image",rx+10,54,rw-20,22,621);
            label(profileNotice.empty()?"Profile images stay on this device.":profileNotice,x+4,27,7.6f,muted,w-8);
        }
    }
