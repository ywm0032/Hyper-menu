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
    bool init(){GarageScope scope;return CharacterColorPage::init();}
    void createColorMenu(){GarageScope scope;CharacterColorPage::createColorMenu();}
    void onMode(CCObject* sender){GarageScope scope;CharacterColorPage::onMode(sender);}
    void onPlayerColor(CCObject* sender){FitSelection select;CharacterColorPage::onPlayerColor(sender);}
    void onClose(CCObject* sender){FitSelection select;CharacterColorPage::onClose(sender);}
};
class $modify(HyperGJGarageLayer,GJGarageLayer){
    bool init(){GarageScope scope;if(!GJGarageLayer::init())return false;addOrb(this,"browse");return true;}
    void setupPage(int page,IconType type){GarageScope scope;GJGarageLayer::setupPage(page,type);}
    void setupSpecialPage(){GarageScope scope;GJGarageLayer::setupSpecialPage();}
    void onSelectTab(CCObject* sender){GarageScope scope;GJGarageLayer::onSelectTab(sender);}
    void onSelect(CCObject* sender){FitSelection select;GJGarageLayer::onSelect(sender);}
    void onSpecial(CCObject* sender){FitSelection select;GJGarageLayer::onSpecial(sender);}
};
