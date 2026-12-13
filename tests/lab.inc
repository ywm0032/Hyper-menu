 {
    namespace hx=hypermenu::hx;
    hx::Bag env;for(auto& var:hx::variables)env.put(var,"0");
    env.set("fps",60);env.set("progress",72.9);env.set("runTime",3661);
    env.put("gamemode","Wave");
    CHECK(hx::defaults.size()==30&&hx::labelNames.size()==hx::defaults.size());
    for(auto const& preset:hx::defaults)CHECK(hx::format(preset,env).error.empty());
    CHECK(hx::format("{runTime:hh:mm:ss} {runTime:mm:ss}",env).plain=="01:01:01 61:01");
    CHECK(hx::format("{clamp(fps * 2, 10, 90)} {progress:0.00}%",env).plain=="90 72.90%");
    CHECK(hx::format("{round(sqrt(pow(3, 2) + 16),2)}",env).plain=="5");
    CHECK(hx::format("<if fps >= 60><b>OK</b><else>Low</if>",env).plain=="OK");
    CHECK(hx::format("<if fps < 30>Low<else><if progress > 50>Yes<else>No</if></if>",env).plain=="Yes");
    CHECK(hx::format("<if fps>59>Fast<else>Slow</if>",env).plain=="Fast");
    CHECK(!hx::format("<if true>Y<else>N<else>Bad</if>",env).error.empty());
    CHECK(hx::condition(env,"fps >= 60 && gamemode == 'Wave' && !(progress < 70)"));
    CHECK(!hx::format("{1/0}",env).error.empty());
    CHECK(!hx::format("{sqrt(-1)}",env).error.empty());
    CHECK(!hx::format("{unsafe(0)}",env).error.empty());
    CHECK(!hx::format("<b>oops</i>",env).error.empty());
    CHECK(!hx::format("{"+std::string(100,'!')+"1}",env).error.empty());
    CHECK(hx::rgb("168,85,247")==hx::rgb("#A855F7")&&hx::rgb("300,0,0")==-1);
    hx::Journal j;auto& doc=j.project;
    int label=doc.add(hx::Label),hud=doc.add(hx::Hud),event=doc.add(hx::Event),ani=doc.add(hx::Animation),var=doc.add(hx::Variable);
    doc.find(label)->set("hud",hud);doc.find(label)->set("event",event);doc.find(label)->set("animation",ani);
    doc.find(label)->put("text","test\\a\n{fps}");doc.find(var)->put("name","counter");
    auto e=doc.find(event);e->set("cooldown",300);e->set("delay",100);e->set("limit",2);
    e->put("action2","Add variable");e->set("variable2",var);e->put("argument2","3");
    CHECK(j.commit().empty());auto saved=j.saved;
    CHECK(doc.load(saved).empty()&&doc.save()==saved);
    CHECK(!doc.load("@label 1\nparent 1\n").empty()&&doc.save()==saved);
    CHECK(!doc.load("@image 1\nasset ../x\n").empty());
    CHECK(!doc.load("@label 1\n@label 1\n").empty());
    CHECK(!doc.load(std::string(99000,'x')).empty());
    hx::EventBus bus;bus.resolve(doc,env);bus.fire(doc,"onDeath",env,5);bus.fire(doc,"onDeath",env,5.1);
    CHECK(bus.pending.size()==1);bus.tick(doc,env,5.01);CHECK(bus.state.empty());
    bus.tick(doc,env,5.2);CHECK(bus.state[label].start==5.2&&env.n("counter")==4);
    bus.fire(doc,"onDeath",env,6);bus.fire(doc,"onDeath",env,7);CHECK(bus.pending.size()==1);
    CHECK(hx::pose(*doc.find(ani),0,true).scale==1);
    doc.erase(event);CHECK(doc.find(label)->link("event")==0);
    CHECK(j.commit().empty());j.step(false);CHECK(doc.save()==saved);j.step(true);CHECK(!doc.find(event));
    auto centred=hx::centreCaption(11,4,53);
    CHECK(centred.icon-5.5f==-(centred.text+26.5f));
    CHECK(hx::pressedScale(54,24)>1&&hx::pressedScale(200,30)<1.04);
    CHECK(hx::matchScore("Speedhack","SpdHk")>=0&&hx::matchScore("Speedhack","xyz")<0);
    CHECK(hx::matches("M",77)&&!hx::matches("Off",79));
    hx::Bag speedOptions;speedOptions.set("factor",2);speedOptions.set("from",30);speedOptions.set("to",80);speedOptions.set("range",1);
    CHECK(hx::speedTarget(speedOptions,29)==1&&hx::speedTarget(speedOptions,30)==2&&hx::speedTarget(speedOptions,80)==1);
    speedOptions.set("to",20);CHECK(!hx::inSpeedRange(speedOptions,25));
    CHECK(hx::advanceSpeed(1,2,.1,0)==2&&hx::advanceSpeed(1,2,.1,200)>1.89);
    hx::FixedClock steps;
    CHECK(steps.take(1./120,60)==0&&steps.take(1./120,60)==1);
    CHECK(steps.take(.5,480)==32&&steps.take(-1,60)==0);
    for(auto const* sheet:{&hx::menuOptions,&hx::shortcuts})for(auto const& f:*sheet)CHECK(!f.checked(f.initial).empty());
    // A tab must expose every saved setting once without changing its key.
    for(bool menu:{false,true}){
        std::map<std::string,int> seen;
        auto all=menu?hx::menuOptions:hx::options(hx::Noclip);
        for(int tab=0;tab<(menu?4:3);++tab){
            auto fields=menu?hx::menuFields(tab):hx::noclipFields(tab);
            CHECK(!fields.empty()&&fields.size()<=size_t(menu&&tab==1?7:6));
            for(auto& f:fields)++seen[f.key];
        }
        CHECK(seen.size()==all.size());
        for(auto& f:all)CHECK(seen[f.key]==1);
    }
    for(auto t:{hx::Noclip,hx::JumpAssist,hx::RepeatInput}){
        hx::Config dual;
        dual.toggle(t);
        auto& opt=dual.opt[t];
        opt.set("p1",0);opt.set("p2",1);opt.put("mode","Ship");
        dual.resolve(true,"Cube",false);
        CHECK(!dual.active[t]&&dual.block[t]==hx::Block::Dual);
        dual.resolve(true,"Cube",false,"Ship");
        CHECK(dual.active[t]&&dual.assisted&&dual.protect);
        opt.set("p1",1);
        dual.resolve(true,"Cube",true,"Ship");
        if(t==hx::Noclip)CHECK(!dual.canClip(false,true,0,100)&&dual.canClip(true,true,0,100));
        dual.resolve(true,"Ship",true,"Cube");
        if(t==hx::Noclip)CHECK(dual.canClip(false,true,0,100)&&!dual.canClip(true,true,0,100));
        dual.resolve(true,"Cube",true,"Cube");
        CHECK(dual.block[t]==hx::Block::Mode&&!dual.assisted);
    }
    hx::Config cfg;
    for(int i=0;i<hx::Tools;++i){
        CHECK(!hx::specs[i].title.empty());
        for(auto const& f:hx::options(i))CHECK(!f.checked(f.initial).empty());
    }
    for(auto const& f:hx::options(hx::Noclip))cfg.opt[hx::Noclip].put(f.key,f.initial);
    cfg.toggle(hx::Noclip);cfg.resolve(false,"Cube",false);
    CHECK(cfg.active[hx::Noclip]&&cfg.protect&&cfg.canClip(false,true,0,100)&&cfg.canClip(true,true,0,100));
    CHECK(!cfg.canClip(false,false,0,100));
    auto& noclip=cfg.opt[hx::Noclip];noclip.set("p1",0);
    CHECK(!cfg.canClip(false,true,0,100)&&cfg.canClip(true,true,0,100));
    noclip.set("p2",0);cfg.resolve(false,"Cube",false);CHECK(cfg.block[hx::Noclip]==hx::Block::Players);
    noclip.set("p1",1);noclip.put("mode","Ship");cfg.resolve(false,"Cube",false);
    CHECK(!cfg.active[hx::Noclip]&&cfg.reason(hx::Noclip)=="Ship only");
    cfg.resolve(false,"Ship",false);CHECK(cfg.canClip(false,true,0,100));
    noclip.put("mode","Any");noclip.set("auto",0);noclip.set("limit",2);noclip.set("minimum",96);
    CHECK(cfg.canClip(false,true,1,96)&&!cfg.canClip(false,true,2,100)&&!cfg.canClip(false,true,1,95));
    noclip.set("practice",1);cfg.resolve(false,"Cube",false);CHECK(!cfg.active[hx::Noclip]&&cfg.reason(hx::Noclip)=="Practice only");
    cfg.resolve(true,"Cube",false);CHECK(cfg.active[hx::Noclip]&&cfg.protect);
    cfg.opt[hx::Noclip].set("practice",0);cfg.resolve(false,"Cube",false);CHECK(cfg.protect);
    cfg.toggle(hx::Speed);cfg.toggle(hx::Step);CHECK(!cfg.enabled[hx::Speed]&&cfg.enabled[hx::Step]);
    cfg.toggle(hx::Step);CHECK(cfg.enabled[hx::Speed]);
    hx::Config chain;
    chain.toggle(hx::Step);chain.toggle(hx::Speed);chain.toggle(hx::ClockRate);chain.toggle(hx::Speed);
    CHECK(!chain.enabled[hx::Step]&&chain.suspended[hx::Step]==hx::ClockRate);
    chain.toggle(hx::ClockRate);CHECK(chain.enabled[hx::Step]);
    for(int i=0;i<hx::Tools;++i){
        hx::Config one;
        for(auto const& f:hx::options(i))one.opt[i].put(f.key,f.initial);
        one.toggle(i);one.resolve(false,"Cube",false);
        CHECK(one.active[i]==(!hx::practiceLocked(i)&&!hx::defaultsToPractice(i)));
        if(one.active[i]&&hx::specs[i].assist)CHECK(one.protect);
        one.resolve(true,"Cube",false);CHECK(one.active[i]&&one.count==1);
        if(hx::specs[i].assist)CHECK(one.protect);
        one.toggle(i);one.resolve(true,"Cube",false);CHECK(!one.active[i]&&one.count==0&&!one.protect);
    }
    hx::ClickCycle cycle;int presses=0,releases=0;
    auto countEdges=[&](bool down){if(down)++presses;else ++releases;};
    cycle.tick(true,0,10,.5,countEdges);
    cycle.tick(true,std::numeric_limits<double>::quiet_NaN(),10,.5,countEdges);
    CHECK(presses==0&&releases==0);
    for(int frame=0;frame<119;++frame)cycle.tick(true,1./120,10,.5,countEdges);
    CHECK(presses==10&&releases==10);
    cycle.tick(true,1./120,10,.5,countEdges);cycle.tick(false,0,10,.5,countEdges);CHECK(presses==11&&releases==11);
    cycle.manual(true);cycle.tick(true,.1,10,.5,countEdges);CHECK(presses==11&&releases==11);
    hx::Stats stats;stats.reset();stats.current.press(true,0,true);stats.current.sample(.25,25,1,2,false);
    stats.contact(42,0,25);stats.contact(42,0,25);CHECK(stats.current.contacts==1);
    stats.current.sample(.25,50,3,4,true);CHECK(stats.current.accuracy()==50);
    stats.finish(40,40);stats.finish(40,40);CHECK(stats.successes==1);
    stats.reset();CHECK(stats.previous.progress==50&&stats.current.contacts==0);
    CHECK(stats.bucket(100)==19&&stats.bucket(0)==0);
    for(int i=0;i<600;++i)stats.tick(1./120,25);
    CHECK(stats.frames.size()==120&&std::abs(stats.average-120)<.001);
 }
 {
    namespace hx=hypermenu::hx;
    hx::Project doc;hx::Layout layout;
    auto panel=doc.add(hx::Component);auto a=doc.add(hx::Label),b=doc.add(hx::Label),c=doc.add(hx::Label);
    doc.find(panel)->put("type","Row");
    for(auto id:{a,b,c}){
        auto q=doc.find(id);q->set("parent",panel);q->set("x",0);q->set("y",0);q->set("width",20);
    }
    layout.build(doc);
    CHECK(layout.at(b).x-layout.at(a).x==24&&layout.at(a).y==layout.at(b).y);
    doc.find(panel)->put("type","Grid");layout.build(doc);
    CHECK(layout.at(c).x==layout.at(a).x&&layout.at(c).y==layout.at(a).y-23);
    doc.find(panel)->put("type","Scroll view");layout.build(doc);
    CHECK(layout.at(c).clip==panel&&layout.at(panel).extent==23);
    layout.shift(panel,500);CHECK(layout.at(c).y==layout.at(panel).y+3);
    layout.shift(panel,-501);CHECK(layout.at(c).y==layout.at(panel).y-20);
    doc.find(panel)->put("type","Column");layout.build(doc);
    CHECK(layout.at(a).y==layout.at(c).y+46);
    CHECK(doc.load(doc.save()).empty());
    auto t=doc.add(hx::Event);auto e=doc.find(t);e->put("action","Notify");e->put("argument","{fps:0}");
    hx::Bag env;env.set("fps",144);hx::EventBus bus;
    for(auto const& name:hx::split(hx::triggers)){
        e->put("trigger",name);e->set("limit",1);bus={};
        bus.fire(doc,name,env,4,49,51);bus.fire(doc,name,env,5,50,52);CHECK(bus.pending.size()==1);
        bus.tick(doc,env,6);CHECK(bus.notice=="144");
        CHECK(!bus.queue(*e,env,7));
    }
    auto animation=doc.add(hx::Animation);
    for(auto const& effect:hx::split(hx::effects)){
        auto q=doc.find(animation);q->put("effect",effect);q->set("keyframe",1);q->set("reverse",1);
        auto pose=hx::pose(*q,.15,false);
        CHECK(std::isfinite(pose.x+pose.y+pose.angle+pose.scale)&&pose.alpha>=0&&pose.alpha<=1);
        auto still=hx::pose(*q,.15,true);CHECK(still.alpha==1&&still.scale==1&&!still.type&&!still.count);
    }
    auto styled=hx::format("<panel opacity=0.85><b><i><u><s><font=Inter><color=#FF00AA>A</color></font></s></u></i></b></panel>",env);
    CHECK(styled.error.empty()&&styled.plain=="A"&&styled.spans.front().style.yes("b"));
    CHECK(styled.spans.front().style.color("color")==0xff00aa);
    CHECK(hx::format("{max(ceil(2.1),floor(3.9)) + abs(-1)}",env).plain=="4");
    CHECK(hx::format("{min(60, fps)} {round(sin(0) + cos(0) + log(1), 2)}",env).plain=="60 1");
    CHECK(hx::format("<if fps != 144 || false>Oops<else>Yes</if>",env).plain=="Yes");
    CHECK(hx::format("<gradient=#9333EA,#D8B4FE>OK</gradient>",env).spans.front().style.yes("gradient"));
    CHECK(!hx::format("<gradient=no>bad</gradient>",env).error.empty());
    CHECK(!hx::format("<if true>missing",env).error.empty());
    CHECK(!hx::format("{fps:0.123}",env).error.empty());
    CHECK(!doc.load("@variable 1\nname fps\n").empty());
    CHECK(!doc.load("@label 1\nname A\nname B\n").empty());
    CHECK(!doc.load("@label 1\nparent 2\n@component 2\nparent 1\n").empty());
    CHECK(!doc.load("@variable 1\nname x\n@variable 2\nname x\n").empty());
    for(auto const& item:doc.items)for(int tab=0;tab<4;++tab)
        for(auto const& f:hx::properties(item,tab))CHECK(!f.name.empty()&&!f.key.empty());
 }
 {
    namespace hx=hypermenu::hx;
    hx::Project doc;
    int n=doc.add(hx::Label),hud=doc.add(hx::Hud),event=doc.add(hx::Event),anim=doc.add(hx::Animation),v=doc.add(hx::Variable);
    auto label=doc.find(n);label->set("hud",hud);label->set("event",event);label->put("text","{multiplier * 2}");
    doc.find(v)->put("name","multiplier");doc.find(event)->set("animation",anim);doc.find(event)->set("target",n);
    doc.add(hx::Image);
    auto bundle=doc.bundle(n);CHECK(bundle.find("@image")==std::string::npos);
    hx::Project dest;dest.add(hx::Label);int root=0;
    CHECK(dest.merge(bundle,root).empty());CHECK(root!=n&&dest.items.size()==6);
    auto trig=dest.find(dest.find(root)->link("event"));
    CHECK(trig&&trig->link("target")==root&&dest.find(trig->link("animation"))->kind==hx::Animation);
    CHECK(dest.merge(bundle,root).empty()&&dest.list(hx::Variable).size()==1);
    dest.find(dest.list(hx::Variable).front())->put("value","12");auto saved=dest.save();
    CHECK(!dest.merge(bundle,root).empty()&&dest.save()==saved);
    CHECK(!dest.merge("@label 1\nevent 2\n",root).empty()&&dest.save()==saved);
    CHECK(!dest.load("@variable 2\nname a-b\n").empty());
 }
 {
    namespace hx=hypermenu::hx;
    hx::Item comp;comp.kind=hx::Component;comp.id=8;
    CHECK(hx::tagItem("<progressbar value={progress} max=100 width=240 height=12 radius=6 color=#9333EA background=#262626 animation=smooth />",comp).empty());
    CHECK(comp.type()=="Progress bar"&&comp.n("width")==240&&comp.get("value")=="progress"&&comp.yes("smooth"));
    CHECK(hx::tagItem("<graph\ntype=line value={fps * 2} history=10s color=#A855F7 width=200 height=80 smooth=true />",comp).empty());
    CHECK(comp.type()=="Graph"&&comp.get("graph")=="Line"&&comp.n("history")==10&&comp.get("value")=="fps * 2");
    auto unchanged=hx::document(comp);
    CHECK(!hx::tagItem("<image file='bad.png'/> <image/>",comp).empty()&&hx::document(comp)==unchanged);
    CHECK(!hx::tagItem("<graph type='bad />",comp).empty());
    CHECK(!hx::tagItem("<execute path=local/>",comp).empty());
    CHECK(!hx::tagItem("<graph value={oops />",comp).empty());
    CHECK(hx::tagItem("<text><b>Run</b> {runTime:mm:ss}</text>",comp).empty());
    CHECK(comp.type()=="Text"&&comp.get("text")=="<b>Run</b> {runTime:mm:ss}");
    comp.put("text","<animation type=fade-in duration=250ms>FPS: {fps}</animation>");
    auto ani=hx::inlineAnimation(comp);CHECK(ani.has_value()&&ani->n("duration")==250&&ani->get("effect")=="fade-in");
    CHECK(hx::pose(*ani,.125,false).alpha==.5);
 }
