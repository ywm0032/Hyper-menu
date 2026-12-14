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
    void touchDeck(){
        const float x=22,w=width-34;
        iconButton("hm-back.png"_spr,x,186,22,22,1100);
        heading("Show Touches",x+29,201,11,white,w-128);
        label("Press, hold or drag inside the preview.",x+29,189,7.2f,muted,w-130);
        bool saved=flag(toolKey(tool)+"star");
        plainIcon(saved?"hm-star-fill.png"_spr:"hm-star.png"_spr,x+w-61,197,12,1101,21,saved?ccColor3B{255,208,74}:muted);
        switcher(x+w-32,191,2000+tool,lab.cfg.enabled[tool]);
        float nav=std::clamp(w*.215f,78.f,113.f);
        float px=x+nav+5,pw=std::min(220.f,w*.32f);
        float rx=px+pw+5,rw=x+w-rx;
        touchTab=std::clamp(touchTab,0,6);
        for(int i=0;i<7;++i)button(hx::touchSections[i],x,163-i*19,nav,17,3520+i,touchTab==i);
        surface(px,49,pw,131);
        auto viewport=RailViewport::create(CCRect(0,0,pw-4,127));
        if(viewport){
            viewport->setPosition({px+2,51});canvas->addChild(viewport,6);
            touchPreview=TouchCanvas::make(viewport,{pw-4,127},true);
        }
        glyph("hm-activity.png"_spr,px+11,169,10,purple);
        label("Live preview",px+20,169,7.2f,purple,pw-24);
        label("Drag here",px+8,59,7,muted,pw-12);
        fields=hx::touchTabs[touchTab];
        if(touchTab==0)fields.push_back(hx::flagField("protect","Auto Safe trigger"));
#ifndef GEODE_IS_WINDOWS
        if(touchTab==0)std::erase_if(fields,[](auto const& f){return f.key=="keys";});
#endif
        int per=6;
        int pages=(int(fields.size())+per-1)/per;
        propertyPage=std::clamp(propertyPage,0,pages-1);
        surface(rx,49,rw,131);
        float cw=(rw-14)/2;
        for(int j=0;j<per;++j){
            int index=propertyPage*per+j;
            if(index>=int(fields.size()))break;
            float xx=rx+5+(cw+4)*(j%2),yy=144-j/2*32;
            auto const& f=fields[index];
            auto& options=lab.opt(tool);
            bool on=f.options=="bool"&&options.yes(f.key);
            auto cell=control(xx,yy,cw,28,1200+index);
            roundedAsset(cell,buttonTexture(on),0,0,cw,28,5,on?tint(accent()):white,1);
            text(cell,f.name,0,5.7f,7.2f,on?white:muted,false,cw-6);
            if(f.options=="color")asset(cell,"hm-dot.png"_spr,-cw*.35f,-5,7,7,colour(options.color(f.key)));
            text(cell,fieldValue(f,options),0,-5.4f,8.3f,white,false,cw-(f.options=="color"?24:7),true);
        }
        if(pages>1)pager(rx+rw/2-46,62,92,propertyPage,pages,3528,3529);
        else if(touchTab==2){
            command("hm-import.png"_spr,"Import image",rx+cw+9,82,cw,24,3527,true);
            bool loaded=touchPreview&&touchPreview->hasImage();
            label(loaded?"Ready   /   Drag to test":"PNG, JPEG or static WebP",rx+9,72,7.2f,white,rw-18);
            label("Up to 2 MB and 1024 x 1024",rx+9,60,6.8f,muted,rw-18);
        }else{
            text(canvas,lab.opt(tool).get("shape","Circle"),rx+rw/2,62,7.6f,purple,false,rw-12,true);
        }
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
