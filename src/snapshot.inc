double editorAt=0,editorFPS=0,nextBackup=0;
std::string editorKey(LevelEditorLayer* e){
    return "hyper-local-"+std::to_string(std::hash<std::string>{}(std::string(e->m_level->m_levelName)+"-"+std::to_string(int(e->m_level->m_levelID))))+"-";
}
int snapshot(LevelEditorLayer* l){
    if(!l||!l->m_level)return -1;
    auto raw=l->getLevelString();if(raw.empty()||raw.size()>8000000)return -1;
    auto k=editorKey(l);int slot=std::clamp(mod()->getSavedValue<int>(k+"next",0),0,4);
    auto prefix=k+std::to_string(slot);
    if(!geode::utils::file::writeString(mod()->getSaveDir()/(prefix+".level"),raw).isOk())return -1;
    mod()->setSavedValue(prefix+"-title",std::to_string(l->m_objects?l->m_objects->count():0)+" objects");
    mod()->setSavedValue(k+"next",(slot+1)%5);return slot;
}
