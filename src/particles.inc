hx::ParticleFilter particleSettings(){
    return hx::ParticleFilter::resolve(lab.cfg,cleanCapture(),lab.budget,
        lab.menuOpen&&lab.menu.yes("suspend",true));
}

// A system can be pooled or attached after simulation. Match the actual
// emitter at draw time. The frame pointer is valid only inside this level's
// visit and no references to emitters survive the frame.
struct ParticleFrame {
    static inline thread_local ParticleFrame* drawing=nullptr;
    ParticleFrame* previous=drawing;
    PlayLayer* game;
    hx::ParticleFilter filter;
    explicit ParticleFrame(PlayLayer* layer):game(layer),filter(particleSettings()){
        drawing=filter.any()?this:nullptr;
    }
    ~ParticleFrame(){drawing=previous;}
    bool hides(CCParticleSystem* emitter)const{
        if(filter.all)return true;
        if(!emitter||lab.owner!=game)return false;
        for(auto p:{game->m_player1,game->m_player2}){
            if(!p||(p==game->m_player2&&!game->m_gameState.m_isDualMode))continue;
            if(emitter==p->m_landParticles0||emitter==p->m_landParticles1||
               emitter==p->m_playerGroundParticles||emitter==p->m_vehicleGroundParticles)
                return filter.land||(filter.ship&&p->m_isShip&&emitter==p->m_vehicleGroundParticles);
            if(emitter==p->m_trailingParticles)return filter.trailing(p->m_isShip);
            if(emitter==p->m_shipClickParticles)return filter.ship;
            if(emitter==p->m_robotBurstParticles)return filter.robot;
            if(emitter==p->m_ufoClickParticles)return filter.ufo;
            if(emitter==p->m_dashParticles)return filter.dash;
            if(emitter==p->m_swingBurstParticles1||emitter==p->m_swingBurstParticles2)return filter.swing;
            if(filter.level&&p->m_particleSystems&&p->m_particleSystems->containsObject(emitter))return false;
        }
        if(emitter==game->m_glitterParticles||
            (game->m_temporaryParticles&&game->m_temporaryParticles->containsObject(emitter)))return filter.temp;
        return filter.level;
    }
};
