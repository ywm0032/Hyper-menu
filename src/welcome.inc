#include "tour_sample.inc"
constexpr char GUIDE_ID[]="ywm0032.hyper-menu/welcome";
class WelcomeGuide final:public CCLayer {
    static constexpr float pitch=402;
    CCNodeRGBA *root=nullptr,*header=nullptr,*cards=nullptr;
    CCNode *cardStrip=nullptr,*back=nullptr,*next=nullptr,*done=nullptr;
    CCSprite *dim=nullptr,*glow=nullptr;
    std::array<CCNodeRGBA*,hx::guideCount> pages{};
    std::array<CCSprite*,hx::guideCount> dots{};
    std::array<TourSample*,hx::guideCount> samples{};
    CCNodeRGBA *progress=nullptr,*leftMark=nullptr,*rightMark=nullptr,*joinedMark=nullptr,*halo=nullptr,*hint=nullptr;
    ccColor3B tourAccent{};
    int activeSample=-1;
    using Stage=hx::WelcomeStage;
    hx::WelcomeFlow flow;
    Stage downStage=Stage::Greeting;
    CCNodeRGBA *emblem=nullptr,*notice=nullptr,*noticeFace=nullptr,*tourBar=nullptr;
    std::array<CCNodeRGBA*,3> riskLines{};
    float transition=0;
    bool replay=false;
    static constexpr float dotStart=150;
    hx::GuidePages slides;
    size_t characters=0;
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
    void makeCard(int i){
        if(!cardStrip||pages[i])return;
        struct Page {char const *icon,*topic,*heading,*first,*second,*third,*action,*path;};
        static const Page content[]={
            {"hm-bolt.png"_spr,"CONTROLS","Put H within reach",
             "Tap H to open the menu. Drag it to keep it","under your thumb across scenes. In H button",
             "settings, adjust the size, opacity or edge snap.","Drag the sample H.","Settings  /  H button"},
            {"hm-shield.png"_spr,"PRACTICE","Read a collision",
             "Test spikes, saws, blocks, slopes and moving","obstacles in the sandbox. Contact counts once",
             "per entry. Accuracy is time spent clear.","Drag the square into the spike.","Cheats  /  Practice  /  Collision Sandbox"},
            {"hm-palette.png"_spr,"COSMETICS","Build a look locally",
             "Choose a form and frame, mix two colours,","then try a trail or a death effect. Your preview",
             "is saved separately from your equipped items.","Tap the icon to cycle all nine forms.","Cheats  /  Cosmetics  /  Preview Studio"},
            {"hm-activity.png"_spr,"SHOW TOUCHES","See each finger separately",
             "Give press, hold and release their own colours.","Choose a shape or import an image, then add",
             "a timer and trail. Save the result in a preset.","Hold and drag on the pad with two fingers.","Cheats  /  Universal  /  Show Touches settings"},
            {"hm-type.png"_spr,"FORMATTING","Make a label react",
             "Create a Custom label and type a variable.","Suggestions follow your cursor. Try a condition",
             "that reads whether an input is being held.","Hold the tile to change its text and colour.","{if(input.held,'Held','Idle')}"},
            {"hm-code.png"_spr,"HYPER STUDIO","Connect code to a HUD",
             "Place a label in Design, link an event in Logic","and edit its text in Code. The braces insert",
             "a value each time the label is evaluated.","Tap to advance the example attempt.","Hyper Studio  /  Project Code"},
            {"hm-ruler.png"_spr,"EDITOR TOOLS","Check an alignment",
             "Open H in the level editor and select objects.","Centre Y puts their centres on one horizontal",
             "line. Review the preview before applying it.","Tap to compare the two arrangements.","Editor Tools  /  Align  /  Centre Y"},
            {"hm-book.png"_spr,"FIELD GUIDE","Take a label with you",
             "Copy this label into Formatting to show your","highest and average clicks per second. The",
             "book has more examples and bookmarks.","Tap Copy CPS label to use the example.","Settings  /  Profile  /  Replay guide"}
        };
        static_assert(std::size(content)==hx::guideCount);
        auto card=group(cardStrip,220,120);pages[i]=card;
        card->setVisible(false);
        auto const& page=content[i];
        roundedAsset(card,"hm-panel.png"_spr,0,0,392,144,11,white,0);
        asset(card,page.icon,-172,53,14,14,purple,255,3);
        text(card,page.topic,-159,53,8.7f,purple,true,144,true);
        text(card,std::to_string(i+1)+" / "+std::to_string(hx::guideCount),160,61,8.5f,muted,false,46);
        text(card,page.heading,-179,31,14,white,true,222,true);
        text(card,page.first,-179,10,9.7f,white,true,220);
        text(card,page.second,-179,-3,9.7f,white,true,220);
        text(card,page.third,-179,-16,9.7f,white,true,220);
        text(card,page.action,-179,-37,9.2f,purple,true,221,true);
        text(card,page.path,-179,-57,8.7f,muted,true,222);
        samples[i]=TourSample::make(card,static_cast<hx::TourTopic>(i));
    }
    void makeCards(){
        cards=group(root);cards->setOpacity(0);
        cardStrip=RailViewport::create(CCRect(22,47,396,146));
        if(!cardStrip)return;
        cards->addChild(cardStrip);
        for(int i=0;i<hx::guideCount;++i){
            dots[i]=asset(cards,"hm-dot.png"_spr,dotStart+i*20.f,25,6,6,white,255,3);
        }
        back=button(cards,"Back",81,25,82,false);
        next=button(cards,"Next",359,25,82,true);
        done=button(cards,"Finish",359,25,82,true);
        layout();
    }
    void layout(){
        int settled=slides.position==float(slides.page)&&!slides.moving?slides.page:-1;
        if(settled!=activeSample){
            if(activeSample>=0&&samples[activeSample])samples[activeSample]->deactivate();
            activeSample=settled;
        }
        if(progress)progress->setScaleX((slides.position+1)/hx::guideCount);
        for(int i=0;i<hx::guideCount;++i){
            const float delta=slides.offset(i);
            const float distance=std::min(1.f,std::abs(delta));
            if(distance<1){
                makeCard(i);
                if(pages[i]){
                    pages[i]->setPositionX(220+pitch*delta);
                    pages[i]->setVisible(true);
                }
            }else if(pages[i])pages[i]->setVisible(false);
            if(auto dot=dots[i]){
                bool on=distance<=.5f;
                dot->setColor(on?tourAccent:muted);
                dot->setScale((8.f-3.f*distance)/std::max(1.f,dot->getContentSize().width));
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
        auto stage=flow.notice();
        if(stage==Stage::Warning){
            roundedAsset(noticeFace,"hm-panel.png"_spr,0,0,374,215,13,white,0);
            asset(noticeFace,"hm-warning.png"_spr,0,85,26,26,{255,196,95});
            text(noticeFace,"Before you use Hyper Menu",0,61,14,white,false,343,true);
            text(noticeFace,"This mod menu was made by AI. It can contain bugs.",0,44,9.7f,white,false,338);
            auto risk=[&](int i,char const* icon,char const* titleText,char const* body){
                auto row=riskLines[i]=group(noticeFace,0,21-26*i);
                asset(row,icon,-155,0,14,14,purple);
                text(row,titleText,-140,5.2f,9.4f,white,true,306,true);
                text(row,body,-140,-5.7f,9.f,muted,true,306);
            };
            risk(0,"hm-bug.png"_spr,"Crashes and conflicts","Hyper Menu can conflict with other mods, freeze or close the game.");
            risk(1,"hm-save.png"_spr,"Lost edits or progress","A crash can lose unsaved work. Back up levels you want to keep.");
            risk(2,"hm-shield.png"_spr,"Leaderboard records","Assisted runs may be rejected. Use the sandbox to test collisions.");
            text(noticeFace,"By choosing Agree, you acknowledge and accept these risks.",0,-55,9.1f,white,false,340,true);
            button(noticeFace,"Uninstall",-85,-83,159,false);
            button(noticeFace,"Agree",85,-83,159,true);
            return;
        }
        bool confirm=stage==Stage::Confirm,removed=stage==Stage::Removed;
        roundedAsset(noticeFace,"hm-panel.png"_spr,0,0,346,154,12,white,0);
        asset(noticeFace,removed?"hm-check.png"_spr:confirm?"hm-trash.png"_spr:"hm-warning.png"_spr,0,50,20,20,purple);
        text(noticeFace,confirm?"Uninstall Hyper Menu?":removed?"Restart to finish uninstalling":"Could not uninstall",0,23,14,white,false,312,true);
        text(noticeFace,confirm?"Geode will remove Hyper Menu and keep your saved projects.":
             removed?"Your settings and projects are still on this device.":"The mod file could not be removed.",0,0,9,white,false,312);
        text(noticeFace,stage==Stage::Failed?"Restart, then use the Geode mod manager to try again.":
             "Restart Geometry Dash to finish unloading the mod.",0,-16,8.7f,muted,false,310);
        if(confirm){button(noticeFace,"Cancel",-79,-48,142,false);button(noticeFace,"Uninstall",79,-48,142,true);}
        else button(noticeFace,removed?"Close":"Back",0,-48,150,true);
    }
    void startTour(bool resumed){
        transition=reduced||resumed?1.f:0.f;
        if(resumed)slides.select(mod()->getSavedValue<int>("welcome-tour-page",0),true);
        makeCards();introToTour();
    }
    void revealGuide(){
        flow.agree();
        if(!flow.reading())return;
        mod()->setSavedValue("welcome-risk-acknowledged",true);
        if(!replay){
            mod()->setSavedValue("welcome-finished",false);
            mod()->setSavedValue("welcome-tour-page",0);
        }
        startTour(false);
    }
    void introToTour(){
        float hide=hx::easeGuide(transition*2);
        notice->setOpacity(GLubyte(255*(1-hide)));
        notice->setPositionY(122.5f+13*hide);notice->setVisible(hide<1);
        float show=hx::easeGuide((transition-.26f)/.74f);
        header->setVisible(false);emblem->setVisible(false);
        tourBar->setOpacity(GLubyte(255*show));tourBar->setPositionY(6*(1-show));
        cards->setPositionY(-12*(1-show));cards->setOpacity(GLubyte(255*show));
    }
    // Cache the positions of the finished line. System-font runs (including
    // combining marks) stay together and never re-rasterise during motion.
    struct RevealLine {
        struct Letter { CCSprite* glyph;float y;size_t index; };
        std::vector<Letter> letters;
        CCNodeRGBA* container=nullptr;
        float baseline=0,lift=0,last=-1;
        size_t length=0;
        void prepare(CCNodeRGBA* row,CCNode* line,std::string_view value,bool gradient){
            container=row;baseline=row->getPosition().y;length=value.size();
            if(!line||!typeinfo_cast<CCLabelBMFont*>(line))return;
            lift=2.2f/std::max(.001f,line->getScaleX());
            letters.reserve(length);
            for(size_t i=0;i<length;++i){
                if(value[i]==' ')continue;
                auto glyph=typeinfo_cast<CCSprite*>(line->getChildByTag(int(i)));
                if(!glyph){letters.clear();return;}
                letters.push_back({glyph,glyph->getPosition().y,i});
                if(gradient){
                    float t=float(i)/std::max(1.f,float(length)-1);
                    glyph->setColor({GLubyte(218-50*t),GLubyte(146-75*t),255});
                }
            }
        }
        void reveal(float progress){
            if(progress==last)return;
            if(letters.empty()){
                float t=hx::easeGuide(progress);
                container->setOpacity(GLubyte(255*t));
                container->setPositionY(baseline-3*(1-t));
            }
            for(auto const& l:letters){
                float t=hx::letterReveal(progress,l.index,length);
                if(last>=0&&t==hx::letterReveal(last,l.index,length))continue;
                l.glyph->setOpacity(GLubyte(255*t));
                l.glyph->setPositionY(l.y-lift*(1-t));
            }
            last=progress;
        }
    } title,name;
    void animate(){
        auto f=hx::welcomeFrame(age,characters,reduced);
        if(dim)dim->setOpacity(GLubyte(234*f.shade));
        if(glow)glow->setOpacity(GLubyte(235*f.glow));
        auto launch=reduced?1.f:hx::easeGuide((age-.08f)/.67f);
        auto offset=1-launch;
        leftMark->setVisible(launch<1);rightMark->setVisible(launch<1);
        joinedMark->setVisible(launch>=1);
        leftMark->setPosition({-19*offset,9*offset});
        rightMark->setPosition({19*offset,-9*offset});
        if(halo){
            float wave=hx::easeGuide((age-.32f)/.70f);
            halo->setScale(.58f+.79f*wave);
            halo->setOpacity(GLubyte(130*launch*(1-wave)));
        }
        emblem->setScale(.77f+.23f*launch+.05f*std::sin(launch*3.141593f));
        emblem->setPositionY(152+18*launch+18*f.rise);
        emblem->setOpacity(GLubyte(255*launch*(1-f.rise)));
        title.reveal(f.title);name.reveal(f.name);
        hint->setOpacity(GLubyte(255*launch));
        header->setPositionY(126+26*f.rise);
        if(f.rise>0)header->setOpacity(GLubyte(255*(1-f.rise)));
        if(f.rise>=1){header->setVisible(false);emblem->setVisible(false);}
        float entry=hx::easeGuide(f.content);
        notice->setVisible(entry>0);
        notice->setPositionY(110.5f+12*entry);
        notice->setOpacity(GLubyte(255*entry));
        for(int i=0;i<3;++i)if(auto row=riskLines[i]){
            float r=hx::easeGuide((f.content-.10f*i)/.8f);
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
        tourAccent=tint(accent());
        auto username=gdUsername();characters=hypermenu::studio::codepoints(username);
        reduced=quietMotion()||!lab.menu.yes("animate",true);
        header=group(root,220,126);
        auto titleLine=group(header);
        title.prepare(titleLine,text(titleLine,std::string(hx::greeting),0,0,19,white,false,346,true),hx::greeting,false);
        auto nameLine=group(header,0,-24);
        name.prepare(nameLine,text(nameLine,username,0,0,17,purple,false,342,true),username,true);
        hint=group(header,0,-64);
        text(hint,"Tap to continue",0,0,9,muted,false,140);
        emblem=group(root,220,170);
        if(glow){halo=group(emblem);asset(halo,"hm-ring.png"_spr,0,0,62,62,tourAccent);}
        leftMark=group(emblem);rightMark=group(emblem);
        for(int side=0;side<2;++side){
            auto clip=RailViewport::create(CCRect(side?0:-28,-25,28,50));
            if(clip){(side?rightMark:leftMark)->addChild(clip);brand(clip,0,0,2.12f);}
        }
        joinedMark=group(emblem);brand(joinedMark,0,0,2.12f);
        tourBar=group(root);tourBar->setOpacity(0);
        brand(tourBar,36,222,1.04f);
        text(tourBar,"Quick tour",54,222,13,white,true,212,true);
        button(tourBar,"Skip",390,222,54,false);
        auto rail=group(tourBar,25,201);
        roundedAsset(rail,"hm-button.png"_spr,195,0,390,2,1,white);
        progress=group(rail);
        roundedAsset(progress,"hm-accent.png"_spr,195,0,390,2,1,tourAccent);
        notice=group(root,220,122.5f);
        if(flow.resume(flag("welcome-risk-acknowledged"),flag("welcome-finished"),replay)){
            ready=true;
            if(dim)dim->setOpacity(234);
            if(glow)glow->setOpacity(235);
            startTour(true);
        }else{showNotice();animate();}
    }
    void finish(){
        if(closing)return;
        closing=true;current=nullptr;
        if(flow.reading())mod()->setSavedValue("welcome-finished",true);
        if(reduced)removeFromParent();
    }
    void rememberPage(int previous){
        if(!replay&&previous!=slides.page)mod()->setSavedValue("welcome-tour-page",slides.page);
    }
    void select(int page){
        int previous=slides.page;slides.select(page,reduced);rememberPage(previous);layout();
    }
    TourSample* sample()const{
        return activeSample>=0&&flow.reading()&&transition>=1?samples[activeSample]:nullptr;
    }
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
            else if(activeSample>=0&&!current){
                // Warm one neighbour per idle frame, never eight on Agree.
                for(int i:{activeSample+1,activeSample-1}){
                    if(i>=0&&i<hx::guideCount&&!pages[i]){makeCard(i);break;}
                }
            }
        }
    }
    bool ccTouchBegan(CCTouch* t,CCEvent*)override{
        if(current||closing||slides.jumping()||(flow.reading()&&transition<1))return true;
        if(auto tile=sample();tile&&tile->pointer(t,0))return true;
        downStage=flow.stage;
        start=root->convertToNodeSpace(t->getLocation());pressed=nowSeconds();current=t;
        swiping=flow.reading()&&CCRect(22,47,396,146).containsPoint(start);
        if(swiping)slides.hold();
        return true;
    }
    void ccTouchMoved(CCTouch* t,CCEvent*)override{
        if(t!=current){if(auto tile=sample())tile->pointer(t,1);return;}
        if(!swiping)return;
        auto p=root->convertToNodeSpace(t->getLocation());
        slides.drag(p.x-start.x,pitch,reduced);layout();
    }
    void ccTouchEnded(CCTouch* t,CCEvent*)override{
        if(t!=current){if(auto tile=sample())tile->pointer(t,2);return;}
        current=nullptr;
        auto end=root->convertToNodeSpace(t->getLocation());
        float x=end.x-start.x,y=end.y-start.y;
        if(swiping){
            swiping=false;int previous=slides.page;
            slides.release(x,y,float(nowSeconds()-pressed),pitch,reduced);rememberPage(previous);layout();return;
        }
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
                        mod()->setSavedValue("welcome-tour-page",0);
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
        if(std::abs(end.y-25)>14)return;
        if(std::abs(end.x-81)<43&&slides.page>0)select(slides.page-1);
        else if(std::abs(end.x-359)<43){
            if(slides.page==hx::guideCount-1)finish();else select(slides.page+1);
        }else if(end.x>=dotStart-10&&end.x<dotStart+150)select(int((end.x-dotStart+10)/20));
    }
    void ccTouchCancelled(CCTouch* t,CCEvent*)override{
        if(t!=current){if(auto tile=sample())tile->pointer(t,3);return;}
        current=nullptr;if(swiping)select(slides.page);swiping=false;
    }
    void onExit()override{
        current=nullptr;swiping=false;
        if(auto tile=sample())tile->deactivate();
        slides.select(slides.page,true);
        if(cards)layout();
        CCLayer::onExit();
    }
    void keyBackClicked()override{
        if(closing||slides.jumping())return;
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
