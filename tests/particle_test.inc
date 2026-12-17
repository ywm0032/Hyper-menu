{
    namespace h=hypermenu::hx;
    h::Config cfg;
    auto filter=[&](bool photo=false,bool reduced=false,bool suspend=false){
        return h::ParticleFilter::resolve(cfg,photo,reduced,suspend);
    };
    CHECK(!filter().any());
    cfg.active[h::Particles]=true;
    auto all=filter();
    CHECK(all.all&&all.land&&all.move&&all.ship&&all.robot&&all.ufo&&all.dash&&all.swing&&all.temp&&all.level&&all.death);
    CHECK(!filter(false,false,true).any());
    cfg.active[h::Particles]=false;
    cfg.active[h::SelectParticles]=true;
    CHECK(filter().land&&filter().move&&!filter().level&&!filter().death);
    auto& advanced=cfg.opt[h::SelectParticles];
    for(auto const& f:h::specs[h::SelectParticles].fields)advanced.set(f.key,0);
    CHECK(!filter().any());
    for(auto const& f:h::specs[h::SelectParticles].fields){
        advanced.set(f.key,1);auto pick=filter();
        CHECK(!pick.all&&pick.any());
        CHECK(pick.land+pick.move+pick.ship+pick.robot+pick.ufo+pick.dash+pick.swing+pick.temp+pick.level+pick.death==1);
        advanced.set(f.key,0);
    }
    cfg.active[h::SelectParticles]=false;
    cfg.active[h::ShipFire]=true;
    CHECK(filter().trailing(true)&&!filter().trailing(false)&&!filter().swing);
    cfg.active[h::RobotFire]=cfg.active[h::DashFire]=true;
    CHECK(filter().ship&&filter().robot&&filter().dash&&!filter().level);
    cfg.active={};cfg.active[h::NoDeath]=true;
    CHECK(filter().death);cfg.opt[h::NoDeath].set("parts",0);CHECK(!filter().death);
    cfg.active[h::Performance]=true;
    CHECK(filter().all);cfg.opt[h::Performance].set("particles",0);CHECK(!filter().any());
    cfg.opt[h::Photo].set("particles",1);CHECK(filter(true).all&&!filter().all&&filter(false,true).all);
    std::array<int,8> quads{1,2,3,4,5,6,7,8};auto original=quads;
    {
        h::QuadMask<int> mask(quads.data(),quads.size());
        mask.hide(1,2);mask.hide(2,2);mask.hide(6,2);
        mask.hide(7,std::size_t(-1));mask.hide(std::size_t(-1),1);
        CHECK((quads==std::array<int,8>{1,0,0,0,5,6,0,0}));
    }
    CHECK(quads==original);
    h::Item item;CHECK(item.textLabel());
    item.kind=h::Component;item.put("type","Text");CHECK(item.textLabel());
    item.put("type","Button");CHECK(!item.textLabel());
    CHECK(!hypermenu::studio::parse(hypermenu::studio::starter).panel);
    CHECK(hypermenu::studio::parse("panel on\nlabel Text").panel);
    std::cout<<"Particle filter, mixed batch restore and label preview checks passed\n";
}
