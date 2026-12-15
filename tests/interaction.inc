{
    using namespace hypermenu;
    hx::ColourWheel wheel;
    for(auto c:hx::swatches){wheel.load(c);CHECK(wheel.rgb()==c);}
    for(int c=0;c<=0xffffff;c+=251){
        wheel.load(c);CHECK(wheel.rgb()==c);
        auto source=wheel;wheel.pick(source.x(),source.y());wheel.brightness(source.value);
        CHECK(wheel.rgb()==c);
    }
    wheel.load(0);wheel.pick(2,0);CHECK(wheel.rgb()==0xff0000);
    wheel.pick(0,0);CHECK(wheel.rgb()==0xffffff);
    wheel.brightness(.5);CHECK(wheel.rgb()==0x808080);
    CHECK(cornerInset(8,0)==8&&cornerInset(8,8)==0&&cornerInset(8,.3f)>cornerInset(8,1.58f));
    LongPress hold;
    hold.begin(2603,10);CHECK(hold.take(10.4)<0);
    hold.move(2603,2,1);CHECK(hold.take(10.46)==2603&&hold.take(11)<0);
    hold.begin(2002,12);hold.move(2003,2,4);CHECK(hold.take(13)<0);
    hold.begin(2002,12);hold.move(2002,11,0);CHECK(hold.take(13)<0);
    for(int hz:{30,60,120,144,240,360,1000}){
        UiPoint shown{382,120};
        hx::FrameMeter frames;
        CHECK(!frames.sample(0));
        for(int i=1;i<=hz*2;++i){
            double t=double(i)/hz;
            UiPoint target{200+float(180*std::sin(t*6)),120+float(80*std::cos(t*5))};
            shown=followOrb(shown,target,1./hz,true);
            CHECK(std::hypot(shown.x-target.x,shown.y-target.y)<2.001f);
            CHECK(frames.sample(t)>0);
        }
        CHECK(std::abs(frames.rate-hz)<.0001);
        CHECK(!frames.sample(6)&&!frames.rate);
        for(int i=0;i<hz;++i)shown=followOrb(shown,{24,88},1./hz,false);
        CHECK(shown.x==24&&shown.y==88);
    }
    hx::FrameMeter uneven;uneven.sample(0);
    for(int i=1;i<=200;++i)uneven.sample(i*.01+(i%2?.003:0));
    CHECK(std::abs(uneven.rate-100)<1);
    hx::FrameTarget cap;
    CHECK(cap.select(1./120,240)==1./240);
    CHECK(cap.shouldRestore(1./120,false)&&!cap.shouldRestore(1./240,false));
    CHECK(!cap.shouldRestore(1./120,true)&&!cap.shouldRestore(1./5,false));
    CHECK(cap.select(1./240,60)==1./60&&cap.select(1./60,0)==1./120);
    CHECK(!cap.shouldRestore(1./240,false)&&!cap.select(1./240,0));

    // Simulate an uncapped renderer, an existing limiter and late frames.
    hx::FramePacer pacer;
    double now=300.;
    for(double rate:{120.,30.,60.,90.,144.,240.,360.,1000.,60.}){
        const auto step=1./rate;
        CHECK(!pacer.deadline(now,step));
        double start=now;
        for(int i=1;i<=600;++i){
            now+=step*(i%3?.15:.92);
            auto due=pacer.deadline(now,step);
            CHECK(due>now&&due-now<step+.000001);
            now=due;
        }
        CHECK(std::abs(now-start-600*step)<.00001);
    }
    CHECK(!pacer.deadline(now,0));
    CHECK(!pacer.deadline(0,1./60));
    for(int i=1;i<=90;++i)CHECK(pacer.deadline(i/60.,1./60)-i/60.<.000001);
    CHECK(!pacer.deadline(10,1./60));
    CHECK(std::abs(pacer.deadline(10.001,1./60)-(10+1./60))<1e-8);
    CHECK(!pacer.deadline(10.01,.2)&&!pacer.step);
    CHECK(!pacer.deadline(std::numeric_limits<double>::infinity(),1./120)&&!pacer.step);
    CHECK(!pacer.deadline(8,1./60)&&!pacer.deadline(7,1./60));
    hx::Project doc;int hud=doc.add(hx::Hud);
    CHECK(!doc.addLabel("","  \n"));
    int label=doc.addLabel("Speed","FPS {fps:0}",hud);
    CHECK(doc.find(label)->get("text")=="FPS {fps:0}"&&doc.find(label)->link("hud")==hud);
    CHECK(doc.find(label)->defaultBackdrop()==0&&doc.find(label)->title()=="Speed");
    auto appearance=hx::properties(*doc.find(label),1);
    CHECK(std::any_of(appearance.begin(),appearance.end(),[](auto& f){return f.key=="font"&&f.options.find("GD Big|GD Chat|GD Gold")!=std::string::npos;}));
    for(int origin:{label,hud,doc.add(hx::Image),doc.add(hx::Component)}){
        auto general=hx::properties(*doc.find(origin),0);
        CHECK(std::any_of(general.begin(),general.end(),[](auto& f){return f.options=="@event";}));
        int id=doc.attachEvent(origin);
        CHECK(id&&doc.find(origin)->link("event")==id&&!doc.attachEvent(id));
    }
    hx::EventBus bus;hx::Bag env;
    bus.fire(doc,"onDeath",env,1);bus.tick(doc,env,1.1);
    CHECK(bus.state[label].props.color("color")==0xa855f7);
    hx::Project copy;CHECK(copy.load(doc.save()).empty()&&copy.save()==doc.save());
    CHECK(hx::boxAppearance("player")&&hx::boxAppearance("stroke")&&!hx::boxAppearance("mode"));
    hx::WaveAppearance wave{.4f,2.f,false};
    hx::Bag style;style.set("scale",2.5);
    auto result=wave.styled(style,true,false);
    CHECK(result.pulse==1&&result.width==5&&result.solid);
    CHECK(wave.width==2&&!wave.solid&&wave.pulse==.4f);
    style.set("freeze",0);CHECK(wave.styled(style,true,false).pulse==.4f);
    CHECK(wave.styled(style,false,true).width==2);
}
