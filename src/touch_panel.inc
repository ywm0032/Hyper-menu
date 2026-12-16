    TouchCanvas* touchPreview=nullptr;
    int touchTab=0;
    inputfx::TouchOutline outlineDraft;
    CCDrawNode* outlineInk=nullptr;
    int outlineSpoke=-1;
    CCPoint outlineCentre{};
    static constexpr float outlineRadius=49;
    void drawOutline(){
        if(!outlineInk)return;
        outlineInk->clear();
        for(auto dir:inputfx::TouchOutline::directions)
            touchart::lineTo(outlineInk,{0,0},{dir.x*outlineRadius,dir.y*outlineRadius},.7f,ink(0x53495e));
        touchart::shape(outlineInk,inputfx::Shape::Custom,{0,0},outlineRadius,1,ink(0xac76ed,.56),ink(0xdfc8ff),&outlineDraft);
        for(int i=0;i<inputfx::TouchOutline::count;++i){
            auto p=outlineDraft.point(i);
            touchart::shape(outlineInk,inputfx::Shape::Circle,{p.x*outlineRadius,p.y*outlineRadius},
                            i==outlineSpoke?3.6f:2.6f,0,ink(i==outlineSpoke?0x85e1ff:0xf2e6ff),{});
        }
    }
    void outlineEditor(){
        const float x=23,w=width-x-12;
        heading("Draw a touch shape",x+8,198,13,white,w-16);
        label("Drag the dots to reshape the outline. Apply uses this shape for Show Touches.",x+8,181,8,muted,w-16);
        surface(x+4,48,w-8,122);
        outlineCentre=CCPoint(x+w/2,109);
        outlineInk=CCDrawNode::create();
        if(outlineInk){outlineInk->setPosition(outlineCentre);canvas->addChild(outlineInk,4);drawOutline();}
        command("hm-check.png"_spr,"Apply",x+4,20,80,22,1180,true);
        command("hm-close.png"_spr,"Cancel",x+90,20,80,22,1181);
    }
    bool editOutline(CCPoint p,bool begin){
        if(!outlineInk)return false;
        float x=(p.x-outlineCentre.x)/outlineRadius,y=(p.y-outlineCentre.y)/outlineRadius;
        if(begin){
            if(std::hypot(x,y)>1.15f)return false;
            outlineSpoke=outlineDraft.nearest(x,y);
        }
        if(outlineSpoke<0)return false;
        outlineDraft.drag(outlineSpoke,x,y);fieldDraft=outlineDraft.encode();drawOutline();
        return true;
    }
    void studioPad(float x,float pw,bool expandedStyle){
        float base=expandedStyle?48.f:21.f;
        surface(x,base,pw,178-base);
        glyph("hm-activity.png"_spr,x+14,164,12,purple);
        heading("Live preview",x+25,164,9.5f,white,pw-32);
        auto clip=RailViewport::create(CCRect(0,0,pw-6,133-base));
        if(clip){
            clip->setPosition({x+3,base+19});canvas->addChild(clip,6);
            touchPreview=TouchCanvas::make(clip,{pw-6,133-base},true);
        }
        text(canvas,"Hold or drag here",x+pw/2,base+11,8.4f,muted,false,pw-12);
    }
    void simpleTouches(float x,float w){
        fields=hx::simpleTouchFields;
        float pw=w*.53f,rx=x+pw+7,rw=w-pw-7;
        studioPad(x,pw,false);
        auto const& a=lab.opt(tool);
        surface(rx,21,rw,157);
        auto swatch=control(rx+6,137,rw-12,33,1200);
        roundedAsset(swatch,buttonTexture(false),0,0,rw-12,33,6,white);
        text(swatch,"Circle colour",12-rw/2,0,9.3f,white,true,rw-88,true);
        asset(swatch,"hm-dot.png"_spr,rw/2-20,0,15,15,colour(a.color("color",0xba78ff)),255,3);
        text(swatch,fields[0].read(a),rw/2-53,0,8.2f,muted,false,43);
        for(int i=1;i<=2;++i){
            auto& f=fields[i];
            float y=150-30*i;
            label(f.name,rx+12,y,9.3f,white,rw-60);
            actions.push_back({CCRect(rx+4,y-15,rw-8,30),1200+i});
            switcher(rx+rw-39,y-6,1200+i,a.yes(f.key));
        }
        separator(rx+10,105,rw-20);
        fieldCell(rx+6,49,rw-12,24,3);
        text(canvas,"The ring fills in 3 seconds.",rx+rw/2,34,8.4f,purple,false,rw-12,true);
    }
    void touchDeck(){
        const float x=22,w=width-34;
        const bool advanced=lab.opt(tool).yes("advancedTouch");
        iconButton("hm-back.png"_spr,x,186,22,22,1100);
        heading("Show Touches",x+29,201,11,white,w-190);
        label(advanced?"Advanced style":"One circle per touch",x+29,189,7.8f,muted,w-190);
        button(advanced?"Simple circle":"Advanced",x+w-155,186,78,22,3531);
        bool saved=flag(toolKey(tool)+"star");
        plainIcon(saved?"hm-star-fill.png"_spr:"hm-star.png"_spr,x+w-61,197,12,1101,21,saved?ccColor3B{255,208,74}:muted);
        switcher(x+w-32,191,2000+tool,lab.cfg.enabled[tool]);
        if(!advanced){simpleTouches(x,w);return;}
        float pw=w*.53f,rx=x+pw+7,rw=w-pw-7;
        studioPad(x,pw,true);
        touchTab=std::clamp(touchTab,0,6);
        surface(rx,48,rw,130);
        iconButton("hm-left.png"_spr,rx+5,153,20,20,3520+(touchTab+6)%7);
        iconButton("hm-right.png"_spr,rx+rw-25,153,20,20,3520+(touchTab+1)%7);
        text(canvas,hx::touchSections[touchTab],rx+rw/2,163,9.2f,white,false,rw-56,true);
        fields=hx::touchTabs[touchTab];
        if(touchTab==0)fields.push_back(hx::flagField("protect","Auto Safe trigger"));
#ifndef GEODE_IS_WINDOWS
        if(touchTab==0)std::erase_if(fields,[](auto const& f){return f.key=="keys";});
#endif
        constexpr int per=3;
        int pages=(int(fields.size())+per-1)/per;
        propertyPage=std::clamp(propertyPage,0,pages-1);
        for(int j=0;j<per;++j)fieldCell(rx+6,129-j*26,rw-12,23,propertyPage*per+j);
        float nav=touchTab==2?76.f:rw-14;
        if(pages>1)pager(rx+7,62,nav,propertyPage,pages,3528,3529);
        if(touchTab==2)command("hm-import.png"_spr,"Import image",rx+87,52,rw-93,20,3527,true,7.2f);
        float bw=(w-15)/4;
        int bank=TouchStorage::selected();
        bool occupied=flag(inputfx::presetPrefix(toolKey(tool),bank)+"preset");
        command("hm-reset.png"_spr,"Defaults",x,20,bw,20,1104);
        button("Slot "+std::to_string(bank)+(occupied?"   Saved":"   Empty"),x+bw+5,20,bw,20,3530,occupied);
        command("hm-save.png"_spr,"Save preset",x+2*(bw+5),20,bw,20,1105);
        command("hm-folder.png"_spr,"Load preset",x+3*(bw+5),20,bw,20,1106);
    }
    void pickTouchImage(){
        if(pickingFile||pickingAvatar)return;
        auto ticket=++pickerSerial;pickingFile=true;
        geode::utils::file::FilePickOptions options;
        options.filters.push_back({"Touch image",{"*.png","*.jpg","*.jpeg","*.webp"}});
        geode::async::spawn(geode::utils::file::pick(geode::utils::file::PickMode::OpenFile,std::move(options)),
            [ticket](geode::utils::file::PickResult result){
                auto scene=CCDirector::sharedDirector()->getRunningScene();
                if(!scene||ticket!=pickerSerial)return;
                auto p=static_cast<HyperPanel*>(scene->getChildByID(PANEL_ID));
                if(!p||!p->pickingFile||p->closing||p->page!=1||p->tool!=hx::TouchDots)return;
                p->pickingFile=false;
                if(!result.isOk()){toast("Could not open image picker",Notice::Error);return;}
                auto chosen=std::move(result).unwrap();if(!chosen)return;
                if(!TouchStorage::put(TouchStorage::read(*chosen))){
                    toast("Use a valid still image up to 1024 px and 2 MB",Notice::Error);return;
                }
                lab.cfg.opt[hx::TouchDots].put("shape","Custom image");
                p->changed();p->render();
                toast("Touch image imported",Notice::Success);
            });
    }
