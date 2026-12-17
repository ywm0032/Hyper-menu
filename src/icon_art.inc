// A design is a snapshot, separate from the four editable local slots. No
// Geode texture IDs, user-supplied URLs or GD unlock IDs are stored in it.
namespace pixel=hypermenu::icons;
struct IconShelf {
    int account=-1,revision=0;
    std::optional<pixel::Cube> worn;
    pixel::Gallery friends;
    std::string key(std::string suffix)const{
        return "cube-art-"+std::to_string(account)+"-"+suffix;
    }
    void load(){
        int id=localAccount();
        if(account==id)return;
        account=id;
        worn=pixel::decode(mod()->getSavedValue<std::string>(key("wear"),""));
        ++revision;
    }
    void wear(std::optional<pixel::Cube> next){
        if(worn==next)return;
        worn=next;++revision;
        mod()->setSavedValue(key("wear"),worn?pixel::encode(*worn):std::string{});
        wardrobeDirty=true;
        if(!garageDepth)flushWardrobe();
    }
    pixel::Cube const* lookup(int id)const{
        if(id<=0)return nullptr;
        if(id==account&&worn)return &*worn;
        return friends.get(id);
    }
} iconShelf;

constexpr char CUBE_ART[]="ywm0032.hyper-menu/cube-art";
CCSprite* makeCubeSprite(pixel::Cube const& cube){
    auto rgba8=cube.rgba();
    auto tex=new CCTexture2D;
    if(!tex->initWithData(rgba8.data(),kCCTexture2DPixelFormat_RGBA8888,16,16,CCSize(16,16))){
        tex->release();return nullptr;
    }
    tex->setAliasTexParameters();
    auto sprite=CCSprite::createWithTexture(tex);
    tex->release();
    if(sprite)sprite->setID(CUBE_ART);
    return sprite;
}
void alignCube(CCSprite* sprite,CCSprite* native){
    auto size=native->getContentSize(),target=sprite->getContentSize();
    sprite->setAnchorPoint(native->getAnchorPoint());
    sprite->setPosition(native->getPosition());
    sprite->setRotation(native->getRotation());
    sprite->setScaleX(native->getScaleX()*size.width/std::max(.01f,target.width));
    sprite->setScaleY(native->getScaleY()*size.height/std::max(.01f,target.height));
    sprite->setFlipX(native->isFlipX());sprite->setFlipY(native->isFlipY());
    sprite->setOpacity(native->getOpacity());
}
// Reuse one sprite per player across frames. RenderState restores the native
// parts immediately after drawing, including during transitions and portals.
CCSprite* wearableSprite(PlayerObject* player){
    auto native=player->m_iconSprite;
    if(!native||!native->isVisible()||native->getBatchNode()||!native->getParent())return nullptr;
    auto parent=native->getParent();
    auto art=static_cast<CCSprite*>(parent->getChildByID(CUBE_ART));
    if(art&&art->getTag()!=iconShelf.revision){art->removeFromParent();art=nullptr;}
    if(!art){
        art=makeCubeSprite(*iconShelf.worn);if(!art)return nullptr;
        art->setVisible(false);art->setTag(iconShelf.revision);
        parent->addChild(art,native->getZOrder());
    }
    alignCube(art,native);return art;
}

void showStaticCube(SimplePlayer* player,pixel::Cube const* design){
    if(!player)return;
    auto base=player->m_firstLayer;
    std::array<CCSprite*,5> layers{base,player->m_secondLayer,player->m_detailSprite,
                                    player->m_outlineSprite,player->m_birdDome};
    if(auto old=player->getChildByID(CUBE_ART)){
        int mask=old->getTag();
        for(int i=0;i<int(layers.size());++i)if(layers[i]&&(mask&(1<<i)))layers[i]->setVisible(true);
        old->removeFromParent();
    }
    if(!design||!base||base->getParent()!=player||!base->isVisible()||player->getBatchNode())return;
    auto sprite=makeCubeSprite(*design);if(!sprite)return;
    alignCube(sprite,base);
    int mask=0;
    for(int i=0;i<int(layers.size());++i)if(layers[i]&&layers[i]->isVisible()){
        mask|=1<<i;layers[i]->setVisible(false);
    }
    sprite->setTag(mask);player->addChild(sprite,base->getZOrder());
}
void garageCube(GJGarageLayer* garage){
    if(garage&&!garage->m_hasClosed)
        showStaticCube(garage->m_playerObject,garage->m_iconType==IconType::Cube&&iconShelf.worn?&*iconShelf.worn:nullptr);
}
void changeCosmetics(int id){
    setCosmeticAccess(id);
    auto scene=CCDirector::sharedDirector()->getRunningScene();
    auto garage=scene?scene->getChildByType<GJGarageLayer>(0):nullptr;
    if(garage&&!garage->m_hasClosed){
        GarageScope scope;
        if(garage->m_iconType==IconType::Special)garage->setupSpecialPage();
        else if(garage->m_iconPages.contains(garage->m_iconType))
            garage->setupPage(garage->m_iconPages.at(garage->m_iconType),garage->m_iconType);
        garage->updatePlayerColors();garageCube(garage);
    }
}
void refreshGarageArt(){
    auto scene=CCDirector::sharedDirector()->getRunningScene();
    if(scene)garageCube(scene->getChildByType<GJGarageLayer>(0));
}
SimplePlayer* rowPlayer(CCNode* root,int depth=3){
    if(!root)return nullptr;
    if(auto player=root->getChildByType<SimplePlayer>(0))return player;
    if(depth>0&&root->getChildrenCount())for(auto child:CCArrayExt<CCNode>(root->getChildren()))
        if(auto player=rowPlayer(child,depth-1))return player;
    return nullptr;
}
void drawProfileCube(ProfilePage* page){
    if(!page->m_mainLayer)return;
    auto menu=page->m_mainLayer->getChildByID("player-menu");
    auto button=menu?menu->getChildByID("player-icon"):nullptr;
    auto player=button?rowPlayer(button):rowPlayer(page->m_buttonMenu,1);
    auto design=page->m_ownProfile&&iconShelf.worn?&*iconShelf.worn:iconShelf.lookup(page->m_accountID);
    showStaticCube(player,design);
}
void drawRowCube(CCNode* layer,GJUserScore* score){
    if(!score||score->m_iconType!=IconType::Cube)return;
    if(auto design=iconShelf.lookup(score->m_accountID))showStaticCube(rowPlayer(layer),design);
}
