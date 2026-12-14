{
    namespace hx=hypermenu::hx;
    namespace input=hx::input;
    hx::WelcomeFlow flow;
    CHECK(flow.stage==hx::WelcomeStage::Greeting&&flow.notice()==hx::WelcomeStage::Warning);
    flow.agree();CHECK(!flow.reading());
    flow.reveal();CHECK(flow.stage==flow.notice()&&flow.notice()==hx::WelcomeStage::Warning);
    flow.ask();flow.agree();CHECK(!flow.accepted&&flow.notice()==hx::WelcomeStage::Confirm);
    flow.cancel();flow.ask();flow.outcome(false);flow.cancel();flow.agree();
    CHECK(flow.reading());
    hx::WelcomeFlow remove;remove.reveal();remove.ask();remove.outcome(true);remove.agree();
    CHECK(!remove.reading()&&remove.stage==hx::WelcomeStage::Removed);
    for(bool acknowledged:{false,true})for(bool finished:{false,true})for(bool replay:{false,true}){
        hx::WelcomeFlow reopened;
        bool resume=acknowledged&&!finished&&!replay;
        CHECK(reopened.resume(acknowledged,finished,replay)==resume);
        CHECK(reopened.reading()==resume);
        if(!resume){reopened.reveal();CHECK(reopened.stage==hx::WelcomeStage::Warning);}
    }

    using C=hx::CosmeticOptions;
    C cosmetic;
    for(int i=0;i<C::Count;++i){
        cosmetic.toggle(i);
        for(int j=0;j<C::Count;++j)
            CHECK(cosmetic.includes(j)==(i==j||i==C::Everything||(i==C::Icons&&j<C::Colours)));
        cosmetic.toggle(i);CHECK(!cosmetic.bits);
    }
    CHECK(C::icon(100)==-1&&C::icon(99)==C::Trails&&C::icon(98)==C::Death);
    hx::LocalSelection selection;
    selection.change(5,42,true);selection.change(42,57,true);
    CHECK(selection.normal(57,false)==5&&selection.normal(57,true)==57);
    selection.change(57,89,true);CHECK(selection.normal(13,false)==13);

    for(auto [w,h]:{std::pair{740.f,320.f},{320.f,740.f},{568.f,320.f},{1024.f,768.f}}){
        auto normal=hypermenu::orbFraction({w*.32f,h*.68f},w,h);
        auto at=hypermenu::orbPosition(normal,568,320,22);
        CHECK(std::abs(at.x-181.76f)<.01f&&std::abs(at.y-217.6f)<.01f);
        auto edge=hypermenu::orbPosition({1,0},w,h,30);
        CHECK(edge.x==w-33&&edge.y==33);
    }

    std::set<std::string> keys;
    CHECK(input::imagePrefix(0)=="touch-active-"&&input::imagePrefix(1)=="touch-preset-");
    CHECK(input::presetPrefix("lab-",1)=="lab-");
    for(int i=0;i<=input::presetCount;++i){
        for(int file:{1,2})CHECK(keys.insert(input::imagePrefix(i)+std::to_string(file)+".img").second);
        if(i)CHECK(keys.insert(input::presetPrefix("lab-",i)+"preset").second);
    }
    keys.clear();
    for(auto const& group:hx::touchTabs)for(auto const& f:group){
        CHECK(keys.insert(f.key).second&&f.restored(f.initial)==f.initial);
    }
    CHECK(keys.size()+1==hx::options(hx::TouchDots).size());
    input::TouchOutline outline;
    for(int i=0;i<outline.count;++i){
        auto p=outline.point(i);CHECK(outline.nearest(p.x,p.y)==i);
        auto direction=outline.directions[i];
        outline.drag(i,2*direction.x,2*direction.y);CHECK(outline.radii[i]==15);
        outline.drag(i,-direction.x,-direction.y);CHECK(outline.radii[i]==1);
        outline.drag(i,direction.x*.6f,direction.y*.6f);CHECK(outline.radii[i]==9);
    }
    auto shapeField=hx::touchTabs[2].back();
    CHECK(shapeField.restored("0bad")==input::TouchOutline::initial);
    CHECK(input::TouchOutline("000000000000").encode()==input::TouchOutline::initial);
    hx::Bag shapeBag;shapeBag.put("shape","Custom shape");
    shapeBag.put(shapeField.key,shapeField.restored(outline.encode()));
    input::Style shaped(shapeBag);
    CHECK(shaped.shape==input::Shape::Custom&&shaped.custom.encode()=="999999999999");
    shapeBag.put("shape","Custom image");CHECK(input::Style(shapeBag).shape==input::Shape::Image);
    hx::Bag bag;bag.set("trail",1);bag.set("length",55);
    input::Style style(bag);
    CHECK(style.shape==input::Shape::Circle&&style.trail);
    input::Tracks events;
    auto left=events.begin(0,false,{100,50,1});auto right=events.begin(1,false,{101,50,1.1});
    auto keyboard=events.begin(0,true,{70,20,1.2});
    CHECK(left&&right&&keyboard&&events.held==3&&events.presses==3);
    CHECK(!events.begin(0,true,{70,20,1.25}));
    CHECK(!events.move(0,false,{std::numeric_limits<float>::infinity(),50,1.22}));
    CHECK(events.release(0,true,1.3)&&keyboard->millis(2)==100);
    CHECK(events.release(1,false,1.345)&&right->millis(2)==245);
    CHECK(left->millis(2)==1000&&events.held==1);
    char buf[32];input::timeText(buf,sizeof(buf),245,false);CHECK(std::string(buf)=="245 ms");
    input::timeText(buf,sizeof(buf),245,true);CHECK(std::string(buf)=="0.245 s");
    for(int j=0;j<300;++j)events.move(0,false,{100.f+j,50,2.+j*.001});
    CHECK(left->count==input::capacity&&left->head.x==399);
    float travelled=0;
    input::trailSegments(*left,style,2.3,[&](auto a,auto b,float w,float alpha,float){
        CHECK(w>0&&alpha>0);travelled+=input::distance(a,b);return 0;
    });
    CHECK(std::abs(travelled-55)<.001);
    CHECK(events.release(0,false,2.31)&&!events.prune(4,style,false));
    for(int i=0;i<input::slots;++i)CHECK(events.begin(i,false,{10,20,5.}));
    CHECK(!events.begin(100,false,{1,1,5.}));
    for(int i=0;i<input::slots;++i)CHECK(events.release(i,false,5.35,i%2==0));
    CHECK(!events.held&&events.begin(100,false,{1,1,5.4}));
    events.clear();CHECK(!events.presses&&!events.held&&!events.prune(5.5,style,false));
    for(auto const& effect:hx::split(hx::touchEffects)){
        bag.put("pressFx",effect);bag.put("holdFx",effect);bag.put("releaseFx",effect);
        input::Style fx(bag);
        auto t=events.begin(77,true,{5,10,6});
        auto edge=input::pose(*t,fx,6.1599999999,false);
        CHECK(edge.alpha>=0&&edge.alpha<=1&&edge.scale>0);
        for(int j=0;j<100;++j){
            auto sample=input::pose(*t,fx,6.+j*.01,false);
            CHECK(sample.alpha>=0&&sample.alpha<=1&&sample.scale>0);
            CHECK(input::pose(*t,fx,6.+j*.01,true).scale==1);
        }
        events.release(77,true,7.);CHECK(input::pose(*t,fx,8.,false).alpha==0);events.clear();
    }
    for(int fps:{8,30,60,120,240}){
        hx::Stats s;
        for(int frame=0;frame<fps*2;++frame){
            for(int i=0;i<6;++i)s.contact(0,i,25,i%2);
            s.current.sample(1./fps,25,1,1,true);
        }
        CHECK(s.current.contacts==2&&s.current.accuracy()<.001);
        s.current.sample(.1,25,1,1,false);s.contact(8,1,25);
        CHECK(s.current.contacts==3);
    }
    std::cout<<"Agreement, cosmetics, shared position, pointer slots, keyboard, timer, trails and per-player contact checks passed\n";
}
