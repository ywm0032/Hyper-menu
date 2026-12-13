hx::BoxSample playerSample(PlayerObject* player,int index){
    auto rect=[](CCRect const& r){
        return hx::RectSample{r.origin.x+r.size.width*.5f,r.origin.y+r.size.height*.5f,r.size.width,r.size.height};
    };
    hx::BoxSample sample;
    sample.outer=rect(player->getObjectRect());
    sample.inner=rect(player->getObjectRect(.3f,.3f));
    auto pos=player->getPosition();
    sample.normalise(pos.x,pos.y,player->m_vehicleSize);
    sample.rotation=-player->getRotation()*.01745329252f;
    sample.time=lab.stats.current.time;
    sample.state=sample.time-lab.stats.current.lastHit<.04?2:lab.stats.current.holds[index*3]>0?1:0;
    return sample;
}
void pairedBoxes(CCDrawNode* d,hx::BoxSample const& pair,float scale,float angle,
                 int outer,int inner,float fill,float width,float alpha){
    auto draw=[&](hx::RectSample const& box,int color,float rotation){
        if(box.valid())plotBox(d,{box.x,box.y},box.w*scale,box.h*scale,rotation,color,fill*alpha,width,alpha);
    };
    draw(pair.outer,outer,angle);draw(pair.inner,inner,0);
}
bool trackBoxes(){
    return enabled(hx::BoxTrail)||(enabled(hx::PauseDeath)&&lab.opt(hx::PauseDeath).yes("trail",true));
}
void recordBoxes(PlayLayer* l){
    bool recording=trackBoxes();
    for(int i=0;i<2;++i){
        auto& history=lab.overlays.boxes[i];
        auto player=i?l->m_player2:l->m_player1;
        if(!recording||!player||(i&&!l->m_gameState.m_isDualMode)){
            if(history.size)history.reset();
            continue;
        }
        if(!player->m_isDead)
            history.observe(playerSample(player,i),lab.opt(hx::BoxTrail).n("spacing",4,4,100)/1000);
    }
}
void playerOverlays(CCDrawNode* d,PlayLayer* l){
    using namespace hx;
    auto const& a=lab.opt(Boxes);auto const& trail=lab.opt(BoxTrail);
    bool live=wantsBoxes()||enabled(TestBox),rotate=a.yes("rotated");
    bool traces=enabled(BoxTrail)||(lab.deadAt>=0&&trackBoxes());
    float scale=enabled(TestBox)?float(lab.opt(TestBox).n("player",1)):1;
    for(int i=0;i<2;++i){
        auto p=i?l->m_player2:l->m_player1;
        if(!p||(i&&!l->m_gameState.m_isDualMode))continue;
        auto pos=p->getPosition();
        if(!std::isfinite(pos.x)||!std::isfinite(pos.y))continue;
        auto show=[&](int id){return enabled(id)&&lab.opt(id).yes(i?"p2":"p1",true);};
        if(show(Guides)){
            auto const& g=lab.opt(Guides);
            auto col=ink(g.color("color"),g.n("opacity",.58));
            float t=float(g.n("stroke",.7))*.5f,r=float(g.n("range",140))*.5f;
            if(g.yes("horizontal",true))d->drawSegment({pos.x-r,pos.y},{pos.x+r,pos.y},t,col);
            if(g.yes("vertical",true))d->drawSegment({pos.x,pos.y-r},{pos.x,pos.y+r},t,col);
        }
        if(show(GroundState)){
            auto const& g=lab.opt(GroundState);
            float side=float(g.n("size",20))*.5f;
            bool flip=g.yes("flip",true);
            float h=float(g.n("gap",24))*(flip&&p->m_isUpsideDown?1.f:-1.f);
            auto at=[&](float x){return flip&&p->m_isSideways?CCPoint(pos.x-h,pos.y+x):CCPoint(pos.x+x,pos.y+h);};
            d->drawSegment(at(-side),at(side),1.2f,ink(g.color(p->m_isDashing?"dash":p->m_isOnGround?"land":"air")));
        }
        auto const& history=lab.overlays.boxes[i];
        if(traces&&trail.yes(i?"p2":"p1",true)){
            int length=int(trail.n("length",120,2,maxBoxSamples)),count=std::min(length,int(history.size));
            auto opacity=float(trail.n("opacity",.9)),width=float(trail.n("stroke",.45));
            int red=trail.color("outer",0xff0000),blue=trail.color("inner",0x0000ff);
            bool fade=trail.yes("fade")&&!lab.reduced,markers=trail.yes("inputs");
            float fill=float(trail.n("fill",0,0,.3));
            // Keep the inner track continuous even where outer edges cross
            // it on a jump. Avoid overdrawing identical stationary boxes.
            for(int pass=0;pass<2;++pass)for(int j=count-1;j>=0;--j){
                auto const& s=history.recent(j);
                auto const& box=pass?s.inner:s.outer;
                if(j>0){
                    auto const& newer=history.recent(j-1);
                    auto const& next=pass?newer.inner:newer.outer;
                    if(box.x==next.x&&box.y==next.y&&box.w==next.w&&box.h==next.h&&
                       (pass||!rotate||s.rotation==newer.rotation))continue;
                }
                float alpha=opacity*(fade?1-j/float(length):1);
                plotBox(d,{box.x,box.y},box.w*scale,box.h*scale,!pass&&rotate?s.rotation:0,
                        pass?blue:red,fill*alpha,width,alpha);
            }
            if(markers)for(int j=count-1;j>=0;--j){
                auto const& s=history.recent(j);
                if(j+1<count&&history.recent(j+1).state==s.state)continue;
                d->drawDot({s.outer.x,s.outer.y},1.4f,ink(trail.color(s.state==2?"collision":s.state?"click":"release"),
                    opacity*(fade?1-j/float(length):1)));
            }
        }
        if(live&&a.yes(i?"p2":"p1",true)){
            auto pair=p->m_isDead&&history.size?history.recent(0):playerSample(p,i);
            pairedBoxes(d,pair,scale,rotate?pair.rotation:0,a.color("player",0xff0000),
                        a.color("inner",0x0000ff),float(a.n("fill",0)),float(a.n("stroke",.65)),1);
        }
        if(show(InputMarks)){
            auto const& m=lab.opt(InputMarks);auto const& marks=lab.overlays.marks[i];
            float size=float(m.n("size",2.5));double life=m.n("life",1.3,.1,5);
            bool fade=m.yes("fade",true)&&!lab.reduced;
            for(size_t k=0;k<marks.size;++k){
                auto const& dot=marks.recent(k);
                double age=(lab.stats.current.time-dot.time)/life;
                if(age>=1)break;
                if(dot.down||m.yes("release",true))
                    d->drawDot({dot.x,dot.y},size,ink(m.color(dot.down?"down":"up"),fade?1-age:1));
            }
        }
    }
}
void progressAlert(double pct){
    if(!enabled(hx::ProgressAlert)){
        lab.overlays.high=std::max(lab.overlays.high,pct);
        return;
    }
    auto const& a=lab.opt(hx::ProgressAlert);
    int mark=lab.overlays.milestone(pct,int(a.n("from",10,1,99)),int(a.n("every",10,1,50)));
    if(!mark)return;
    auto msg=std::to_string(mark)+"% reached";
    if(a.yes("best",true))msg+="   /   "+hx::decimal(lab.stats.current.time,2)+" s";
    auto tone=a.get("tone");
    toast(msg,tone=="Green"?Notice::Success:tone=="Amber"?Notice::Warning:Notice::Info,float(a.n("life",1.5)));
}
