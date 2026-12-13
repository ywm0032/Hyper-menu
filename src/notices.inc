enum class Notice { Success, Info, Warning, Error };
// Scene ownership prevents a stale timer touching the next scene. Only the newest
// status is shown, so rapid toggles don't build a queue across the screen.
class StatusToast final:public CCLayerRGBA {
    CCDrawNode* timeBar=nullptr;
    ccColor4F lineColor{};
    float age=0,life=2.6f,base=0,half=0;
    CCTouch* finger=nullptr;
    CCPoint down{};
    bool reduced=false;
    bool contains(CCPoint p)const{
        float dx=std::max(0.f,std::abs(p.x)-half+8),dy=std::max(0.f,std::abs(p.y)-8);
        return dx*dx+dy*dy<=64;
    }
    void progress(float part){
        timeBar->clear();
        if(part<=0)return;
        // The left edge meets the actual corner. Clip only the moving edge at the right.
        constexpr float bottom=.30f,top=1.58f;
        float lo=half-hypermenu::cornerInset(8,bottom),hi=half-hypermenu::cornerInset(8,top);
        float end=std::lerp(-hi,hi,part);
        if(end<=-lo){
            float t=(end+hi)/(hi-lo);
            CCPoint tail[]={{-hi,top-16},{end,std::lerp(top,bottom,t)-16},{end,top-16}};
            timeBar->drawPolygon(tail,3,lineColor,0,{0,0,0,0});return;
        }
        CCPoint strip[]={{-lo,bottom-16},{std::min(end,lo),bottom-16},{end,top-16},{-hi,top-16}};
        timeBar->drawPolygon(strip,4,lineColor,0,{0,0,0,0});
    }
public:
    void registerWithTouchDispatcher()override{
        CCDirector::sharedDirector()->getTouchDispatcher()->addTargetedDelegate(this,-3100,true);
    }
    bool ccTouchBegan(CCTouch* t,CCEvent*)override{
        auto pos=t->getLocation();
        if(finger||!contains(convertToNodeSpace(pos)))return false;
        down=pos;finger=t;return true;
    }
    void ccTouchEnded(CCTouch* t,CCEvent*)override{
        if(finger!=t)return;
        finger=nullptr;auto p=t->getLocation();
        if(std::hypot(p.x-down.x,p.y-down.y)<10&&contains(convertToNodeSpace(p)))removeFromParent();
    }
    void ccTouchCancelled(CCTouch* t,CCEvent*)override{if(finger==t)finger=nullptr;}
    void update(float dt)override{
        age+=std::max(dt,0.f);
        if(age>=life){removeFromParent();return;}
        progress(hypermenu::toastRemaining(age,life));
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
        n->setContentSize({0,0});n->setAnchorPoint({0,0});n->setTouchEnabled(true);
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
        n->timeBar=CCDrawNode::create();n->addChild(n->timeBar,3);
        auto c=accents[i];n->half=w*.5f;n->lineColor=rgba(c.r/255.f,c.g/255.f,c.b/255.f,.96f);
        n->progress(1);
        if(!n->reduced)n->setOpacity(0);
        scene->addChild(n,30000);n->scheduleUpdate();
    }
};
void toast(std::string const& value,Notice kind=Notice::Success,float duration=noticeDuration){
    StatusToast::show(value,kind,duration);
}
