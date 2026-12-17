#pragma once
// Exercise the same selection/save scopes used by the game. A simulated
// process death discards all changes that have not reached saveData().
namespace garage_test {
namespace hx=hypermenu::hx;
namespace geode {using SeedValueRSV=int;}
namespace log {inline void warn(char const*){}}
struct Settings {
    std::map<std::string,int> ram,disk;
    int writes=0;
    bool fail=false;
    template<class T>T getSavedValue(std::string key,T fallback){
        return ram.count(key)?ram.at(key):fallback;
    }
    void setSavedValue(std::string key,int value){ram[key]=value;}
    struct Result {bool success;bool isOk()const{return success;}};
    Result saveData(){if(fail)return {false};++writes;disk=ram;return {true};}
};
inline Settings* mod(){static Settings data;return &data;}
enum class IconType{Cube,Ship,Ball,Ufo,Wave,Robot,Spider,Swing,Jetpack,Special=99,DeathEffect=98,ShipFire=101};
enum class UnlockType{Col1,Col2};
struct GJAccountManager {
    int m_accountID=401;
    static GJAccountManager* sharedState(){static GJAccountManager a;return &a;}
};
struct GameManager {
    int m_playerFrame=1,m_playerShip=1,m_playerBall=1,m_playerBird=1,m_playerDart=1;
    int m_playerRobot=1,m_playerSpider=1,m_playerSwing=1,m_playerJetpack=1,m_playerStreak=1;
    int m_playerDeathEffect=1,m_playerShipFire=1,m_playerColor=1,m_playerColor2=1,m_playerGlowColor=1;
    bool m_playerGlow=false;
    IconType m_playerIconType=IconType::Cube;
    int newlyEarned=1;
    bool isIconUnlocked(int id,IconType){return id==1||id==newlyEarned;}
    bool isColorUnlocked(int id,UnlockType){return id==1||id==newlyEarned;}
    int countForType(IconType){return 100;}
    static GameManager* sharedState(){static GameManager game;return &game;}
};
#include "../src/cosmetics.inc"

inline int exercise(){
    auto gm=GameManager::sharedState();
    auto account=GJAccountManager::sharedState();
    Outfit original=outfit(gm);
    auto restart=[&](){
        mod()->ram=mod()->disk;
        *gm={};cosmeticsLoaded=false;cosmetics={};fitted={};wardrobeAccount=-1;
        lastGarage.reset();wardrobeDirty=false;
        restoreSelections(gm);
    };
    for(int slot=0;slot<Cosmetics::Count;++slot){
        *mod()={};restart();
        setCosmeticAccess(slot);
        auto fields=outfitFields(gm);
        {FitSelection selecting;
            for(size_t i=0;i<fields.size();++i)if(cosmetics.includes(cosmeticSlot(i)))
                *fields[i]=int(i)+3;
        }
        auto requested=outfit(gm);
        CHECK(requested!=original);
        restart();
        CHECK(outfit(gm)==requested);
        {NormalOutfit saved(gm);
            CHECK(outfit(gm)==original);
            NormalOutfit nested(gm);CHECK(outfit(gm)==original);
        }
        CHECK(outfit(gm)==requested);
        auto writes=mod()->writes;
        *gm={};restoreSelections(gm);restoreSelections(gm);
        CHECK(outfit(gm)==requested&&mod()->writes==writes);
        ++account->m_accountID;restoreSelections(gm);CHECK(outfit(gm)==original);
        --account->m_accountID;restoreSelections(gm);CHECK(outfit(gm)==requested);
        setCosmeticAccess(slot);restart();CHECK(outfit(gm)==original);
        setCosmeticAccess(slot);CHECK(outfit(gm)==requested);
        setCosmeticAccess(Cosmetics::Count);restart();
        setCosmeticAccess(slot);CHECK(outfit(gm)==original);
    }
    *mod()={};restart();setCosmeticAccess(Cosmetics::Everything);
    {FitSelection first;gm->m_playerFrame=32;}
    {FitSelection second;gm->m_playerFrame=48;gm->m_playerColor=0;
        gm->m_playerGlow=true;gm->m_playerIconType=IconType::Ball;}
    restart();
    CHECK(gm->m_playerFrame==48&&gm->m_playerColor==0&&gm->m_playerGlow&&gm->m_playerIconType==IconType::Ball);
    {NormalOutfit saving(gm);CHECK(gm->m_playerFrame==1&&gm->m_playerColor==1);}
    // An internal garage setup may temporarily reset an ID.
    {GarageScope setup;FitSelection callback;gm->m_playerFrame=1;}
    restoreSelections(gm);CHECK(gm->m_playerFrame==48);
    lastGarage=garageLook(gm);gm->m_playerShipFire=4;finishGarage();restart();
    CHECK(gm->m_playerShipFire==4);
    gm->newlyEarned=48;
    {NormalOutfit earned(gm);CHECK(gm->m_playerFrame==48);}
    setCosmeticAccess(Cosmetics::Everything);CHECK(gm->m_playerFrame==48);
    setCosmeticAccess(Cosmetics::Everything);
    {FitSelection owned;gm->m_playerFrame=1;}
    restart();CHECK(gm->m_playerFrame==1);
    mod()->fail=true;
    {FitSelection selecting;gm->m_playerShip=42;}
    CHECK(wardrobeDirty);mod()->fail=false;finishGarage();restart();
    CHECK(gm->m_playerShip==42);
    // Old saved-value keys remain readable, malformed IDs never reach GD.
    mod()->disk[wardrobeKey(0)]=70;mod()->disk[wardrobeKey(1)]=101;
    mod()->disk[wardrobeKey(13)]=107;
    restart();CHECK(gm->m_playerFrame==70&&gm->m_playerShip==1&&gm->m_playerColor2==1);
    account->m_accountID=0;restart();CHECK(gm->m_playerFrame==1);
    {FitSelection selecting;gm->m_playerFrame=77;}
    restart();CHECK(gm->m_playerFrame==77);
    std::cout<<"Garage cold starts, nested saves, delayed selections, account changes and reset passed\n";
    return 0;
}
}
