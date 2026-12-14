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
void changeCosmetics(int id){
    loadCosmetics();
    if(id==Cosmetics::Count)cosmetics.bits=0;
    else cosmetics.toggle(id);
    mod()->setSavedValue("local-cosmetics",int(cosmetics.bits));
    {NormalOutfit restore(GameManager::sharedState(),true);}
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
