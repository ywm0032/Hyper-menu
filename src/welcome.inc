constexpr char GUIDE_ID[]="ywm0032.hyper-menu/welcome";
class WelcomeGuide final:public CCLayer {
    static constexpr float pitch=380;
    CCNodeRGBA *root=nullptr,*header=nullptr,*cards=nullptr;
    CCNode *title=nullptr,*name=nullptr,*back=nullptr,*next=nullptr,*done=nullptr;
    CCSprite *dim=nullptr,*glow=nullptr;
    std::array<CCNode*,hx::guideCount> pages{},dots{};
    using Stage=hx::WelcomeStage;
    hx::WelcomeFlow flow;
    Stage downStage=Stage::Greeting;
    CCNodeRGBA *emblem=nullptr,*notice=nullptr,*noticeFace=nullptr,*tourBar=nullptr;
    std::array<CCNodeRGBA*,3> riskLines{};
    std::string username;
    float transition=0;
    bool replay=false;
    static constexpr float dotStart=150;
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
        auto viewport=RailViewport::create(CCRect(36,58,368,104));
        if(!viewport)return;
        cards->addChild(viewport);
        struct Page {char const *icon,*topic,*heading,*first,*second,*example;};
        static const Page content[]={
            {"hm-bolt.png"_spr,"GETTING STARTED","One H, wherever you play",
             "Tap H to open the menu. Drag it once to move it across pages.",
             "Hold a tool name for settings. Tap its star to save a favourite.",
             "Swipe this card or tap a dot below to jump to a topic."},
            {"hm-shield.png"_spr,"PRACTICE","Know when a run stays local",
             "Start in Practice. Open Cheats, then Safety to see active tools.",
             "Safe Mode reasons shows what protects the current attempt.",
             "Restart with assists off before trying for a record."},
            {"hm-palette.png"_spr,"COSMETICS","Try a new look",
             "In Cheats, open Cosmetics. Enable one form, then visit the garage.",
             "Unlock All Icons covers player forms. Unlock Everything adds effects.",
             "Reset All restores your earned selections."},
            {"hm-activity.png"_spr,"SHOW TOUCHES","Test a touch before playing",
             "In Cheats, choose Universal and hold Show Touches.",
             "Press and drag in the preview. Try a ring, a timer and a tapered trail.",
             "Save a preset to bring back your whole style."},
            {"hm-type.png"_spr,"FORMATTING","Create your first label",
             "Open Formatting, choose Labels, then tap + and Custom label.",
             "Type the example below. Use Transform to set the screen anchor.",
             "FPS {fps:0}    /    {progress:0.0}%"},
            {"hm-code.png"_spr,"HYPER STUDIO","From design to code",
             "Place a label in Design and connect an event in Logic.",
             "Open that item in Project Code and edit its text line. Try this one.",
             "text Attempt {attempt}   /   {level.name}"},
            {"hm-ruler.png"_spr,"EDITOR TOOLS","Preview a layout",
             "Open H inside the level editor and choose the ruler.",
             "Select a few objects, preview a layout, then apply it or go back.",
             "Make a local backup before editing a large selection."},
            {"hm-book.png"_spr,"WHAT COMES NEXT","Keep exploring",
             "The book has searchable guides, examples and bookmarks.",
             "The free Community Catalogue is planned for v1.50.",
             "Replay this tour in Settings under Profile."}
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
            dots[i]=asset(cards,"hm-dot.png"_spr,dotStart+i*20.f,34,6,6,white,255,3);
        }
        back=button(cards,"Back",81,34,82,false);
        next=button(cards,"Next",359,34,82,true);
        done=button(cards,"Finish",359,34,82,true);
        layout();
    }
    void layout(){
        for(int i=0;i<hx::guideCount;++i){
            float delta=i-slides.position;
            if(!pages[i])continue;
            pages[i]->setVisible(std::abs(delta)<1.01f);
            pages[i]->setPositionX(220+pitch*delta);
            if(auto dot=static_cast<CCSprite*>(dots[i])){
                bool on=i==int(std::round(slides.position));
                dot->setColor(on?tint(accent()):muted);
                float s=(on?8.f:5.f)/std::max(1.f,dot->getContentSize().width);dot->setScale(s);
            }
        }
        if(!back)return;
        back->setVisible(slides.page>0);
        done->setVisible(slides.page==hx::guideCount-1);
        next->setVisible(slides.page!=hx::guideCount-1);
    }
    void showNotice(){
        if(noticeFace)noticeFace->removeFromParent();
        noticeFace=group(notice);
        riskLines={};
        auto stage=flow.stage;
        if(stage==Stage::Warning){
            roundedAsset(noticeFace,"hm-panel.png"_spr,0,0,374,215,13,white,0);
            asset(noticeFace,"hm-warning.png"_spr,0,85,26,26,{255,196,95});
            text(noticeFace,"Before you use Hyper Menu",0,61,14,white,false,343,true);
            text(noticeFace,"This mod menu was made by AI. It may contain mistakes.",0,44,9.7f,white,false,338);
            auto risk=[&](int i,char const* icon,char const* titleText,char const* body){
                auto row=riskLines[i]=group(noticeFace,0,21-26*i);
                asset(row,icon,-155,0,14,14,purple);
                text(row,titleText,-140,4.7f,8.8f,white,true,306,true);
                text(row,body,-140,-5.5f,8.2f,muted,true,306);
            };
            risk(0,"hm-bug.png"_spr,"Crashes and conflicts","Other mods or game updates may cause stuttering, freezes or crashes.");
            risk(1,"hm-save.png"_spr,"Lost progress","Back up your levels and saves. A crash can undo recent changes.");
            risk(2,"hm-shield.png"_spr,"Account risk","Using cheats online may lead to removed records or an account ban.");
            text(noticeFace,"By choosing Agree, you acknowledge and accept these risks.",0,-55,8.5f,white,false,340,true);
            button(noticeFace,"Uninstall",-85,-83,159,false);
            button(noticeFace,"Agree",85,-83,159,true);
            return;
        }
        bool confirm=stage==Stage::Confirm,removed=stage==Stage::Removed;
        roundedAsset(noticeFace,"hm-panel.png"_spr,0,0,346,154,12,white,0);
        asset(noticeFace,removed?"hm-check.png"_spr:confirm?"hm-trash.png"_spr:"hm-warning.png"_spr,0,50,20,20,purple);
        text(noticeFace,confirm?"Uninstall Hyper Menu?":removed?"Hyper Menu removed":"Could not uninstall",0,23,14,white,false,312,true);
        text(noticeFace,confirm?"Geode will remove Hyper Menu and keep your saved projects.":
             removed?"Your settings and projects are still on this device.":"The mod file could not be removed.",0,0,9,white,false,312);
        text(noticeFace,stage==Stage::Failed?"Restart, then use the Geode mod manager to try again.":
             "Restart Geometry Dash to finish unloading the mod.",0,-16,8.7f,muted,false,310);
        if(confirm){button(noticeFace,"Cancel",-79,-48,142,false);button(noticeFace,"Uninstall",79,-48,142,true);}
        else button(noticeFace,removed?"Close":"Back",0,-48,150,true);
    }
    void revealGuide(){
        flow.agree();
        if(!flow.reading())return;
        mod()->setSavedValue("welcome-risk-acknowledged",true);
        transition=reduced?1:0;
        makeCards();introToTour();
    }
    void introToTour(){
        float t=hx::easeGuide(transition);
        notice->setOpacity(GLubyte(255*(1-hx::easeGuide(transition*2))));
        notice->setScale(1-.045f*t);notice->setVisible(transition<.51f);
        float show=hx::easeGuide((transition-.26f)/.74f);
        header->setOpacity(GLubyte(255*show));header->setPositionY(199+8*show);
        tourBar->setOpacity(GLubyte(255*show));
        cards->setPositionY(-12*(1-show));cards->setOpacity(GLubyte(255*show));
    }
    void animate(){
        auto f=hx::welcomeFrame(age,characters,reduced);
        if(dim)dim->setOpacity(GLubyte(234*f.shade));
        if(glow)glow->setOpacity(GLubyte(250*f.glow));
        auto launch=hx::easeGuide((age-.15f)/.61f);
        emblem->setScale(.66f+.34f*launch+.08f*std::sin(launch*3.141593f));
        emblem->setPositionY(145+23*launch+17*f.rise);
        emblem->setOpacity(GLubyte(255*launch*(1-f.rise)));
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
        header->setOpacity(GLubyte(255*(1-hx::easeGuide(f.rise*1.35f))));
        float entry=hx::easeGuide((f.content-.13f)/.87f);
        notice->setPositionY(112.5f+10*entry);
        notice->setScale(.95f+.05f*entry);
        notice->setOpacity(GLubyte(255*entry));
        for(int i=0;i<3;++i)if(auto row=riskLines[i]){
            float r=hx::easeGuide((entry-.11f*i)/.78f);
            row->setOpacity(GLubyte(255*r));row->setPositionX(-8*(1-r));
        }
        ready=f.ready();
        if(ready)flow.reveal();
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
        emblem=group(root,220,168);
        brand(emblem,0,0,1.74f);
        text(emblem,"Tap to continue",0,-108,8,muted,false,140);
        tourBar=group(root);tourBar->setOpacity(0);
        brand(tourBar,35,220,1.04f);
        button(tourBar,"Skip",396,220,48,false);
        notice=group(root,220,122.5f);
        showNotice();
        username=gdUsername();characters=hypermenu::studio::codepoints(username);
        reduced=quietMotion()||!lab.menu.yes("animate",true);
        animate();
    }
    void finish(){
        if(closing)return;
        closing=true;current=nullptr;
        if(flow.reading())mod()->setSavedValue("welcome-finished",true);
        if(reduced)removeFromParent();
    }
    void select(int page){slides.select(page,reduced);layout();}
public:
    static void show(CCScene* scene){
        if(!scene||scene->getChildByID(GUIDE_ID)||mod()->isUninstalled())return;
        auto size=CCDirector::sharedDirector()->getWinSize();
        if(!(size.width>0&&size.height>0))return;
        auto guide=new WelcomeGuide;
        if(!guide->init()){delete guide;return;}
        guide->autorelease();guide->setID(GUIDE_ID);
        guide->replay=scene->getChildByID(PANEL_ID)!=nullptr;
        guide->build();
        guide->setTouchEnabled(true);guide->setKeypadEnabled(true);
        scene->addChild(guide,29000);guide->scheduleUpdate();
    }
    void registerWithTouchDispatcher()override{
        CCDirector::sharedDirector()->getTouchDispatcher()->addTargetedDelegate(this,-3300,true);
    }
    void update(float dt)override{
        if(!std::isfinite(dt)||dt<=0)return;
        if(closing){
            fade+=dt;
            if(fade>=.23f){removeFromParent();return;}
            static_cast<CCNodeRGBA*>(root->getParent())->setOpacity(GLubyte(255*(1-hx::easeGuide(fade/.23f))));
            return;
        }
        if(!ready){age+=std::clamp(dt,0.f,.12f);animate();}
        else if(flow.reading()){
            if(transition<1){transition=std::min(1.f,transition+dt/.48f);introToTour();}
            else if(slides.advance(dt))layout();
        }
    }
    bool ccTouchBegan(CCTouch* t,CCEvent*)override{
        if(current||closing||(flow.reading()&&transition<1))return true;
        downStage=flow.stage;
        start=root->convertToNodeSpace(t->getLocation());pressed=nowSeconds();current=t;
        swiping=flow.reading()&&start.y>=56&&start.y<170;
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
        if(std::hypot(x,y)>10||downStage!=flow.stage)return;
        if(!ready){age=10;animate();return;}
        if(!flow.reading()){
            auto tapped=[&](float cx,float cy,float w){
                auto r=CCRect(cx-w/2,cy-13,w,26);
                return r.containsPoint(start)&&r.containsPoint(end);
            };
            if(flow.stage==Stage::Warning){
                if(tapped(135,39.5f,159)){flow.ask();showNotice();}
                else if(tapped(305,39.5f,159))revealGuide();
            }else if(flow.stage==Stage::Confirm){
                if(tapped(141,74.5f,142)){flow.cancel();showNotice();}
                else if(tapped(299,74.5f,142)){
                    auto result=mod()->uninstall(false);
                    flow.outcome(result.isOk());
                    if(result.isOk()){
                        mod()->setSavedValue("welcome-risk-acknowledged",false);
                        mod()->setSavedValue("welcome-finished",false);
                    }
                    showNotice();
                }
            }else if(tapped(220,74.5f,150)){
                if(flow.stage==Stage::Removed)finish();
                else{flow.cancel();showNotice();}
            }
            return;
        }
        if(CCRect(368,205,56,30).containsPoint(end)){finish();return;}
        if(std::abs(end.y-34)>16)return;
        if(std::abs(end.x-81)<43&&slides.page>0)select(slides.page-1);
        else if(std::abs(end.x-359)<43){
            if(slides.page==hx::guideCount-1)finish();else select(slides.page+1);
        }else if(end.x>=dotStart-10&&end.x<dotStart+150)select(int((end.x-dotStart+10)/20));
    }
    void ccTouchCancelled(CCTouch* t,CCEvent*)override{
        if(t==current){current=nullptr;if(swiping)select(slides.page);}
    }
    void keyBackClicked()override{
        if(closing)return;
        current=nullptr;swiping=false;
        if(!ready){age=10;animate();return;}
        if(flow.stage==Stage::Confirm||flow.stage==Stage::Failed){flow.cancel();showNotice();return;}
        if(flow.stage==Stage::Warning){if(replay)finish();return;}
        if(flow.reading()&&slides.page>0)select(slides.page-1);else finish();
    }
};
// A scene-owned timer never takes input while the main menu is loading.
class WelcomeDelay final:public CCNode {
    float wait=0;
public:
    static void offer(MenuLayer* layer){
        if(mod()->isUninstalled()||(flag("welcome-finished")&&flag("welcome-risk-acknowledged")))return;
        auto timer=new WelcomeDelay;
        if(!timer->init()){delete timer;return;}
        timer->autorelease();layer->addChild(timer);timer->scheduleUpdate();
    }
    void update(float dt)override{
        auto scene=CCDirector::sharedDirector()->getRunningScene();
        if(!scene||!getParent()||getParent()->getParent()!=scene)return;
        if(scene->getChildByID(PANEL_ID)||scene->getChildByID(GUIDE_ID)){wait=0;return;}
        if((wait+=std::min(dt,.1f))<2.f)return;
        if(!flag("welcome-finished")||!flag("welcome-risk-acknowledged"))WelcomeGuide::show(scene);
        removeFromParent();
    }
};
