// Only local files and the game's existing music library are used.
struct AudioState {
    std::string practice,menu;
    bool overriding=false,background=false,death=false;
    unsigned pausedAt=0;
    double volume=1,check=0,offset=0;
} sound;
std::string audioKey(int tool){return "audio-file-"+std::to_string(tool);}
std::string selectedAudio(int tool,PlayLayer* level=nullptr){
    auto& a=lab.opt(tool);
    auto source=a.get(tool==hx::DeathAudio?"sound":"source");
    if(source=="Level song")return level&&level->m_level?level->m_level->getAudioFileName():"";
    if(source=="Built-in song")return LevelTools::getAudioFileName(int(a.n("track",0,0,21)));
    if(source=="Click")return "clickSound.ogg";
    if(source=="Achievement")return "achievement_01.ogg";
    std::string file;
    if(source=="Custom file")file=mod()->getSavedValue<std::string>(audioKey(tool),"");
    else if(source=="Downloaded song"||source=="Downloaded SFX"){
        auto dm=MusicDownloadManager::sharedState();if(!dm)return {};
        file=tool==hx::DeathAudio?dm->pathForSFX(int(a.n("sfx",1,1,999999999))):dm->pathForSong(int(a.n("song",1,1,999999999)));
    }
    return !file.empty()&&asp::fs::fileSize(asp::fs::Path(file)).isOk()?file:"";
}
float fadeDuration(){return lab.on(hx::Mixer)?float(lab.opt(hx::Mixer).n("fade",350)*.001):0.f;}
void pausePlayback(bool paused){
    auto audio=FMODAudioEngine::get();if(!audio||paused==sound.background)return;
    if(paused){sound.pausedAt=audio->getMusicTimeMS(0);audio->resumeMusic(0);}
    else{audio->pauseMusic(0);audio->setMusicTimeMS(sound.pausedAt,false,0);}
    sound.background=paused;
}
void musicSettings(PlayLayer* l){
    auto audio=FMODAudioEngine::get();if(!audio)return;
    bool mix=lab.on(hx::Mixer);
    auto& mixer=lab.opt(hx::Mixer);auto& practice=lab.opt(hx::Music);
    bool use=l&&lab.on(hx::Music)&&l->m_isPracticeMode;
    bool sync=lab.musicSync;
    if(l&&l->m_isPaused)pausePlayback(mix&&mixer.yes("pause"));
    if(!l){
        if(lab.owner){sound.background=false;sound.practice.clear();sound.overriding=false;}
        else{
            auto path=lab.on(hx::MenuMusic)?selectedAudio(hx::MenuMusic):"";
            if(path!=sound.menu){
                sound.menu=path;
                auto manager=GameManager::sharedState();
                if(manager)audio->playMusic(manager->getMenuMusicFile(),true,fadeDuration(),0);
                sync=true;
            }
        }
    }
    bool switched=false;
    if(use&&(sync||nowSeconds()>=sound.check)){
        sound.check=nowSeconds()+.75;
        auto path=selectedAudio(hx::Music,l);
        if(!path.empty()&&(!sound.overriding||path!=sound.practice||(!l->m_isPaused&&!audio->isMusicPlaying(path,0)))){
            audio->playMusic(path,true,fadeDuration(),0);
            if(l->m_isPaused&&!sound.background)audio->pauseMusic(0);
            switched=true;
        }
        if(path.empty()&&sound.overriding)l->playPracticeMusic();
        sound.practice=path;sound.overriding=!path.empty();
    }else if(!use&&sound.overriding){
        sound.overriding=false;sound.practice.clear();
        if(l&&l->m_isPracticeMode)l->playPracticeMusic();
    }
    if(l&&(sync||switched)){
        bool align=use&&practice.yes("sync",true);
        double offset=(use?practice.n("offset"):0)+(mix?mixer.n("offset"):0);
        if(align||offset!=0||sound.offset!=0){
            double position=l->m_gameState.m_levelTime;
            if((!use||practice.get("source")=="Level song")&&l->m_levelSettings)position+=l->m_levelSettings->m_songOffset;
            double ms=position*1000.+offset;
            if(std::isfinite(ms)){
                auto target=unsigned(std::clamp(ms,0.,36000000.));
                audio->setMusicTimeMS(target,false,0);if(sound.background)sound.pausedAt=target;
            }
        }
        sound.offset=offset;
    }
    lab.musicSync=false;
    double volume=(mix?mixer.n(l?"music":"menu",1):1)*(use?practice.n("volume",.8):1);
    if(volume!=sound.volume||((sync||switched)&&volume!=1)){
        audio->setChannelVolumeMod(0,AudioTargetType::MusicChannel,float(volume));sound.volume=volume;
    }
    double pitch=l&&lab.on(hx::Speed)&&lab.opt(hx::Speed).yes("sync",true)?lab.speed:1;
    if(l&&lab.on(hx::Pitch))pitch*=std::exp2(lab.opt(hx::Pitch).n("shift",0,-12,12)/12);
    if(mix)pitch*=mixer.n("speed",1);
    pitch=std::clamp(pitch,.05,6.);
    if(std::abs(lab.lastPitch-pitch)>.004||(pitch==1&&lab.lastPitch!=1)||((sync||switched)&&pitch!=1)){
        audio->setChannelPitch(0,AudioTargetType::MusicChannel,float(pitch));lab.lastPitch=pitch;
    }
}
