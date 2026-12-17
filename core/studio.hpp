#pragma once
#include "runtime.hpp"
#include <charconv>
#include <sstream>
#include <vector>
#include <algorithm>
#include <array>
#include <cctype>
namespace hypermenu::studio {
inline constexpr int slots=8;
inline constexpr std::size_t maxSource=2048;
inline constexpr std::string_view starter="# HyperScript UI\npanel off\ncolor #c5a8ff\nsize 12\nlabel Attempts: {attempts}\nlabel Retries: {resets}\nbar attempts 100\non reset";
struct Program{
 std::vector<std::string> labels; unsigned color=0xc5a8ff; int size=12;
 bool panel=true,bar=false,onReset=true; std::string stat="attempts"; int maximum=100;
 std::string error; int errorLine=0;
};
inline std::string trim(std::string_view v){auto a=v.find_first_not_of(" \t\r");if(a==v.npos)return {};return std::string(v.substr(a,v.find_last_not_of(" \t\r")-a+1));}
inline bool number(std::string_view v,int& n){auto r=std::from_chars(v.data(),v.data()+v.size(),n);return !v.empty()&&r.ec==std::errc{}&&r.ptr==v.data()+v.size();}
inline bool validLabel(std::string_view v){
 if(v.empty()||v.size()>100)return false;
 for(std::size_t i=0;i<v.size();++i){unsigned char c=v[i];if(c<32||c>126)return false;
  if(c=='{'){auto j=v.find('}',i+1);if(j==v.npos)return false;auto k=v.substr(i+1,j-i-1);
   if(k!="attempts"&&k!="resets"&&k!="completions")return false;
   i=j;
  }else if(c=='}')return false;
 }return true;
}
inline Program parse(std::string_view source){
 Program p;auto fail=[&](int line,std::string message){p.errorLine=line;p.error=std::move(message);return p;};
 if(source.size()>maxSource)return fail(0,"Source exceeds 2048 bytes");
 std::istringstream input{std::string(source)};std::string raw;int line=0;
 while(std::getline(input,raw)){
  ++line;if(line>64)return fail(line,"At most 64 lines");
  auto v=trim(raw);if(v.empty()||v[0]=='#')continue;
  auto i=v.find(' ');auto op=v.substr(0,i);auto arg=i==v.npos?std::string{}:trim(std::string_view(v).substr(i+1));
  if(op=="label"){if(p.labels.size()>=4||!validLabel(arg))return fail(line,"Use up to 4 labels with known variables");p.labels.push_back(arg);}
  else if(op=="panel"){if(arg!="on"&&arg!="off")return fail(line,"panel on/off");p.panel=arg=="on";}
  else if(op=="size"){int n=0;if(!number(arg,n)||n<8||n>22)return fail(line,"size 8 through 22");p.size=n;}
  else if(op=="color"){if(arg.size()!=7||arg[0]!='#')return fail(line,"color #RRGGBB");unsigned n=0;auto r=std::from_chars(arg.data()+1,arg.data()+7,n,16);if(r.ec!=std::errc{}||r.ptr!=arg.data()+7)return fail(line,"Invalid hex color");p.color=n;}
  else if(op=="bar"){if(arg=="off"){p.bar=false;continue;}std::istringstream a(arg);std::string stat,max,extra;a>>stat>>max;if(a>>extra)return fail(line,"bar attempts 100");int n=0;if((stat!="attempts"&&stat!="resets"&&stat!="completions")||!number(max,n)||n<1||n>1000000)return fail(line,"bar <stat> <positive max>");p.bar=true;p.stat=stat;p.maximum=n;}
  else if(op=="on"){if(arg!="reset"&&arg!="manual")return fail(line,"on reset/manual");p.onReset=arg=="reset";}
  else return fail(line,"Unknown command: "+op.substr(0,32));
 }
 if(p.labels.empty()&&!p.bar)return fail(0,"Add a label or bar");
 return p;
}
inline std::uint64_t stat(Program const& p,LabelValues v){return p.stat=="resets"?v.resets:p.stat=="completions"?v.completions:v.attempts;}
inline float fraction(Program const& p,LabelValues v){return static_cast<float>(std::min<std::uint64_t>(stat(p,v),p.maximum))/p.maximum;}
inline std::string serialize(Program const& p){
 constexpr char hex[]="0123456789abcdef";std::string c="#000000";for(int i=0;i<6;++i)c[6-i]=hex[(p.color>>(4*i))&15u];
 std::string s="# HyperScript UI\npanel "+std::string(p.panel?"on":"off")+"\ncolor "+c+"\nsize "+std::to_string(p.size)+"\n";
 for(auto const& label:p.labels)s+="label "+label+"\n";
 if(p.bar)s+="bar "+p.stat+" "+std::to_string(p.maximum)+"\n";else s+="bar off\n";
 return s+"on "+(p.onReset?"reset":"manual");
}
// Design and Logic edit one directive in the active Code buffer. Keep comments,
// line endings and unrelated commands intact, including hand-authored labels.
inline std::string editCommand(std::string source, std::string_view op, std::string_view arg) {
    const bool addLabel = op == "label" && !arg.empty();
    std::size_t match = std::string::npos, length = 0;
    for (std::size_t pos = 0; !addLabel && pos < source.size();) {
        const auto end = source.find('\n', pos);
        const auto stop = end == std::string::npos ? source.size() : end;
        const auto line = std::string_view(source).substr(pos, stop - pos);
        const auto start = line.find_first_not_of(" \t\r");
        if (start != line.npos && line.substr(start, op.size()) == op &&
            start + op.size() < line.size() && line[start + op.size()] == ' ') {
            if (arg.empty()) {
                match = pos;
                length = stop - pos + (end != std::string::npos);
            } else {
                match = pos + start;
                length = line.find_last_not_of(" \t\r") - start + 1;
            }
        }
        pos = stop + 1;
    }
    if (arg.empty()) {
        if (match != std::string::npos) source.erase(match, length);
        return source;
    }
    const std::string command = std::string(op) + " " + std::string(arg);
    if (match != std::string::npos) return source.replace(match, length, command);
    const auto newline = source.find("\r\n") != std::string::npos ? "\r\n" : "\n";
    const bool trailing = source.ends_with('\n');
    if (!source.empty() && !trailing) source += newline;
    source += command;
    if (trailing) source += newline;
    return source;
}

inline std::string fileKey(int i,std::string_view field){return "studio-"+std::to_string(std::clamp(i,0,slots-1))+"-"+std::string(field);}
inline std::string defaultName(int i){return "Script "+std::to_string(i+1)+".hui";}
inline bool validName(std::string_view v){return !trim(v).empty()&&v.size()<=30&&std::all_of(v.begin(),v.end(),[](unsigned char c){return (c>='a'&&c<='z')||(c>='A'&&c<='Z')||(c>='0'&&c<='9')||c==' '||c=='-'||c=='_'||c=='.';})&&v!="."&&v!="..";}
inline std::string lower(std::string v){for(char& c:v)if(c>='A'&&c<='Z')c=char(c-'A'+'a');return v;}
}
