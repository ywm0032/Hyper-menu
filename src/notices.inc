enum class Notice { Success, Info, Warning, Error };
// Scene ownership prevents a stale timer touching the next scene. Only the newest
// status is shown, so rapid toggles don't build a queue across the screen.
class StatusToast final:public CCNodeRGBA {
    CCSprite* timeBar=nullptr;
    float age=0,life=2.6f,barScale=1,base=0;
    bool reduced=false;
public:
    void update(float dt)override{
        age+=std::max(dt,0.f);
        if(age>=life){removeFromParent();return;}
        if(timeBar)timeBar->setScaleX(barScale*hypermenu::toastRemaining(age,life));
        if(reduced)return;
        auto a=std::min({1.f,age/.23f,(life-age)/.19f});
        float t=1-(1-a)*(1-a)*(1-a);
        setOpacity(GLubyte(t*255));setPositionY(base+9*(1-t));
    }
    static void show(std::string const& value,Notice kind,float duration){
        auto scene=CCDirector::sharedDirector()->getRunningScene();
        if(!scene||value.empty())return;
        constexpr char id[]="ywm0032.hyper-menu/notice";
        if(auto old=scene->getChildByID(id))old->removeFromParent();
        auto n=new StatusToast;
        if(!n->init()){delete n;return;}
        n->autorelease();n->setID(id);n->setCascadeOpacityEnabled(true);
        n->life=std::clamp(duration,1.f,8.f);n->reduced=flag("motion")||flag("lab-quiet");
        const auto size=CCDirector::sharedDirector()->getWinSize();
        const float w=std::min(size.width-24,std::clamp(38.f+5.35f*value.size(),103.f,242.f));
        static const ccColor3B accents[]={{98,240,178},{194,158,255},{255,201,99},{255,120,142}};
        static const ccColor3B surfaces[]={{8,33,24},{26,15,42},{42,29,9},{44,13,23}};
        static const char* icons[]={"hm-success.png"_spr,"hm-info.png"_spr,"hm-warning.png"_spr,"hm-error.png"_spr};
        int i=int(kind);
        n->base=size.height-27;n->setPosition({size.width/2,n->base});
        asset(n,"hm-orb-halo.png"_spr,0,-3,w*1.45f,49,{0,0,0},115,0);
        roundedAsset(n,"hm-accent.png"_spr,0,0,w,32,8,surfaces[i],1);
        asset(n,icons[i],-w/2+15,1,15,15,accents[i],255,2);
        text(n,value,-w/2+27,1,10.1f,accents[i],true,w-37,true);
        if(auto line=asset(n,"hm-accent.png"_spr,-w/2+6,-14.6f,w-12,1.45f,accents[i],242,3)){
            line->setAnchorPoint({0,.5f});n->timeBar=line;n->barScale=line->getScaleX();
        }
        if(!n->reduced)n->setOpacity(0);
        scene->addChild(n,30000);n->scheduleUpdate();
    }
};
void toast(std::string const& value,Notice kind=Notice::Success,float duration=2.5f){
    StatusToast::show(value,kind,duration);
}
