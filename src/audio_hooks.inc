class $modify(HyperAudio,FMODAudioEngine){
    void playMusic(std::string path,bool loop,float fade,int channel){
        if(channel==0&&lab.loaded){
            if(lab.on(hx::Mixer))fade=fadeDuration();
            lab.musicSync=true;
        }
        FMODAudioEngine::playMusic(path,loop,fade,channel);
    }
    int playEffectAdvanced(std::string path,float speed,float unknown,float volume,float pitch,bool fft,bool reverb,
        int startMs,int endMs,int fadeIn,int fadeOut,bool loop,int effectID,bool replace,bool noPreload,
        int channelID,int uniqueID,float interval,int group){
        if(lab.loaded){
            bool death=sound.death||path.find("explode_")!=std::string::npos;
            if(death&&enabled(hx::NoDeath)&&lab.opt(hx::NoDeath).yes("sound"))volume=0;
            else if(death&&enabled(hx::DeathAudio)){
                auto& a=lab.opt(hx::DeathAudio);
                if(a.get("sound")=="Silent")volume=0;
                else if(auto custom=selectedAudio(hx::DeathAudio);!custom.empty())path=custom;
                volume*=float(a.n("volume",1));speed*=float(a.n("speed",1));
            }
            if(lab.on(hx::Mixer)){
                auto& mix=lab.opt(hx::Mixer);
                bool ui=path.find("click")!=std::string::npos||path.find("Click")!=std::string::npos;
                volume*=float(mix.n(death?"death":ui?"click":"sfx",1));
            }
        }
        return FMODAudioEngine::playEffectAdvanced(path,speed,unknown,volume,pitch,fft,reverb,startMs,endMs,fadeIn,
            fadeOut,loop,effectID,replace,noPreload,channelID,uniqueID,interval,group);
    }
};
class $modify(HyperTransition,CCTransitionScene){
    bool initWithDuration(float duration,CCScene* next){
        if(lab.loaded&&lab.on(hx::SceneMotion))duration=std::max(.01f,float(lab.opt(hx::SceneMotion).n("duration",250)/1000.));
        if(lab.loaded&&lab.reduced)duration=std::min(duration,.01f);
        return CCTransitionScene::initWithDuration(duration,next);
    }
};
