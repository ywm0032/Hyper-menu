class $modify(HyperParticleDraw,CCParticleSystemQuad){
    void draw(){
        auto frame=ParticleFrame::drawing;
        if(!frame||!frame->hides(this))CCParticleSystemQuad::draw();
    }
};
class $modify(HyperParticleBatch,CCParticleBatchNode){
    void draw(){
        auto frame=ParticleFrame::drawing;
        if(!frame){CCParticleBatchNode::draw();return;}
        if(frame->filter.all)return;
        auto children=getChildren();
        if(!children||!children->count()){CCParticleBatchNode::draw();return;}
        unsigned hidden=0;
        for(auto item:CCArrayExt<CCParticleSystem>(children))if(frame->hides(item))++hidden;
        if(!hidden){CCParticleBatchNode::draw();return;}
        if(hidden==children->count())return;
        auto atlas=getTextureAtlas();
        if(!atlas){CCParticleBatchNode::draw();return;}
        {
            hx::QuadMask<ccV3F_C4B_T2F_Quad> mask(atlas->getQuads(),atlas->getTotalQuads());
            for(auto item:CCArrayExt<CCParticleSystem>(children))
                if(item&&frame->hides(item))mask.hide(item->getAtlasIndex(),item->getTotalParticles());
            atlas->setDirty(true);
            CCParticleBatchNode::draw();
        }
        atlas->setDirty(true);
    }
};
