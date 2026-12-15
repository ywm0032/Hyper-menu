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
    CHECK(C::icon(100)==-1&&C::icon(99)==C::Trails&&C::icon(98)==C::Death&&C::icon(101)==C::Fire);
    // Existing saves use 12 and 13 for the two master switches.
    CHECK(C::Icons==12&&C::Everything==13&&C::Fire==14);
    cosmetic.toggle(C::Ship);cosmetic.toggle(C::Icons);cosmetic.toggle(C::Everything);
    CHECK(cosmetic.includes(C::Fire)&&cosmetic.includes(C::Colours));
    cosmetic.toggle(C::Everything);CHECK(!cosmetic.includes(C::Fire)&&cosmetic.includes(C::Cube));
    cosmetic.toggle(C::Icons);CHECK(!cosmetic.includes(C::Cube)&&cosmetic.includes(C::Ship));
    for(int id=0;id<=26;++id){
        int cost=id==14?10:id==18?20:id==20?30:0;
        CHECK(hx::DemonAccess::cost(id)==cost);
        for(bool main:{true,false})for(bool enabled:{true,false})for(bool owned:{true,false})
            for(int n=-1;n<=32;++n){
                auto expected=main&&enabled&&!owned&&n>=0&&n<cost;
                CHECK(hx::DemonAccess::needsPreview(id,main,enabled,n,cost,owned)==expected);
                CHECK(hx::DemonAccess::needsPreview(id,main,enabled,n,0,owned)==expected);
            }
    }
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
    CHECK(keys.insert("ringWidth").second);
    CHECK(keys.size()+2==hx::options(hx::TouchDots).size());
    CHECK(hx::simpleTouchFields.size()==4);
    CHECK(hx::ringWidthField.restored("0")=="1"&&hx::ringWidthField.restored("27")=="4");
    CHECK(hx::ringWidthField.restored("broken")=="2");
    for(int n=4;n<=16;++n){
        auto width=.25f*n;
        hx::Bag saved;saved.set("ringWidth",width);CHECK(input::Style(saved).ringWidth==width);
        auto pixels=input::ringPixels(width);
        constexpr int side=input::ringSide;
        double area=0;
        auto alpha=[&](int x,int y){return pixels[(y*side+x)*4+3];};
        for(int y=0;y<side;++y)for(int x=0;x<side;++x){
            CHECK(alpha(x,y)==alpha(y,x)&&alpha(x,y)==alpha(side-1-x,y));
            area+=alpha(x,y)/255.;
        }
        auto unit=input::ringSpan/side;
        CHECK(!alpha(side/2,side/2)&&!alpha(side/2,0));
        CHECK(std::abs(area*unit*unit/(2*input::pi*input::ringRadius*width)-1)<.01);
    }
    for(auto& f:hx::simpleTouchFields)CHECK(keys.contains(f.key));
    hx::Bag quick;
    quick.put("color","#12AB56");quick.put("shape","Custom image");quick.set("separate",1);
    quick.put("holdFx","Pulse");quick.set("interval",.25);quick.set("stateColours",1);
    for(int timer:{0,1})for(int trail:{0,1}){
        quick.set("timer",timer);quick.set("trail",trail);
        input::Style s(quick);
        CHECK(s.simple&&s.timer==timer&&s.trail==trail&&s.shape==input::Shape::Circle);
        CHECK(!s.separate&&!s.stateColours&&!s.shadow&&!s.glow&&!s.stroke&&!s.info&&s.trailColour==0x12ab56);
        input::Tracks taps;
        auto one=taps.begin(1,false,{15,23,100.}),two=taps.begin(2,false,{20,12,101.5});
        CHECK(one&&two&&one->ring(100)==0&&one->ring(101.5)==.5f&&two->ring(101.5)==0);
        CHECK(one->ring(103)==1&&two->ring(103)==.5f&&one->ring(180)==1&&one->millis(180)==80000);
        for(bool reduced:{false,true})for(int hz:{30,60,90,120,240}){
            for(int i=0;i<=4*hz;++i){
                double now=100.+double(i)/hz;
                auto p=input::pose(*one,s,now,reduced);
                CHECK(p.colour==0x12ab56&&p.scale==1&&p.wave==0&&p.alpha==1);
                CHECK(std::abs(one->ring(now)-std::min(1.,double(i)/(hz*3)))<1e-6);
            }
        }
        taps.move(1,false,{22,18,104.});
        CHECK(taps.release(1,false,104.)&&one->ring(104.)==0&&two->ring(104.)>0);
        CHECK(input::pose(*one,s,104.,false).alpha==0);
        CHECK(taps.release(2,false,104.,true)&&!taps.prune(105.,s,false));
        CHECK(taps.begin(1,false,{23,25,106.})->ring(106.)==0);
    }
    // Short taps can end before the first draw. Cancellation, retries and
    // long holds must never leave a ring or a ghost timer behind.
    for(bool reduced:{true,false})for(bool trail:{true,false}){
        quick.set("trail",trail);
        input::Style simple(quick);
        input::Tracks batch;
        auto tap=batch.begin(0,false,{15,10,1});
        CHECK(tap&&batch.release(0,false,1.001)&&!batch.held);
        CHECK(batch.prune(1.08,simple,reduced)&&tap->ring(1.08)==0);
        CHECK(input::pose(*tap,simple,1.08,reduced).alpha==1);
        tap->shown=true;
        CHECK(!batch.prune(1.09,simple,reduced));
        tap=batch.begin(0,false,{25,18,2});
        CHECK(tap&&batch.release(0,false,2.004));
        tap->shown=true;
        CHECK(batch.prune(2.025,simple,reduced)&&!batch.prune(2.06,simple,reduced));
        CHECK(batch.begin(0,false,{25,18,3})&&batch.release(0,false,3.001,true));
        CHECK(!batch.prune(3.002,simple,reduced));
        CHECK(batch.begin(0,false,{25,18,4})&&batch.release(0,false,4.01));
        CHECK(!batch.prune(5,simple,reduced));
        batch.clear();CHECK(!batch.held&&!batch.presses);
    }
    quick.set("advancedTouch",1);CHECK(input::Style(quick).shape==input::Shape::Image);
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
    hx::Bag shapeBag;shapeBag.set("advancedTouch",1);shapeBag.put("shape","Custom shape");
    shapeBag.put(shapeField.key,shapeField.restored(outline.encode()));
    input::Style shaped(shapeBag);
    CHECK(shaped.shape==input::Shape::Custom&&shaped.custom.encode()=="999999999999");
    shapeBag.put("shape","Custom image");CHECK(input::Style(shapeBag).shape==input::Shape::Image);
    hx::Bag bag;bag.set("advancedTouch",1);bag.set("trail",1);bag.set("length",55);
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
