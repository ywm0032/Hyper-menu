{
    namespace hx=hypermenu::hx;
    for(auto view:{hx::Viewport::fit(2340,1080),hx::Viewport::fit(1920,1080),hx::Viewport::fit(1080,810),hx::Viewport::fit(3440,1440)}){
        hx::Project doc;hx::Layout layout;
        for(int kind:{hx::Label,hx::Image,hx::Component}){
            int id=doc.add(kind);
            auto& item=*doc.find(id);
            for(int a=0;a<9;++a)for(int degrees:{0,17,90,260})for(double scale:{.5,1.,1.5}){
                item.set("width",86);item.set("height",18);item.set("scale",scale);item.set("rotation",degrees);
                hx::anchorItem(item,a);layout.build(doc,view);
                auto b=layout.at(id);
                auto ext=hx::halfExtent(b.w,b.h,float(scale),float(degrees));
                CHECK(std::abs(b.x+b.w/2-(a%3==0?ext.x+8:a%3==1?view.w/2:view.w-8-ext.x))<.001);
                CHECK(std::abs(b.y+b.h/2-(a/3==0?view.h-8-ext.y:a/3==1?view.h/2:8+ext.y))<.001);
                if(kind==hx::Label&&a==4)CHECK(item.get("align")=="Centre");
                layout.place(doc,item,{115.25f,97.75f},91,27);layout.build(doc,view);
                b=layout.at(id);CHECK(std::abs(b.x+b.w/2-115.25f)<.001&&std::abs(b.y+b.h/2-97.75f)<.001);
                auto v=hx::rotatePoint(hx::rotatePoint({17,-3},float(degrees)),-float(degrees));
                CHECK(std::abs(v.x-17)<.0001&&std::abs(v.y+3)<.0001);
            }
        }
    }
    CHECK(hx::dragAxis(218,60,440,5,3)==220&&hx::dragAxis(51,60,440,5,3)==60);
    CHECK(hx::dragAxis(280,300,440,5,3)==220);
    CHECK(hx::lineOrigin(180,2,102,5,.5f,"Centre")==64);
    CHECK(hx::lineOrigin(180,2,102,5,1,"Right")==73);
    CHECK(hx::lineOrigin(180,2,102,5,1,"Left")==3);
    hx::Project doc;int group=doc.add(hx::Component),id=doc.add(hx::Label);
    auto& parent=*doc.find(group);auto& item=*doc.find(id);
    parent.put("type","Container");parent.set("width",240);parent.set("height",140);
    item.set("parent",group);hx::anchorItem(item,4);
    hx::Layout layout;layout.build(doc);
    auto a=layout.at(group),b=layout.at(id);
    CHECK(a.x+a.w/2==b.x+b.w/2&&a.y+a.h/2==b.y+b.h/2);
    layout.place(doc,item,{130.5f,180},152,35);layout.build(doc);b=layout.at(id);
    CHECK(b.x+b.w/2==130.5f&&b.y+b.h/2==180);
    auto fonts=hx::properties(item,1);CHECK(hx::split(fonts.front().options).size()==12);
    for(auto const& name:hx::split(fonts.front().options)){
        auto preview=hx::format("<font="+name+">123</font>",{});
        CHECK(preview.error.empty()&&preview.spans.front().style.get("font")==name);
    }
    hx::OverlayHistory overlay;
    hx::BoxSample sample{};sample.normalise(20,60,.6f);
    CHECK(sample.outer.w==18&&std::abs(sample.inner.w-5.4f)<.001);
    for(int i=0;i<240;++i){
        sample.time=i*.01;sample.outer.x=float(i);sample.inner.x=float(i);
        overlay.boxes[0].observe(sample,.01);
        sample.outer.x+=30;overlay.boxes[1].observe(sample,.01);
    }
    CHECK(overlay.boxes[0].size==hx::maxBoxSamples&&overlay.boxes[0].recent(143).outer.x==96);
    CHECK(overlay.boxes[1].recent(0).outer.x==269&&overlay.boxes[0].recent(0).outer.x==239);
    sample.time=3;sample.outer.x=1200;overlay.boxes[0].observe(sample,.01);CHECK(overlay.boxes[0].size==1);
    overlay.marks[0].push({30,40,.1,true});CHECK(overlay.marks[0].recent(0).down);
    CHECK(!overlay.milestone(3,10,5)&&overlay.milestone(10,10,5)==10);
    CHECK(!overlay.milestone(7,10,5)&&!overlay.milestone(14,10,5)&&overlay.milestone(31,10,5)==30);
    CHECK(!overlay.milestone(100,10,5));
    overlay.reset();CHECK(!overlay.marks[0].size&&!overlay.boxes[1].size&&overlay.high==0);
    for(auto t:{hx::Guides,hx::GroundState,hx::InputMarks,hx::ProgressAlert}){
        hx::Config cfg;cfg.toggle(t);cfg.resolve(false,"Cube",true);
        CHECK(cfg.active[t]);cfg.opt[t].set("practice",1);cfg.resolve(false,"Cube",true);CHECK(!cfg.active[t]);
        cfg.resolve(true,"Cube",true);CHECK(cfg.active[t]);
    }
    CHECK(!hx::welcomeFrame(0,6,false).shade&&hx::welcomeFrame(0,6,true).ready());
    auto pause=hx::welcomeFrame(1.7f,8,false);
    CHECK(pause.title==1&&pause.name==0&&!pause.ready());
    auto f=hx::welcomeFrame(6,24,false);CHECK(f.name==1&&f.ready()&&f.rise==1);
    for(size_t count:{1,2,8,21,64}){
        for(size_t i=0;i<count;++i){
            CHECK(hx::letterReveal(0,i,count)==0&&hx::letterReveal(1,i,count)==1);
            int partial=0;float prev=0;
            for(int n=1;n<=120;++n){
                float a=hx::letterReveal(n/120.f,i,count);
                CHECK(a>=prev&&a<=1);
                if(i)CHECK(a<=hx::letterReveal(n/120.f,i-1,count));
                partial+=a>0&&a<1;prev=a;
            }
            CHECK(partial>=25);
        }
    }
    for(int hz:{30,60,90,120,144,240}){
        hx::GuidePages p;p.select(1,false);
        CHECK(!p.advance(NAN)&&!p.advance(-1)&&p.position==0);
        for(int tick=1;tick<=hz;++tick){
            float last=p.position;
            p.advance(1.f/hz);
            CHECK(p.position>=last&&p.position<=1);
            CHECK(std::abs(p.position-hx::easeGuide(float(tick)/hz/.37f))<.00001f);
        }
        CHECK(!p.moving&&p.position==1);
        p.select(7,false);CHECK(p.jumping());p.advance(.185f);
        CHECK(std::abs(p.offset(1)+.5f)<.00001f&&std::abs(p.offset(7)-.5f)<.00001f);
        for(int j=2;j<7;++j)CHECK(p.offset(j)>=1);
        p.advance(.2f);CHECK(!p.jumping()&&p.position==7);
        p.hold();p.drag(144,400,false);p.release(144,0,.2f,400,false);
        float start=p.position;p.advance(.001f);
        CHECK(std::abs((start-p.position)*1000-1.8f)<.05f);
        p.hold();start=p.position;CHECK(!p.advance(1)&&p.position==start);
        p.release(-100,0,.2f,400,false);p.advance(1);CHECK(p.position==7);
    }
    for(bool reduced:{false,true}){
        hx::GuidePages pages;
        pages.hold();pages.drag(-190,380,reduced);CHECK(pages.position==(reduced?0:.5f));
        pages.release(-190,0,.3f,380,reduced);CHECK(pages.page==1);
        for(int i=0;i<100;++i)pages.advance(.01f);
        CHECK(pages.position==1&&!pages.moving);
        pages.select(30,reduced);pages.advance(1);CHECK(pages.page==hx::guideCount-1&&pages.position==hx::guideCount-1);
        pages.hold();pages.release(-120,0,.35f,380,reduced);CHECK(pages.page==hx::guideCount-1);
        pages.hold();pages.release(120,1,.35f,380,reduced);CHECK(pages.page==hx::guideCount-2);
        pages.select(0,reduced);pages.advance(1);CHECK(pages.position==0);
    }
}
