#pragma once
#include "hyperformat.hpp"
namespace hypermenu::hx {
enum Kind { Label, Hud, Event, Animation, Image, Component, Variable, Preset, Kinds };
inline const std::array<string,Kinds> keyword={"label","hud","event","animation","image","component","variable","preset"};
inline const std::array<string,Kinds> pages={"Labels","HUDs","Events","Animations","Images","Components","Variables","Presets"};
struct Item : Bag {
    int id=0,kind=Label;
    bool visible()const{return yes("enabled",true);}
    string title()const{return get("name",keyword[kind]+" "+std::to_string(id));}
    string type()const{return kind==Image?"Image":kind==Label?"Text":get("type","Panel");}
    bool textLabel()const{return kind==Label||(kind==Component&&type()=="Text");}
    bool drawable()const{return kind==Image||kind==Component||kind==Label;}
    double defaultBackdrop()const{return type()=="Text"?0.:.86;}
    int link(View key)const{return int(n(key));}
};
inline string escape(View s){
    string out;
    for(char c:s){
        if(c=='\n')out+="\\n";
        else if(c=='\\')out+="\\\\";
        else if(c!='\r')out+=c;
    }
    return out;
}
inline string unescape(View s){
    string out;
    for(size_t i=0;i<s.size();++i){
        if(s[i]=='\\'&&i+1<s.size()){++i;out+=s[i]=='n'?'\n':s[i];}
        else out+=s[i];
    }
    return out;
}
inline string document(Item const& item){
    string out="@"+keyword[item.kind]+" "+std::to_string(item.id)+"\n";
    for(auto const& [k,v]:item.data)out+=k+" "+escape(v)+"\n";
    return out;
}
inline constexpr std::array<View,15> links={"event","animation","variable","component","hud","image","target","parent","label","preset","animation2","target2","target3","variable2","variable3"};
struct Project {
    std::vector<Item> items;
    int next=1;
    static constexpr size_t maxSize=96*1024,capacity=96;
    Item* find(int id) {
        for(auto& item:items)if(item.id==id)return &item;
        return nullptr;
    }
    Item const* find(int id)const{
        for(auto const& item:items)if(item.id==id)return &item;
        return nullptr;
    }
    std::vector<int> list(int kind)const{
        std::vector<int> out;
        for(auto const& item:items)if(item.kind==kind)out.push_back(item.id);
        return out;
    }
    int add(int kind,int sample=0){
        if(items.size()>=capacity||kind<0||kind>=Kinds||next>=999999)return 0;
        Item it;it.id=next++;it.kind=kind;
        it.put("name",keyword[kind]+" "+std::to_string(it.id));
        if(kind==Label){
            auto i=size_t(std::clamp(sample,0,int(defaults.size()-1)));
            it.put("name",labelNames[i]);it.put("text",defaults[i]);
        }
        if(kind==Variable){it.put("name","value"+std::to_string(it.id));it.put("value","1");}
        if(kind==Event){it.put("trigger","onDeath");it.put("action","Play");}
        if(kind==Animation)it.put("effect","popup");
        if(kind==Component){it.put("type","Progress bar");it.put("value","progress");}
        if(it.drawable())it.set("y",8+(list(kind).size()%9)*20);
        items.push_back(it);return it.id;
    }
    int addLabel(string name,string content,int hud=0){
        if(clean(content).empty()||content.size()>4096)return 0;
        int id=add(Label);if(!id)return 0;
        auto label=find(id);
        label->put("name",clean(name).empty()?"Label "+std::to_string(id):clean(name));
        label->put("text",content);
        if(auto h=find(hud);h&&h->kind==Hud)label->set("hud",hud);
        return id;
    }
    int attachEvent(int origin){
        auto item=find(origin);
        if(!item||(!item->drawable()&&item->kind!=Hud))return 0;
        int id=add(Event);if(!id)return 0;
        // Adding the record may reallocate the project.
        item=find(origin);
        item->set("event",id);
        auto e=find(id);e->put("name",prefixBytes(item->title(),42)+" event");
        if(!item->link("animation")){
            e->put("action","Colour");e->put("argument","#A855F7");
        }
        return id;
    }
    int copy(int id){
        auto old=find(id);if(!old||items.size()>=capacity||next>=999999)return 0;
        Item it=*old;it.id=next++;
        it.put("name",it.kind==Variable?"value"+std::to_string(it.id):prefixBytes(it.title(),36)+" copy");
        if(it.drawable())it.set("y",it.n("y",8)+16);
        items.push_back(it);return it.id;
    }
    void erase(int id){
        std::erase_if(items,[id](auto const& o){return o.id==id;});
        for(auto& it:items)for(auto k:links)if(it.link(k)==id)it.data.erase(string(k));
    }
    void move(int id,int by){
        if(!by||!find(id))return;
        for(int i=0;i<int(items.size());++i)if(items[i].id==id){
            for(int j=i+by;j>=0&&j<int(items.size());j+=by)if(items[i].kind==items[j].kind){
                std::swap(items[i],items[j]);return;
            }
            return;
        }
    }
    string save()const{
        string out="# HyperScript workspace v1\n";
        for(auto const& it:items)out+=document(it);
        return out;
    }
    // An individual export carries its referenced records, including variables
    // named inside expressions. A HUD export also takes its child components.
    string bundle(int root)const{
        auto item=find(root);if(!item)return "";
        std::vector<int> queue{root};
        auto include=[&](int id){
            if(id&&find(id)&&std::find(queue.begin(),queue.end(),id)==queue.end())queue.push_back(id);
        };
        string out="# HyperScript item v1\n";
        for(size_t i=0;i<queue.size();++i){
            auto cur=find(queue[i]);
            out+=document(*cur);
            for(auto k:links)include(cur->link(k));
            for(auto const& other:items){
                if((item->kind==Hud&&other.link("hud")==root)||(cur->kind==Component&&other.link("parent")==cur->id))include(other.id);
                if(other.kind==Variable)for(auto const& [key,value]:cur->data)
                    if(key!="name"&&value.find(other.title())!=string::npos){include(other.id);break;}
            }
        }
        return out;
    }
    string merge(string const& source,int& selected){
        Project incoming;auto err=incoming.load(source);
        if(!err.empty())return err;
        if(incoming.items.empty())return "No items to import";
        Project combined=*this;std::map<int,int> ids;
        for(auto const& item:incoming.items){
            if(item.kind==Variable){
                for(auto const& local:items)if(local.kind==Variable&&local.title()==item.title()){
                    if(item.data!=local.data)return "Variable already has a different value";
                    ids[item.id]=local.id;break;
                }
            }
            if(!ids.contains(item.id))ids[item.id]=combined.next++;
        }
        for(auto item:incoming.items){
            if(combined.find(ids.at(item.id)))continue;
            item.id=ids.at(item.id);
            for(auto key:links)if(auto ref=item.link(key)){
                if(!ids.contains(ref))return "Missing linked item";
                item.set(string(key),ids.at(ref));
            }
            combined.items.push_back(std::move(item));
        }
        err=combined.load(combined.save());
        if(!err.empty())return err;
        selected=ids.at(incoming.items.front().id);*this=std::move(combined);return "";
    }
    // Decode into a temporary project so an invalid import never damages the open one.
    string load(string const& src){
        if(src.empty()||src.size()>maxSize||src.find('\0')!=src.npos)return "Invalid project size";
        if(!validText(src))return "Invalid UTF-8 in project";
        Project temp;std::istringstream in(src);string line;int row=0;
        auto error=[&](string const& msg){return "Line "+std::to_string(row)+"  "+msg;};
        while(std::getline(in,line)){
            ++row;if(!line.empty()&&line.back()=='\r')line.pop_back();
            if(line.empty()||line[0]=='#')continue;
            auto space=line.find(' ');
            if(space==line.npos||line.size()>8200)return error("Expected key and value");
            auto key=line.substr(0,space),v=line.substr(space+1);
            if(key.starts_with('@')){
                auto k=std::find(keyword.begin(),keyword.end(),key.substr(1));
                auto n=number(v,-1);
                if(k==keyword.end()||n<=0||n>=999999||std::floor(n)!=n||temp.find(int(n)))return error("Invalid item or ID");
                if(temp.items.size()>=capacity)return error("Project full");
                Item it;it.kind=int(k-keyword.begin());it.id=int(n);temp.next=std::max(temp.next,it.id+1);
                temp.items.push_back(it);continue;
            }
            if(temp.items.empty()||!identifier(key))return error("Unexpected property");
            auto& it=temp.items.back();
            if(it.data.size()>=120||it.data.contains(key))return error("Too many or duplicate properties");
            auto decoded=unescape(v);
            if(decoded.size()>4096||(key=="name"&&(decoded.empty()||decoded.size()>48)))return error("Invalid property length");
            it.put(key,decoded);
        }
        if(temp.items.empty()&&src!="# HyperScript workspace v1\n")return "No project items";
        for(auto const& it:temp.items){
            if(it.kind==Variable&&(!identifier(it.title())||it.title().find('-')!=string::npos||it.title()=="true"||it.title()=="false"))return "Invalid variable name";
            // Keep older projects that defined a name added by this update readable.
            // As with other project overrides their existing expression wins.
            if(it.kind==Variable&&std::find(variables.begin(),variables.end(),it.title())!=variables.end()
               &&it.title()!="cps.peak"&&!it.title().starts_with("input."))return "Reserved variable name";
            if(it.kind==Variable&&std::count_if(temp.items.begin(),temp.items.end(),[&](auto const& v){return v.kind==Variable&&v.title()==it.title();})>1)return "Duplicate variable";
            if(it.kind==Image&&it.data.contains("asset")){
                auto s=it.get("asset");
                if(s.size()>12||s.empty()||s.find_first_not_of("0123456789")!=s.npos)return "Invalid image reference";
            }
            if(it.link("parent")){
                auto p=&it;int depth=0;
                while(p&&p->link("parent")){
                    if(++depth>8)return "Cyclic or deep grouping";
                    p=temp.find(p->link("parent"));
                }
            }
        }
        if(temp.save().size()>maxSize)return "Project too large";
        *this=std::move(temp);return "";
    }
};
struct Journal {
    Project project;
    std::deque<string> past,future;
    string saved=project.save();
    int revision=0;
    string commit(){
        auto next=project.save();if(next==saved)return "";
        Project check;auto err=check.load(next);
        if(!err.empty()){project.load(saved);return err;}
        if(past.size()>=20)past.pop_front();
        past.push_back(saved);future.clear();saved=std::move(next);++revision;return "";
    }
    void step(bool redo){
        auto& from=redo?future:past;auto& to=redo?past:future;
        if(from.empty())return;
        to.push_back(saved);saved=std::move(from.back());from.pop_back();project.load(saved);++revision;
    }
};
struct Patch {Bag props;int animation=0;double start=-1;bool stopped=false;};
struct EventBus {
    struct Due {int id;double at;};
    struct Counter{int hits=0;double last=-1000000;};
    std::map<int,Counter> counts;
    std::vector<Due> pending;
    std::map<int,Patch> state;
    Bag overrides;
    int hud=0;
    string notice,sound;
    double until=0;
    bool queue(Item const& e,Bag const& vars,double now){
        if(e.kind!=Event||!e.visible()||!condition(vars,e.get("condition"))||pending.size()>=64)return false;
        auto& c=counts[e.id];
        if((e.n("limit")>0&&c.hits>=e.n("limit"))||now-c.last<e.n("cooldown",0,0)/1000)return false;
        ++c.hits;c.last=now;
        pending.push_back({e.id,now+e.n("delay",0,0,60000)/1000});
        return true;
    }
    void fire(Project const& doc,View name,Bag const& vars,double now,double from=0,double to=0){
        for(auto const& e:doc.items){
            if(e.kind!=Event||!e.visible()||e.get("trigger","onDeath")!=name)continue;
            if(name=="onProgressReached"&&!(from<e.n("threshold",50)&&to>=e.n("threshold",50)))continue;
            queue(e,vars,now);
        }
    }
    void tick(Project const& doc,Bag& vars,double now){
        for(auto it=pending.begin();it!=pending.end();){
            if(it->at>now){++it;continue;}
            auto e=doc.find(it->id);it=pending.erase(it);if(!e||!e->visible())continue;
            for(string suffix:{"","2","3"}){
                string op=e->get("action"+suffix,suffix.empty()?"Play":"None");
                if(op=="None")continue;
                string raw=e->get("argument"+suffix,"1");
                auto v=hypermenu::hx::format(raw,vars);
                if(!v.error.empty())continue;
                auto value=prefixBytes(v.plain,512);
                if(op=="Notify"){notice=value;until=now+2;continue;}
                if(op=="Sound"){sound=value=="click"?"click":"notify";continue;}
                if(op=="Switch HUD"){
                    auto h=doc.find(e->link("target"+suffix));
                    if(h&&h->kind==Hud){hud=h->id;vars.put("hyper.preset",h->title());}
                    continue;
                }
                if(op=="Set variable"||op=="Add variable"){
                    auto t=doc.find(e->link("variable"+suffix));
                    if(t&&t->kind==Variable){
                        if(op=="Add variable")value=decimal(vars.n(t->title())+number(value));
                        overrides.put(t->title(),value);vars.put(t->title(),value);
                    }
                    continue;
                }
                for(auto const& t:doc.items){
                    if(!t.drawable()&&t.kind!=Hud)continue;
                    auto target=e->link("target"+suffix);
                    if(target?target!=t.id&&target!=t.link("hud"):t.link("event")!=e->id&&
                       !(doc.find(t.link("hud"))&&doc.find(t.link("hud"))->link("event")==e->id))continue;
                    auto& p=state[t.id];
                    if(op=="Show"||op=="Hide")p.props.set("enabled",op=="Show");
                    else if(op=="Text")p.props.put("text",value);
                    else if(op=="Colour"&&rgb(value)>=0)p.props.put("color",hex(rgb(value)));
                    else if(op=="Opacity")p.props.set("opacity",std::clamp(number(value),0.,1.));
                    else if(op=="Scale")p.props.set("scale",std::clamp(number(value,1.),.1,4.));
                    else if(op=="Move X"||op=="Move Y")p.props.set(op=="Move X"?"dx":"dy",std::clamp(number(value),-2048.,2048.));
                    else if(op=="Stop")p.stopped=true;
                    else if(op=="Play"){p.stopped=false;p.animation=e->link("animation");p.start=now;}
                }
            }
        }
    }
    void resolve(Project const& doc,Bag& vars)const{
        for(auto const& it:doc.items)if(it.kind==Variable&&it.visible()){
            auto key=it.title();
            if(overrides.data.contains(key)){vars.put(key,overrides.get(key));continue;}
            Expression ex(vars,it.get("value","1"));
            auto value=ex.evaluate();
            vars.put(key,ex.error.empty()?value:"0");
        }
    }
};
struct Pose {
    double alpha=1,scale=1,angle=0,x=0,y=0,progress=1;
    bool type=false,count=false;
    int tint=-1;
};
// Only changes to the rendered glyphs or their style require new text nodes.
// Transform, alpha and position still update each frame on their parent.
struct TextFrame {
    Rich rich;
    int tint=-1;
    double reveal=-1,count=-1;
    TextFrame(Rich value,Pose const& pose):rich(std::move(value)),tint(pose.tint),
        reveal(pose.type?pose.progress:-1),count(pose.count?pose.progress:-1){}
    bool sameAs(TextFrame const& last)const{
        if(tint!=last.tint||reveal!=last.reveal||count!=last.count||
           rich.error!=last.rich.error||rich.spans.size()!=last.rich.spans.size())return false;
        for(size_t i=0;i<rich.spans.size();++i){
            auto const& a=rich.spans[i];auto const& b=last.rich.spans[i];
            if(a.content!=b.content||a.style.data!=b.style.data)return false;
        }
        return true;
    }
};
inline Pose pose(Item const& a,double elapsed,bool reduced){
    Pose out;if(reduced)return out;
    double ms=elapsed*1000-a.n("delay",0,0,60000);
    double u=std::max(0.,ms/a.n("duration",300,16,60000));
    int repeats=int(a.n("repeat",1,1,100));
    double p=!a.yes("loop")&&u>=repeats?1:u-std::floor(u);
    if(a.yes("reverse"))p=1-p;
    string ease=a.get("ease","Smooth");
    if(ease=="Smooth")p=p*p*(3-2*p);
    if(ease=="In")p*=p;
    if(ease=="Out")p=1-(1-p)*(1-p);
    if(a.yes("keyframe")){
        double at=a.n("at",.5,.01,.99),v=a.n("mid",.8,0,1);
        p=p<at?p/at*v:v+(p-at)/(1-at)*(1-v);
    }
    p=std::lerp(a.n("from",0,-2,2),a.n("to",1,-2,2),p);
    out.progress=std::clamp(p,0.,1.);
    double m=a.n("intensity",1,0,5),s=std::sin(p*3.14159265);
    auto t=a.get("effect","popup");
    if(t=="fade-in")out.alpha=p;
    if(t=="fade-out")out.alpha=1-p;
    if(t=="popup"){out.scale=.75+.25*p+.18*m*s;out.alpha=p*2;}
    if(t=="scale-in")out.scale=p;
    if(t=="scale-out")out.scale=1-p;
    if(t=="pulse")out.scale=1+.14*s*m;
    if(t=="rotate")out.angle=p*360*m;
    if(t=="shake")out.x=6*m*std::sin(p*31.4159)*(1-p);
    if(t=="bounce")out.y=std::abs(std::sin(p*9.42478))*(1-p)*18*m;
    if(t=="slide-left"||t=="slide-right")out.x=(t=="slide-left"?1:-1)*(1-p)*36*m;
    if(t=="slide-up"||t=="slide-down")out.y=(t=="slide-up"?-1:1)*(1-p)*36*m;
    if(t=="typewriter")out.type=true;
    if(t=="count-up")out.count=true;
    if(t=="color-transition")out.tint=blend(a.color("color",0x9333ea),a.color("endColor"),p);
    out.alpha=std::clamp(out.alpha,0.,1.);out.scale=std::clamp(out.scale,0.,3.);
    return out;
}
} // namespace hypermenu::hx
