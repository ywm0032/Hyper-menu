{
    namespace hx=hypermenu::hx;
    namespace wb=hypermenu::workbench;
    namespace book=hypermenu::manual;
    auto const& pages=book::articles();
    std::set<std::string> keys;
    int samples=0,tools=0,vars=0;
    hx::Bag stats;
    for(auto const& key:hx::variables)stats.set(key,0);
    stats.set("fps",120);stats.put("gamemode","Ship");stats.put("player.name","Tester");
    for(auto const& a:pages){
        CHECK(!a.title.empty()&&!a.body.empty()&&keys.insert(a.key()).second);
        CHECK(std::find(book::chapters.begin(),book::chapters.end(),a.chapter)!=book::chapters.end());
        if(a.tool>=0)++tools;
        if(a.chapter=="Variables"){CHECK(stats.data.contains(a.title)&&!a.body.starts_with("Current value in the Formatting"));++vars;}
        if(a.code.empty())continue;
        ++samples;
        CHECK(!a.destination().empty());
        std::string error;
        if(a.sample==book::formatSample)error=hx::format(a.code,stats).error;
        else if(a.sample==book::quickSample)error=hypermenu::studio::parse(a.code).error;
        else if(a.sample==book::expressionSample){
            hx::Expression expression(stats,a.code);expression.evaluate();error=expression.error;
        }else{
            hx::Project project;auto item=*project.find(project.add(a.sample));
            error=hx::tagItem(a.code,item);
            if(error.empty())error=project.load(hx::document(item));
            if(error.empty()&&item.type()=="Text")error=hx::format(item.get("text"),stats).error;
        }
        if(!error.empty())std::cerr<<a.title<<" / "<<error<<"\n";
        CHECK(error.empty());
    }
    CHECK(samples>100&&pages.size()>270&&vars==int(hx::variables.size()));
#ifdef GEODE_IS_WINDOWS
    CHECK(tools==hx::Tools);
#else
    CHECK(tools==hx::Tools-1);
#endif
    book::Reader reader;reader.restore("","");
    CHECK(reader.article()&&reader.article()->chapter=="Start here");
    for(auto const& chapter:book::chapters){reader.filter(chapter,"");CHECK(!reader.rows.empty());}
    reader.filter("","hitbox trail");CHECK(reader.article()&&reader.article()->tool==hx::BoxTrail);
    auto key=reader.article()->key(),saved=reader.toggle();
    book::Reader restored;restored.restore(key,saved);
    CHECK(restored.article()->key()==key&&restored.marks.count(key));
    restored.filter("","",true);CHECK(restored.rows.size()==1);
    CHECK(restored.toggle().empty()&&!restored.article());
    reader.filter("","missing-result-sentinel");reader.select(-1);CHECK(!reader.article());
    reader.filter("Editor Tools","stairs");CHECK(!reader.rows.empty());
    CHECK(book::wrap("abc def ghijkl",10).size()==2);
    std::cout<<pages.size()<<" guide articles, "<<samples<<" working examples, "<<tools<<" tools and "<<vars<<" variables\n";
    std::vector<wb::Point> p={{120,50},{80,40},{95,80},{130,45}};
    hx::Bag prefs;prefs.set("columns",2);
    for(int i=0;i<wb::MoveCount;++i){
        auto plan=wb::arrange(p,i,prefs);
        CHECK(plan.ready()&&plan.before==p&&plan.after.size()==p.size());
        for(auto& point:plan.after)CHECK(point.valid());
    }
    auto spaced=wb::arrange(p,wb::SpreadX,prefs);
    CHECK(spaced.after[1].x==80&&spaced.after[3].x==130);
    CHECK(std::abs(spaced.after[2].x-96.66667f)<.001f);
    auto grid=wb::arrange(p,wb::Grid,prefs);
    CHECK(grid.after[1].x==90&&grid.after[1].y==45&&grid.after[3].x==120&&grid.after[3].y==75);
    CHECK(wb::arrange(p,wb::MidX,prefs).after[0].x==105);
    CHECK(wb::arrange(p,wb::NudgeLeft,prefs).after[2].x==90);
    auto ring=wb::arrange(p,wb::Ring,prefs);
    for(auto q:ring.after)CHECK(std::abs(std::hypot(q.x-105,q.y-60)-90)<.001);
    CHECK(!wb::arrange({},0,prefs).ready());
    CHECK(!wb::arrange({{1,2}},wb::Row,prefs).ready());
    CHECK(!wb::arrange({{1,2},{3,4}},wb::SpreadY,prefs).ready());
    CHECK(!wb::arrange(std::vector<wb::Point>(2001),wb::Snap,prefs).ready());
    prefs.set("angle",360);CHECK(!wb::arrange(p,wb::Arc,prefs).ready());
    CHECK(wb::snap(25,30,15)==15&&wb::snap(32,30,15)==45&&wb::snap(32,30)==30);
    wb::Object obj;obj.id=7;obj.p={15,45};prefs.set("id",7);
    wb::Search filter(prefs);CHECK(filter.matches(obj));
    filter.mode="Off grid";CHECK(!filter.matches(obj));obj.p.x+=.1f;CHECK(filter.matches(obj));
    filter.mode="Duplicates";CHECK(!filter.matches(obj)&&filter.matches(obj));
    obj.layer=3;CHECK(!filter.matches(obj));
    filter.mode="Target group";obj.target=7;CHECK(filter.matches(obj));filter.selectedOnly=true;CHECK(!filter.matches(obj));
    filter.mode="Inverted selection";CHECK(filter.matches(obj));
    wb::Density density;for(auto q:p)density.bounds.add(q);for(auto q:p)density.add(q);
    CHECK(density.counts[0]==1&&density.counts[31]==1&&density.total==4);
    CHECK(density.focus(0)==p[1]);
    for(int hz:{30,60,90,120,144,240,360}){
        hx::BoxHistory h;
        for(int i=0;i<=hz;++i){
            hx::BoxSample sample;sample.time=double(i)/hz;sample.normalise(300*float(sample.time),0,1);
            h.observe(sample,.004);
        }
        CHECK(h.size==hx::maxBoxSamples);
        for(int i=0;i<120;++i){
            auto const& box=h.recent(i);CHECK(std::abs(box.outer.x-(300-1.2f*i))<.001f);
            CHECK(box.inner.x==box.outer.x&&box.inner.w==9);
        }
        hx::BoxSample mini;mini.time=1.02;mini.normalise(306,0,.6f);h.observe(mini,.004);
        CHECK(h.recent(0).outer.w==18&&h.recent(1).outer.w==30);
        mini.time+=.02;mini.outer.x=mini.inner.x=900;h.observe(mini,.004);CHECK(h.size==1);
    }
}
