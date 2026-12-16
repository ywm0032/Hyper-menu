#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <cctype>
#include <cstdint>
#include <cstdlib>
#include <deque>
#include <functional>
#include <map>
#include <optional>
#include <sstream>
#include <string>
#include <string_view>
#include <utility>
#include <vector>
#include <cstdio>

namespace hypermenu::hx {
using std::string;
using View = std::string_view;
// Geode and the platform font renderers expect complete UTF-8 characters.
inline bool validText(View s){
    for(size_t i=0;i<s.size();){
        unsigned char c=s[i++];
        if(c==0)return false;
        if(c<128)continue;
        if(c<0xc2||c>0xf4)return false;
        size_t extra=c<0xe0?1:c<0xf0?2:3;
        if(extra>s.size()-i)return false;
        unsigned char second=s[i];
        if((c==0xe0&&second<0xa0)||(c==0xed&&second>=0xa0)||
           (c==0xf0&&second<0x90)||(c==0xf4&&second>=0x90))return false;
        while(extra--)if((s[i++]&0xc0)!=0x80)return false;
    }
    return true;
}
inline string prefixBytes(View s,size_t limit){
    if(s.size()<=limit)return string(s);
    while(limit&&(s[limit]&0xc0)==0x80)--limit;
    return string(s.substr(0,limit));
}
inline string clean(View s) {
    const auto i=s.find_first_not_of(" \t\r\n");
    return i==s.npos?"":string(s.substr(i,s.find_last_not_of(" \t\r\n")-i+1));
}
inline std::vector<string> split(View s,char delim='|') {
    std::vector<string> items;
    for(;;) {
        auto n=s.find(delim);items.push_back(clean(s.substr(0,n)));
        if(n==s.npos)break;
        s.remove_prefix(n+1);
    }
    return items;
}
inline bool numeric(string const& s,double& out) {
    if(s.empty()||s.size()>64)return false;
    char* end=nullptr;
    out=std::strtod(s.c_str(),&end);
    return end==s.c_str()+s.size()&&std::isfinite(out)&&std::abs(out)<=1e14;
}
inline double number(string const& s,double fallback=0) {
    double n=0;return numeric(s,n)?n:fallback;
}
inline string decimal(double n,int precision=-1) {
    if(!std::isfinite(n)||std::abs(n)>1e14)return "0";
    char buf[80];
    std::snprintf(buf,sizeof(buf),"%.*f",precision<0?4:std::min(6,precision),n);
    string s=buf;
    if(precision<0&&s.find('.')!=s.npos){
        while(s.ends_with('0'))s.pop_back();
        if(s.ends_with('.'))s.pop_back();
    }
    return s=="-0"?"0":s;
}
inline string hex(int c) {
    char buf[12];std::snprintf(buf,sizeof(buf),"#%06X",unsigned(c)&0xffffffu);return buf;
}
inline int rgb(string s,int fallback=-1) {
    if(s.find(',')!=s.npos){
        auto a=split(s,',');if(a.size()!=3)return fallback;
        int c=0;for(auto const& v:a){
            double n;if(!numeric(v,n)||n<0||n>255||std::floor(n)!=n)return fallback;
            c=c*256+int(n);
        }
        return c;
    }
    if(s.starts_with('#'))s.erase(0,1);
    if(s.size()!=6||s.find_first_not_of("0123456789abcdefABCDEF")!=s.npos)return fallback;
    return int(std::strtoul(s.c_str(),nullptr,16));
}
inline int blend(int a,int b,double f) {
    int c=0;
    for(int k:{0,8,16})c|=int(std::lerp(double((a>>k)&255),double((b>>k)&255),std::clamp(f,0.,1.)))<<k;
    return c;
}
struct Bag {
    std::map<string,string,std::less<>> data;
    string get(View k,string fallback="")const{
        auto it=data.find(k);return it==data.end()?fallback:it->second;
    }
    double n(View k,double d=0,double lo=-1000000,double hi=1000000)const{
        auto it=data.find(k);return std::clamp(it==data.end()?d:number(it->second,d),lo,hi);
    }
    bool yes(View k,bool fallback=false)const{return n(k,fallback?1:0)!=0;}
    int color(View k,int d=0xffffff)const{return rgb(get(k),d);}
    void put(string k,string v){data[std::move(k)]=std::move(v);}
    void set(string k,double v){put(std::move(k),decimal(v));}
};
inline bool identifier(View k) {
    return !k.empty()&&k.size()<=64&&(std::isalpha((unsigned char)k.front())||k.front()=='_')&&
        k.find_first_not_of("abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789._-")==k.npos;
}
inline const std::vector<string> variables=split(
    "fps|fps.average|fps.minimum|fps.maximum|fps.limit|tps|frameTime|memoryUsage|inputDelay|"
    "cps|cps.average|cps.maximum|cps.peak|clicks|releases|holdTime|framePerfects|"
    "input.held|input.count|input.p1|input.p2|input.state|"
    "attempt|attempts.total|attempts.session|deaths|progress|bestRun|previousRun|gamemode|speed|gravity|"
    "player.x|player.y|player.rotation|player.velocity|player.dual|practice|"
    "noclip.enabled|noclip.accuracy|noclip.deaths|noclip.lastDeath|noclip.tintColor|"
    "level.name|level.creator|level.id|level.difficulty|level.length|level.objects|"
    "runTime|sessionTime|totalPlaytime|time|date|player.name|player.stars|player.moons|player.diamonds|player.demons|"
    "hyper.version|hyper.activeCheats|hyper.safeMode|hyper.preset|hyper.accent|attempts|resets|completions|noclipAccuracy|"
    "practice.completions|section.runs|frameSpikes|memoryPeak|collision.object|collision.gap|currentBest|cheat.name");
inline const string triggers="onLevelStart|onLevelEnd|onAttempt|onDeath|onCollision|onClick|onRelease|onCheckpoint|onRestart|onPause|onResume|onGamemodeChange|onGravityChange|onSpeedChange|onProgressReached|onFPSDrop|onNewBest|onNoclipDeath|onCheatEnabled|onCheatDisabled|onMenuOpen|onMenuClose";
inline const string effects="fade-in|fade-out|slide-left|slide-right|slide-up|slide-down|scale-in|scale-out|popup|bounce|pulse|shake|rotate|count-up|color-transition|typewriter";
inline const string modes="Any|Cube|Ship|Ball|UFO|Wave|Robot|Spider|Swing";
inline const string types="Text|Image|Icon|Panel|Progress bar|Graph|Button|Toggle|Slider|Container|Divider|Spacer|Row|Column|Grid|Scroll view";
inline const string anchors="Top left|Top centre|Top right|Centre left|Centre|Centre right|Bottom left|Bottom centre|Bottom right";
inline const string actions="Show|Hide|Text|Colour|Opacity|Scale|Move X|Move Y|Play|Stop|Set variable|Add variable|Notify|Sound|Switch HUD";
inline const std::vector<string> labelNames=split(
    "FPS Counter|CPS Counter|Current CPS|Maximum CPS|Average CPS|Total Clicks|Attempt Counter|Total Attempts|Session Attempts|Death Counter|Noclip Death Counter|Noclip Accuracy|Best Run|Previous Run|Current Progress|Session Playtime|Total Playtime|Frame Time|Frame Perfect Counter|Current Gamemode|Current Speed|Current Gravity|Level Name|Level Creator|Level ID|Run Timer|Input Delay Monitor|Safe Mode Indicator|Cheat Indicator|Practice Completion Counter");
inline const std::vector<string> defaults=split(
    "FPS: {fps:0}|CPS: {cps}|Now: {cps}|Peak CPS: {cps.maximum}|Avg CPS: {cps.average:0.0}|Clicks: {clicks}|Attempt: {attempt}|Total: {attempts.total}|Session: {attempts.session}|Deaths: {deaths}|Noclip: {noclip.deaths}|Accuracy: {noclip.accuracy:0.00}%|Best Run: {bestRun:0.00}%|Previous: {previousRun:0.00}%|Progress: {progress:0.0}%|Session: {sessionTime:hh:mm:ss}|Playtime: {totalPlaytime:hh:mm:ss}|{frameTime:0.00} ms|1-frame taps: {framePerfects}|{gamemode}|Speed: {speed}x|Gravity: {gravity}|{level.name}|By {level.creator}|ID: {level.id}|Run: {runTime:mm:ss}|Input: {inputDelay} ms|Safe: {hyper.safeMode}|Active: {hyper.activeCheats}|Practice: {practice.completions}");

// Bounded expression grammar. It has no access to the filesystem, reflection or native calls.
class Expression {
    Bag const& values;
    string source;
    size_t end=0;
    View input()const{return View(source).substr(0,end);}
    size_t at=0;
    int steps=0;
    bool ignoreValue=false;
    void skip(){auto s=input();while(at<s.size()&&std::isspace((unsigned char)s[at]))++at;}
    bool take(View op){
        skip();if(!input().substr(at).starts_with(op))return false;
        at+=op.size();return true;
    }
    string fail(string what){if(error.empty())error=std::move(what);return "0";}
    double num(string const& v){
        double n;if(numeric(v,n))return n;
        if(!ignoreValue)fail("Expected a number");
        return 0;
    }
    string checked(double n){if(ignoreValue)return "0";return std::isfinite(n)&&std::abs(n)<=1e14?decimal(n,6):fail("Math out of range");}
    string call(string const& op,std::vector<double> const& a){
        if(a.size()==1){
            double x=a[0];
            if(op=="floor")return checked(std::floor(x));
            if(op=="ceil")return checked(std::ceil(x));
            if(op=="abs")return checked(std::abs(x));
            if(op=="sqrt")return checked(std::sqrt(x));
            if(op=="sin")return checked(std::sin(x));
            if(op=="cos")return checked(std::cos(x));
            if(op=="log")return checked(std::log(x));
            if(op=="round")return checked(std::round(x));
        }
        if(a.size()==2){
            if(op=="min")return checked(std::min(a[0],a[1]));
            if(op=="max")return checked(std::max(a[0],a[1]));
            if(op=="pow")return checked(std::pow(a[0],a[1]));
            if(op=="round"){
                double k=std::pow(10.,std::clamp(a[1],-6.,6.));
                return checked(std::round(a[0]*k)/k);
            }
        }
        if(a.size()==3&&op=="clamp"&&a[1]<=a[2])return checked(std::clamp(a[0],a[1],a[2]));
        return fail("Unknown function or arguments");
    }
    string primary(int depth){
        if(depth>24||++steps>160)return fail("Expression too complex");
        if(take("!"))return truth(primary(depth+1))?"0":"1";
        if(take("-"))return checked(-num(primary(depth+1)));
        if(take("+"))return checked(num(primary(depth+1)));
        if(take("(")){auto v=parse(1,depth+1);if(!take(")"))return fail("Missing )");return v;}
        skip();
        auto s=input();
        if(at==s.size())return fail("Missing value");
        if(s[at]=='\''||s[at]=='"'){
            auto c=s[at++];auto end=s.find(c,at);
            if(end==s.npos)return fail("Missing quote");
            auto v=string(s.substr(at,end-at));at=end+1;return v;
        }
        const auto start=at;
        while(at<s.size()&&(std::isalnum((unsigned char)s[at])||s[at]=='.'||s[at]=='_'))++at;
        if(start==at)return fail("Expected variable");
        string name(s.substr(start,at-start));
        double n;
        if(numeric(name,n))return name;
        if(name=="true")return "1";
        if(name=="false")return "0";
        if(take("(")){
            if(name=="if"){
                // Parse both arms against one depth/step budget. Only the
                // selected arm can raise a value error, e.g. division by zero.
                bool condition=truth(parse(1,depth+1));
                if(!take(","))return fail("Expected true branch");
                bool parent=ignoreValue;
                ignoreValue=parent||!condition;
                auto yes=parse(1,depth+1);ignoreValue=parent;
                if(!take(","))return fail("Expected false branch");
                ignoreValue=parent||condition;
                auto no=parse(1,depth+1);ignoreValue=parent;
                if(!take(")"))return fail("Missing )");
                return condition?yes:no;
            }
            std::vector<double> a;
            do{
                a.push_back(num(parse(1,depth+1)));
                if(a.size()>3||!error.empty())return fail("Invalid argument");
            }while(take(","));
            if(!take(")"))return fail("Missing )");
            return call(name,a);
        }
        if(ignoreValue)return "0";
        if(!values.data.contains(name))return fail("Unknown variable "+name.substr(0,32));
        return values.get(name);
    }
    string parse(int minPrec,int depth){
        auto s=input();
        string left=primary(depth);
        while(error.empty()){
            skip();
            static constexpr std::pair<View,int> ops[]={{"||",1},{"&&",2},{"==",3},{"!=",3},{"<=",4},{">=",4},{"<",4},{">",4},{"+",5},{"-",5},{"*",6},{"/",6},{"%",6}};
            int prec=0;View op;
            for(auto const& o:ops)if(s.substr(at).starts_with(o.first)){prec=o.second;op=o.first;break;}
            if(prec<minPrec)break;
            at+=op.size();
            auto right=parse(prec+1,depth+1);
            if(op=="||")left=truth(left)||truth(right)?"1":"0";
            else if(op=="&&")left=truth(left)&&truth(right)?"1":"0";
            else if(prec==3){
                double a,b;bool same=numeric(left,a)&&numeric(right,b)?a==b:left==right;
                left=same==(op=="==")?"1":"0";
            }else{
                double a=num(left),b=num(right);
                if(op=="<=")left=a<=b?"1":"0";
                else if(op==">=")left=a>=b?"1":"0";
                else if(op=="<")left=a<b?"1":"0";
                else if(op==">")left=a>b?"1":"0";
                else if(op=="+")left=checked(a+b);
                else if(op=="-")left=checked(a-b);
                else if(op=="*")left=checked(a*b);
                else if(ignoreValue)left="0";
                else if(!b)return fail("Division by zero");
                else left=checked(op=="/"?a/b:std::fmod(a,b));
            }
        }
        return left;
    }
public:
    string error;
    Expression(Bag const& v,View expr):values(v),source(expr){}
    static bool truth(string const& v){double n;return numeric(v,n)?n!=0:!v.empty()&&v!="false"&&v!="off";}
    string evaluate(){
        error.clear();at=0;steps=0;ignoreValue=false;
        View s=source;
        if(s.size()>512)return fail("Expression too long");
        size_t colon=s.npos;char quote=0;
        for(size_t i=0;i<s.size();++i){
            if(quote){if(s[i]==quote)quote=0;}
            else if(s[i]=='\''||s[i]=='"')quote=s[i];
            else if(s[i]==':'){colon=i;break;}
        }
        auto fmt=colon==s.npos?"":clean(s.substr(colon+1));
        end=s.substr(0,colon).size();
        string val=parse(1,0);skip();
        if(at!=end)return fail("Unexpected symbol");
        if(!error.empty())return "";
        double n;
        if(fmt.empty())return numeric(val,n)&&val.find('.')!=val.npos?decimal(n):val;
        if(!numeric(val,n))return fail("Format needs a number");
        if(fmt=="mm:ss"||fmt=="hh:mm:ss"){
            auto t=static_cast<unsigned>(std::clamp(n,0.,4000000000.));
            auto pad=[](unsigned x){return (x<10?"0":"")+std::to_string(x);};
            return (fmt.size()==8?pad(t/3600)+":":"")+pad(fmt.size()==8?t/60%60:t/60)+":"+pad(t%60);
        }
        if(fmt=="0")return decimal(n,0);
        if(fmt.starts_with("0.")&&fmt.size()<=8&&fmt.find_first_not_of('0',2)==fmt.npos)return decimal(n,int(fmt.size())-2);
        return fail("Unknown number format");
    }
};
inline bool condition(Bag const& vars,View expr){
    if(expr.empty())return true;
    Expression e(vars,expr);auto result=e.evaluate();return e.error.empty()&&Expression::truth(result);
}
struct Span {string content;Bag style;};
struct Rich {
    std::vector<Span> spans;
    string plain,error;
};
// Ignore quoted delimiters in expressions. The formatter and its editor
// must agree on which '>' ends a conditional or a reactive colour tag.
inline size_t expressionClose(View s,size_t start,char delimiter){
    char quote=0;
    for(size_t i=start;i<s.size();++i){
        if(quote){if(s[i]==quote)quote=0;}
        else if(s[i]=='\''||s[i]=='"')quote=s[i];
        else if(s[i]==delimiter)return i;
    }
    return s.npos;
}
inline size_t formatTagEnd(View raw){
    size_t from=1;
    if(raw.starts_with("<color={")){
        auto brace=expressionClose(raw,8,'}');
        if(brace==raw.npos)return raw.npos;
        from=brace+1;
    }
    if(!raw.starts_with("<if "))return raw.find('>',from);
    for(;;){
        size_t end=expressionClose(raw,from,'>');
        if(end==raw.npos||end+1==raw.size())return end;
        auto next=raw.find_first_of("<>",end+1);
        if(raw[end+1]!='='&&!(raw[end-1]==' '&&raw[end+1]==' ')&&
           !(next!=raw.npos&&raw[next]=='>'&&next-end<=512))return end;
        from=end+1;
    }
}
inline Rich format(View raw,Bag const& values,Bag style={}){
    Rich r;
    struct Frame{string key;Bag style;bool show;bool alternate=false;};
    std::vector<Frame> stack;
    bool show=true;
    string buffer;
    auto flush=[&]{
        if(!buffer.empty()&&show){
            if(r.spans.size()>=40||r.plain.size()+buffer.size()>3072)r.error="Label output too large";
            else{r.plain+=buffer;r.spans.push_back({buffer,style});}
        }
        buffer.clear();
    };
    if(raw.size()>4096){r.error="Use at most 4096 bytes";return r;}
    while(!raw.empty()&&r.error.empty()){
        if(raw.front()=='{'){
            auto end=expressionClose(raw,1,'}');
            if(end==raw.npos){r.error="Missing }";break;}
            if(show){
                Expression e(values,raw.substr(1,end-1));auto value=e.evaluate();r.error=e.error;
                if(r.plain.size()+buffer.size()+value.size()>3072){r.error="Label output too large";break;}
                buffer+=value;
            }
            raw.remove_prefix(end+1);continue;
        }
        if(raw.front()!='<'){buffer.push_back(raw.front());raw.remove_prefix(1);continue;}
        size_t end=formatTagEnd(raw);
        if(end==raw.npos){r.error="Missing >";break;}
        auto tag=clean(raw.substr(1,end-1));raw.remove_prefix(end+1);
        flush();
        if(tag=="else"){
            if(stack.empty()||stack.back().key!="if"){r.error="Unexpected else";break;}
            if(stack.back().alternate){r.error="Duplicate else";break;}
            stack.back().alternate=true;
            show=stack.back().show&&!show;continue;
        }
        if(tag.starts_with('/')){
            if(stack.empty()||tag.substr(1)!=stack.back().key){r.error="Mismatched tag";break;}
            auto f=std::move(stack.back());stack.pop_back();show=f.show;style=std::move(f.style);continue;
        }
        if(stack.size()>=12){r.error="Too many nested tags";break;}
        auto cut=tag.find_first_of(" =\t\n");
        auto k=tag.substr(0,cut),v=cut==tag.npos?"":clean(tag.substr(cut+1));
        stack.push_back({k,style,show});
        if(k=="if"){
            if(show){Expression e(values,v);show=Expression::truth(e.evaluate());r.error=e.error;}
        }else if(k=="b"||k=="i"||k=="u"||k=="s")style.set(k,1);
        else if(k=="color"&&v.starts_with('{')&&v.ends_with('}')){
            if(show){
                Expression e(values,View(v).substr(1,v.size()-2));
                auto value=e.evaluate();auto c=rgb(value);
                if(!e.error.empty())r.error=e.error;
                else if(c<0)r.error="Colour expression must return RGB or HEX";
                else style.put("color",hex(c));
            }
        }else if(k=="color"||k=="size"||k=="opacity"||k=="font")style.put(k,v);
        else if(k=="gradient"){
            auto pair=split(v,',');
            if(pair.size()!=2||rgb(pair[0])<0||rgb(pair[1])<0)r.error="Invalid gradient";
            else{style.put("color",pair[0]);style.put("endColor",pair[1]);style.set("gradient",1);}
        }else if(k=="shadow"||k=="outline"||k=="panel"||k=="animation"){
            style.set(k,1);std::istringstream args(v);string arg;
            while(args>>arg){
                auto eq=arg.find('=');if(eq==arg.npos)continue;
                auto key=arg.substr(0,eq),value=arg.substr(eq+1);
                if(k=="panel")key=key=="opacity"?"bgOpacity":key;
                else key=k+"."+key;
                style.put(key,value);
            }
        }else if(k!="text"){r.error="Use Components for "+k;}
    }
    flush();if(!stack.empty()&&r.error.empty())r.error="Missing closing tag";
    return r;
}
} // namespace hypermenu::hx
