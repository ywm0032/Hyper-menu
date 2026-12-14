#pragma once
#include "workspace.hpp"
#include "hyperformat.hpp"
namespace hypermenu::hx {
// Editor positions are Unicode codepoints. Source and replace ranges use bytes.
inline size_t formatByte(View text,int caret){
    size_t at=0;
    while(at<text.size()&&caret-->0){
        ++at;while(at<text.size()&&(text[at]&0xc0)==0x80)++at;
    }
    return at;
}
inline bool wordChar(char c){return std::isalnum(static_cast<unsigned char>(c))||c=='_'||c=='.';}
struct Completion {
    size_t begin=0,end=0;
    bool wrap=false,close=false;
    std::vector<string> list;
    int insert(string& source,View name)const{
        if(begin>end||end>source.size())return -1;
        string token=wrap?"{"+string(name)+"}":string(name)+(close?"}":"");
        if(source.size()-(end-begin)+token.size()>4096)return -1;
        auto candidate=source;candidate.replace(begin,end-begin,token);
        if(studio::codepoints(candidate)>1024||!validText(candidate))return -1;
        source=std::move(candidate);
        return int(studio::codepoints(View(source).substr(0,begin+token.size())));
    }
};
inline Completion completeFormat(View text,int caret,bool label,std::vector<string> const& names){
    Completion c;
    auto at=formatByte(text,caret);
    auto prefix=text.substr(0,at);
    auto l=prefix.rfind('{'),r=prefix.rfind('}');
    bool expression=l!=text.npos&&(r==text.npos||r<l);
    auto cond=prefix.rfind("<if ");
    bool condition=false;
    if(cond!=text.npos){
        auto end=formatTagEnd(text.substr(cond));
        condition=end==text.npos||at<=cond+end;
    }
    c.begin=c.end=at;
    c.wrap=label&&!expression&&!condition;
    if(!c.wrap){
        while(c.begin&&wordChar(text[c.begin-1]))--c.begin;
        while(c.end<text.size()&&wordChar(text[c.end]))++c.end;
    }
    auto fragment=text.substr(c.begin,at-c.begin);
    c.close=label&&expression&&text.find('}',at)==text.npos&&c.end==text.size()&&
        text.substr(l+1,c.begin-l-1).find_first_not_of(" \t")==text.npos;
    for(auto const& v:names)if(v.starts_with(fragment))c.list.push_back(v);
    if(!fragment.empty())for(auto const& v:names)
        if(!v.starts_with(fragment)&&v.find(fragment)!=string::npos)c.list.push_back(v);
    return c;
}
inline std::vector<studio::Ink> formatInk(View source,bool label){
    using Ink=studio::Ink;
    std::vector<Ink> inks;
    inks.reserve(source.size());
    bool tag=false,expr=!label;
    size_t tagEnd=source.npos;
    bool conditional=false;
    char quote=0;
    for(size_t i=0;i<source.size();++i){
        unsigned char ch=source[i];if((ch&0xc0)==0x80)continue;
        auto colour=Ink::Plain;
        if(quote){colour=Ink::String;if(ch==quote)quote=0;}
        else if(ch=='{'&&label){expr=true;colour=Ink::Command;}
        else if(ch=='}'&&label){colour=expr?Ink::Command:Ink::Invalid;expr=false;}
        else if(!expr&&!tag&&ch=='<'){
            tag=true;auto remainder=source.substr(i);auto end=formatTagEnd(remainder);
            tagEnd=end==source.npos?end:i+end;
            conditional=remainder.starts_with("<if ");colour=Ink::Command;
        }
        else if(tag&&i==tagEnd){tag=conditional=false;colour=Ink::Command;}
        else if(expr||tag){
            if(ch=='\''||ch=='"'){quote=char(ch);colour=Ink::String;}
            else if(std::isdigit(ch)||ch=='#')colour=Ink::Number;
            else if(wordChar(char(ch)))colour=(expr||conditional)?Ink::Variable:Ink::Command;
            else colour=Ink::Option;
        }
        inks.push_back(colour);
    }
    return inks;
}
} // namespace hypermenu::hx
