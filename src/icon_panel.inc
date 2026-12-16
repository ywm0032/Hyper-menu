    pixel::Editor cubeEdit;
    hx::Bag cubeFields;
    CCTouch* cubeFinger=nullptr;
    CCDrawNode* cubeCanvas=nullptr;
    int cubeSlot=0,cubeOrigin=10;
    bool cubeSharing=false;
    static constexpr float gridX=24,gridY=18;
    std::string cubeKey()const{return iconShelf.key("draft-"+std::to_string(cubeSlot));}
    void selectCubeSlot(int slot){
        cubeSlot=std::clamp(slot,0,3);
        mod()->setSavedValue(iconShelf.key("slot"),cubeSlot);
        cubeEdit={};
        auto value=mod()->getSavedValue<std::string>(cubeKey(),"");
        cubeEdit.cube=pixel::decode(value,true).value_or(cubeSlot?pixel::Cube{}:pixel::starter());
    }
    void saveCube(){
        mod()->setSavedValue(cubeKey(),pixel::encode(cubeEdit.cube));
    }
    void updateInk(){
        if(cubeEdit.ink<1||cubeEdit.ink>3)return;
        auto next=cubeEdit.cube;
        next.palette[cubeEdit.ink-1]=cubeFields.color("ink");
        if(cubeEdit.replace(next))saveCube();
    }
    void clearCubeTouch(){
        cubeFinger=nullptr;cubeCanvas=nullptr;cubeEdit.cancel();
    }
    void repaintCube(){
        if(!cubeCanvas)return;
        cubeCanvas->clear();
        auto& c=cubeEdit.cube;
        for(int i=0;i<pixel::area;++i){
            int x=i%16,y=15-i/16,ink=c.pixels[i];
            auto fill=((x+y)&1)?rgba(.15f,.14f,.19f):rgba(.21f,.2f,.25f);
            if(ink){
                auto rgb=colour(c.palette[ink-1]);
                fill=rgba(rgb.r/255.f,rgb.g/255.f,rgb.b/255.f);
                if(!cubeSharing)rect(cubeCanvas,202+2*x,140+2*y,2,2,0,fill);
            }
            float gap=cubeSharing?0:.25f;
            rect(cubeCanvas,gridX+10*x+gap,gridY+10*y+gap,10-2*gap,10-2*gap,0,fill);
        }
    }
    bool drawCubeAt(CCTouch* touch){
        if(!cubeCanvas||cubeSharing||!canvas||safetyPrompt.open())return false;
        auto p=canvas->convertToNodeSpace(touch->getLocation());
        float x=p.x-gridX,y=p.y-gridY;
        if(!(x>=0&&x<160&&y>=0&&y<160)){cubeEdit.point(-1,-1);return false;}
        if(cubeEdit.point(int(x/10),15-int(y/10)))repaintCube();
        return true;
    }
    void finishCubeStroke(CCTouch* touch,bool cancel){
        cubeFinger=nullptr;
        if(cancel){cubeEdit.cancel();repaintCube();return;}
        drawCubeAt(touch);
        if(cubeEdit.finish())saveCube();
    }
    void importCube(std::optional<pixel::Cube> design,bool fromImage){
        if(!design){
            toast(fromImage?"Use a visible PNG, JPEG or WebP up to 1024 px and 2 MB":"Copy a complete HMI1 code first",Notice::Warning);
            return;
        }
        if(cubeEdit.replace(*design))saveCube();
        cubeSharing=false;revealPage=true;
        toast("Design imported. Undo to restore your draft",Notice::Success);
    }
    void cubeFile(bool save){
        if(pickingFile||pickingAvatar)return;
        if(save&&cubeEdit.cube.empty()){toast("Draw a cube first",Notice::Info);return;}
        auto request=++pickerSerial;pickingFile=true;
        geode::utils::file::FilePickOptions options;
        if(save){
            options.filters.push_back({"PNG",{"*.png"}});
            options.defaultPath=mod()->getSaveDir()/"Hyper-Cube.png";
        }else options.filters.push_back({"Image",{"*.png","*.jpg","*.jpeg","*.webp"}});
        auto mode=save?geode::utils::file::PickMode::SaveFile:geode::utils::file::PickMode::OpenFile;
        geode::async::spawn(geode::utils::file::pick(mode,std::move(options)),
            [request,save](geode::utils::file::PickResult result){
                auto scene=CCDirector::sharedDirector()->getRunningScene();
                if(!scene||request!=pickerSerial)return;
                auto p=static_cast<HyperPanel*>(scene->getChildByID(PANEL_ID));
                if(!p||p->closing||!p->pickingFile)return;
                p->pickingFile=false;
                if(!result.isOk()){toast("File picker unavailable",Notice::Warning);return;}
                auto path=std::move(result).unwrap();if(!path)return;
                if(save){
                    auto png=hypermenu::encodeIconPng(p->cubeEdit.cube.rgba(16));
                    bool ok=!png.empty()&&geode::utils::file::writeBinarySafe(*path,png).isOk();
                    toast(ok?"Saved transparent PNG":"Could not save image",ok?Notice::Success:Notice::Error);
                }else{
                    auto image=hypermenu::decodeTouchImage(readLocal(*path,hypermenu::maxAvatarBytes));
                    p->importCube(pixel::sample(image),true);
                }
                p->render();
            });
    }
    void cubeAction(int id){
        if(id==3700){
            iconShelf.load();
            cubeOrigin=searching?-1:group==13?13:10;
            searching=starsOnly=cubeSharing=false;page=1;tool=-1;group=15;
            selectCubeSlot(mod()->getSavedValue<int>(iconShelf.key("slot"),0));revealPage=true;
        }else if(id==3701){
            searching=cubeOrigin<0;group=searching?0:cubeOrigin;revealPage=true;
        }else if(id>=3702&&id<=3705)selectCubeSlot(id-3702);
        else if(id==3706||id==3707){cubeSharing=id==3707;revealPage=true;}
        else if(id>=3708&&id<=3711)cubeEdit.ink=pixel::Byte(id-3708);
        else if(id==3712){
            if(!cubeEdit.ink)cubeEdit.ink=1;
            cubeFields.put("ink",hx::hex(cubeEdit.cube.palette[cubeEdit.ink-1]));
            fields={hx::tintField("ink","Ink colour")};fieldSelect(0);
        }else if(id==3713||id==3714)cubeEdit.fill=id==3714;
        else if(id==3715)cubeEdit.mirror=!cubeEdit.mirror;
        else if(id==3716){if(cubeEdit.rotate())saveCube();}
        else if(id==3717||id==3718){
            if(cubeEdit.undo(id==3718))saveCube();
            else toast(id==3718?"Nothing to redo":"Nothing to undo",Notice::Info);
        }else if(id==3719){
            auto blank=cubeEdit.cube;blank.pixels.fill(0);
            if(cubeEdit.replace(blank))saveCube();
        }else if(id==3720||id==3721){
            if(id==3720&&cubeEdit.cube.empty()){toast("Draw a cube first",Notice::Info);return;}
            if(id==3720)iconShelf.wear(cubeEdit.cube);
            else iconShelf.wear(std::nullopt);
            refreshGarageArt();
            toast(id==3720?"Wearing this cube locally":"Restored garage cube",Notice::Success);
        }else if(id==3722){
            if(cubeEdit.cube.empty()){toast("Draw a cube first",Notice::Info);return;}
            bool ok=geode::utils::clipboard::write(pixel::encode(cubeEdit.cube));
            toast(ok?"Code copied. Paste it into your profile post":"Clipboard unavailable",ok?Notice::Success:Notice::Warning);
        }else if(id==3723)importCube(pixel::decode(geode::utils::clipboard::read()),false);
    }
    void iconStudio(){
        const float x=198,w=width-x-12,half=(w-5)/2,slot=(w-12)/4;
        iconButton("hm-back.png"_spr,22,186,22,22,3701);
        heading("Icon Studio",51,197,12,white,80);
        button(cubeSharing?"Draw":"Share",134,186,50,22,cubeSharing?3706:3707,cubeSharing);
        for(int i=0;i<4;++i)button("Slot "+std::to_string(i+1),x+i*(slot+4),186,slot,22,3702+i,i==cubeSlot);
        box(gridX-3,gridY-3,166,166,rgba(.02f,.016f,.03f,.88f),5);
        cubeCanvas=CCDrawNode::create();canvas->addChild(cubeCanvas,2);repaintCube();
        if(cubeSharing){
            heading("Share your cube",x,169,11,white,w);
            label("Copy the code and post it on your GD profile.",x,153,8.2f,white,w);
            label("Keep it on the first page. Hyper Menu users",x,141,8.2f,muted,w);
            label("see the design when they open your profile.",x,129,8.2f,muted,w);
            command("hm-copy.png"_spr,"Copy code",x,97,half,22,3722,true);
            button("Paste code",x+half+5,97,half,22,3723);
            heading("Images",x,82,10.5f,white,w);
            label("Import to 16 x 16 with three colours.",x,67,8.2f,muted,w);
            label("Export a 256 px PNG for anyone to view.",x,55,8.2f,muted,w);
            command("hm-folder.png"_spr,"Import",x,18,half,24,3724);
            command("hm-download.png"_spr,"Save PNG",x+half+5,18,half,24,3725);
            return;
        }
        box(x,136,40,40,rgba(.05f,.04f,.07f,.95f),6);
        float space=(w-47)/4;
        for(int i=0;i<3;++i){
            float xx=x+47+i*space;
            auto node=control(xx,149,space-4,27,3709+i);
            roundedAsset(node,buttonTexture(cubeEdit.ink==i+1),0,0,space-4,27,6,cubeEdit.ink==i+1?tint(accent()):white);
            asset(node,"hm-dot.png"_spr,0,0,17,17,colour(cubeEdit.cube.palette[i]),255,3);
        }
        button("Erase",x+47+3*space,149,space,27,3708,!cubeEdit.ink);
        label(cubeEdit.ink?"Select an ink to paint":"Eraser selected",x+47,139,7.5f,muted,w-47);
        command("hm-palette.png"_spr,"Edit colour",x,109,half,21,3712);
        button("Mirror",x+half+5,109,half,21,3715,cubeEdit.mirror);
        float third=(w-10)/3;
        button("Pen",x,83,third,21,3713,!cubeEdit.fill);
        button("Fill",x+third+5,83,third,21,3714,cubeEdit.fill);
        button("Rotate",x+2*(third+5),83,third,21,3716);
        command("hm-undo.png"_spr,"Undo",x,57,third,21,3717);
        command("hm-redo.png"_spr,"Redo",x+third+5,57,third,21,3718);
        command("hm-trash.png"_spr,"Clear",x+2*(third+5),57,third,21,3719);
        label("Drafts autosave. Wear applies a copy.",x,47,7.7f,muted,w);
        bool worn=iconShelf.worn&&*iconShelf.worn==cubeEdit.cube;
        button(worn?"Wearing":"Wear cube",x,15,iconShelf.worn?half:w,24,3720,true);
        if(iconShelf.worn)button("Take off",x+half+5,15,half,24,3721);
    }
