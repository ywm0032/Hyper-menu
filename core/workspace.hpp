#pragma once

#include "studio.hpp"
#include "ui_math.hpp"
#include <array>
#include <deque>
#include <string>
#include <string_view>
#include <vector>

namespace hypermenu {
// Save the centre as fractions of the available travel, not screen pixels.
struct WindowBounds {
    float left, bottom, right, top;
    UiPoint clamp(UiPoint p) const {
        return {std::clamp(p.x, left, right), std::clamp(p.y, bottom, top)};
    }
    UiPoint restore(UiPoint saved) const {
        auto normal=[](float v){return std::isfinite(v)?std::clamp(v,0.f,1.f):.5f;};
        return {left+(right-left)*normal(saved.x), bottom+(top-bottom)*normal(saved.y)};
    }
    UiPoint store(UiPoint centre) const {
        auto p=clamp(centre);
        return {right>left?(p.x-left)/(right-left):.5f, top>bottom?(p.y-bottom)/(top-bottom):.5f};
    }
};
inline WindowBounds compactBounds(float w,float h,float panelW,float panelH) {
    const float x=std::min(w*.5f,panelW*.5f+3.f), y=std::min(h*.5f,panelH*.5f+3.f);
    return {x,y,w-x,h-y};
}

// Auto is armed separately from individual utility choices. Nothing changes
// the player's record by default. A protected attempt stays so until restart.
struct Safety {
    bool manual=false, automatic=false;
    unsigned enabled=0, triggers=0;
    constexpr bool requested() const {return manual || (automatic && (enabled&triggers)!=0);}
    constexpr bool protectedRun(bool alreadyMarked, bool newAttempt) const {
        return requested() || (alreadyMarked && !newAttempt);
    }
};

// Gameplay decisions must outlive HUD refreshes and layer transitions.
// "safe" reflects the user's policies. "local" also covers assisted runs.
struct AttemptSafety {
    bool safe=false,local=false,restricted=false;
    constexpr void refresh(Safety prefs,bool autoTrigger,bool assisted,bool newAttempt=false){
        safe=prefs.requested()||(prefs.automatic&&autoTrigger);
        restricted=assisted||(restricted&&!newAttempt);
        local=safe||restricted||(local&&!newAttempt);
    }
};
enum class SafetyChoice { None, Manual, Automatic };
struct SafetyPrompt {
    SafetyChoice pending=SafetyChoice::None;
    bool ask(SafetyChoice choice,bool on){
        pending=on?choice:SafetyChoice::None;
        return on;
    }
    SafetyChoice finish(bool confirmed){
        auto result=confirmed?pending:SafetyChoice::None;
        pending=SafetyChoice::None;
        return result;
    }
    bool open()const{return pending!=SafetyChoice::None;}
};

namespace studio {
struct Layout {
    float filesX, filesWidth, centre, editorWidth, side, sideWidth, bottom, top;
};
inline Layout layout(float full, bool mobile, bool focused) {
    const float outside=9.f, gap=5.f;
    const float files=focused?0.f:std::clamp(full*(mobile?.246f:.184f),81.f,mobile?130.f:112.f);
    const float side=mobile?29.f:focused?0.f:std::clamp(full*.20f,88.f,120.f);
    const float centre=outside+(files>0?files+gap:0);
    const float right=full-outside-side;
    return {outside,files,centre,right-centre-(side>0?gap:0),right,side,mobile?48.f:10.f,mobile?208.f:216.f};
}
inline std::size_t codepoints(std::string_view value) {
    return static_cast<std::size_t>(std::count_if(value.begin(),value.end(),[](unsigned char c){return (c&0xc0)!=0x80;}));
}

struct Position {int line,column;};
inline Position position(std::string_view text,int cursor){
    Position out{1,1};
    for(unsigned char c:text){
        if((c&0xc0)==0x80) continue;
        if(cursor--<=0) break;
        if(c=='\n'){++out.line;out.column=1;}
        else ++out.column;
    }
    return out;
}

enum class Ink { Plain, Command, Comment, Number, Variable, Option, String, Invalid };
inline std::vector<Ink> highlight(std::string_view value){
    std::vector<Ink> result;
    result.reserve(value.size());
    auto emit=[&](std::string_view span,Ink ink) {
        result.insert(result.end(),codepoints(span),ink);
    };
    while(!value.empty()){
        const auto end=value.find('\n');
        auto line=value.substr(0,end);
        const auto first=line.find_first_not_of(" \t\r");
        if(first==line.npos||line[first]=='#')emit(line,Ink::Comment);
        else{
            emit(line.substr(0,first),Ink::Plain);
            line.remove_prefix(first);
            auto command=line.substr(0,line.find_first_of(" \t\r"));
            const bool known=command=="label"||command=="panel"||command=="bar"||
                command=="size"||command=="color"||command=="on";
            emit(command,known?Ink::Command:Ink::Invalid);
            line.remove_prefix(command.size());
            bool variable=false;
            for(unsigned char c:line){
                if((c&0xc0)==0x80)continue;
                if(c=='{')variable=true;
                if(variable)result.push_back(Ink::Variable);
                else if(command=="label")result.push_back(Ink::String);
                else if(command=="color"||(c>='0'&&c<='9'))result.push_back(Ink::Number);
                else result.push_back(Ink::Option);
                if(c=='}')variable=false;
            }
        }
        if(end==value.npos)break;
        result.push_back(Ink::Plain);
        value.remove_prefix(end+1);
    }
    return result;
}

// A small per-document undo history avoids copying the entire workspace.
struct History {
    std::deque<std::string> past,future;
    void record(std::string const& previous){
        if(past.size()>=24)past.pop_front();
        past.push_back(previous);future.clear();
    }
    std::string step(std::string current,bool redo) {
        auto& from=redo?future:past;
        auto& to=redo?past:future;
        if(from.empty())return current;
        to.push_back(std::move(current));
        auto restored=std::move(from.back());from.pop_back();
        return restored;
    }
};

struct Tabs {
    std::vector<int> open;
    void visit(int slot) {
        if(std::find(open.begin(),open.end(),slot)!=open.end())return;
        if(open.size()==3)open.erase(open.begin());
        open.push_back(slot);
    }
    int close(int slot,int current) {
        open.erase(std::remove(open.begin(),open.end(),slot),open.end());
        if(open.empty())return 0;
        return slot==current?open.back():current;
    }
};
}
}
