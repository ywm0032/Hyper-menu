// Restrict ownership answers to the garage and colour picker. Outside these
// calls GD always sees its own unlocks, including newly earned items.
using Cosmetics=hx::CosmeticOptions;
Cosmetics cosmetics;
bool cosmeticsLoaded=false;
void loadCosmetics(){
    if(cosmeticsLoaded)return;
    cosmetics.bits=unsigned(mod()->getSavedValue<int>("local-cosmetics",0))&((1u<<Cosmetics::Count)-1);
    cosmeticsLoaded=true;
}
thread_local unsigned garageDepth=0;
struct GarageScope {
    GarageScope(){loadCosmetics();++garageDepth;}
    ~GarageScope(){--garageDepth;}
};
using Outfit=std::array<int,15>;
std::array<hx::LocalSelection,15> fitted;
constexpr std::array<IconType,12> outfitTypes={IconType::Cube,IconType::Ship,IconType::Ball,IconType::Ufo,IconType::Wave,
    IconType::Robot,IconType::Spider,IconType::Swing,IconType::Jetpack,IconType::Special,IconType::DeathEffect,IconType::ShipFire};
int cosmeticSlot(size_t i){
    return i<outfitTypes.size()?Cosmetics::icon(int(outfitTypes[i])):Cosmetics::Colours;
}
auto outfitFields(GameManager* gm){
    return std::array<geode::SeedValueRSV*,15>{&gm->m_playerFrame,&gm->m_playerShip,&gm->m_playerBall,&gm->m_playerBird,
        &gm->m_playerDart,&gm->m_playerRobot,&gm->m_playerSpider,&gm->m_playerSwing,&gm->m_playerJetpack,&gm->m_playerStreak,
        &gm->m_playerDeathEffect,&gm->m_playerShipFire,&gm->m_playerColor,&gm->m_playerColor2,&gm->m_playerGlowColor};
}
Outfit outfit(GameManager* gm){
    Outfit current{};
    if(gm){auto fields=outfitFields(gm);for(size_t i=0;i<fields.size();++i)current[i]=int(*fields[i]);}
    return current;
}
bool ownsCosmetic(GameManager* gm,size_t i,int id){
    if(i<outfitTypes.size())return id<=0||gm->isIconUnlocked(id,outfitTypes[i]);
    return id<0||gm->isColorUnlocked(id,i==outfitTypes.size()+1?UnlockType::Col2:UnlockType::Col1);
}
int wardrobeAccount=-1;
int localAccount(){
    auto a=GJAccountManager::sharedState();return a?std::max(0,a->m_accountID):0;
}
std::string wardrobeKey(size_t i){
    return "wardrobe-"+std::to_string(wardrobeAccount)+"-"+std::to_string(i);
}
// A normal exit is not guaranteed on mobile. Commit changes during the
// garage action itself, without waiting for GD to save the account.
bool wardrobeDirty=false;
void writeWardrobe(std::string const& key,int value){
    if(mod()->getSavedValue<int>(key,-1)==value)return;
    mod()->setSavedValue(key,value);
    wardrobeDirty=true;
}
void flushWardrobe(){
    if(!wardrobeDirty)return;
    wardrobeDirty=false;
    if(!mod()->saveData().isOk()){
        wardrobeDirty=true;
        log::warn("Could not save the local garage. Retrying on the next change.");
    }
}
void rememberSelection(size_t i,int id){
    if(wardrobeAccount>=0)writeWardrobe(wardrobeKey(i),id);
}
constexpr size_t glowSlot=15,formSlot=16;
struct GarageLook {
    Outfit ids{};
    int glow=0,form=0;
};
GarageLook garageLook(GameManager* gm){
    return gm?GarageLook{outfit(gm),int(gm->m_playerGlow),int(gm->m_playerIconType)}:GarageLook{};
}
std::optional<GarageLook> lastGarage;
void restoreSelections(GameManager*);
struct OwnershipScope {
    unsigned depth=garageDepth;
    OwnershipScope(){garageDepth=0;}
    ~OwnershipScope(){garageDepth=depth;}
};
void captureChanges(GameManager* gm,GarageLook const& before){
    if(!gm||wardrobeAccount<0||wardrobeAccount!=localAccount())return;
    OwnershipScope real;
    auto current=garageLook(gm);
    for(size_t i=0;i<current.ids.size();++i){
        int id=current.ids[i];
        if(id==before.ids[i])continue;
        bool active=cosmetics.includes(cosmeticSlot(i));
        bool local=active&&!ownsCosmetic(gm,i,id);
        auto& pick=fitted[i];
        pick.change(before.ids[i],id,local);
        // Store the requested ID even if a temporary ownership check
        // returns true. Only the native save guard depends on ownership.
        rememberSelection(i,active?id:-1);
        writeWardrobe(wardrobeKey(i)+"-base",local?pick.original:-1);
    }
    if(current.glow!=before.glow)
        rememberSelection(glowSlot,cosmetics.includes(Cosmetics::Colours)?current.glow:-1);
    if(current.form!=before.form)
        rememberSelection(formSlot,current.form>=0&&current.form<9&&cosmetics.includes(current.form)?current.form:-1);
    lastGarage=current;
    flushWardrobe();
}
struct FitSelection {
    GameManager* gm=GameManager::sharedState();
    GarageLook before;
    GarageScope scope;
    FitSelection(){
        if(wardrobeAccount!=localAccount()){
            OwnershipScope real;restoreSelections(gm);
        }
        before=garageLook(gm);
    }
    ~FitSelection(){if(garageDepth==1)captureChanges(gm,before);}
};
void finishGarage(){
    auto gm=GameManager::sharedState();
    if(lastGarage&&gm)captureChanges(gm,*lastGarage);
    lastGarage.reset();
    flushWardrobe();
}
// Temporary equipment stays out of GD's save stream and account score updates.
struct NormalOutfit {
    GameManager* gm;
    unsigned depth=garageDepth;
    Outfit saved{};
    unsigned changed=0;
    static inline unsigned nesting=0;
    explicit NormalOutfit(GameManager* value,bool disabling=false):gm(value){
        garageDepth=0;
        if(++nesting!=1||!gm)return;
        auto fields=outfitFields(gm);
        for(size_t i=0;i<fields.size();++i){
            auto& pick=fitted[i];
            if(!pick.temporary||(disabling&&cosmetics.includes(cosmeticSlot(i))))continue;
            int id=int(*fields[i]);
            int actual=pick.normal(id,ownsCosmetic(gm,i,id));
            if(!pick.temporary)continue;
            *fields[i]=actual;
            if(disabling)pick.temporary=false;
            else{changed|=1u<<i;saved[i]=id;}
        }
    }
    ~NormalOutfit(){
        if(changed){
            auto fields=outfitFields(gm);
            for(size_t i=0;i<fields.size();++i)if(changed&(1u<<i))*fields[i]=saved[i];
        }
        --nesting;garageDepth=depth;
    }
};
bool validOutfitID(GameManager* gm,size_t slot,int id){
    if(id<0)return false;
    if(slot>=outfitTypes.size())return id<=106;
    if(!id)return slot>=9;
    return id<=gm->countForType(outfitTypes[slot]);
}
// Repeat this at scene boundaries. GD may validate an outfit between
// loading the menu and creating the actual player.
void restoreSelections(GameManager* gm){
    if(!gm||NormalOutfit::nesting||garageDepth)return;
    loadCosmetics();
    auto fields=outfitFields(gm);
    int account=localAccount();
    if(account!=wardrobeAccount){
        for(size_t i=0;i<fields.size();++i){
            auto& pick=fitted[i];
            if(pick.temporary&&int(*fields[i])==pick.local&&!ownsCosmetic(gm,i,pick.local))
                *fields[i]=pick.original;
        }
        fitted={};lastGarage.reset();wardrobeAccount=account;
    }
    for(size_t i=0;i<fields.size();++i){
        if(!cosmetics.includes(cosmeticSlot(i)))continue;
        int id=mod()->getSavedValue<int>(wardrobeKey(i),-1);
        if(!validOutfitID(gm,i,id))continue;
        auto& pick=fitted[i];int current=int(*fields[i]);
        if(ownsCosmetic(gm,i,id)){
            pick.temporary=false;
        }else if(current!=id){
            pick.change(current,id,true);
        }else if(!pick.temporary||pick.local!=id){
            // An earlier scene may already have applied the borrowed icon.
            // Never use that same unearned icon as the native save fallback.
            int base=mod()->getSavedValue<int>(wardrobeKey(i)+"-base",-1);
            if(!validOutfitID(gm,i,base)||!ownsCosmetic(gm,i,base)||base==id)
                base=i<outfitTypes.size()?1:0;
            pick={base,id,true};
        }
        if(current!=id)*fields[i]=id;
    }
    int glow=mod()->getSavedValue<int>(wardrobeKey(glowSlot),-1);
    if((glow==0||glow==1)&&cosmetics.includes(Cosmetics::Colours))gm->m_playerGlow=glow!=0;
    int form=mod()->getSavedValue<int>(wardrobeKey(formSlot),-1);
    if(form>=0&&form<9&&cosmetics.includes(form))gm->m_playerIconType=IconType(form);
    if(lastGarage)lastGarage=garageLook(gm);
}
void setCosmeticAccess(int id){
    loadCosmetics();
    auto gm=GameManager::sharedState();
    if(wardrobeAccount!=localAccount())restoreSelections(gm);
    if(id==Cosmetics::Count)cosmetics.bits=0;
    else cosmetics.toggle(id);
    writeWardrobe("local-cosmetics",int(cosmetics.bits));
    {NormalOutfit restore(gm,true);}
    if(id==Cosmetics::Count){
        for(size_t i=0;i<=formSlot;++i){
            rememberSelection(i,-1);
            if(i<fitted.size())writeWardrobe(wardrobeKey(i)+"-base",-1);
        }
    }
    restoreSelections(gm);
    flushWardrobe();
}
