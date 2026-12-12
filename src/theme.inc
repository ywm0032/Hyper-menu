    Ref<CCRenderTexture> softScene;
    void captureBackground(){
        if(!lab.menu.yes("blur"))return;
        auto director=CCDirector::sharedDirector();auto scene=director->getRunningScene();
        if(!scene)return;
        auto s=director->getWinSize();int w=int(s.width),h=int(s.height);
        if(w<4||h<4)return;
        auto full=CCRenderTexture::create(w,h);
        auto reducedScene=CCRenderTexture::create(w/4,h/4);
        if(!full||!reducedScene||!full->getSprite()||!reducedScene->getSprite())return;
        // Capture once before mounting the popup. Downsampling the game alone
        // keeps fonts and controls at their original resolution.
        lab.capturing=true;
        full->beginWithClear(0,0,0,1);scene->visit();full->end();
        lab.capturing=false;
        auto sample=full->getSprite();sample->setAnchorPoint({.5f,.5f});
        sample->setPosition({float(w/4)*.5f,float(h/4)*.5f});
        sample->setScaleX(sample->getScaleX()*.25f);sample->setScaleY(sample->getScaleY()*.25f);
        reducedScene->beginWithClear(0,0,0,1);sample->visit();reducedScene->end();
        softScene=reducedScene;
    }
    void backdrop(CCSize s){
        auto& prefs=lab.menu;auto theme=prefs.get("theme","Transparent");
        auto centre=CCPoint(s.width/2,s.height/2);
        if(softScene&&prefs.yes("blur")){
            if(softScene->getParent())softScene->removeFromParent();
            softScene->setPosition(centre);
            auto sprite=softScene->getSprite();sprite->setPosition({0,0});
            sprite->getTexture()->setAntiAliasTexParameters();
            softScene->setScaleX(s.width/std::max(1.f,sprite->getContentSize().width));
            softScene->setScaleY(s.height/std::max(1.f,sprite->getContentSize().height));
            screenFrame->addChild(softScene.data(),-4);
        }
        if(theme=="Image"){
            auto path=mod()->getSavedValue<std::string>("theme-path","");
            if(auto art=path.empty()?nullptr:CCSprite::create(path.c_str())){
                auto sz=art->getContentSize();art->setPosition(centre);
                art->setScale(std::max(s.width/std::max(1.f,sz.width),s.height/std::max(1.f,sz.height)));
                screenFrame->addChild(art,-3);
            }
        }
        if(theme=="Gradient"){
            auto a=colour(prefs.color("upper",0x311044)),b=colour(prefs.color("lower",0x080510));
            auto gradient=CCLayerGradient::create({a.r,a.g,a.b,224},{b.r,b.g,b.b,224},{0,-1});
            if(gradient)screenFrame->addChild(gradient,-2);
        }
        auto opacity=prefs.n("dim",.91,0,1);
        if(theme=="Dark")opacity=std::max(opacity,.975);
        if(theme=="Image"||theme=="Gradient")opacity*=.52;
        if(!expanded&&theme=="Transparent")opacity*=.156;
        asset(screenFrame,"hm-dim.png"_spr,centre.x,centre.y,s.width,s.height,white,GLubyte(opacity*255),0);
        if(prefs.yes("snow")&&!reduced){
            for(int i=0;i<32;++i){
                float x=s.width*((i*37)%101)/100.f,y=s.height*((i*17)%37)/37.f;
                float size=.9f+(i%4)*.43f,duration=5.f+(i%7)*.75f;
                auto dot=asset(screenFrame,"hm-dot.png"_spr,x,y,size,size,white,GLubyte(65+i%5*26),1);
                if(!dot)continue;
                auto fall=CCSequence::create(CCPlace::create({x,s.height+3}),CCMoveTo::create(duration,{x+float(i%2?10:-10),-3}),nullptr);
                dot->runAction(CCMoveTo::create(duration*y/s.height,{x,-3}));
                dot->runAction(CCRepeatForever::create(CCSequence::create(CCDelayTime::create(duration*y/s.height),fall,nullptr)));
            }
        }
    }
