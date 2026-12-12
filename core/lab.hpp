#pragma once
#include "project.hpp"
namespace hypermenu::hx {
// One schema powers the inspector, persisted defaults, sliders, resets and presets.
struct Field {
    string key,name,initial,options;
    double lo=0,hi=0,step=1;
    Field(string k,string title,string value="",string opts="text"):
        key(std::move(k)),name(std::move(title)),initial(std::move(value)),options(std::move(opts)){}
    Field(string k,string title,double value,double low,double high,double increment=1):
        key(std::move(k)),name(std::move(title)),initial(decimal(value)),options("number"),lo(low),hi(high),step(increment){}
    string read(Bag const& bag)const{return bag.get(key,initial);}
    string checked(string v)const{
        if(options=="number"){
            double x;if(!numeric(v,x))return "";
            return decimal(std::clamp(x,lo,hi));
        }
        if(options=="color")return rgb(v)<0?"":hex(rgb(v));
        return v;
    }
};
inline Field flagField(string key,string name,bool on=false){return {key,name,on?"1":"0","bool"};}
inline Field tintField(string key="color",string name="Colour",string val="#A855F7"){return {key,name,val,"color"};}
using Fields=std::vector<Field>;
inline const string keyChoices="Off|A|B|C|D|E|F|G|H|I|J|K|L|M|N|O|P|Q|R|S|T|U|V|W|X|Y|Z|0|1|2|3|4|5|6|7|8|9";
// Existing ids are also save keys. Append new IDs at the tail.
enum Tool { Noclip, Speed, Restart, NoDeath, Freeze, TestBox, Mirror, Shake, Zoom, Rotation, Offset, Flash, Particles, Pulse, WavePulse, Transition, Background, Ground, Deco,
    Start, Music, AutoCP, Checkpoints, Step, AutoRestart, Section, Ghost, PauseDeath,
    Fps, Performance, Adaptive, FrameTime, Stability, Vsync, Detail, Memory, Profiler,
    Boxes, BoxTrail, WaveTrail, Trail, DeathFX, Progress, BgTint, FloorTint, ObjectTint, Opacity, Transparent, HidePlayer, HidePause, HidePractice, HideAttempt, HideBar, HideEnd,
    Collision, Coach, Heat, Timeline, Timing, Compare, Modes, Difficulty, SessionInfo, Challenge, Pitch, ClockRate, ConfirmRestart, ConfirmPractice, Tools };
struct ToolSpec {string title,description;Fields fields;bool assist=false;};
inline const std::array<ToolSpec,Tools> specs=[]{
    auto f=[](string k,string title,bool on=false){return flagField(k,title,on);};auto c=tintField;
    std::array<ToolSpec,Tools> a;
    a[Noclip]={"Noclip","Count distinct contacts and continue the attempt.",{
        f("p1","Player 1",true),f("p2","Player 2",true),f("tint","Death tint",true),c("color","Tint HEX or RGB","#FF365E"),
        {"opacity","Opacity",.32,0,1,.05},{"duration","Duration (ms)",320,30,4000,25},f("fade","Fade out",true),
        f("counter","Death counter",true),f("accuracy","Accuracy",true),{"limit","Deaths (0 unlimited)",0,0,999},{"minimum","Minimum %",0,0,100,.1},f("auto","Restart on limit",true)},true};
    a[Speed]={"Speedhack","Scale the game clock for the selected mode.",{
        {"factor","Multiplier",1,0.1,4,.05},{"step","Increment",.05,.01,1,.01},f("sync","Sync music",true),
        {"smooth","Transition (ms)",200,0,2000,50},f("range","Auto in range"),{"from","Start %",0,0,99.9,.1},{"to","End %",100,.1,100,.1},
        {"key","Toggle key","Off",keyChoices},{"slower","Slower key","Off",keyChoices},{"faster","Faster key","Off",keyChoices},
        f("hold","Hold toggle key"),f("meter","Show multiplier",true)},true};
    a[Restart]={"Instant Restart","Shorten the delay after a death.",{{"delay","Delay (ms)",40,0,1500,10},f("animate","Fade on restart"),{"key","Restart key","R",keyChoices}}};
    a[NoDeath]={"No Death Effect","Suppress selected parts of the death sequence.",{f("parts","Hide particles",true),f("sound","Mute death sound",true),f("shake","No shake",true)}};
    a[Freeze]={"Freeze Player","Lock position on selected axes in practice.",{f("x","Lock X",true),f("y","Lock Y",true)},true};
    a[TestBox]={"Hitbox Customisation","Draw scaled boxes and highlight test overlaps in practice.",{{"player","Player scale",1,.1,3,.05},{"object","Object scale",1,.1,3,.05},f("test","Test overlap",true)},true};
    a[Mirror]={"No Mirror","Ignore mirror portal flips.",{}};
    a[Shake]={"No Camera Shake","Suppress camera shake.",{}};
    a[Zoom]={"No Camera Zoom","Use the normal camera zoom.",{}};
    a[Rotation]={"No Camera Rotation","Hold camera rotation at zero.",{}};
    a[Offset]={"No Camera Offset","Clear scripted camera offsets.",{}};
    a[Flash]={"No Screen Flash","Hide the gameplay flash layer.",{}};
    a[Particles]={"No Particles","Stop player and triggered particles.",{}};
    a[Pulse]={"No Pulse","Suppress colour pulse effects.",{}};
    a[WavePulse]={"No Wave Pulse","Keep the wave streak width stable.",{}};
    a[Transition]={"No Transition","Skip portal flip transitions.",{}};
    a[Background]={"No Background","Hide the level background.",{}};
    a[Ground]={"No Ground","Hide both ground layers.",{}};
    a[Deco]={"No Decorations","Hide decorative game objects.",{}};
    a[Start]={"StartPos Switcher","Choose a start position in the pause menu.",{f("smart","Sort along level",true),{"name","Start name","Start"},f("favourite","Favourite start")},true};
    a[Music]={"Practice Music Sync","Align the current music channel after resets.",{{"offset","Offset (ms)",0,-10000,10000,25},{"volume","Volume",.8,0,1,.05},f("sync","Sync checkpoints",true)}};
    a[AutoCP]={"Auto Checkpoint","Request spaced checkpoints while alive.",{{"interval","Interval (s)",4,.2,120,.1},{"spacing","Distance",100,0,3000,10}}};
    a[Checkpoints]={"Checkpoint Manager","Manage the current practice checkpoint stack.",{{"name","Bookmark name","Checkpoint"},f("favourite","Favourite")}};
    a[Step]={"Frame Stepper","Tap the in-game arrow to advance fixed ticks.",{{"count","Ticks per step",1,1,60},f("record","Record step inputs",true)},true};
    a[AutoRestart]={"Auto Restart","Restart at a threshold or after a collision.",{{"percent","Progress (0 off)",0,0,100,.5},{"seconds","Time (0 off)",10,0,3600,.5},f("collision","On collision"),{"countdown","Countdown (s)",0,0,15,.1}},true};
    a[Section]={"Section Practice","Mark a checkpoint at the start and repeat at the end.",{{"start","Start %",20,0,99,.5},{"end","End %",40,.5,100,.5},{"goal","Runs needed",3,1,100}},true};
    a[Ghost]={"Practice Ghost","Replay the best saved path in this level.",{c("color","Ghost colour","#67EDFF"),{"opacity","Opacity",.45,.05,1,.05},f("practice","Practice only",true)}};
    a[PauseDeath]={"Pause on Death","Hold the death frame before restarting.",{{"delay","Resume (s)",2,.2,15,.1},f("show","Show collider",true),f("trail","Movement trail",true),{"zoom","Zoom",1.2,1,2,.05}}};
    a[Fps]={"FPS Limit","Request a frame interval from the game.",{{"fps","Gameplay FPS",120,30,1000,5},{"menu","Menu FPS",60,30,240,5}}};
    a[Performance]={"Performance Mode","Reduce selected rendering costs.",{f("particles","Fewer particles",true),f("deco","Less detail",true),f("effects","Reduce effects",true),f("menu","Simplify animations",true)}};
    a[Adaptive]={"Adaptive Performance","Trim effects on sustained low FPS.",{{"target","Target FPS",60,20,240,5},{"recovery","Recovery (s)",3,.5,60,.5}}};
    a[FrameTime]={"Frame Time Monitor","Plot frame times and count threshold spikes.",{{"threshold","Warning (ms)",25,4,300}}};
    a[Stability]={"FPS Stability Monitor","Plot sampled FPS with minimum, average and maximum.",{}};
    a[Vsync]={"VSync Control","Request vertical sync through the Windows renderer.",{f("on","VSync",true)}};
    a[Detail]={"Low Detail Mode","Hide high-detail decorations.",{}};
    a[Memory]={"Memory Usage Monitor","Sample process memory once a second.",{}};
    a[Profiler]={"Performance Profiler","Measure CPU time spent updating gameplay.",{}};
    a[Boxes]={"Show Hitboxes","Draw nearby player and object outlines.",{
        c("player","Player","#69FF89"),c("solid","Solid","#FFFFFF"),c("hazard","Hazard","#FF5365"),c("orb","Orb","#FFE478"),c("portal","Portal","#56CBFF"),
        {"fill","Fill opacity",.12,0,1,.05},{"stroke","Outline",1,.2,4,.2},f("rotated","Rotate outlines"),f("near","Nearby only",true)},true};
    a[BoxTrail]={"Hitbox Trail","Trace recent input and collision states.",{{"length","Length",16,2,60},{"opacity","Opacity",.5,.05,1,.05},c("click","Pressed","#52FFF3"),c("release","Released","#CE8CFF"),c("collision","Collision","#FF4157"),f("fade","Auto fade",true)}};
    a[WaveTrail]={"Custom Wave Trail","Set wave width and trace colours.",{{"thickness","Thickness",2,.3,8,.1},c("color","Primary","#9F3AF2"),c("second","Secondary","#E9B9FF"),f("rainbow","Rainbow"),{"speed","Cycle rate",1,.1,6,.1},f("solid","Solid trail",true)}};
    a[Trail]={"Player Trail","Draw a fading path behind the player.",{{"length","Length",25,2,90},c("color","Trail colour","#BC7DFF"),{"fade","Fade (s)",.6,.05,4,.05}}};
    a[DeathFX]={"Custom Death Effect","Animate a burst at the collision point.",{c("color","Particle colour","#B958FF"),{"amount","Particles",16,2,48},{"duration","Duration (ms)",400,100,2000,25}}};
    a[Progress]={"Custom Progress Bar","Show a styled progress bar above the level.",{
        {"width","Width",220,40,450},{"height","Height",7,2,22},{"radius","Radius",3,0,11},c("color","Fill","#A855F7"),c("bg","Background","#262626"),
        {"opacity","Opacity",.9,.05,1,.05},{"x","Offset X",0,-220,220},{"y","Top inset",14,5,260},f("percent","Show percent",true)}};
    a[BgTint]={"Custom Background Colour","Tint the background sprite.",{c("color","Colour","#552C88")}};
    a[FloorTint]={"Custom Ground Colour","Tint the ground.",{c("color","Colour","#8146ED")}};
    a[ObjectTint]={"Custom Object Colour","Tint visible solids.",{c("color","Colour","#C39EFF")}};
    a[Opacity]={"Custom Player Opacity","Adjust player transparency.",{{"opacity","Opacity",.65,0,1,.05}}};
    a[Transparent]={"Transparent Player","Reduce the player to 30% opacity.",{}};
    a[HidePlayer]={"Hide Player","Hide the player sprite.",{}};
    a[HidePause]={"Hide Pause Menu","Hide the in-game pause button.",{}};
    a[HidePractice]={"Hide Practice Buttons","Hide practice checkpoint controls.",{}};
    a[HideAttempt]={"Hide Attempt Text","Hide the attempt label.",{}};
    a[HideBar]={"Hide Progress Bar","Hide the standard progress bar and percentage.",{}};
    a[HideEnd]={"Hide End Screen Effects","Suppress the completion burst.",{}};
    a[Collision]={"Collision Analysis","Inspect the most recent contact and input timing.",{}};
    a[Coach]={"Adaptive Practice","Recommend the section with the most contacts.",{}};
    a[Heat]={"Death Heatmap","See collisions by 5% section.",{c("color","Peak colour","#FF4870"),c("low","Low colour","#7636C7")}};
    a[Timeline]={"Input Timeline","Compare recent press, release and hold timing.",{{"zoom","Time zoom",1,1,16}}};
    a[Timing]={"Timing Consistency","Measure variation in the timing of matched inputs.",{}};
    a[Compare]={"Run Comparison","Compare progress, duration and movement.",{}};
    a[Modes]={"Gamemode Analytics","Compare time and collisions across modes.",{}};
    a[Difficulty]={"Difficulty Analysis","Estimate difficult sections from inputs and collisions.",{}};
    a[SessionInfo]={"Session Intelligence","Compare this level with local personal records.",{}};
    a[Challenge]={"Personal Challenge","Complete consecutive runs above your targets.",{{"goal","Required runs",3,1,100},{"accuracy","Minimum accuracy",98,0,100,.1},{"progress","Progress goal",75,1,100}}};
    a[Pitch]={"Pitch Shifter","Adjust music pitch by semitones. Combine with speed sync.",{{"shift","Semitones",0,-12,12,.5}},false};
    a[ClockRate]={"Fixed Update Rate","Request fixed update steps. GD still owns its internal physics ticks.",{{"rate","Steps per second",240,30,480,10}},true};
    a[ConfirmRestart]={"Confirm Restart","Repeat a manual restart to confirm.",{{"window","Confirm within (s)",2,1,5,.5}}};
    a[ConfirmPractice]={"Confirm Practice","Repeat a practice switch to confirm.",{{"window","Confirm within (s)",2,1,5,.5}}};
    return a;
}();
inline int category(int t){if(t==Pitch||t==ClockRate)return 8;if(t>=ConfirmRestart)return 0;return t<Start?0:t<Fps?1:t<Boxes?2:t<Collision?3:4;}
inline bool practiceLocked(int t){return t==Step||t==Section||t==AutoCP||t==Music||t==Freeze||t==TestBox||t==Checkpoints;}
inline bool conflicting(int a,int b){
    if(a>b)std::swap(a,b);
    return (a==Speed&&b==Step)||(a==Step&&b==ClockRate)||(a==Restart&&b==PauseDeath)||(a==NoDeath&&b==DeathFX)||
        (a==Freeze&&b==Step)||(a==AutoRestart&&b==Section)||(a>=Opacity&&b<=HidePlayer&&a!=b)||
        (a==Restart&&b==AutoRestart)||(a==Noclip&&b==PauseDeath);
}
inline Fields options(int tool){
    auto out=specs[tool].fields;
    if(!practiceLocked(tool)&&tool!=Ghost&&(tool<Fps||tool==ClockRate||tool==Pitch))out.push_back(flagField("practice","Practice only",specs[tool].assist));
    if(tool<Fps||(tool>=Boxes&&tool<Collision)||tool==Heat||tool==Pitch||tool==ClockRate)out.emplace_back("mode","Gamemode","Any",modes);
    if(!specs[tool].assist)out.push_back(flagField("protect","Auto Safe trigger"));
    return out;
}
struct Config {
    std::array<Bag,Tools> opt;
    std::array<bool,Tools> enabled{};
    std::array<bool,Tools> active{};
    std::array<int,Tools> suspended{};
    int count=0;
    bool protect=false;
    Config(){suspended.fill(-1);}
    void resolve(bool practice,View mode,bool automatic){
        count=0;protect=false;
        for(int i=0;i<Tools;++i){
            active[i]=enabled[i]&&(practice||(!practiceLocked(i)&&!opt[i].yes("practice",i==Ghost||(specs[i].assist&&(i<Fps||i==ClockRate)))));
            if(active[i]&&opt[i].data.contains("mode")){
                auto const& m=opt[i].data.at("mode");if(m!="Any"&&m!=mode)active[i]=false;
            }
            if(active[i]){++count;protect|=specs[i].assist||(automatic&&opt[i].yes("protect"));}
        }
    }
    string toggle(int t){
        if(t<0||t>=Tools)return "";
        enabled[t]=!enabled[t];suspended[t]=-1;string note;
        if(enabled[t]){
            for(int i=0;i<Tools;++i)if(enabled[i]&&i!=t&&conflicting(t,i)){
                enabled[i]=false;suspended[i]=t;note="Paused "+specs[i].title;
            }
        }else{
            for(int i=0;i<Tools;++i)if(suspended[i]==t){
                bool blocked=false;
                for(int j=0;j<Tools;++j)if(enabled[j]&&conflicting(i,j))blocked=true;
                if(!blocked){enabled[i]=true;suspended[i]=-1;note="Restored "+specs[i].title;}
            }
        }
        return note;
    }
};
} // namespace hypermenu::hx
