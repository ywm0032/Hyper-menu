#pragma once
#include "lab.hpp"
#include <numeric>

namespace hypermenu::hx {
// One sample per presented game loop, independent of physics substeps and
// speed multipliers. Count complete intervals over a real-time window.
struct FrameMeter {
    double previous=-1,start=0,rate=0;
    int count=0;
    double sample(double now){
        if(!std::isfinite(now))return 0;
        if(previous<0||now<previous||now-previous>.5){
            previous=start=now;rate=0;count=0;return 0;
        }
        const double dt=now-previous;if(dt<=0)return 0;
        previous=now;++count;
        const double elapsed=now-start;
        if(elapsed>=.35||(rate==0&&elapsed>=.1)){
            rate=count/elapsed;start=now;count=0;
        }
        return dt;
    }
};
struct FrameTarget {
    double saved=0,target=0;
    double select(double current,double fps){
        if(fps>0&&std::isfinite(fps)){
            if(!saved)saved=std::isfinite(current)&&current>0?current:1./60;
            return target=1./std::clamp(fps,30.,1000.);
        }
        double previous=saved;saved=target=0;return previous;
    }
    bool shouldRestore(double requested,bool paused)const{
        return target>0&&!paused&&requested>0&&requested<.05&&std::abs(requested-target)>.0000001;
    }
};
// Rendering, the driver's swap and native waits all consume the same budget.
// Keep absolute deadlines, dropping missed frames after a stall.
struct FramePacer {
    double next=0,step=0;
    double deadline(double now,double interval){
        if(!std::isfinite(now)||!std::isfinite(interval)||interval<=0||interval>=.05){
            next=step=0;return 0;
        }
        if(interval!=step||now-next>=interval||next-now>interval+.000001){
            step=interval;next=now+step;return 0;
        }
        double due=next;
        next+=step;
        return due>now?due:0;
    }
};
struct Sample {double t,x,y;float progress;int state;};
struct Input {double t;bool down;int key;};
struct Attempt {
    double time=0,progress=0,contactTime=0,lastHit=-10,lastInput=-10;
    int clips=0;
    double lastClip=0;
    int contacts=0,clicks=0,releases=0,peak=0,shortTaps=0;
    std::vector<Input> inputs;
    std::vector<Sample> path;
    std::array<double,6> holds{};
    std::deque<double> recentPresses;
    double lastRelease=-10;
    int heldInputs()const{return int(std::count_if(holds.begin(),holds.end(),[](double t){return t>0;}));}
    bool heldBy(bool second)const{
        size_t i=second?3:0;return holds[i]>0||holds[i+1]>0||holds[i+2]>0;
    }
    const char* state()const{
        if(heldInputs())return time-lastInput<.12?"Pressed":"Holding";
        return time-lastRelease<.12?"Released":"Idle";
    }
    double accuracy()const{return time>0?std::clamp(100*(1-contactTime/time),0.,100.):100.;}
    int cps()const{
        int n=0;for(auto i=recentPresses.rbegin();i!=recentPresses.rend()&&*i>time-1;++i)++n;
        return n;
    }
    void press(bool down,int key,bool record){
        if(key<0||key>=6)return;
        if(down){
            ++clicks;holds[key]=time+1;lastInput=time;
            while(!recentPresses.empty()&&(recentPresses.front()<=time-1||recentPresses.size()>=4096))recentPresses.pop_front();
            recentPresses.push_back(time);peak=std::max(peak,int(recentPresses.size()));
        }
        else {lastRelease=time;++releases;if(holds[key]&&time+1-holds[key]<=1./240.+.0001)++shortTaps;holds[key]=0;}
        if(record){
            if(inputs.size()==4096)inputs.erase(inputs.begin(),inputs.begin()+1024);
            inputs.push_back({time,down,key});
        }
    }
    double held()const{double h=0;for(auto start:holds)if(start>0)h=std::max(h,time+1-start);return h;}
    // Track both players independently. Adjacent simulation frames are the
    // same sustained contact even when the device drops below 12 FPS.
    std::array<double,2> contactUntil{-1,-1};
    unsigned touchedPlayers=0;
    bool hit(bool second=false){
        unsigned who=second?1:0;
        bool edge=time>contactUntil[who]+1e-6;
        touchedPlayers|=1u<<who;
        contactUntil[who]=time+.025;
        lastHit=time;if(edge)++contacts;return edge;
    }
    static constexpr size_t pathLimit=14400;
    void sample(double delta,double pct,double x,double y,bool touched){
        if(!(delta>0)||!std::isfinite(time+delta))return;
        time+=delta;
        if(std::isfinite(pct))progress=std::max(progress,std::clamp(pct,0.,100.));
        if(touched){
            contactTime+=delta;
            for(unsigned i=0;i<2;++i)if(touchedPlayers&(1u<<i))
                contactUntil[i]=std::max(contactUntil[i],time);
        }
        touchedPlayers=0;
        if(!std::isfinite(x)||!std::isfinite(y)||!std::isfinite(pct)||
           (!path.empty()&&time-path.back().t<1./60.-.0001))return;
        if(path.size()>=pathLimit){
            // Keep the most recent ten seconds intact for trails and timing.
            // Thin only the older ghost path, retaining coverage from the start.
            auto cut=path.size()-600;
            double stride=(path[cut-1].t-path.front().t)/(pathLimit/2);
            size_t keep=1;
            for(size_t i=1;i<path.size();++i){
                if(i<cut&&path[i].t-path[keep-1].t<stride)continue;
                if(keep!=i)path[keep]=path[i];
                ++keep;
            }
            path.resize(keep);
        }
        path.push_back({time,x,y,float(std::clamp(pct,0.,100.)),touched?2:held()>0?1:0});
    }
    Sample const* at(double t)const{
        auto i=std::lower_bound(path.begin(),path.end(),t,[](auto const& p,double time){return p.t<time;});
        return i==path.end()?nullptr:&*i;
    }
};
struct Stats {
    Attempt current,previous,best;
    std::array<int,20> deaths{},density{},lastDeaths{};
    std::array<int,8> hits{};
    std::array<double,8> seconds{},inContact{};
    std::deque<double> frames,rates;
    int attempts=0,realDeaths=0,spikes=0,completed=0,successes=0,sections=0,collisionID=0,lastMode=0;
    double session=0,maximum=0,low=0,average=0,frame=0,ms=0,gap=0;
    bool touched=false,recorded=false;
    int bucket(double pct)const{return std::isfinite(pct)?std::min(19,int(std::clamp(pct,0.,100.)/5)):0;}
    void contact(int id,int mode,double pct,bool second=false){
        if(current.hit(second)){
            collisionID=id;gap=current.lastInput<0?-1:(current.time-current.lastInput)*1000;
            ++deaths[bucket(pct)];++hits[mode];
        }
        touched=true;
    }
    void finish(double goal,double accuracy){
        if(recorded||current.time<=0)return;
        recorded=true;
        if(current.progress>=goal&&current.accuracy()>=accuracy)++successes;else successes=0;
        if(current.progress>best.progress)best=current;
        previous=current;
    }
    void reset(){current={};current.path.reserve(600);current.inputs.reserve(100);++attempts;recorded=false;touched=false;}
    void tick(double dt,double warn){
        if(dt<=0||dt>1||!std::isfinite(dt))return;
        session+=dt;frame=dt*1000;if(frame>warn)++spikes;
        frames.push_back(frame);if(frames.size()>120)frames.pop_front();
        if(session-lastSummary>=.1||rates.empty()){
            lastSummary=session;ms=std::accumulate(frames.begin(),frames.end(),0.)/frames.size();
            auto [mn,mx]=std::minmax_element(frames.begin(),frames.end());
            maximum=1000/ *mn;low=1000/ *mx;average=1000/ms;
            rates.push_back(average);if(rates.size()>120)rates.pop_front();
        }
    }
    double lastSummary=0;
    std::array<double,3> compare()const{
        auto const& a=current.inputs;auto const& b=previous.inputs;
        double sum=0,sq=0,n=0;
        for(size_t i=0;i<std::min(a.size(),b.size());++i)if(a[i].down&&b[i].down&&a[i].key==b[i].key){
            double d=(a[i].t-b[i].t)*1000;sum+=d;sq+=d*d;++n;
        }
        if(!n)return {};
        return {sum/n,std::sqrt(std::max(0.,sq/n-sum*sum/n/n)),n};
    }
    std::vector<string> report(int tool)const{
        auto const& r=current;
        auto diff=compare();auto peak=std::max_element(deaths.begin(),deaths.end());
        int start=int(peak-deaths.begin())*5;
        switch(tool){
            case Collision:return {"Last object  "+(collisionID?std::to_string(collisionID):"None"),
                "Time since press  "+(gap<0?string("No input"):decimal(gap,1)+" ms"),
                "Contacts this run  "+decimal(r.contacts),"Per minute  "+decimal(60*r.contacts/std::max(1.,r.time),1)};
            case Coach:return {*peak?"Practise "+decimal(start)+" - "+decimal(start+5)+"%":"Record a collision first",
                "Current contacts  "+decimal(*peak),"Last session  "+decimal(lastDeaths[start/5]),
                "Suggested clean runs  "+decimal(std::clamp(2+*peak/3,2,10))};
            case Timing:return {"Matched presses  "+decimal(diff[2]),"Mean shift  "+decimal(diff[0],2)+" ms",
                "Deviation  "+decimal(diff[1],2)+" ms",diff[2]?(diff[0]<0?"Earlier than previous":"Later or equal"):"Complete two runs"};
            case Compare:{
                auto p=previous.at(r.time);
                auto delta=p&&!r.path.empty()?decimal(std::hypot(p->x-r.path.back().x,p->y-r.path.back().y),1):"No overlap";
                return {"Now  "+decimal(r.progress,2)+"%","Previous  "+decimal(previous.progress,2)+"%",
                    "Movement gap  "+delta,"Timing shift  "+decimal(diff[0],1)+" ms"};
            }
            case SessionInfo:return {"Attempts  "+decimal(attempts),"Best  "+decimal(best.progress,2)+"%",
                "Deaths  "+decimal(realDeaths),"Played  "+decimal(session,1)+"s"};
            default:return {};
        }
    }
};
} // namespace hypermenu::hx
