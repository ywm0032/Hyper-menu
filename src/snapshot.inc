double editorAt=0,editorFPS=0,nextBackup=0;
std::string editorKey(LevelEditorLayer* e){
    return "hyper-local-"+std::to_string(std::hash<std::string>{}(std::string(e->m_level->m_levelName)+"-"+std::to_string(int(e->m_level->m_levelID))))+"-";
}
int snapshot(LevelEditorLayer* l){
    if(!l||!l->m_level||!l->m_editorUI||l->m_playbackMode!=PlaybackMode::Not)return -1;
    auto raw=l->getLevelString();if(raw.empty()||raw.size()>8000000)return -1;
    auto k=editorKey(l);int slot=std::clamp(mod()->getSavedValue<int>(k+"next",0),0,4);
    auto prefix=k+std::to_string(slot);
    if(!geode::utils::file::writeString(mod()->getSaveDir()/(prefix+".level"),raw).isOk())return -1;
    mod()->setSavedValue(prefix+"-title",std::to_string(l->m_objects?l->m_objects->count():0)+" objects");
    mod()->setSavedValue(k+"next",(slot+1)%5);return slot;
}
struct EditorPreview {
    static constexpr auto id="ywm0032.hyper-menu/editor-trails";
    std::deque<CCPoint> samples;
    bool wave=false,ghost=false,smooth=false,dirty=false;
    double sampleAt=0;
    void load(){
        wave=flag("editor-wave");ghost=flag("editor-ghost");smooth=flag("editor-smooth");
        samples.clear();dirty=true;sampleAt=0;
    }
    void update(LevelEditorLayer* l){
        if(!l||!l->m_objectLayer)return;
        if((!wave&&!ghost)||!l->m_player1||l->m_playbackMode==PlaybackMode::Not){
            if(dirty||!samples.empty()){
                if(auto n=l->m_objectLayer->getChildByID(id))n->removeFromParent();
                samples.clear();dirty=false;
            }
            return;
        }
        auto now=nowSeconds();
        if(now<sampleAt||l->m_playbackMode==PlaybackMode::Paused)return;
        sampleAt=now+1./120;
        auto player=l->m_player1;
        auto point=player->getPosition();
        if(!std::isfinite(point.x)||!std::isfinite(point.y))return;
        if(!samples.empty()){
            float gap=std::hypot(point.x-samples.back().x,point.y-samples.back().y);
            if(gap>95)samples.clear();
            else if(gap<.2f)return;
        }
        samples.push_back(point);if(samples.size()>80)samples.pop_front();
        auto pen=canvasFor(l->m_objectLayer,id,9901);dirty=true;
        auto prev=samples.front();
        for(size_t i=1;i<samples.size();++i){
            auto here=samples[i];float alpha=float(i)/samples.size();
            if(smooth&&i+1<samples.size()){
                here.x=(samples[i-1].x+2*here.x+samples[i+1].x)*.25f;
                here.y=(samples[i-1].y+2*here.y+samples[i+1].y)*.25f;
            }
            if(wave&&player->m_isDart&&(here.x!=prev.x||here.y!=prev.y))
                pen->drawSegment(prev,here,2.2f,ink(0xb968ff,alpha));
            if(ghost&&(samples.size()-i)%8==0){
                float r=11*player->m_vehicleSize;
                rect(pen,here.x-r,here.y-r,2*r,2*r,3,ink(0x98dfff,alpha*.2f),ink(0x98dfff,alpha*.65f));
            }
            prev=here;
        }
    }
} editorPreview;
