constexpr char GUIDE_ID[]="ywm0032.hyper-menu/welcome";
class WelcomeGuide final:public CCLayer {
    static constexpr float pitch=380;
    CCNodeRGBA *root=nullptr,*header=nullptr,*cards=nullptr;
    CCNode *title=nullptr,*name=nullptr,*back=nullptr,*next=nullptr,*done=nullptr;
    CCSprite *dim=nullptr,*glow=nullptr;
    std::array<CCNode*,hx::guideCount> pages{},dots{};
    std::string username;
    hx::GuidePages slides;
    size_t lastTitle=0,lastName=0,characters=0;
    float age=0,fade=0;
    bool reduced=false,ready=false,closing=false,swiping=false;
    CCTouch* current=nullptr;
    CCPoint start{};
    double pressed=0;
    CCNodeRGBA* group(CCNode* parent,float x=0,float y=0,int z=1){
        auto result=CCNodeRGBA::create();result->setCascadeOpacityEnabled(true);
        result->setPosition({x,y});parent->addChild(result,z);return result;
    }
    CCNode* button(CCNode* parent,std::string const& caption,float x,float y,float w,bool on){
        auto face=group(parent,x,y);
        roundedAsset(face,on?"hm-accent.png"_spr:"hm-button.png"_spr,0,0,w,24,7,on?tint(accent()):white);
        text(face,caption,0,0,9,white,false,w-10,true);return face;
    }
    void makeCards(){
        cards=group(root);cards->setOpacity(0);
        auto viewport=RailViewport::create(CCRect(36,58,368,104));cards->addChild(viewport);
        struct Page {char const *icon,*topic,*heading,*first,*second,*example;};
        static const Page content[]={
            {"hm-bolt.png"_spr,"CONTROLS","Make the menu yours",
             "Drag H to move it. Tap H to open Hyper Menu.",
             "Hold a tool name for settings. Tap its switch to toggle it.",
             "Tap the star beside a tool to save it to Favourites."},
            {"hm-type.png"_spr,"FORMATTING","Create your first label",
             "Open Formatting, choose Labels, then tap + and Custom label.",
             "Type a format below. Use Centre to align the label on screen.",
             "FPS {fps:0}    /    {progress:0.0}%"},
            {"hm-code.png"_spr,"HYPER STUDIO","Go from design to code",
             "Place a label in Design. Connect an event in Logic.",
             "Open the same item in Code and edit its HyperScript text line.",
             "text Attempt {attempt}   /   {level.name}"},
            {"hm-bag.png"_spr,"COMING IN v1.50","Community Catalogue",
             "Browse community cheats, extensions, HUDs and themes.",
             "The catalogue is planned for v1.50. Your projects stay local in v1.00.",
             "Replay this guide in Settings  /  Profile."}
        };
        static_assert(std::size(content)==hx::guideCount);
        for(int i=0;i<hx::guideCount;++i){
            auto card=group(viewport,220,110);pages[i]=card;
            auto const& page=content[i];
            roundedAsset(card,"hm-panel.png"_spr,0,0,364,102,11,white,0);
            asset(card,page.icon,-158,29,17,17,purple,255,3);
            text(card,page.topic,-140,30,7.7f,purple,true,220,true);
            text(card,std::to_string(i+1)+" / "+std::to_string(hx::guideCount),145,30,8,muted,false,42);
            text(card,page.heading,-166,11,12,white,true,332,true);
            text(card,page.first,-166,-5,8.8f,white,true,332);
            text(card,page.second,-166,-17,8.8f,muted,true,332);
            text(card,page.example,-166,-35,8.7f,purple,true,332,true);
            dots[i]=asset(cards,"hm-dot.png"_spr,190+i*20.f,34,6,6,white,255,3);
        }
        back=button(cards,"Back",81,34,82,false);
        next=button(cards,"Next",359,34,82,true);
        done=button(cards,"Finish",359,34,82,true);
        layout();
    }
    void layout(){
        for(int i=0;i<hx::guideCount;++i){
            float delta=i-slides.position;
            pages[i]->setVisible(std::abs(delta)<1.01f);
            pages[i]->setPositionX(220+pitch*delta);
            if(auto dot=static_cast<CCSprite*>(dots[i])){
                bool on=i==int(std::round(slides.position));
                dot->setColor(on?tint(accent()):muted);
                float s=(on?8.f:5.f)/std::max(1.f,dot->getContentSize().width);dot->setScale(s);
            }
        }
        back->setVisible(slides.page>0);
        done->setVisible(slides.page==hx::guideCount-1);
        next->setVisible(slides.page!=hx::guideCount-1);
    }
    void animate(){
        auto f=hx::welcomeFrame(age,characters,reduced);
        if(dim)dim->setOpacity(GLubyte(228*f.shade));
        if(glow)glow->setOpacity(GLubyte(250*f.glow));
        if(f.title!=lastTitle){
            if(title)title->removeFromParent();
            title=text(header,std::string(hx::greeting.substr(0,f.title)),0,0,19,white,false,346,true);
            lastTitle=f.title;
        }
        if(f.name!=lastName){
            if(name)name->removeFromParent();
            auto part=username.substr(0,hx::prefixLength(username,f.name));
            name=text(header,part,0,-24,17,purple,false,342,true);
            if(name&&part.size()==f.name)for(size_t i=0;i<f.name;++i){
                if(auto glyph=typeinfo_cast<CCSprite*>(name->getChildByTag(int(i)))){
                    float t=float(i)/std::max(1.f,float(characters)-1);
                    glyph->setColor({GLubyte(218-50*t),GLubyte(146-75*t),255});
                }
            }
            lastName=f.name;
        }
        header->setPositionY(123+84*f.rise);
        cards->setPositionY(-8*(1-f.content));cards->setOpacity(GLubyte(255*f.content));
        ready=f.ready();
    }
    void build(){
        auto screen=CCDirector::sharedDirector()->getWinSize();
        auto scale=std::min(screen.width/440,screen.height/245);
        auto centre=CCPoint(screen.width/2,screen.height/2);
        root=group(this);
        dim=asset(root,"hm-dim.png"_spr,centre.x,centre.y,screen.width,screen.height,white,0,0);
        if(!flag("no-glow")){
            float ratio=screen.width/screen.height;
            auto tex=ratio>2.1f?"hm-ambient-wide.png"_spr:ratio<1.65f?"hm-ambient-narrow.png"_spr:"hm-ambient.png"_spr;
            glow=asset(root,tex,centre.x,centre.y,screen.width,screen.height,tint(accent()),0,1);
            if(glow){
                auto src=glow->getTexture()->hasPremultipliedAlpha()?GL_ONE:GL_SRC_ALPHA;
                glow->setBlendFunc({GLenum(src),GL_ONE});
            }
        }
        auto backdrop=root;
        root=group(backdrop,centre.x-220*scale,centre.y-122.5f*scale,2);root->setScale(scale);
        header=group(root,220,123);
        brand(root,35,220,1.04f);
        button(root,"Skip",396,220,48,false);
        username=gdUsername();characters=hypermenu::studio::codepoints(username);
        reduced=quietMotion()||!lab.menu.yes("animate",true);
        makeCards();animate();
    }
    void finish(){
        if(closing)return;
        closing=true;current=nullptr;
        mod()->setSavedValue("welcome-finished",true);
        if(reduced)removeFromParent();
    }
    void select(int page){slides.select(page,reduced);layout();}
public:
    static void show(CCScene* scene){
        if(!scene||scene->getChildByID(GUIDE_ID))return;
        auto guide=new WelcomeGuide;
        if(!guide->init()){delete guide;return;}
        guide->autorelease();guide->setID(GUIDE_ID);guide->build();
        guide->setTouchEnabled(true);guide->setKeypadEnabled(true);
        scene->addChild(guide,29000);guide->scheduleUpdate();
    }
    void registerWithTouchDispatcher()override{
        CCDirector::sharedDirector()->getTouchDispatcher()->addTargetedDelegate(this,-3300,true);
    }
    void update(float dt)override{
        if(closing){
            fade+=dt;
            if(fade>=.23f){removeFromParent();return;}
            static_cast<CCNodeRGBA*>(root->getParent())->setOpacity(GLubyte(255*(1-hx::easeGuide(fade/.23f))));
            return;
        }
        if(!ready){age+=std::clamp(dt,0.f,.12f);animate();}
        else if(slides.advance(dt))layout();
    }
    bool ccTouchBegan(CCTouch* t,CCEvent*)override{
        if(current||closing)return true;
        start=root->convertToNodeSpace(t->getLocation());pressed=nowSeconds();current=t;
        swiping=ready&&start.y>=56&&start.y<170;
        if(swiping)slides.hold();
        return true;
    }
    void ccTouchMoved(CCTouch* t,CCEvent*)override{
        if(t!=current||!swiping)return;
        auto p=root->convertToNodeSpace(t->getLocation());
        slides.drag(p.x-start.x,pitch,reduced);layout();
    }
    void ccTouchEnded(CCTouch* t,CCEvent*)override{
        if(t!=current)return;
        current=nullptr;
        auto end=root->convertToNodeSpace(t->getLocation());
        float x=end.x-start.x,y=end.y-start.y;
        if(swiping){slides.release(x,y,float(nowSeconds()-pressed),pitch,reduced);layout();return;}
        if(std::hypot(x,y)>10)return;
        if(CCRect(368,205,56,30).containsPoint(end)){finish();return;}
        if(!ready){age=10;animate();return;}
        if(std::abs(end.y-34)>16)return;
        if(std::abs(end.x-81)<43&&slides.page>0)select(slides.page-1);
        else if(std::abs(end.x-359)<43){
            if(slides.page==hx::guideCount-1)finish();else select(slides.page+1);
        }else if(end.x>=180&&end.x<260)select(int((end.x-180)/20));
    }
    void ccTouchCancelled(CCTouch* t,CCEvent*)override{
        if(t==current){current=nullptr;if(swiping)select(slides.page);}
    }
    void keyBackClicked()override{
        if(ready&&slides.page>0)select(slides.page-1);else finish();
    }
};
// A scene-owned timer never takes input while the main menu is loading.
class WelcomeDelay final:public CCNode {
    float wait=0;
public:
    static void offer(MenuLayer* layer){
        if(flag("welcome-finished"))return;
        auto timer=new WelcomeDelay;
        if(!timer->init()){delete timer;return;}
        timer->autorelease();layer->addChild(timer);timer->scheduleUpdate();
    }
    void update(float dt)override{
        auto scene=CCDirector::sharedDirector()->getRunningScene();
        if(!scene||!getParent()||getParent()->getParent()!=scene)return;
        if(scene->getChildByID(PANEL_ID)||scene->getChildByID(GUIDE_ID)){wait=0;return;}
        if((wait+=std::min(dt,.1f))<2.f)return;
        if(!flag("welcome-finished"))WelcomeGuide::show(scene);
        removeFromParent();
    }
};
