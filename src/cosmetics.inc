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
void rememberSelection(size_t i,int id){
    if(wardrobeAccount>=0)mod()->setSavedValue(wardrobeKey(i),id);
}
struct FitSelection {
    GameManager* gm=GameManager::sharedState();
    Outfit before=outfit(gm);
    GarageScope scope;
    ~FitSelection(){
        if(!gm)return;
        auto current=outfit(gm);
        auto depth=garageDepth;garageDepth=0;
        for(size_t i=0;i<current.size();++i)if(current[i]!=before[i]){
            bool local=cosmetics.includes(cosmeticSlot(i))&&!ownsCosmetic(gm,i,current[i]);
            fitted[i].change(before[i],current[i],local);
            rememberSelection(i,local?current[i]:-1);
        }
        garageDepth=depth;
    }
};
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
// Reapply the user's local garage choices only after the game manager has
// loaded this account. GD still serialises the actual, earned loadout.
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
        fitted={};wardrobeAccount=account;
    }
    for(size_t i=0;i<fields.size();++i){
        if(!cosmetics.includes(cosmeticSlot(i)))continue;
        int id=mod()->getSavedValue<int>(wardrobeKey(i),-1);
        if(id<0)continue;
        if(i<outfitTypes.size()){
            if(id<1||id>gm->countForType(outfitTypes[i]))continue;
        }else if(id>106)continue;
        auto& pick=fitted[i];int current=int(*fields[i]);
        if(ownsCosmetic(gm,i,id)){
            // An earned selection no longer needs the local override.
            rememberSelection(i,-1);pick.temporary=false;
            if(current!=id)*fields[i]=id;
            continue;
        }
        if(current!=id){
            pick.change(current,id,true);
            *fields[i]=id;
        }
    }
}
void changeCosmetics(int id){
    loadCosmetics();
    if(id==Cosmetics::Count)cosmetics.bits=0;
    else cosmetics.toggle(id);
    mod()->setSavedValue("local-cosmetics",int(cosmetics.bits));
    auto gm=GameManager::sharedState();
    {NormalOutfit restore(gm,true);}
    restoreSelections(gm);
    if(id==Cosmetics::Count)for(size_t i=0;i<fitted.size();++i)rememberSelection(i,-1);
    auto scene=CCDirector::sharedDirector()->getRunningScene();
    auto garage=scene?scene->getChildByType<GJGarageLayer>(0):nullptr;
    if(garage&&!garage->m_hasClosed){
        GarageScope scope;
        if(garage->m_iconType==IconType::Special)garage->setupSpecialPage();
        else if(garage->m_iconPages.contains(garage->m_iconType))
            garage->setupPage(garage->m_iconPages.at(garage->m_iconType),garage->m_iconType);
        garage->updatePlayerColors();
    }
}
