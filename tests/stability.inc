{
    namespace hx=hypermenu::hx;
    // An imported image can have all the right chunk lengths and still be damaged.
    for(auto i:{24,25,29,43,55,66}){
        auto damaged=png;damaged[i]^=1;
        CHECK(!hypermenu::validAvatarPng(damaged));
    }
    auto mode=hx::Field{"mode","Mode","Any",hx::modes};
    CHECK(mode.restored("Wave")=="Wave"&&mode.restored("Removed mode")=="Any");
    auto flag=hx::flagField("toggle","Toggle",true);
    CHECK(flag.restored("0")=="0"&&flag.restored("-1")=="1");
    auto size=hx::Field{"size","Size",10,4,42};
    CHECK(size.restored("0")=="4"&&size.restored("NaN")=="10"&&size.restored("99999")=="42");
    CHECK(hx::tintField().restored("red")=="#A855F7");

    hx::Journal journal;
    auto& project=journal.project;
    int title=project.addLabel(std::string(48,'Q'),"FPS: {fps}");
    CHECK(journal.commit().empty());
    int event=project.attachEvent(title);
    CHECK(event&&journal.commit().empty()&&project.find(event));
    CHECK(project.find(event)->title().size()==48);
    CHECK(project.find(title)->link("event")==event);
    auto emoji=std::string("\xf0\x9f\x9a\x80");
    auto original=std::string(35,'a')+emoji;
    project.find(title)->put("name",original);
    auto copied=project.copy(title);
    CHECK(copied&&journal.commit().empty());
    CHECK(project.find(copied)->title()==std::string(35,'a')+" copy");
    CHECK(hx::validText(original));
    for(size_t bytes=0;bytes<=original.size();++bytes)CHECK(hx::validText(hx::prefixBytes(original,bytes)));
    for(auto invalid:{"\xc3","\xc0\x80","\xed\xa0\x80","\xf4\x90\x80\x80","\xe0\x80\x80","\x80","\xf0\x90\x80"}){
        CHECK(!hx::validText(invalid));
        auto before=project.save();
        CHECK(!project.load(std::string("@label 1\ntext ")+invalid+"\n").empty()&&project.save()==before);
    }
    auto revision=journal.revision;
    project.find(title)->put("name",std::string(49,'Q'));
    CHECK(!journal.commit().empty()&&project.find(title)->title()==original&&journal.revision==revision);
    journal.step(false);CHECK(!project.find(copied)&&project.find(event));
    journal.step(true);CHECK(project.find(copied)&&project.find(title)->title()==original);

    hx::Bag values;
    values.set("fps",60);
    auto exp=[&](){
        hx::Expression parser(values,"fps + 1:0.00");
        auto another=parser;
        return another;
    }();
    CHECK(exp.evaluate()=="61.00");
    values.set("fps",30);CHECK(exp.evaluate()=="31.00");
    values.put("huge",std::string(2048,'X'));
    auto tooBig=hx::format("{huge}{huge}{huge}",values);
    CHECK(!tooBig.error.empty()&&tooBig.plain.size()<=3072);
    auto sample=[&](std::string const& text,hx::Pose pose={}){
        return hx::TextFrame(hx::format(text,values),pose);
    };
    auto plain=sample("FPS {fps}");
    CHECK(plain.sameAs(sample("FPS {fps}")));
    CHECK(!plain.sameAs(sample("<b>FPS {fps}</b>")));
    auto conditional="<if fps < 60><color=#FF0000>FPS</color><else>FPS</if>";
    auto red=sample(conditional);values.set("fps",90);
    CHECK(!red.sameAs(sample(conditional)));
    CHECK(!plain.sameAs(sample("FPS {fps}")));
    hx::Pose pose;pose.alpha=.5;pose.x=3;
    CHECK(sample("x").sameAs(sample("x",pose)));
    pose.tint=0xcccccc;CHECK(!sample("x").sameAs(sample("x",pose)));
    pose={};pose.type=true;pose.progress=.25;
    CHECK(!sample("x").sameAs(sample("x",pose)));
    pose.type=false;pose.count=true;
    CHECK(!sample("42").sameAs(sample("42",pose)));

    hx::Attempt run;
    const auto nan=std::numeric_limits<double>::quiet_NaN();
    run.sample(nan,12,0,0,false);run.sample(-1,12,0,0,false);
    CHECK(!run.time&&run.path.empty());
    run.sample(.01,10,nan,50,false);CHECK(run.path.empty());
    run.sample(.01,nan,0,50,false);CHECK(run.path.empty());
    for(int i=0;i<36000;++i){
        run.sample(1./60,56,i,10,false);
        CHECK(run.path.size()<=hx::Attempt::pathLimit);
    }
    CHECK(run.path.front().x==0&&run.path.back().x==35999);
    CHECK(run.at(200)&&run.at(599)&&run.at(599)->t>=599);
    for(size_t i=1;i<run.path.size();++i)CHECK(run.path[i].t>run.path[i-1].t);
    for(int i=0;i<600;++i)CHECK(run.path[run.path.size()-1-i].x==35999-i);
    hx::FixedClock clock;
    CHECK(clock.take(.25,1e16)==32);
    std::cout<<"Preset, PNG, UTF-8, event, label redraw and 10-minute trail checks passed\n";
}
