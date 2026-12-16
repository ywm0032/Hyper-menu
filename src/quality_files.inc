    static std::vector<uint8_t> readLocal(asp::fs::Path const& path,size_t limit){
        auto size=asp::fs::fileSize(path);
        if(!size.isOk()||std::move(size).unwrap()>limit)return {};
        auto b=geode::utils::file::readBinary(path);
        if(!b.isOk())return {};
        auto bytes=std::move(b).unwrap();
        if(bytes.size()>limit)return {};
        return bytes;
    }
    static bool importAudio(int id,asp::fs::Path const& path){
        auto bytes=readLocal(path,id==hx::DeathAudio?4194304:33554432);
        if(bytes.size()<16)return false;
        auto ext=hx::audioExtension(bytes);if(ext.empty())return false;
        auto key=audioKey(id);
        int slot=1-std::clamp(mod()->getSavedValue<int>(key+"-slot",0),0,1);
        auto into=mod()->getSaveDir()/(key+"-"+std::to_string(slot)+ext);
        if(into==path||!geode::utils::file::writeBinarySafe(into,bytes).isOk())return false;
        mod()->setSavedValue(key,into.string());mod()->setSavedValue(key+"-slot",slot);
        lab.cfg.opt[id].put(id==hx::DeathAudio?"sound":"source","Custom file");
        lab.persist(id);applySettings(lab.owner);
        return true;
    }
    bool writeTheme(asp::fs::Path const& path){
        auto bag=lab.menu;
        for(auto k:{"no-glow","orb-small"})bag.set(k,flag(k));
        bag.set("accent-index",mod()->getSavedValue<int>("accent-index",0));
        std::vector<uint8_t> image;
        if(bag.get("theme")=="Image"){
            image=readLocal(asp::fs::Path(mod()->getSavedValue<std::string>("theme-path","")),hypermenu::maxAvatarBytes);
            if(!hypermenu::validAvatarPng(image))return false;
        }
        auto bytes=hx::themeFile(bag,image);
        return geode::utils::file::writeBinarySafe(path,bytes).isOk();
    }
    bool readTheme(asp::fs::Path const& path){
        hx::Bag bag;std::vector<uint8_t> image;
        if(!hx::parseTheme(readLocal(path,hypermenu::maxAvatarBytes+8192),bag,image))return false;
        if(!image.empty()){
            if(!hypermenu::validAvatarPng(image))return false;
            auto staging=mod()->getSaveDir()/"theme-staging.png";
            if(staging==path||!geode::utils::file::writeBinarySafe(staging,image).isOk())return false;
            auto ok=importAvatar(staging,true)=="Theme updated";
            (void)asp::fs::removeFile(staging);
            if(!ok)return false;
        }
        for(auto& f:hx::menuOptions)if(bag.data.count(f.key))lab.menu.put(f.key,bag.get(f.key));
        for(auto k:{"no-glow","orb-small"})mod()->setSavedValue(k,bag.yes(k));
        mod()->setSavedValue("accent-index",int(bag.n("accent-index")));
        lab.preferences(true);
        if(lab.menu.yes("blur")&&!softScene){setVisible(false);captureBackground();setVisible(true);}
        return true;
    }
    void pickQualityFile(int id){
        if(pickingFile||pickingAvatar)return;
        bool save=id==3633,audio=id==3611;
        auto request=++pickerSerial;pickingFile=true;
        geode::utils::file::FilePickOptions options;
        if(audio)options.filters.push_back({"Audio",{"*.mp3","*.ogg","*.wav"}});
        else options.filters.push_back({"Hyper theme",{"*.hmtheme"}});
        if(save)options.defaultPath=mod()->getSaveDir()/"Hyper.hmtheme";
        auto type=save?geode::utils::file::PickMode::SaveFile:geode::utils::file::PickMode::OpenFile;
        geode::async::spawn(geode::utils::file::pick(type,std::move(options)),
            [request,audio,save](geode::utils::file::PickResult result){
                auto scene=CCDirector::sharedDirector()->getRunningScene();
                if(!scene||request!=pickerSerial)return;
                auto p=static_cast<HyperPanel*>(scene->getChildByID(PANEL_ID));
                if(!p||p->closing||!p->pickingFile)return;
                p->pickingFile=false;
                if(!result.isOk()){toast("File picker unavailable",Notice::Warning);return;}
                auto path=std::move(result).unwrap();if(!path)return;
                bool ok=audio?importAudio(p->tool,*path):save?p->writeTheme(*path):p->readTheme(*path);
                p->render();
                if(!ok)toast(audio?"Choose MP3, WAV or OGG. Music up to 32 MB, sounds 4 MB.":"Could not read or save this theme",Notice::Error);
                else toast(audio?"Audio imported":save?"Theme exported":"Theme applied",Notice::Success);
            });
    }
