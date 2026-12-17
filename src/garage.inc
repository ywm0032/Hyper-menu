class $modify(HyperCosmeticChecks,GameManager){
    bool isIconUnlocked(int id,IconType type){
        if(garageDepth&&id>0&&cosmetics.includes(Cosmetics::icon(int(type))))return true;
        return GameManager::isIconUnlocked(id,type);
    }
    bool isColorUnlocked(int id,UnlockType type){
        if(garageDepth&&id>=0&&(type==UnlockType::Col1||type==UnlockType::Col2)&&cosmetics.includes(Cosmetics::Colours))return true;
        return GameManager::isColorUnlocked(id,type);
    }
    void encodeDataTo(DS_Dictionary* dict){
        NormalOutfit normal(this);
        GameManager::encodeDataTo(dict);
    }
};
class $modify(HyperColourChoices,CharacterColorPage){
    bool init(){restoreSelections(GameManager::sharedState());GarageScope scope;return CharacterColorPage::init();}
    void createColorMenu(){GarageScope scope;CharacterColorPage::createColorMenu();}
    void onMode(CCObject* sender){FitSelection select;CharacterColorPage::onMode(sender);}
    void onPlayerColor(CCObject* sender){FitSelection select;CharacterColorPage::onPlayerColor(sender);}
    void onClose(CCObject* sender){FitSelection select;CharacterColorPage::onClose(sender);}
};
class $modify(HyperGJGarageLayer,GJGarageLayer){
    bool init(){
        auto gm=GameManager::sharedState();restoreSelections(gm);
        {GarageScope scope;if(!GJGarageLayer::init())return false;}
        restoreSelections(gm);lastGarage=garageLook(gm);
        iconShelf.load();garageCube(this);addOrb(this,"browse");return true;
    }
    void onToggleItem(CCObject* sender){FitSelection select;GJGarageLayer::onToggleItem(sender);}
    void onBack(CCObject* sender){finishGarage();GJGarageLayer::onBack(sender);}
    void setupPage(int page,IconType type){GarageScope scope;GJGarageLayer::setupPage(page,type);}
    void setupSpecialPage(){GarageScope scope;GJGarageLayer::setupSpecialPage();}
    void onSelectTab(CCObject* sender){
        showStaticCube(m_playerObject,nullptr);
        {FitSelection select;GJGarageLayer::onSelectTab(sender);}
        garageCube(this);
    }
    void onSelect(CCObject* sender){
        showStaticCube(m_playerObject,nullptr);
        auto gm=GameManager::sharedState();
        int before=gm?int(gm->m_playerFrame):0;
        {
            FitSelection select;GJGarageLayer::onSelect(sender);
            if(garageDepth==1&&gm&&before!=int(gm->m_playerFrame)&&iconShelf.worn)
                iconShelf.wear(std::nullopt);
        }
        garageCube(this);
    }
    void onSpecial(CCObject* sender){FitSelection select;GJGarageLayer::onSpecial(sender);}
};

// Decode only posts delivered to their author's profile. Level comments
// and leaderboard rows can display an existing association, never create it.
class $modify(HyperProfileArt,ProfilePage){
    void loadPageFromUserInfo(GJUserScore* score){
        ProfilePage::loadPageFromUserInfo(score);
        iconShelf.load();drawProfileCube(this);
    }
    void setupCommentsBrowser(CCArray* comments){
        if(m_accountID>0&&m_page==0){
            iconShelf.friends.clear(m_accountID);
            if(comments)for(auto item:CCArrayExt<GJComment>(comments)){
                if(!item)continue;
                iconShelf.friends.read(m_accountID,item->m_accountID,item->m_commentID,item->m_commentString,
                    item->m_commentDeleted||item->m_isSpam);
            }
        }
        ProfilePage::setupCommentsBrowser(comments);
        drawProfileCube(this);
    }
};
class $modify(HyperScoreArt,GJScoreCell){
    void loadFromScore(GJUserScore* score){
        if(m_mainLayer&&m_mainLayer->getChildrenCount())showStaticCube(rowPlayer(m_mainLayer),nullptr);
        GJScoreCell::loadFromScore(score);
        drawRowCube(m_mainLayer,score);
    }
};
class $modify(HyperCommentArt,CommentCell){
    void loadFromComment(GJComment* comment){
        if(m_mainLayer&&m_mainLayer->getChildrenCount())showStaticCube(rowPlayer(m_mainLayer),nullptr);
        CommentCell::loadFromComment(comment);
        if(comment)drawRowCube(m_mainLayer,comment->m_userScore);
    }
};
