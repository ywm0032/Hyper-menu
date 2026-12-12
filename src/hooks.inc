class $modify(HyperPlay,PlayLayer){
    void setupHasCompleted(){
        PlayLayer::setupHasCompleted();
        lab.open(this);lab.restart(this);updateProtection(this,true);frameLimit(true);
        refreshHUD(this);HyperOverlay::mount(this,this);
    }
    void resetLevel(){
        if(lab.owner==this)lab.finish();
        PlayLayer::resetLevel();
        if(lab.owner==this)lab.restart(this);
        updateProtection(this,true);
        const int n=retries();
        if(n<std::numeric_limits<int>::max())mod()->setSavedValue("observed-retries",n+1);
        if(!flag("studio-hud")||hypermenu::studio::parse(mod()->getSavedValue<std::string>("studio-active-source","")).onReset||
           !getChildByID(HUD_ID))refreshHUD(this);
    }
    void togglePracticeMode(bool enabledPractice){
        PlayLayer::togglePracticeMode(enabledPractice);
        if(this==lab.owner){lab.sectionStarted=false;applySettings(this);}
    }
    void storeCheckpoint(CheckpointObject* cp){
        PlayLayer::storeCheckpoint(cp);
        if(this!=lab.owner||!cp||!m_isPracticeMode)return;
        if(lab.cpPending){lab.sectionStarted=true;lab.cpPending=false;}
        auto count=m_checkpointArray?m_checkpointArray->count():0;
        lab.cpHistory.push_back("Checkpoint "+std::to_string(count)+"   "+hx::decimal(lab.previousProgress,1)+"%");
        if(lab.cpHistory.size()>32)lab.cpHistory.erase(lab.cpHistory.begin());
        lab.fire("onCheckpoint");
    }
    void pauseGame(bool unfocused){
        if(lab.owner==this){releaseSpeed();lab.confirm=-1;lab.fire("onPause");lab.remember();lab.lastClock=0;lab.dirty=true;}
        PlayLayer::pauseGame(unfocused);
    }
    void resume(){
        PlayLayer::resume();
        if(lab.owner==this){lab.lastClock=0;lab.fire("onResume");lab.dirty=true;}
    }
    void onQuit(){
        if(lab.owner==this){
            releaseSpeed();lab.shortcutAction=-1;lab.finish();lab.remember();
            musicSettings(nullptr);lab.nearby.clear();lab.owner=nullptr;lab.resolve(nullptr);frameLimit(false);
        }
        PlayLayer::onQuit();
    }
    void destroyPlayer(PlayerObject* player,GameObject* object){
        if(lab.owner!=this||!player||player->m_isDead||object==m_anticheatSpike||!object||m_hasCompletedLevel){
            TestResultScope scope(this);PlayLayer::destroyPlayer(player,object);return;
        }
        syncMode(this);
        auto& n=lab.opt(hx::Noclip);
        bool noclip=enabled(hx::Noclip)&&n.yes(player==m_player2?"p2":"p1",true);
        if(noclip&&!n.yes("auto",true)){
            auto const& run=lab.stats.current;
            if((n.n("limit")>0&&run.clips>=n.n("limit"))||run.accuracy()<n.n("minimum"))noclip=false;
        }
        auto& stats=lab.stats;auto before=stats.current.contacts;
        bool wasTouching=stats.touched;
        stats.contact(object->m_objectID,gameMode(player),lab.previousProgress);
        lab.collision=player->getPosition();
        if(before!=stats.current.contacts){
            ++lab.modeDeaths[gameMode(player)][stats.bucket(lab.previousProgress)];
            if(noclip){++stats.current.clips;stats.current.lastClip=stats.current.time;lab.contactAt=nowSeconds();}
            lab.fire("onCollision");
            if(noclip)lab.fire("onNoclipDeath");
        }
        if(noclip&&markedAttempt(this))return;
        stats.touched=wasTouching||enabled(hx::AutoRestart);
        if(lab.deadAt<0){
            lab.deadAt=nowSeconds();++stats.realDeaths;lab.fire("onDeath");
            if(enabled(hx::Restart))lab.restartAt=lab.deadAt+lab.opt(hx::Restart).n("delay")/1000;
            if(enabled(hx::PauseDeath))lab.restartAt=lab.deadAt+lab.opt(hx::PauseDeath).n("delay",2);
        }
        bool mute=enabled(hx::NoDeath)&&lab.opt(hx::NoDeath).yes("sound");
        auto audio=FMODAudioEngine::get();float old=mute&&audio?audio->getEffectsVolume():0;
        if(mute&&audio)audio->setEffectsVolume(0);
        TestResultScope scope(this);PlayLayer::destroyPlayer(player,object);
        if(mute&&audio)audio->setEffectsVolume(old);
    }
    void showCompleteEffect(){if(!enabled(hx::HideEnd))PlayLayer::showCompleteEffect();}
    void levelComplete(){
        if(this==lab.owner&&!lab.previewFinish){
            lab.stats.current.progress=100;lab.previousProgress=100;
            if(m_isPracticeMode)++lab.stats.completed;
            lab.finish();lab.fire("onLevelEnd");lab.remember();
        }
        if(markedAttempt(this)){
            // Do not enter the completion/reward path for an assisted attempt.
            toast("Protected run finished",Notice::Info);
            if(lab.owner==this){lab.restartFull=true;lab.restartAt=nowSeconds();}
            else PlayLayer::resetLevelFromStart();
            return;
        }
        PlayLayer::levelComplete();
    }
};
// Scope the fallback guards to the exact level in the marked play session.
// Opening another level or claiming a separate chest cannot consume this marker.
static bool protectedLevel(GJGameLevel* level){
    return lab.owner&&level&&lab.owner->m_level==level&&markedAttempt(lab.owner);
}
class $modify(HyperRewards,GameStatsManager){
    int awardCurrencyForLevel(GJGameLevel* level){
        return protectedLevel(level)?0:GameStatsManager::awardCurrencyForLevel(level);
    }
    int awardDiamondsForLevel(GJGameLevel* level){
        return protectedLevel(level)?0:GameStatsManager::awardDiamondsForLevel(level);
    }
    void completedLevel(GJGameLevel* level){
        if(!protectedLevel(level))GameStatsManager::completedLevel(level);
    }
#ifdef GEODE_IS_ANDROID
    void checkCoinsForLevel(GJGameLevel* level){
        if(!protectedLevel(level))GameStatsManager::checkCoinsForLevel(level);
    }
#endif
};
class $modify(HyperScores,GameLevelManager){
#ifdef GEODE_IS_ANDROID
    void saveLocalScore(int id,int value,int type){
        auto level=lab.owner?lab.owner->m_level:nullptr;
        if(!protectedLevel(level)||id!=int(level->m_levelID))GameLevelManager::saveLocalScore(id,value,type);
    }
#endif
    void updateUserScore(){
        if(!markedAttempt(lab.owner))GameLevelManager::updateUserScore();
    }
};
class $modify(HyperProgress,GJGameLevel){
    void savePercentage(int percent,bool practice,int clicks,int attempts,bool valid){
        auto layer=PlayLayer::get();
        if(layer&&layer->m_level==this&&markedAttempt(layer))return;
        GJGameLevel::savePercentage(percent,practice,clicks,attempts,valid);
    }
};
class $modify(HyperClock,GJBaseGameLayer){
    void handleButton(bool down,int button,bool p1){
        if(static_cast<GJBaseGameLayer*>(this)==lab.owner&&button>=1&&button<=3){
            auto& s=lab.stats;
            s.current.press(down,button-1+(p1?0:3),!enabled(hx::Step)||lab.opt(hx::Step).yes("record",true));
            if(down){lab.inputAt=nowSeconds();++s.density[s.bucket(lab.previousProgress)];}
            lab.fire(down?"onClick":"onRelease");
        }
        GJBaseGameLayer::handleButton(down,button,p1);
    }
    void update(float dt){
        auto l=lab.owner;
        if(!l||l!=static_cast<GJBaseGameLayer*>(this)||!l->m_player1||l->m_isPaused){GJBaseGameLayer::update(dt);return;}
        const double now=nowSeconds();
        if(lab.shortcutAction>=0&&!lab.restartFull&&!l->m_hasCompletedLevel){
            auto action=Quick(lab.shortcutAction);lab.shortcutAction=-1;
            if(action==Quick::Restart){l->resetLevel();return;}
            if(action==Quick::Practice){l->togglePracticeMode(!l->m_isPracticeMode);return;}
            if(action==Quick::Pause){l->pauseGame(false);return;}
            if(action==Quick::Finish&&l->m_isPracticeMode&&!l->m_player1->m_isDead){
                updateProtection(l,false,true);
                if(markedAttempt(l)){
                    lab.previewFinish=true;
                    TestResultScope scope(l);
                    l->playEndAnimationToPos(l->m_player1->getPosition());
                }
                return;
            }
        }
        if(lab.restartAt>=0&&lab.restartAt<=now){
            lab.restartAt=-1;lab.flashAt=now;
            if(lab.restartFull){lab.restartFull=false;l->resetLevelFromStart();}
            else l->resetLevel();
            return;
        }
        auto actual=lab.lastClock>0?std::clamp(now-lab.lastClock,.0001,.25):double(std::clamp(dt,.0001f,.25f));
        lab.lastClock=now;lab.elapsed+=actual;lab.stats.tick(actual,lab.opt(hx::FrameTime).n("threshold",25));
        if(lab.inputAt>0){lab.inputDelay=(now-lab.inputAt)*1000;lab.inputAt=-1;}
        if(enabled(hx::Step)&&!l->m_player1->m_isDead&&lab.frameSteps<=0){readout(l,now);return;}
        if(lab.deadAt>=0&&enabled(hx::PauseDeath)&&lab.restartAt>now){
            worldFeatures(l,now);readout(l,now);return;
        }
        if(enabled(hx::Speed)){
            auto& opt=lab.opt(hx::Speed);double t=opt.n("smooth");
            lab.speed=hx::advanceSpeed(lab.speed,hx::speedTarget(opt,lab.previousProgress),actual,t);
        }else lab.speed=1;
        if(enabled(hx::Speed)||enabled(hx::Pitch)||lab.lastPitch!=1||lab.musicSync||lab.originalMusic>=0)musicSettings(l);
        if(enabled(hx::Step)&&lab.frameSteps>0){--lab.frameSteps;dt=1.f/240;}
        else dt=float(dt*lab.speed);
        int before=m_tickIndex;
        if(enabled(hx::ClockRate)&&!enabled(hx::Step)&&!l->m_player1->m_isDead){
            auto rate=lab.opt(hx::ClockRate).n("rate",240,30,480);
            auto count=lab.clock.take(dt,rate);int done=0;auto attempt=lab.stats.attempts;
            while(done<count){
                GJBaseGameLayer::update(float(1./rate));++done;
                if(lab.owner!=l||lab.stats.attempts!=attempt)return;
                if(l->m_isPaused||!l->m_player1||l->m_player1->m_isDead||l->m_hasCompletedLevel||lab.restartFull)break;
            }
            dt=float(done/rate);
        }else GJBaseGameLayer::update(dt);
        if(lab.owner!=l)return;
        lab.updateCost=(nowSeconds()-now)*1000;
        lab.ticks+=std::max(0,m_tickIndex-before);lab.tickTime+=actual;
        if(lab.tickTime>=1){lab.tps=int(lab.ticks/lab.tickTime);lab.tickTime=0;lab.ticks=0;}
        afterPhysics(l,dt,now);
    }
    void visit(){
        if(!lab.owner||static_cast<GJBaseGameLayer*>(this)!=lab.owner||!lab.cfg.count){GJBaseGameLayer::visit();return;}
        RenderState restore(lab.owner);GJBaseGameLayer::visit();
    }
    void toggleFlipped(bool flipped,bool instant){
        if(static_cast<GJBaseGameLayer*>(this)==lab.owner&&enabled(hx::Mirror))flipped=false;
        GJBaseGameLayer::toggleFlipped(flipped,instant||(static_cast<GJBaseGameLayer*>(this)==lab.owner&&enabled(hx::Transition)));
    }
    void shakeCamera(float duration,float strength,float interval){
        if(static_cast<GJBaseGameLayer*>(this)==lab.owner&&skipShake())return;
        GJBaseGameLayer::shakeCamera(duration,strength,interval);
    }
    void updateCamera(float dt){
        if(static_cast<GJBaseGameLayer*>(this)==lab.owner){
            if(enabled(hx::Zoom))m_gameState.m_cameraZoom=m_gameState.m_targetCameraZoom=1;
            if(enabled(hx::Rotation))m_gameState.m_cameraAngle=m_gameState.m_targetCameraAngle=0;
            if(enabled(hx::Offset))m_gameState.m_cameraOffset=m_gameState.m_cameraOffsetTarget=CCPoint(0,0);
        }
        GJBaseGameLayer::updateCamera(dt);
    }
};
class $modify(HyperPlayer,PlayerObject){
    void playDeathEffect(){
        if(enabled(hx::NoDeath)&&lab.opt(hx::NoDeath).yes("parts"))return;
        PlayerObject::playDeathEffect();
    }
};
class $modify(HyperEffects,GJEffectManager){
    ccColor3B colorForPulseEffect(ccColor3B const& c,PulseEffectAction* effect){
        if(enabled(hx::Pulse))return c;
        return GJEffectManager::colorForPulseEffect(c,effect);
    }
};
class $modify(HyperObjects,GameObject){
    void setVisible(bool visible){
        if(visible&&lab.owner&&((enabled(hx::Deco)&&(m_isDecoration||m_objectType==GameObjectType::Decoration))||(m_isHighDetail&&suppressDetail())))visible=false;
        GameObject::setVisible(visible);
    }
    void setObjectColor(ccColor3B const& color){
        if(enabled(hx::ObjectTint)&&m_objectType==GameObjectType::Solid)GameObject::setObjectColor(colour(lab.opt(hx::ObjectTint).color("color")));
        else GameObject::setObjectColor(color);
    }
};
class $modify(HyperKeys,CCKeyboardDispatcher){
    bool dispatchKeyboardMSG(enumKeyCodes code,bool down,bool repeat,double time){
        auto l=lab.owner;
        auto scene=CCDirector::sharedDirector()->getRunningScene();
        auto& speed=lab.opt(hx::Speed);
        if(!down&&lab.speedHeld&&hx::matches(speed.get("key"),int(code))){releaseSpeed();return true;}
        if(scene&&!scene->getChildByID(PANEL_ID)&&down&&!repeat){
            if((!l||l->m_isPaused)&&hx::matches(lab.menu.get("key"),int(code))){
                auto size=CCDirector::sharedDirector()->getWinSize();
                openHyper({size.width*.5f,size.height*.5f});return true;
            }
            if(l&&!l->m_isPaused){
                auto hit=[&](const hx::Bag& bag,const char* key){return hx::matches(bag.get(key),int(code));};
                if(hit(speed,"key")){
                    if(speed.yes("hold")){
                        if(lab.speedHeld)return true;
                        lab.speedHeld=true;lab.speedBeforeHold=lab.cfg.enabled[hx::Speed];
                        if(lab.speedBeforeHold)return true;
                    }
                    queueQuick(Quick::Speed);return true;
                }
                if(hit(speed,"faster")){queueQuick(Quick::Faster);return true;}
                if(hit(speed,"slower")){queueQuick(Quick::Slower);return true;}
                if(hit(lab.shortcuts,"practice")){queueQuick(Quick::Practice);return true;}
                if(hit(lab.shortcuts,"pause")){queueQuick(Quick::Pause);return true;}
                if(hit(lab.shortcuts,"step")){queueQuick(Quick::Step);return true;}
                if(hit(lab.shortcuts,"restart")||(enabled(hx::Restart)&&hit(lab.opt(hx::Restart),"key"))){
                    queueQuick(Quick::Restart);return true;
                }
            }
        }
        return CCKeyboardDispatcher::dispatchKeyboardMSG(code,down,repeat,time);
    }
};
