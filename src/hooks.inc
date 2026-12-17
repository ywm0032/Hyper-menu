// Deferred and normal level setup share the same attachment path. Re-entering
// the same scene must never add a second touch delegate or reset its attempt.
void prepareSession(PlayLayer* game){
    if(!game||game==lab.owner||!game->m_player1)return;
    iconShelf.load();
    lab.demonTrial=bindDemonTrial(game);
    lab.open(game);lab.restart(game);updateProtection(game,true);
}
void detachSession(PlayLayer* game){
    if(!game||game!=lab.owner)return;
    // Releasing a key normally reapplies every gameplay setting. During exit
    // the old players, checkpoint UI and platform controls may already be gone.
    HyperTouchFeedback::clearFor(game);
    lab.speedHeld=false;lab.shortcutAction=-1;lab.finish();lab.summary();lab.remember();
    musicSettings(nullptr);lab.forget(game);
    lab.resolve(nullptr);frameLimit(false);
}
void attachSession(PlayLayer* game){
    if(!game||!game->m_player1)return;
    prepareSession(game);
    if(lab.attached)return;
    lab.attached=true;
    lab.resolve(game);updateProtection(game);
    if(enabled(hx::AutoPractice)&&!game->m_isPracticeMode)game->togglePracticeMode(true);
    frameLimit(true);refreshHUD(game);
    if(!game->getChildByID("ywm0032.hyper-menu/overlay")){
        HyperOverlay::mount(game,game);
    }
}
// A lethal boundary may have no GameObject. Only treat objectless deaths
// produced inside the running simulation as contacts. Manual restarts, scene
// changes and GD's own system callbacks must keep their normal behaviour.
thread_local PlayLayer* physicsOwner=nullptr;
struct PhysicsScope {
    PlayLayer* previous=physicsOwner;
    explicit PhysicsScope(PlayLayer* game){physicsOwner=game;}
    ~PhysicsScope(){physicsOwner=previous;}
};
class $modify(HyperPlay,PlayLayer){
public:
    struct Fields {
        PlayLayer* session=nullptr;
        // A cancelled deferred load may be destroyed without entering a scene.
        // Only invalidate the matching owner. Never call the engine here.
        ~Fields(){if(session)lab.forget(session);}
    };
    bool init(GJGameLevel* level,bool dontCreateObjects){
        restoreSelections(GameManager::sharedState());
        return PlayLayer::init(level,dontCreateObjects);
    }
    bool shouldDrawDebugHitboxes(){
        return (lab.owner==this&&nativeBoxes())||PlayLayer::shouldDrawDebugHitboxes();
    }
    void setupHasCompleted(){
        // Bind the saved profile as soon as the player exists. Mount UI only
        // after GD has finished constructing the level and touch controls.
        m_fields->session=this;
        Ref<PlayLayer> loading(this);
        prepareSession(this);
        bool prepared=lab.owner==this;
        PlayLayer::setupHasCompleted();
        if((prepared&&lab.owner==this)||(!prepared&&PlayLayer::get()==this))attachSession(this);
    }
    void resetLevel(){
        HyperTouchFeedback::clearFor(this);
        if(lab.owner==this){
            sendClicks(this,0,false);
            if(lab.attached)lab.finish();
        }
        PlayLayer::resetLevel();
        if(lab.owner==this){
            if(lab.attached)lab.restart(this);
            else lab.resolve(this);
            updateProtection(this,true);
        }
        const int n=retries();
        if(n<std::numeric_limits<int>::max())mod()->setSavedValue("observed-retries",n+1);
        if(!flag("studio-hud")||hypermenu::studio::parse(mod()->getSavedValue<std::string>("studio-active-source","")).onReset||
           !getChildByID(HUD_ID))refreshHUD(this);
    }
    void playPracticeMusic(){
        PlayLayer::playPracticeMusic();
        if(this==lab.owner){sound.overriding=false;lab.musicSync=true;}
    }
    void togglePracticeMode(bool enabledPractice){
        if(this==lab.owner&&m_isPracticeMode!=enabledPractice){
            if(!enabledPractice){lab.finish();lab.summary();}
            else{lab.practiceElapsed=lab.practiceBest=0;lab.practiceRuns=lab.practiceDeaths=0;lab.summaryShown=false;}
        }
        PlayLayer::togglePracticeMode(enabledPractice);
        if(this==lab.owner){lab.sectionStarted=false;applySettings(this);}
    }
    void updateAttempts(){
        if(this==lab.owner&&m_isPracticeMode&&markedAttempt(this)&&enabled(hx::FreezeAttempts))return;
        PlayLayer::updateAttempts();
    }
    void delayedResetLevel(){
        if(this==lab.owner&&lab.stopping&&lab.restartAt>=0)return;
        PlayLayer::delayedResetLevel();
    }
    void loadFromCheckpoint(CheckpointObject* cp){
        Ref<CheckpointObject> checkpoint(cp);
        PlayLayer::loadFromCheckpoint(cp);
        if(this!=lab.owner||!cp||!m_isPracticeMode||!enabled(hx::FixedCP)||!markedAttempt(this))return;
        auto& a=lab.opt(hx::FixedCP);
        auto restore=[&](PlayerObject* p,PlayerCheckpoint* saved){
            if(!p||!saved)return;
            if(a.yes("y",true)&&std::isfinite(saved->m_yVelocity))p->m_yVelocity=saved->m_yVelocity;
            if(a.yes("x",true)&&p->m_isPlatformer&&std::isfinite(saved->m_platformerXVelocity))p->m_platformerXVelocity=saved->m_platformerXVelocity;
            if(a.yes("rotation",true)&&std::isfinite(saved->m_rotation))p->setRotation(saved->m_rotation);
        };
        restore(m_player1,cp->m_player1Checkpoint);restore(m_player2,cp->m_player2Checkpoint);
    }
    void storeCheckpoint(CheckpointObject* cp){
        PlayLayer::storeCheckpoint(cp);
        if(this!=lab.owner||!cp||!m_isPracticeMode)return;
        if(lab.cpPending){lab.sectionStarted=true;lab.cpPending=false;}
        auto count=m_checkpointArray?m_checkpointArray->count():0;
        auto k=lab.key+"cp-"+std::to_string(count);
        auto name=mod()->getSavedValue<std::string>(k,"Checkpoint "+std::to_string(count));
        lab.cpHistory.push_back((flag(k+"-star")?"* ":"")+name+"   "+hx::decimal(lab.previousProgress,1)+"%");
        if(lab.cpHistory.size()>32)lab.cpHistory.erase(lab.cpHistory.begin());
        lab.fire("onCheckpoint");
    }
    void pauseGame(bool unfocused){
        HyperTouchFeedback::clearFor(this);
        if(lab.owner==this){sendClicks(this,0,false);lab.clicks={};releaseSpeed();lab.confirm=-1;lab.fire("onPause");lab.summary(true);lab.remember();lab.lastClock=0;lab.dirty=true;}
        PlayLayer::pauseGame(unfocused);
        if(lab.owner==this&&m_isPaused){
            frameLimit(false);
            if(!unfocused&&lab.on(hx::Mixer)&&lab.opt(hx::Mixer).yes("pause"))pausePlayback(true);
        }
    }
    void resume(){
        m_fields->session=this;
        Ref<PlayLayer> resuming(this);
        if(lab.owner==this)pausePlayback(false);
        PlayLayer::resume();
        if(PlayLayer::get()!=this)return;
        attachSession(this);
        if(lab.owner==this){
            HyperTouchFeedback::clearFor(this);
            lab.resolve(this);updateProtection(this);frameLimit(true);lab.lastClock=0;lab.musicSync=true;
            lab.fire("onResume");lab.dirty=true;
        }
    }
    void onQuit(){
        // Keep record guards active while the game processes the quit.
        retain();
        PlayLayer::onQuit();
        detachSession(this);release();
    }
    void onExit(){
        detachSession(this);PlayLayer::onExit();
    }
    void destroyPlayer(PlayerObject* player,GameObject* object){
        // GD owns system callbacks. They are not playable contacts or HUD events.
        if((object&&object==m_anticheatSpike)||(!object&&(physicsOwner!=this||m_isPaused||lab.restartFull||!enabled(hx::Noclip)))){
            PlayLayer::destroyPlayer(player,object);return;
        }
        if(!lab.owner&&m_player1&&PlayLayer::get()==this){m_fields->session=this;prepareSession(this);}
        if(lab.owner!=this||!player||player->m_isDead||m_hasCompletedLevel||
           (player!=m_player1&&player!=m_player2)){
            TestResultScope scope(this);PlayLayer::destroyPlayer(player,object);return;
        }
        syncMode(this);
        // Resolve the attempt guard before accepting any assisted collision.
        if(enabled(hx::Noclip)&&!markedAttempt(this))updateProtection(this);
        auto const& run=lab.stats.current;
        bool noclip=enabled(hx::Noclip)&&lab.cfg.canClip(player==m_player2,markedAttempt(this),run.clips,run.accuracy());
        auto& stats=lab.stats;auto before=stats.current.contacts;
        bool wasTouching=stats.touched;
        stats.contact(object?object->m_objectID:0,gameMode(player),lab.previousProgress,player==m_player2);
        lab.collision=player->getPosition();
        if(before!=stats.current.contacts){
            ++lab.modeDeaths[gameMode(player)][stats.bucket(lab.previousProgress)];
            if(noclip){++stats.current.clips;stats.current.lastClip=stats.current.time;lab.contactAt=nowSeconds();}
            lab.fire("onCollision");
            if(noclip){
                lab.fire("onNoclipDeath");
                if(lab.opt(hx::Noclip).yes("sound"))
                    if(auto audio=FMODAudioEngine::get())audio->playEffect("clickSound.ogg");
            }
        }
        if(noclip&&markedAttempt(this))return;
        stats.touched=wasTouching||enabled(hx::AutoRestart);
        if(lab.deadAt<0){
            lab.deadAt=nowSeconds();++stats.realDeaths;if(m_isPracticeMode)++lab.practiceDeaths;lab.fire("onDeath");
            if(enabled(hx::Respawn))lab.restartAt=lab.deadAt+lab.opt(hx::Respawn).n("delay",700)/1000;
            if(enabled(hx::Restart))lab.restartAt=lab.deadAt+lab.opt(hx::Restart).n("delay")/1000;
            if(enabled(hx::PauseDeath))lab.restartAt=lab.deadAt+lab.opt(hx::PauseDeath).n("delay",2);
            if(enabled(hx::StopTriggers)&&lab.restartAt<0)lab.restartAt=lab.deadAt+lab.opt(hx::StopTriggers).n("delay",1000)/1000;
            lab.stopping=enabled(hx::StopTriggers)||enabled(hx::PauseDeath)||enabled(hx::Respawn)||
                (enabled(hx::AutoRestart)&&(lab.restartAt>=0||lab.opt(hx::AutoRestart).yes("collision")));
        }
        auto previous=sound.death;sound.death=true;
        TestResultScope scope(this);PlayLayer::destroyPlayer(player,object);
        sound.death=previous;
    }
    float opacityForObject(GameObject* obj){
        if(lab.owner==this&&enabled(hx::RevealObjects)&&obj&&!obj->m_isTrigger&&(obj->m_isInvisible||obj->m_isInvisibleBlock))return 255.f;
        return PlayLayer::opacityForObject(obj);
    }
    void updateProgressbar(){
        PlayLayer::updateProgressbar();
        if(this!=lab.owner||!m_percentageLabel||m_isPlatformer)return;
        if(!enabled(hx::Precise)&&!enabled(hx::Classic)&&!enabled(hx::BestPercent))return;
        double progress=getCurrentPercent();
        if(!std::isfinite(progress))return;
        progress=std::clamp(progress,0.,100.);
        int digits=enabled(hx::Precise)?int(lab.opt(hx::Precise).n("digits",2,1,4)):0;
        if(!digits)progress=std::floor(progress);
        auto value=hx::decimal(progress,digits)+"%";
        if(enabled(hx::BestPercent)&&m_level)value+="  /  "+std::to_string(int(m_level->m_normalPercent))+"%";
        if(value!=m_percentageLabel->getString())m_percentageLabel->setString(value.c_str());
    }
    void showCompleteEffect(){if(!enabled(hx::HideEnd))PlayLayer::showCompleteEffect();}
    void levelComplete(){
        if(this==lab.owner&&!lab.previewFinish){
            lab.stats.current.progress=100;lab.previousProgress=100;
            if(m_isPracticeMode)++lab.stats.completed;
            lab.finish();lab.summary();lab.fire("onLevelEnd");lab.remember();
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
        if(!markedAttempt(lab.owner)){
            NormalOutfit normal(GameManager::sharedState());
            GameLevelManager::updateUserScore();
        }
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
    double getModifiedDelta(float dt){
        if(physicsOwner&&physicsOwner==static_cast<GJBaseGameLayer*>(this)&&lab.owner==physicsOwner&&
           markedAttempt(physicsOwner)&&enabled(hx::ClockRate)&&lab.opt(hx::ClockRate).yes("lock",true)&&
           std::isfinite(dt)&&dt>0)return double(dt);
        return GJBaseGameLayer::getModifiedDelta(dt);
    }
    void handleButton(bool down,int button,bool p1){
        if(static_cast<GJBaseGameLayer*>(this)==lab.owner&&button>=1&&button<=3){
            if(button==1){
                if(!lab.injecting)lab.clicks[p1?0:1].manual(down);
                auto p=p1?m_player1:m_player2;
                if(enabled(hx::InputMarks)&&p&&!p->m_isDead&&(p1||m_gameState.m_isDualMode)){
                    auto point=p->getPosition();
                    if(std::isfinite(point.x)&&std::isfinite(point.y))
                        lab.overlays.marks[p1?0:1].push({point.x,point.y,lab.stats.current.time,down});
                }
                if(down&&p&&!p->m_isDead&&gameMode(p)==0&&m_isPracticeMode&&markedAttempt(lab.owner)&&
                   enabled(hx::JumpAssist)&&lab.opt(hx::JumpAssist).yes(p1?"p1":"p2",true)&&
                   hx::Config::modeMatches(lab.opt(hx::JumpAssist),modeNames[gameMode(p)]))p->m_isOnGround=true;
            }
            auto& s=lab.stats;
            s.current.press(down,button-1+(p1?0:3),!enabled(hx::Step)||lab.opt(hx::Step).yes("record",true));
            if(down){lab.inputAt=nowSeconds();++s.density[s.bucket(lab.previousProgress)];}
            lab.fire(down?"onClick":"onRelease");
        }
        GJBaseGameLayer::handleButton(down,button,p1);
    }
    void update(float dt){
        if(!lab.attached&&m_player1&&PlayLayer::get()==static_cast<GJBaseGameLayer*>(this))attachSession(PlayLayer::get());
        auto l=lab.owner;
        if(!l||l!=static_cast<GJBaseGameLayer*>(this)||!l->m_player1||l->m_isPaused){GJBaseGameLayer::update(dt);return;}
        if(!std::isfinite(dt)||dt<0)dt=0;
        syncMode(l);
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
        lab.lastClock=now;lab.elapsed+=actual;
        if(l->m_isPracticeMode&&!l->m_isPaused)lab.practiceElapsed+=actual;
        if(lab.inputAt>0){lab.inputDelay=(now-lab.inputAt)*1000;lab.inputAt=-1;}
        if(enabled(hx::Step)&&!l->m_player1->m_isDead&&lab.frameSteps<=0){worldFeatures(l,now);readout(l,now);return;}
        if(lab.deadAt>=0&&lab.stopping&&lab.restartAt>now){
            worldFeatures(l,now);readout(l,now);return;
        }
        if(enabled(hx::Speed)){
            auto& opt=lab.opt(hx::Speed);double t=opt.n("smooth");
            lab.speed=hx::advanceSpeed(lab.speed,hx::speedTarget(opt,lab.previousProgress),actual,t);
        }else lab.speed=1;
        if(enabled(hx::Speed)||enabled(hx::Pitch)||enabled(hx::Music)||lab.lastPitch!=1||lab.musicSync)musicSettings(l);
        if(enabled(hx::Step)&&lab.frameSteps>0){--lab.frameSteps;dt=1.f/240;}
        else dt=float(dt*lab.speed);
        if(lab.platformOverride||enabled(hx::Platformer))platformControls(l);
        auto advance=[&](float step){
            // Input and physics must consume the same amount of simulation time.
            if(enabled(hx::RepeatInput)||lab.clicks[0].held||lab.clicks[1].held)
                sendClicks(l,step,!lab.previewFinish&&!l->m_hasCompletedLevel);
            PhysicsScope physics(l);
            GJBaseGameLayer::update(step);
        };
        int before=m_tickIndex;
        auto runAtStart=lab.stats.attempts;
        if(markedAttempt(l)&&enabled(hx::ClockRate)&&!enabled(hx::Step)&&!l->m_player1->m_isDead){
            auto rate=lab.opt(hx::ClockRate).n("rate",240,30,480);
            auto count=lab.clock.take(dt,rate);int done=0;auto attempt=lab.stats.attempts;
            while(done<count){
                if(done){syncMode(l);if(!enabled(hx::ClockRate)||!markedAttempt(l))break;}
                advance(float(1./rate));++done;
                if(lab.owner!=l||lab.stats.attempts!=attempt)return;
                if(l->m_isPaused||!l->m_player1||l->m_player1->m_isDead||l->m_hasCompletedLevel||lab.restartFull)break;
            }
            dt=float(done/rate);
        }else advance(dt);
        if(lab.owner!=l||lab.stats.attempts!=runAtStart)return;
        lab.updateCost=(nowSeconds()-now)*1000;
        auto elapsedTicks=std::clamp(double(m_tickIndex)-double(before),0.,1e6);
        lab.ticks=std::min(10000000,lab.ticks+int(elapsedTicks));lab.tickTime+=actual;
        if(lab.tickTime>=1){lab.tps=int(lab.ticks/lab.tickTime);lab.tickTime=0;lab.ticks=0;}
        if(dt>0)afterPhysics(l,dt,now);
        else readout(l,now);
    }
    void visit(){
        if(!lab.owner||static_cast<GJBaseGameLayer*>(this)!=lab.owner||(!lab.cfg.count&&!iconShelf.worn&&!lab.budget)){GJBaseGameLayer::visit();return;}
        ParticleFrame particles(lab.owner);
        RenderState restore(lab.owner,particles.filter);
        GJBaseGameLayer::visit();
    }
    void toggleFlipped(bool flipped,bool instant){
        if(static_cast<GJBaseGameLayer*>(this)==lab.owner&&enabled(hx::Mirror))flipped=false;
        GJBaseGameLayer::toggleFlipped(flipped,instant||(static_cast<GJBaseGameLayer*>(this)==lab.owner&&enabled(hx::Transition)));
    }
    void shakeCamera(float duration,float strength,float interval){
        if(static_cast<GJBaseGameLayer*>(this)==lab.owner&&skipShake())return;
        GJBaseGameLayer::shakeCamera(duration,strength,interval);
    }
    void lightningFlash(CCPoint from,CCPoint to,ccColor3B color,float width,float duration,int displacement,bool flash,float opacity){
        if(static_cast<GJBaseGameLayer*>(this)==lab.owner&&enabled(hx::Lightning))return;
        GJBaseGameLayer::lightningFlash(from,to,color,width,duration,displacement,flash,opacity);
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
    void animatePlatformerJump(float scale){if(!enabled(hx::NoJumpAnim))PlayerObject::animatePlatformerJump(scale);}
    void playSpiderDashEffect(CCPoint from,CCPoint to){if(!enabled(hx::SpiderFlash))PlayerObject::playSpiderDashEffect(from,to);}
    void playDeathEffect(){
        auto game=lab.owner;
        if(game&&(game->m_player1==this||game->m_player2==this)&&
           (particleSettings().death||(enabled(hx::DeathFX)&&lab.deadAt>=0&&!lab.reduced)))return;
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
#ifdef GEODE_IS_WINDOWS
        if(scene&&!repeat&&!scene->getChildByID(GUIDE_ID)){
            if(auto panel=static_cast<HyperPanel*>(scene->getChildByID(PANEL_ID)))panel->previewKey(int(code),down);
            else if(l&&lab.on(hx::TouchDots))HyperTouchFeedback::key(l,int(code),down);
        }
#endif
        if(!down&&lab.speedHeld&&hx::matches(speed.get("key"),int(code))){releaseSpeed();return true;}
        if(scene&&scene->getChildByID(GUIDE_ID)&&down&&!repeat){
            if(int(code)==27)static_cast<WelcomeGuide*>(scene->getChildByID(GUIDE_ID))->keyBackClicked();
            return true;
        }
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
                        if(lab.cfg.enabled[hx::Step]){toast("Disable Frame Stepper first",Notice::Info);return true;}
                        lab.speedHeld=true;applySettings(l);
                        if(!lab.on(hx::Speed))toast(lab.cfg.reason(hx::Speed),Notice::Info);
                        return true;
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
class $modify(HyperShaders,ShaderLayer){
    void visit(){
        if(enabled(hx::SkipShaders)&&lab.owner->m_shaderLayer==this)CCLayer::visit();
        else ShaderLayer::visit();
    }
};
// HardStreak builds the mesh before visit(). Apply the style only during that
// build, keeping the engine's original size, pulse and player state intact.
class $modify(HyperWaveStroke,HardStreak){
    void updateStroke(float dt){
        auto layer=lab.owner;
        bool style=enabled(hx::WaveStyle),noPulse=enabled(hx::WavePulse);
        auto mine=[&](PlayerObject* p){return p&&p->m_isDart&&p->m_waveTrail==this;};
        if(!layer||(!style&&!noPulse)||(!mine(layer->m_player1)&&
            !(layer->m_gameState.m_isDualMode&&mine(layer->m_player2)))){
            HardStreak::updateStroke(dt);return;
        }
        hx::WaveAppearance old{m_pulseSize,m_waveSize,m_isSolid};
        auto next=old.styled(lab.opt(hx::WaveStyle),style,noPulse);
        m_pulseSize=next.pulse;m_waveSize=next.width;m_isSolid=next.solid;
        HardStreak::updateStroke(dt);
        m_pulseSize=old.pulse;m_waveSize=old.width;m_isSolid=old.solid;
    }
};
class $modify(HyperCircles,CCCircleWave){
    void draw(){if(!enabled(hx::Circles))CCCircleWave::draw();}
};
class $modify(HyperRings,RingObject){
    void spawnCircle(){if(!enabled(hx::OrbPulse))RingObject::spawnCircle();}
};
class $modify(HyperResult,EndLevelLayer){
    void customSetup(){
        EndLevelLayer::customSetup();
        if(!enabled(hx::EndCheats)||!m_mainLayer)return;
        auto size=CCDirector::sharedDirector()->getWinSize();
        auto& a=lab.opt(hx::EndCheats);
        auto scale=float(a.n("scale",1,.75,1.05));
        auto pos=m_mainLayer->getPosition();
        m_mainLayer->setScale(m_mainLayer->getScale()*scale);
        m_mainLayer->setPosition({size.width*.5f+(pos.x-size.width*.5f)*scale,size.height*.5f+(pos.y-size.height*.5f)*scale});
        auto line=a.get("title","Level complete");
        if(a.yes("summary",true))line+="    /    "+std::to_string(lab.stats.attempts)+" attempts    "+hx::clockText(lab.stats.current.time,true);
        if(a.yes("count",true))line+="    /    "+std::to_string(std::max(0,lab.cfg.count-1-int(lab.on(hx::LiveCheats))))+" tools";
        text(m_mainLayer,line,size.width/2,15,9,colour(a.color("color")),false,size.width*.78f,true);
    }
    void showLayer(bool instant){EndLevelLayer::showLayer(instant||enabled(hx::FastEnd));}
};

// Keep the selected foreground interval across GD settings and scene resets.
// Pauses and low-frequency background intervals still belong to the engine.
class $modify(HyperFrameInterval,CCDisplayLinkDirector){
    void setAnimationInterval(double seconds){
        CCDisplayLinkDirector::setAnimationInterval(lab.cap.shouldRestore(seconds,isPaused())?lab.cap.target:seconds);
    }
};
#ifdef GEODE_IS_WINDOWS
// The application timer can also be changed without going through CCDirector.
class $modify(HyperApplicationFrames,CCApplication){
    void setAnimationInterval(double seconds){
        auto d=CCDirector::sharedDirector();
        CCApplication::setAnimationInterval(d&&lab.cap.shouldRestore(seconds,d->isPaused())?lab.cap.target:seconds);
    }
};
#endif
class $modify(HyperVideoSettings,GameManager){
    std::string getMenuMusicFile(){
        if(lab.loaded&&lab.on(hx::MenuMusic)){
            auto file=selectedAudio(hx::MenuMusic);if(!file.empty())return file;
        }
        return GameManager::getMenuMusicFile();
    }
    void updateCustomFPS(){
        GameManager::updateCustomFPS();
        if(lab.cap.target>0)lab.nextFrameCheck=0;
    }
};
void measuredFpsLabel(CCScene* scene){
    if(!scene)return;
    constexpr char id[]="ywm0032.hyper-menu/measured-fps";
    auto old=scene->getChildByID(id);
    constexpr char plateID[]="ywm0032.hyper-menu/fps-backdrop";
    auto plate=scene->getChildByID(plateID);
    if(cleanCapture()||!lab.showFps||lab.frames.rate<=0){
        if(old)old->removeFromParent();
        if(plate)plate->removeFromParent();
        return;
    }
    auto value=measuredRate();
    bool showTarget=lab.cap.target>0&&lab.opt(hx::Fps).yes("showTarget",true);
    if(showTarget)value+="   /   Target "+hx::decimal(1./lab.cap.target,0);
    auto label=static_cast<CCLabelBMFont*>(old);
    if(!label){
        label=menuFont(value.c_str(),"hm-ui-bold.fnt"_spr);
        if(!label)return;
        label->setID(id);label->setAnchorPoint({0,0});label->setPosition({6,5});
        label->setScale(hypermenu::fontScale(9,label->getContentSize().height));
        scene->addChild(label,9950);
    }else label->setString(value.c_str());
    auto where=lab.opt(hx::Fps).get("corner");
    bool top=where.starts_with("Top"),right=where.ends_with("right");
    auto size=CCDirector::sharedDirector()->getWinSize();
    float w=showTarget?124.f:69.f;
    float y=top?size.height-13:13;
    if(top&&!right&&lab.owner&&lab.on(hx::LiveCheats)&&lab.opt(hx::LiveCheats).n("y",13)<27&&lab.opt(hx::LiveCheats).n("x",13)<w+10)y-=20;
    float x=right?size.width-5-w*.5f:5+w*.5f;
    if(plate&&plate->getTag()!=int(w)){plate->removeFromParent();plate=nullptr;}
    if(!plate){
        auto bg=roundedAsset(scene,"hm-accent.png"_spr,x,y,w,16,5,{9,6,14},9949);
        if(bg){bg->setID(plateID);bg->setOpacity(198);bg->setTag(int(w));plate=bg;}
    }
    if(plate)plate->setPosition({x,y});
    label->setAnchorPoint({.5f,.5f});
    auto box=label->getContentSize();
    label->setScale(std::min(hypermenu::fontScale(9,box.height),(w-7)/std::max(1.f,box.width)));
    label->setPosition({x,y});
}
class $modify(HyperFrames,CCDirector){
    void pause(){
        if(lab.loaded&&!isPaused()){
            if(auto v=HyperTouchFeedback::current(false))v->clear();
            // Cocos saves the current interval for resume. Give it the real
            // original value before it installs the background interval.
            setRenderRate(this,0);
            lab.frames={};framePacer={};
        }
        CCDirector::pause();
    }
    void resume(){
        CCDirector::resume();
        lab.nextFrameCheck=0;
        if(lab.loaded&&!isPaused())frameLimit(gameplayFrames());
    }
    void drawScene(){
        if(lab.loaded&&!isPaused()){
            auto now=nowSeconds();
            bool game=gameplayFrames();
            if(game!=lastGameplayRate||now>=lab.nextFrameCheck){
                if(game!=lastGameplayRate)lab.nextFrameCheck=0;
                frameLimit(game);
            }
            if(lab.cap.target>0&&getAnimationInterval()<.05)paceFrame(nowSeconds());
            else framePacer={};
        }
        CCDirector::drawScene();
        if(!lab.loaded||isPaused())return;
        // Sample exactly once per completed draw, with native waits included.
        double now=nowSeconds();
        double dt=lab.frames.sample(now);
        if(dt&&gameplayFrames()){lab.stats.tick(dt,lab.frameWarn);lab.adapt(dt);}
        if(now>=lab.nextFpsLabel){
            measuredFpsLabel(getRunningScene());lab.nextFpsLabel=now+.2;
            lab.vars.set("fps",lab.frames.rate);
        }
    }
};
