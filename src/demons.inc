constexpr char DEMON_OPTION[]="local-main-demons";
constexpr char DEMON_TRIAL[]="ywm0032.hyper-menu/main-demon-trial";
bool mainDemon(GJGameLevel* level){
    return level&&level->m_levelType==GJLevelType::Main&&hx::DemonAccess::cost(int(level->m_levelID))>0;
}
bool needsDemonTrial(GJGameLevel* level){
    if(!mainDemon(level)||!flag(DEMON_OPTION)||mod()->isUninstalled())return false;
    auto stats=GameStatsManager::sharedState();
    return stats&&hx::DemonAccess::needsPreview(int(level->m_levelID),true,true,
        stats->getStat("8"),level->m_requiredCoins,level->m_isUnlocked);
}
// LevelPage is recycled as the player swipes. Present the local choice only
// while GD lays out or opens that page. Never write to the coin counter.
struct MainDemonScope {
    static inline thread_local int current=0;
    GJGameLevel* level=nullptr;
    int required=0,previous=current;
    bool unlocked=false;
    explicit MainDemonScope(GJGameLevel* value){
        if(!needsDemonTrial(value))return;
        level=value;level->retain();
        current=int(level->m_levelID);
        required=level->m_requiredCoins;unlocked=level->m_isUnlocked;
        level->m_requiredCoins=0;level->m_isUnlocked=true;
    }
    MainDemonScope(MainDemonScope const&)=delete;
    ~MainDemonScope(){
        if(!level)return;
        level->m_requiredCoins=required;level->m_isUnlocked=unlocked;
        current=previous;level->release();
    }
};
// Keep the local result guard on this PlayLayer across pause, resets and a
// settings change mid-run. Both immediate and deferred loads use this path.
bool bindDemonTrial(PlayLayer* game){
    if(game->getChildByID(DEMON_TRIAL))return true;
    auto level=game->m_level;
    if(!mainDemon(level)||(MainDemonScope::current!=int(level->m_levelID)&&!needsDemonTrial(level)))return false;
    auto marker=CCNode::create();marker->setID(DEMON_TRIAL);game->addChild(marker);
    return true;
}
void setDemonAccess(bool enabled){
    mod()->setSavedValue(DEMON_OPTION,enabled);
    auto scene=CCDirector::sharedDirector()->getRunningScene();
    auto selector=scene?scene->getChildByType<LevelSelectLayer>(0):nullptr;
    auto scroll=selector?selector->m_scrollLayer:nullptr;
    if(!scroll||!scroll->m_pages)return;
    for(auto node:CCArrayExt<CCObject>(scroll->m_pages)){
        auto page=typeinfo_cast<LevelPage*>(node);
        if(!page||page->m_isBusy||!mainDemon(page->m_level))continue;
        Ref<GJGameLevel> keep(page->m_level);
        page->updateDynamicPage(page->m_level);
    }
}
