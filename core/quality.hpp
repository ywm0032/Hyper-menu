#pragma once
#include "controls.hpp"
#include "telemetry.hpp"

namespace hypermenu::hx {
struct RunEntry {
    double progress=0,seconds=0,accuracy=0,cps=0;
    int deaths=0;
    bool practice=false,assisted=false;
};
struct RunLog {
    std::deque<RunEntry> entries;
    void add(RunEntry entry){
        entries.push_back(entry);
        if(entries.size()>64)entries.pop_front();
    }
    string save()const{
        string s;
        for(auto r:entries)s+=decimal(r.progress,2)+"|"+decimal(r.seconds,3)+"|"+decimal(r.accuracy,2)+"|"+
            decimal(r.cps,2)+"|"+decimal(r.deaths)+"|"+decimal(r.practice)+"|"+decimal(r.assisted)+"\n";
        return s;
    }
    void load(View text){
        entries.clear();
        if(text.size()>16000)return;
        for(auto& row:split(text,'\n')){
            auto v=split(row);if(v.size()!=7)continue;
            std::array<double,7> n{};bool ok=true;
            for(size_t i=0;i<v.size();++i)ok&=numeric(v[i],n[i])&&n[i]>=0;
            if(ok&&n[0]<=100&&n[1]<=86400&&n[2]<=100&&n[3]<=1e6&&n[4]<=1&&n[5]<=1&&n[6]<=1)
                add({n[0],n[1],n[2],n[3],int(n[4]),bool(n[5]),bool(n[6])});
        }
    }
    std::deque<double> graph(View metric)const{
        std::deque<double> data;
        std::array<double,20> buckets{};
        for(auto& run:entries){
            int i=std::clamp(int(run.progress/5),0,19);
            if(metric=="Attempts")++buckets[i];
            else if(metric=="Deaths")buckets[i]+=run.deaths;
            else data.push_back(metric=="CPS"?run.cps:metric=="Playtime"?run.seconds:metric=="Accuracy"?run.accuracy:run.progress);
        }
        if(!entries.empty()&&(metric=="Attempts"||metric=="Deaths"))data.assign(buckets.begin(),buckets.end());
        return data;
    }
    int recommend(Stats const& stats)const{
        std::array<double,20> score{};
        for(int i=0;i<20;++i)score[i]=stats.deaths[i]+.45*stats.lastDeaths[i];
        double weight=.8;
        for(auto i=entries.rbegin();i!=entries.rend();++i){
            if(i->deaths)score[stats.bucket(i->progress)]+=weight;
            weight*=.965;
        }
        auto top=std::max_element(score.begin(),score.end());
        return *top>0?int(top-score.begin())*5:-1;
    }
};
inline string savePath(Attempt const& a){
    string data;
    auto n=a.path.size();
    auto count=std::min<size_t>(n,1800);
    for(size_t i=0;i<count;++i){
        auto& p=a.path[i*(n-1)/std::max<size_t>(1,count-1)];
        data+=decimal(p.t,4)+"|"+decimal(p.x,2)+"|"+decimal(p.y,2)+"|"+decimal(p.progress,2)+"\n";
    }
    return data;
}
inline Attempt loadPath(View source){
    Attempt path;
    if(source.size()>144000)return {};
    for(auto& line:split(source,'\n')){
        if(line.empty())continue;
        auto cells=split(line);
        double t,x,y,p;
        if(path.path.size()>=1800||cells.size()!=4||!numeric(cells[0],t)||!numeric(cells[1],x)||
           !numeric(cells[2],y)||!numeric(cells[3],p)||t<path.time||t>86400||std::abs(x)>1e8||std::abs(y)>1e8||p<0||p>100)return {};
        path.path.push_back({t,x,y,float(p),0});path.time=t;path.progress=std::max(path.progress,p);
    }
    return path;
}
inline string clockText(double seconds,bool tenths){
    int ticks=std::isfinite(seconds)?int(std::clamp(seconds,0.,1e7)*10):0;
    int s=ticks/10%60;
    return std::to_string(ticks/600)+":"+(s<10?"0":"")+std::to_string(s)+(tenths?"."+std::to_string(ticks%10):"");
}
struct Budget {
    double elapsed=0;
    bool low=false;
    void sample(double fps,double target,double recovery,double dt){
        if(fps<=0||dt<=0||!std::isfinite(fps+dt))return;
        bool change=low?fps>=target*.975:fps<target*.92;
        if(!change)elapsed=0;
        else if((elapsed+=std::min(dt,.25))>=(low?recovery:.6)){low=!low;elapsed=0;}
    }
};
// Keep each scalar in a separate escaped record. Validate before applying any edit.
inline string packFields(Bag const& data){
    string result;
    for(auto& [k,v]:data.data)result+=k+"="+escape(v)+"\n";
    return result;
}
inline bool unpackFields(View source,Bag& dest){
    Bag data;
    if(source.empty()||source.size()>196608||source.find('\0')!=View::npos)return false;
    while(!source.empty()){
        auto next=source.find('\n');if(next==View::npos)return false;
        auto row=source.substr(0,next);source.remove_prefix(next+1);
        auto sep=row.find('=');
        if(!sep||sep==View::npos||sep>64||data.data.size()>4096)return false;
        string k(row.substr(0,sep)),v=unescape(row.substr(sep+1));
        if(data.data.count(k)||!validText(v)||v.size()>4096)return false;
        data.put(k,v);
    }
    dest=std::move(data);return true;
}
inline string captureTools(Config const& cfg){
    Bag data;data.set("schema",1);
    for(int i=0;i<Tools;++i){
        string base=std::to_string(i)+".";
        data.set(base+"onFlag",cfg.enabled[i]);data.set(base+"blocker",cfg.suspended[i]);
        for(auto& field:options(i))data.put(base+field.key,field.read(cfg.opt[i]));
    }
    return packFields(data);
}
inline bool unpackTools(View data,Config& cfg){
    Bag fields;
    if(!unpackFields(data,fields)||fields.get("schema")!="1")return false;
    Config next;
    for(int i=0;i<Tools;++i){
        auto base=std::to_string(i)+".";
        auto enabled=fields.get(base+"onFlag");
        double blocker=-1;
        if((enabled!="0"&&enabled!="1")||!numeric(fields.get(base+"blocker"),blocker)||
           blocker< -1||blocker>=int(Tools)||std::floor(blocker)!=blocker||blocker==i)return false;
        next.enabled[i]=enabled=="1";next.suspended[i]=int(blocker);
        for(auto& f:options(i))next.opt[i].put(f.key,f.restored(fields.get(base+f.key,f.initial)));
        if(next.enabled[i])for(int j=0;j<i;++j)if(next.enabled[j]&&conflicting(i,j))return false;
    }
    cfg=std::move(next);return true;
}
struct ProfileRule {
    string level;
    int mode=-1,practice=-1;
    bool matches(View key,int current,bool practicing)const{
        return (!level.empty()||mode>=0||practice>=0)&&(level.empty()||level==key)&&
            (mode<0||mode==current)&&(practice<0||practice==int(practicing));
    }
};
inline Fields const& themeFields(){
    static const auto fields=[]{
        auto list=fieldsFor(menuOptions,"theme|dim|accentOn|accent|upper|lower|uiScale|orbScale|orbAlpha|pop|animate|fadeIn|scaleIn|slide|duration|snow|blur|notice");
        list.push_back(flagField("no-glow","Disable glow"));
        list.push_back(flagField("orb-small","Compact H"));
        list.emplace_back("accent-index","Accent index",0,0,3);
        return list;
    }();
    return fields;
}
inline std::vector<uint8_t> themeFile(Bag const& values,std::vector<uint8_t> const& image){
    Bag clean;
    for(auto& f:themeFields())clean.put(f.key,f.restored(f.read(values)));
    auto header="HYPER-THEME-1\n"+packFields(clean)+"\n";
    std::vector<uint8_t> bytes(header.begin(),header.end());
    if(clean.get("theme")=="Image")bytes.insert(bytes.end(),image.begin(),image.end());
    return bytes;
}
inline bool parseTheme(std::vector<uint8_t> const& bytes,Bag& values,std::vector<uint8_t>& image){
    if(bytes.size()<16||bytes.size()>2097152+8192)return false;
    View file(reinterpret_cast<char const*>(bytes.data()),bytes.size());
    constexpr View magic="HYPER-THEME-1\n";
    auto end=file.find("\n\n");
    if(!file.starts_with(magic)||end==View::npos||end>8190||end<magic.size())return false;
    Bag temp;
    if(!unpackFields(file.substr(magic.size(),end+1-magic.size()),temp)||temp.data.size()!=themeFields().size())return false;
    for(auto& f:themeFields()){
        auto v=temp.get(f.key);
        if(v.empty()||f.checked(v)!=v)return false;
    }
    if((end+2<bytes.size())!=(temp.get("theme")=="Image"))return false;
    image.assign(bytes.begin()+end+2,bytes.end());
    values=std::move(temp);return true;
}
inline string audioExtension(std::vector<uint8_t> const& file){
    if(file.size()<16)return {};
    View data(reinterpret_cast<char const*>(file.data()),file.size());
    if(data.starts_with("RIFF")&&data.substr(8,4)=="WAVE")return ".wav";
    if(data.starts_with("OggS"))return ".ogg";
    if(data.starts_with("ID3")||(file[0]==255&&(file[1]&0xe0)==0xe0))return ".mp3";
    return {};
}
inline int wheelSlot(float dx,float dy,float radius,int count){
    if(count<=0||radius<=0||!std::isfinite(dx+dy+radius))return -1;
    float distance=std::hypot(dx,dy);
    if(distance<radius*.44f||distance>radius*1.65f)return -1;
    constexpr double tau=6.283185307179586;
    return (int(std::lround(std::atan2(dx,dy)*count/tau))+count)%count;
}
} // namespace hypermenu::hx
