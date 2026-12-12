#pragma once
#include "project.hpp"

namespace hypermenu::hx {
// Single-tag shorthand for a Studio item. Attributes are parsed as data.
// Nested layouts use the same explicit parent IDs as the Design inspector.
inline string tagItem(View source,Item& output){
    auto trimmed=clean(source);
    if(trimmed.empty()||trimmed.size()>8192||!trimmed.starts_with('<')||!trimmed.ends_with('>'))return "Expected an item tag";
    View s(trimmed);s.remove_prefix(1);
    auto end=s.find_first_of(" \n\r\t/>");
    if(!end||end==s.npos)return "Missing tag name";
    string tag(s.substr(0,end));s.remove_prefix(end);
    auto item=output;
    if(item.kind==Component){
        static const auto keys=split("text|image|icon|panel|progressbar|graph|button|toggle|slider|container|divider|spacer|row|column|grid|scrollview");
        static const auto names=split(types);
        auto pos=std::find(keys.begin(),keys.end(),tag);
        if(pos==keys.end())return "Unknown component";
        item.put("type",names.at(pos-keys.begin()));
    }else if((item.kind==Label&&tag!="text"&&tag!="label")||(item.kind!=Label&&tag!=keyword[item.kind]))return "Tag does not match this page";
    auto space=[&](){while(!s.empty()&&std::isspace((unsigned char)s.front()))s.remove_prefix(1);};
    int count=0;
    for(;;){
        space();
        if(s.empty())return "Unclosed tag";
        if(s.front()=='>'||s.starts_with("/>"))break;
        if(++count>60)return "Too many attributes";
        auto equal=s.find('=');
        if(equal==s.npos||equal>65)return "Expected key=value";
        auto key=clean(s.substr(0,equal));s.remove_prefix(equal+1);space();
        if(!identifier(key)||s.empty())return "Invalid attribute";
        string value;
        auto open=s.front();
        if(open=='{'||open=='"'||open=='\''){
            s.remove_prefix(1);
            auto i=s.find(open=='{'?'}':open);
            if(i==s.npos)return "Unclosed attribute";
            value=string(s.substr(0,i));s.remove_prefix(i+1);
        }else{
            auto i=s.find_first_of(" \t\n\r/>");
            if(!i||i==s.npos)return "Missing attribute value";
            value=string(s.substr(0,i));s.remove_prefix(i);
        }
        if(key=="type"&&tag=="graph"){
            if(!value.empty())value.front()=char(std::toupper((unsigned char)value.front()));
            key="graph";
        }
        if(key=="type"&&tag=="animation")key="effect";
        if(key=="history"&&value.ends_with('s'))value.pop_back();
        if(key=="duration"||key=="delay"||key=="cooldown"||key=="interval"){
            if(value.ends_with("ms"))value.resize(value.size()-2);
            else if(value.ends_with('s')){value.pop_back();value=decimal(1000*number(value));}
        }
        if(key=="animation"&&value=="smooth"){key="smooth";value="1";}
        if(value=="true")value="1";
        if(value=="false")value="0";
        if(value.size()>4096)return "Attribute too long";
        item.put(key,value);
    }
    if(s.front()=='>'){
        s.remove_prefix(1);
        auto close="</"+tag+">";
        if(!s.ends_with(close))return "Missing closing tag";
        s.remove_suffix(close.size());string body=clean(s);
        if(!body.empty()){
            if(tag=="text"||tag=="button"||tag=="label")item.put("text",body);
            else if(tag=="variable")item.put("value",body);
            else return "Connect child items in Design";
        }
    }else if(s!="/>")return "Only one item per tab";
    output=std::move(item);return "";
}
inline std::optional<Item> inlineAnimation(Item const& it){
    auto text=it.get("text");auto i=text.find("<animation ");
    if(i==text.npos)return {};
    auto end=text.find('>',i);if(end==text.npos)return {};
    Item a;a.kind=Animation;
    if(!tagItem(text.substr(i,end-i)+"/>",a).empty())return {};
    return a;
}
} // namespace hypermenu::hx
