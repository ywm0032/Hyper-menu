#pragma once
#include "project.hpp"
#include "touch_outline.hpp"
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
        if(options=="touch-outline")return input::TouchOutline::valid(v)?v:"";
        if(options=="bool"&&v!="1"&&v!="0")return "";
        if(options.find('|')!=string::npos){
            auto allowed=split(options);
            if(std::find(allowed.begin(),allowed.end(),v)==allowed.end())return "";
        }
        return v;
    }
    string restored(string const& value)const{
        auto result=checked(value);
        return result.empty()||result.size()>4096||!validText(result)?initial:result;
    }
};
inline Field flagField(string key,string name,bool on=false){return {key,name,on?"1":"0","bool"};}
inline Field tintField(string key="color",string name="Colour",string val="#A855F7"){return {key,name,val,"color"};}
using Fields=std::vector<Field>;
#include "touch_fields.inc"
inline const string keyChoices="Off|A|B|C|D|E|F|G|H|I|J|K|L|M|N|O|P|Q|R|S|T|U|V|W|X|Y|Z|0|1|2|3|4|5|6|7|8|9";
// Existing ids are also save keys. Append new IDs at the tail.
enum Tool { Noclip, Speed, Restart, NoDeath, Freeze, TestBox, Mirror, Shake, Zoom, Rotation, Offset, Flash, Particles, Pulse, WavePulse, Transition, Background, Ground, Deco,
    Start, Music, AutoCP, Checkpoints, Step, AutoRestart, Section, Ghost, PauseDeath,
    Fps, Performance, Adaptive, FrameTime, Stability, Vsync, Detail, Memory, Profiler,
    Boxes, BoxTrail, WaveTrail, Trail, DeathFX, Progress, BgTint, FloorTint, ObjectTint, Opacity, Transparent, HidePlayer, HidePause, HidePractice, HideAttempt, HideBar, HideEnd,
    Collision, Coach, Heat, Timeline, Timing, Compare, Modes, Difficulty, SessionInfo, Challenge, Pitch, ClockRate, ConfirmRestart, ConfirmPractice,
    Respawn, JumpAssist, RepeatInput, AutoPractice, FreezeAttempts, Platformer, VisiblePlayer, DeathBoxes, PathGuide, Coins, GravityGuide,
    FixedCP, FastEnd, StopTriggers, Precise, Classic, BestPercent, LiveCheats, EndCheats,
    NoGlow, SkipShaders, SelectParticles, Lightning, Circles, OrbPulse, HideWave, NoBlink, StillPlayer, NoJumpAnim, ShipFire, RobotFire, DashFire,
    SpiderFlash, NoBlend, RevealObjects, AlwaysTrail, NeverTrail, GhostOn, GhostOff, WaveStyle, ShipTilt, HideFinish, IconFX,
    HideScreen, HidePauseScreen, PauseScale, TouchDots, PaintInput, InputMarks, Guides, GroundState, ProgressAlert,
    MenuMusic, Mixer, DeathAudio, PracticeTimer, Summary, Analytics, PlayerGlow,
    SceneMotion, Photo, Wheel, Tools };
struct ToolSpec {string title,description;Fields fields;bool assist=false;};
inline const std::array<ToolSpec,Tools> specs=[]{
    auto f=[](string k,string title,bool on=false){return flagField(k,title,on);};auto c=tintField;
    std::array<ToolSpec,Tools> a;
    a[Noclip]={"Noclip","Count distinct contacts and continue the attempt.",{
        f("p1","Player 1",true),f("p2","Player 2",true),f("tint","Noclip tint",true),c("color","Tint HEX or RGB","#FF365E"),
        {"opacity","Opacity",.32,0,1,.05},{"duration","Duration (ms)",320,30,4000,25},f("fade","Fade out",true),
        f("sound","Collision sound"),f("counter","Prevented deaths",true),f("accuracy","Noclip accuracy",true),{"limit","Deaths (0 unlimited)",0,0,999},{"minimum","Minimum %",0,0,100,.1},f("auto","Restart on limit",true)},true};
    a[Speed]={"Speedhack","Scale the game clock for the selected mode.",{
        {"factor","Multiplier",1,0.1,4,.05},{"step","Increment",.05,.01,1,.01},f("sync","Sync music",true),
        {"smooth","Transition (ms)",200,0,2000,50},f("range","Auto in range"),{"from","Start %",0,0,99.9,.1},{"to","End %",100,.1,100,.1},
        {"key","Toggle key","Off",keyChoices},{"slower","Slower key","Off",keyChoices},{"faster","Faster key","Off",keyChoices},
        f("hold","Hold toggle key"),f("meter","Show multiplier",true)},true};
    a[Restart]={"Instant Restart","Shorten the delay after a death.",{{"delay","Delay (ms)",40,0,1500,10},f("animate","Fade on restart"),{"key","Restart key","R",keyChoices}}};
    a[NoDeath]={"No Death Effect","Suppress selected parts of the death sequence.",{f("parts","Hide particles",true),f("sound","Mute death sound",true),f("shake","No shake",true)}};
    a[Freeze]={"Freeze Player","Lock position on selected axes in practice.",{f("x","Lock X",true),f("y","Lock Y",true)},true};
    a[TestBox]={"Hitbox Customisation","Draw scaled boxes and highlight test overlaps in practice.",{{"player","Player scale",1,.1,3,.05},{"object","Object scale",1,.1,3,.05},f("test","Test overlap",true)},true};
    a[Mirror]={"No Mirror Portal","Ignore mirror portal flips.",{}};
    a[Shake]={"No Camera Shake","Suppress camera shake.",{}};
    a[Zoom]={"No Camera Zoom","Use the normal camera zoom.",{}};
    a[Rotation]={"No Camera Rotation","Hold camera rotation at zero.",{}};
    a[Offset]={"No Camera Offset","Clear scripted camera offsets.",{}};
    a[Flash]={"No Screen Flash","Hide the gameplay flash layer.",{}};
    a[Particles]={"No Particles","Hide player, level, trigger and death particles during play.",{}};
    a[Pulse]={"No Pulse","Suppress colour pulse effects.",{}};
    a[WavePulse]={"No Wave Pulse","Keep the wave streak width stable.",{}};
    a[Transition]={"Instant Mirror Portal","Skip portal flip transitions.",{}};
    a[Background]={"No Background","Hide the level background.",{}};
    a[Ground]={"No Ground","Hide both ground layers.",{}};
    a[Deco]={"No Decorations","Hide decorative game objects.",{}};
    a[Start]={"StartPos Switcher","Choose a start position in the pause menu.",{f("smart","Smart StartPos order",true),{"name","Start name","Start"},f("favourite","Favourite start")},true};
    a[Music]={"Practice Music Bypass","Use the level song or choose a local track. Sync on each checkpoint.",{
        {"source","Practice music","Level song","Level song|Game default|Built-in song|Downloaded song|Custom file"},
        {"track","Built-in track ID",0,0,21},{"song","Downloaded ID",1,1,999999999},{"offset","Offset (ms)",0,-10000,10000,25},{"volume","Volume",.8,0,1,.05},f("sync","Sync checkpoints",true)}};
    a[AutoCP]={"Auto Checkpoint","Request spaced checkpoints while alive.",{{"interval","Interval (s)",4,.2,120,.1},{"spacing","Distance",100,0,3000,10}}};
    a[Checkpoints]={"Checkpoint Manager","Manage the current practice checkpoint stack.",{{"name","Bookmark name","Checkpoint"},f("favourite","Favourite")}};
    a[Step]={"Frame Stepper","Tap the in-game arrow to advance fixed ticks.",{{"count","Ticks per step",1,1,60},f("record","Record step inputs",true)},true};
    a[AutoRestart]={"Auto Restart","Restart at a threshold or after a collision.",{{"percent","Progress (0 off)",0,0,100,.5},{"seconds","Time (0 off)",10,0,3600,.5},f("collision","On collision"),{"countdown","Countdown (s)",0,0,15,.1}},true};
    a[Section]={"Section Practice","Mark a checkpoint at the start and repeat at the end.",{{"start","Start %",20,0,99,.5},{"end","End %",40,.5,100,.5},{"goal","Runs needed",3,1,100}},true};
    a[Ghost]={"Personal Ghost Replay","Replay your best path or your previous attempt.",{{"source","Path","Personal best","Personal best|Previous|Session best"},c("color","Ghost colour","#67EDFF"),{"opacity","Opacity",.45,.05,1,.05},f("practice","Practice only",true)}};
    a[PauseDeath]={"Pause on Death","Hold the death frame before restarting.",{{"delay","Resume (s)",2,.2,15,.1},f("show","Show collider",true),f("trail","Movement trail",true),{"zoom","Zoom",1.2,1,2,.05}}};
    a[Fps]={"FPS Bypass","Set game and menu targets. Display and device limits still apply.",{{"fps","Gameplay FPS",120,30,1000,1},{"menu","Menu FPS",60,30,1000,1},{"digits","FPS decimals",1,0,4},{"corner","Label position","Bottom left","Bottom left|Bottom right|Top left|Top right"},f("showTarget","Show target",true)}};
    a[Performance]={"Performance Mode","Reduce selected rendering costs.",{f("particles","Fewer particles",true),f("deco","Less detail",true),f("effects","Reduce effects",true),f("menu","Simplify animations",true)}};
    a[Adaptive]={"Adaptive Performance","Trim effects on sustained low FPS.",{{"target","Target FPS",60,20,240,5},{"recovery","Recovery (s)",3,.5,60,.5}}};
    a[FrameTime]={"Frame Time Monitor","Plot frame times and count threshold spikes.",{{"threshold","Warning (ms)",25,4,300}}};
    a[Stability]={"FPS Stability Monitor","Plot sampled FPS with minimum, average and maximum.",{}};
    a[Vsync]={"VSync Control","Request vertical sync through the Windows renderer.",{f("on","VSync",true)}};
    a[Detail]={"Low Detail Mode","Trim high-detail objects always or only below a chosen frame rate.",{f("auto","Automatic"),{"target","Below FPS",60,20,360,5},{"recovery","Recovery (s)",3,.5,20,.5}}};
    a[Memory]={"Memory Usage Monitor","Sample process memory once a second.",{}};
    a[Profiler]={"Performance Profiler","Measure CPU time spent updating gameplay.",{}};
    a[Boxes]={"Show Hitboxes","Red outer and blue inner boxes. Choose Game or Custom for level objects.",{
        {"renderer","Renderer","Game","Game|Custom"},
        c("player","Outer box","#FF0000"),c("inner","Inner box","#0000FF"),f("p1","Player 1",true),f("p2","Player 2",true),c("solid","Solid","#FFFFFF"),c("hazard","Hazard","#FF5365"),c("orb","Orb","#FFE478"),c("portal","Portal","#56CBFF"),
        {"fill","Fill opacity",0,0,1,.05},{"stroke","Outline",.65,.15,4,.05},f("rotated","Rotate outlines"),f("near","Nearby only",true)},true};
    a[BoxTrail]={"Hitbox Trail","Track both box sizes for each player, including mini and dual changes.",{
        {"length","Samples",120,2,144},{"opacity","Opacity",.9,.05,1,.05},c("outer","Outer box","#FF0000"),c("inner","Inner box","#0000FF"),
        {"stroke","Outline",.45,.15,4,.05},{"spacing","Interval (ms)",4,4,100,1},{"fill","Fill opacity",0,0,.3,.01},f("p1","Player 1",true),f("p2","Player 2",true),
        f("inputs","Input colour dots"),c("click","Pressed","#52FFF3"),c("release","Released","#CE8CFF"),c("collision","Collision","#FF4157"),f("fade","Auto fade")}};
    a[WaveTrail]={"Custom Wave Trail","Set wave width and trace colours.",{{"thickness","Thickness",2,.3,8,.1},c("color","Primary","#9F3AF2"),c("second","Secondary","#E9B9FF"),f("rainbow","Rainbow"),{"speed","Cycle rate",1,.1,6,.1},f("solid","Solid trail",true)}};
    a[Trail]={"Player Trail","Draw a fading path behind the player.",{{"length","Length",25,2,90},c("color","Trail colour","#BC7DFF"),{"fade","Fade (s)",.6,.05,4,.05}}};
    a[DeathFX]={"Custom Death Effect","Animate a burst at the collision point.",{c("color","Particle colour","#B958FF"),{"amount","Particles",16,2,48},{"duration","Duration (ms)",400,100,2000,25}}};
    a[Progress]={"Custom Progress Bar","Show a styled progress bar above the level.",{
        {"width","Width",220,40,450},{"height","Height",7,2,22},{"radius","Radius",3,0,11},c("color","Fill","#A855F7"),c("bg","Background","#262626"),
        {"opacity","Opacity",.9,.05,1,.05},{"x","Offset X",0,-220,220},{"y","Top inset",14,5,260},f("percent","Show percent",true)}};
    a[BgTint]={"Background Dimmer","Dim the original background or add your own colour.",{f("tint","Use tint",true),c("color","Colour","#552C88"),{"dim","Dimming",0,0,1,.05}}};
    a[FloorTint]={"Custom Ground Colour","Tint the ground.",{c("color","Colour","#8146ED")}};
    a[ObjectTint]={"Custom Object Colour","Tint visible solids.",{c("color","Colour","#C39EFF")}};
    a[Opacity]={"Custom Player Opacity","Adjust player transparency.",{{"opacity","Opacity",.65,0,1,.05}}};
    a[Transparent]={"Transparent Player","Reduce the player to 30% opacity.",{}};
    a[HidePlayer]={"Hide Player","Hide the player sprite.",{}};
    a[HidePause]={"Hide Pause Button","Hide the in-game pause button.",{}};
    a[HidePractice]={"Hide Practice Buttons","Hide practice checkpoint controls.",{}};
    a[HideAttempt]={"Hide Attempt Text","Hide the attempt label.",{}};
    a[HideBar]={"Hide Progress Bar","Hide the standard progress bar and percentage.",{}};
    a[HideEnd]={"Hide End Screen Effects","Suppress the completion burst.",{}};
    a[Collision]={"Collision Analysis","Inspect the most recent contact and input timing.",{}};
    a[Coach]={"Smart Practice","Rank hard sections using recent deaths and previous sessions.",{{"lead","Lead-in %",2,0,10,.5},{"goal","Clean runs",3,1,20}}};
    a[Heat]={"Death Heatmap","See collisions by 5% section.",{c("color","Peak colour","#FF4870"),c("low","Low colour","#7636C7")}};
    a[Timeline]={"Input Timeline","Compare recent press, release and hold timing.",{{"zoom","Time zoom",1,1,16}}};
    a[Timing]={"Timing Consistency","Measure variation in the timing of matched inputs.",{}};
    a[Compare]={"Run Comparison","Compare progress, duration and movement.",{}};
    a[Modes]={"Gamemode Analytics","Compare time and collisions across modes.",{}};
    a[Difficulty]={"Difficulty Analysis","Estimate difficult sections from inputs and collisions.",{}};
    a[SessionInfo]={"Session Statistics","Compare this level with local personal records.",{}};
    a[Challenge]={"Personal Challenge","Complete consecutive runs above your targets.",{{"goal","Required runs",3,1,100},{"accuracy","Minimum accuracy",98,0,100,.1},{"progress","Progress goal",75,1,100}}};
    a[Pitch]={"Pitch Shifter","Adjust music pitch by semitones. Combine with speed sync.",{{"shift","Semitones",0,-12,12,.5}},false};
    a[ClockRate]={"Physics Bypass","Fixed updates in normal and practice. Lock delta skips timing corrections. Runs stay local.",{{"rate","Steps per second",240,30,480,1},f("lock","Lock delta",true)},true};
    a[ConfirmRestart]={"Confirm Restart","Repeat a manual restart to confirm.",{{"window","Confirm within (s)",2,1,5,.5}}};
    a[ConfirmPractice]={"Confirm Practice","Repeat a practice switch to confirm.",{{"window","Confirm within (s)",2,1,5,.5}}};
    a[Respawn]={"Respawn Time Customiser","Choose the full wait after a death.",{{"delay","Respawn (ms)",700,0,10000,25}}};
    a[JumpAssist]={"Jump Hack","Allow extra cube jumps on press in practice.",{f("p1","Player 1",true),f("p2","Player 2",true)},true};
    a[RepeatInput]={"Auto Clicker","Alternate jump and release while practising. Manual input takes priority.",{
        {"rate","Clicks per second",8,1,30,.5},{"duty","Hold %",50,10,90,5},{"start","Start %",0,0,100,.5},{"end","Stop %",100,0,100,.5},f("p1","Player 1",true),f("p2","Player 2")},true};
    a[AutoPractice]={"Auto Practice","Enter practice when a new level starts.",{}};
    a[FreezeAttempts]={"Freeze Attempts","Skip the native attempt increment during practice. Session stats still run.",{},true};
    a[Platformer]={"Force Platformer","Turn on platformer controls during practice.",{f("all","All modes platformer",true)},true};
    a[VisiblePlayer]={"Force Player Visibility","Draw live players at full opacity.",{},true};
    a[DeathBoxes]={"Show Hitboxes on Death","Use Show Hitboxes colours and filters on the death frame.",{}};
    a[PathGuide]={"Show Trajectory","Estimate the current path from motion. Ignores obstacles and future clicks.",{
        {"ahead","Look ahead (ms)",280,60,600,20},c("color","Path colour","#7DEBFF"),{"size","Dot size",2,1,6,.25}},true};
    a[Coins]={"Coin Tracers","Draw lines to nearby uncollected level coins.",{c("color","Tracer colour","#FFC343"),{"range","Range",900,100,5000,50},{"alpha","Opacity",.65,.1,1,.05}},true};
    a[GravityGuide]={"Gravity Arrow","Point towards the player's current gravity.",{c("color","Arrow colour","#CB87FF"),{"size","Size",16,8,32}}};
    a[FixedCP]={"Fixed Checkpoints","Reapply saved motion after restoring a practice checkpoint.",{f("y","Vertical velocity",true),f("x","Platformer speed",true),f("rotation","Rotation",true)},true};
    a[FastEnd]={"Fast Endscreen","Show the results without the entry delay.",{}};
    a[StopTriggers]={"Stop Triggers on Death","Stop level updates on the last frame until restart.",{{"delay","Fallback wait (ms)",1000,100,5000,50}}};
    a[Precise]={"Accurate Percentage","Show current level progress with decimal places.",{{"digits","Decimals",2,1,4}}};
    a[Classic]={"Classic Percentage","Show the whole percentage rounded down.",{}};
    a[BestPercent]={"Best in Percentage","Include the saved normal best in the progress display.",{}};
    a[LiveCheats]={"Cheat Indicator","Green for clean play. Red if an assist was used this attempt. Hyper Menu tools only.",{
        {"size","Dot diameter",7,4,16,1},{"x","Left inset",13,5,400},{"y","Top inset",13,5,290},f("names","Show active assists")}};
    a[EndCheats]={"Custom Level Complete Screen","Add your own title, run stats and tool count to results.",{{"title","Title","Level complete"},c("color","Text","#D4B5FF"),f("summary","Run statistics",true),f("count","Tool count",true),{"scale","Results scale",1,.75,1.05,.05}}};
    a[NoGlow]={"No Glow","Hide glow on objects and icons independently.",{f("objects","Object glow",true),f("player","Icon glow",true)}};
    a[SkipShaders]={"No Shaders","Draw the level without the shader pass.",{}};
    a[SelectParticles]={"Advanced No Particles","Choose particle emitters to hide.",{
        f("land","Ground",true),f("move","Movement",true),f("ship","Ship"),f("robot","Robot"),f("ufo","UFO"),f("dash","Dash"),f("swing","Swing"),f("temp","Temporary FX"),
        f("level","Level and trigger effects"),f("death","Death effects")}};
    a[Lightning]={"No Lightning","Skip level lightning bolts.",{}};
    a[Circles]={"No Circles","Hide expanding circle waves.",{}};
    a[OrbPulse]={"No Orb Pulse","Suppress orb activation circles.",{}};
    a[HideWave]={"No Wave Trail","Hide the native wave streak.",{}};
    a[NoBlink]={"No Respawn Blink","Hold the player visible for the first moments of a run.",{{"duration","Duration (ms)",1200,100,3000,50}}};
    a[StillPlayer]={"No Player Rotation","Use a fixed display angle for both players.",{{"angle","Angle",0,-180,180,5}}};
    a[NoJumpAnim]={"No Platformer Jump Animation","Skip platformer jump animation.",{}};
    a[ShipFire]={"No Ship Fire","Hide ship exhaust and thrust particles.",{}};
    a[RobotFire]={"No Robot Fire","Hide robot burst particles.",{}};
    a[DashFire]={"No Dash Fire","Hide the dash flame and particles.",{}};
    a[SpiderFlash]={"No Spider Teleport Effect","Skip the spider dash streak.",{}};
    a[NoBlend]={"No Trail Blending","Draw motion streaks with normal alpha.",{}};
    a[RevealObjects]={"No Invisible Objects","Make invisible blocks easier to see.",{},true};
    a[AlwaysTrail]={"Force Trail On","Keep a movement trail across gamemodes.",{c("color","Trail colour","#AE64F5"),{"length","Length",55,2,100},{"fade","Fade (s)",.9,.05,4,.05},{"width","Width",2,.5,5,.25},{"cut","Trail cutting distance",90,15,500,5}}};
    a[NeverTrail]={"Force Trail Off","Hide regular and ship streaks.",{}};
    a[GhostOn]={"Force Ghost Trail On","Draw fading copies of the player outline.",{c("color","Ghost colour","#B66CFF"),{"gap","Sample interval",4,1,10},{"copies","Copies",5,1,12},{"alpha","Opacity",.45,.1,.9,.05}}};
    a[GhostOff]={"Force Ghost Trail Off","Hide the built-in ghost trail.",{}};
    a[WaveStyle]={"Solid Wave Trail","Lock the trail width while the wave moves normally.",{{"scale","Trail size",1.5,.1,5,.1},f("solid","Solid fill",true),f("freeze","Freeze pulse",true)}};
    a[ShipTilt]={"Bugged Ship Rotation","Tilt the ship with vertical velocity.",{{"tilt","Tilt factor",5,-12,12,.5}}};
    a[HideFinish]={"Hide Percentage After Completion","Hide the standard percentage on completion.",{}};
    a[IconFX]={"Icon Effects","Tint primary and secondary icon colours just for play.",{c("primary","Primary","#AE5BFF"),c("second","Secondary","#E1BDFF"),f("cycle","Cycle colours"),{"rate","Cycle speed",2,.1,8,.1}}};
    a[HideScreen]={"Hide UI","Hide gameplay controls and the standard progress display.",{}};
    a[HidePauseScreen]={"Hide Pause Menu","Hide the pause controls. Keep H and use Back to resume.",{}};
    a[PauseScale]={"Custom Pause Menu","Scale the pause controls and add a live session card.",{{"scale","Zoom",.9,.6,1.4,.05},f("card","Session card",true),c("color","Text","#D4B5FF"),f("top","Place at top",true)}};
    a[TouchDots]={"Show Touches","Show taps as circles. The outer ring fills in three seconds.",allTouchFields()};
    a[PaintInput]={"Paint","Draw fading strokes as you play.",{c("color","Colour","#A459FF"),{"size","Width",3,1,12},{"fade","Fade (s)",1,.2,5,.1}}};
    a[InputMarks]={"Input Markers","Mark jump presses and releases at the player's position.",{
        c("down","Press","#BC81FF"),c("up","Release","#66EAB7"),{"size","Dot radius",2.5,.5,7,.25},
        {"life","Duration (s)",1.3,.1,5,.1},f("release","Show releases",true),f("fade","Fade",true),f("p1","Player 1",true),f("p2","Player 2",true)}};
    a[Guides]={"Player Guides","Show horizontal and vertical alignment lines through the player.",{
        f("horizontal","Horizontal",true),f("vertical","Vertical",true),c("color","Line colour","#CB9CFF"),
        {"range","Length",140,20,640,5},{"stroke","Thickness",.7,.2,3,.1},{"opacity","Opacity",.58,.05,1,.05},
        f("p1","Player 1",true),f("p2","Player 2",true)},true};
    a[GroundState]={"Ground Indicator","Show when a player is grounded, airborne or dashing.",{
        c("land","Grounded","#60F5A1"),c("air","Airborne","#FF6079"),c("dash","Dashing","#FFE06C"),
        {"gap","Distance",24,12,75},{"size","Width",20,5,56},f("flip","Follow gravity",true),
        f("p1","Player 1",true),f("p2","Player 2",true)}};
    a[ProgressAlert]={"Progress Alerts","Show a notice as you reach milestones. Each one fires once per attempt.",{
        {"every","Every %",10,1,50},{"from","Start at %",10,1,99},{"life","Duration (s)",1.5,1,6,.25},
        {"tone","Colour","Purple","Purple|Green|Amber"},f("best","Show attempt time",true)}};
    a[MenuMusic]={"Menu Music Changer","Play a built-in track, a downloaded song or your own file in the menu.",{
        {"source","Menu music","Built-in song","Built-in song|Downloaded song|Custom file"},{"track","Built-in track ID",0,0,21},{"song","Downloaded ID",1,1,999999999}}};
    a[Mixer]={"Audio Mixer","Set independent music speed, volume, pause playback, fades and sync.",{
        {"speed","Music speed",1,.25,3,.05},{"offset","Music offset (ms)",0,-10000,10000,5},f("pause","Play during pause"),
        {"fade","Fade time (ms)",350,0,3000,25},{"music","Music volume",1,0,1,.05},{"sfx","Effects volume",1,0,1,.05},
        {"menu","Menu volume",1,0,1,.05},{"death","Death volume",1,0,1,.05},{"click","UI sound volume",1,0,1,.05}}};
    a[DeathAudio]={"Death Sound Customiser","Choose a death sound and set its volume and speed.",{
        {"sound","Sound","Click","Click|Achievement|Downloaded SFX|Custom file|Silent"},{"sfx","SFX ID",1,1,999999999},
        {"volume","Volume",1,0,1,.05},{"speed","Speed",1,.25,3,.05}}};
    a[PracticeTimer]={"Practice Session Timer","Count active practice time. Pauses are excluded.",{f("attempt","Show attempt time",true),f("ms","Show tenths",true)}};
    a[Summary]={"Practice Summary","Show a local report after leaving or completing practice.",{f("pause","Also on pause"),f("deaths","Include deaths",true)}};
    a[Analytics]={"Hyper Analytics","Browse your last 64 attempts and compare six graphs.",{{"metric","Graph","Progress","Progress|Deaths|Accuracy|CPS|Attempts|Playtime"},{"view","Style","Line","Line|Bar"},c("color","Graph colour","#BA82FF")}};
    a[PlayerGlow]={"Custom Player Glow","Colour the player and vehicle glow without changing your icons.",{c("color","Glow colour","#BA78FF"),f("cycle","Cycle colours"),{"rate","Cycle speed",2,.1,8,.1}}};
    a[SceneMotion]={"Scene Transitions","Set transition duration. Reduced Motion shortens scene changes.",{{"duration","Duration (ms)",250,0,1200,25}}};
    a[Photo]={"Screenshot Mode","Hide the game HUD, overlays and touches during play. Pause to restore controls.",{f("markers","Hide practice markers",true),f("particles","Hide particles")}};
    a[Wheel]={"Quick Access Wheel","Hold H to open your starred tools. Drag to select, release to toggle.",{
        {"delay","Hold time (ms)",400,200,1000,25},{"radius","Radius",74,58,92,2},{"slots","Slots",6,3,8},c("color","Selection","#981DE3")}};
    return a;
}();
inline int category(int t){
    if(t>=MenuMusic)return t==PracticeTimer||t==Summary?1:t==Analytics?4:t==PlayerGlow||t==SceneMotion?3:8;
    if(t>=InputMarks)return t==ProgressAlert?1:3;
    if(t==Pitch||t==ClockRate||t>=HideScreen)return 8;
    if(t>=NoGlow)return 3;
    if(t>=ConfirmRestart)return 0;
    return t<Start?0:t<Fps?1:t<Boxes?2:t<Collision?3:4;}
inline bool practiceLocked(int t){return t==JumpAssist||t==RepeatInput||t==FreezeAttempts||t==Platformer||t==FixedCP||t==Step||t==Section||t==AutoCP||t==Music||t==Freeze||t==TestBox||t==Checkpoints;}
inline bool conflicting(int a,int b){
    if(a>b)std::swap(a,b);
    return ((a==Restart||a==AutoRestart||a==PauseDeath)&&b==Respawn)||(a==Precise&&b==Classic)||
        (a>=Opacity&&a<=HidePlayer&&b==VisiblePlayer)||(a==Mirror&&b==Transition)||(a==WaveTrail&&b==HideWave)||
        (a==StillPlayer&&b==ShipTilt)||(a==HideWave&&b==WaveStyle)||(a==AlwaysTrail&&b==NeverTrail)||
        (a==Trail&&(b==NeverTrail||b==AlwaysTrail))||(a==GhostOn&&b==GhostOff)||
        (a==Speed&&b==Step)||(a==Step&&b==ClockRate)||(a==Restart&&b==PauseDeath)||(a==NoDeath&&b==DeathFX)||
        (a==Freeze&&b==Step)||(a==AutoRestart&&b==Section)||(a>=Opacity&&b<=HidePlayer&&a!=b)||
        (a==Restart&&b==AutoRestart)||(a==Noclip&&b==PauseDeath);
}
inline bool defaultsToPractice(int tool){
    return tool==Ghost||tool==Start||tool==AutoRestart;
}
enum class Block { None, Practice, Mode, Players, Dual };
inline Fields options(int tool){
    auto out=specs[tool].fields;
    if(!practiceLocked(tool)&&tool!=Ghost&&((tool>=InputMarks&&tool<=ProgressAlert)||tool<Fps||tool==ClockRate||tool==Pitch||(tool>=Respawn&&tool<HideScreen&&tool!=AutoPractice)))out.insert(out.begin(),flagField("practice","Practice only",defaultsToPractice(tool)));
    if((tool>=InputMarks&&tool<=ProgressAlert)||tool<Fps||(tool>=Boxes&&tool<Collision)||tool==Heat||tool==Pitch||tool==ClockRate||(tool>=JumpAssist&&tool<HideScreen&&tool!=AutoPractice&&tool!=Platformer&&tool!=FixedCP))out.emplace_back("mode","Gamemode","Any",modes);
    if(tool==Noclip)std::rotate(out.begin()+1,out.end()-1,out.end());
    if(!specs[tool].assist)out.push_back(flagField("protect","Auto Safe trigger"));
    return out;
}
inline bool boxAppearance(View key){
    for(auto const& f:specs[Boxes].fields)if(f.key==key)return key!="renderer"&&key!="p1"&&key!="p2"&&key!="inner";
    return false;
}
struct WaveAppearance {
    float pulse,width;
    bool solid;
    WaveAppearance styled(Bag const& options,bool enabled,bool noPulse)const{
        return {(noPulse||(enabled&&options.yes("freeze",true)))?1.f:pulse,
                enabled?width*float(options.n("scale",1.5,.1,5)):width,
                enabled?options.yes("solid",true):solid};
    }
};
struct Config {
    std::array<Bag,Tools> opt;
    std::array<bool,Tools> enabled{};
    std::array<bool,Tools> active{};
    std::array<Block,Tools> block{};
    bool allowFirst=true,allowSecond=true;
    static bool modeMatches(Bag const& a,View mode){
        auto it=a.data.find("mode");
        return it==a.data.end()||it->second=="Any"||it->second==mode;
    }
    Block restriction(int i,bool practice,View mode,View secondary={})const{
        auto& a=opt[i];
        if(!practice&&(practiceLocked(i)||a.yes("practice",defaultsToPractice(i))))return Block::Practice;
        if(i==Noclip||i==JumpAssist||i==RepeatInput){
            bool first=a.yes("p1",true),second=a.yes("p2",i!=RepeatInput);
            if(!first&&!second)return Block::Players;
            if(!first&&secondary.empty())return Block::Dual;
            if((first&&modeMatches(a,mode))||(second&&!secondary.empty()&&modeMatches(a,secondary)))return Block::None;
            return Block::Mode;
        }
        if(!modeMatches(a,mode))return Block::Mode;
        return Block::None;
    }
    string reason(int i)const{
        if(block[i]==Block::Practice)return "Practice only";
        if(block[i]==Block::Mode)return opt[i].get("mode")+" only";
        if(block[i]==Block::Players)return "No players selected";
        if(block[i]==Block::Dual)return "Waiting for P2";
        return "";
    }
    bool canClip(bool second,bool marked,int contacts,double accuracy)const{
        if(!marked||!active[Noclip]||!(second?allowSecond:allowFirst))return false;
        auto& n=opt[Noclip];
        if(!n.yes(second?"p2":"p1",true))return false;
        if(n.yes("auto",true))return true;
        return !(n.n("limit")>0&&contacts>=n.n("limit"))&&accuracy>=n.n("minimum");
    }
    std::array<int,Tools> suspended{};
    int count=0;
    bool protect=false,assisted=false;
    Config(){suspended.fill(-1);}
    void resolve(bool practice,View mode,bool automatic,View secondary={}){
        count=0;protect=false;assisted=false;
        allowFirst=modeMatches(opt[Noclip],mode);
        allowSecond=modeMatches(opt[Noclip],secondary.empty()?mode:secondary);
        for(int i=0;i<Tools;++i){
            block[i]=enabled[i]?restriction(i,practice,mode,secondary):Block::None;
            active[i]=enabled[i]&&block[i]==Block::None;
            if(active[i]){
                ++count;assisted|=specs[i].assist;
                protect|=specs[i].assist||(automatic&&opt[i].yes("protect"));
            }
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
                // A second, compatible tool may still conflict with the
                // suspended one. Let the last blocker restore it.
                int blocker=-1;
                for(int j=0;j<Tools;++j)if(enabled[j]&&conflicting(i,j)){blocker=j;break;}
                suspended[i]=blocker;
                if(blocker<0){enabled[i]=true;note="Restored "+specs[i].title;}
            }
        }
        return note;
    }
};
} // namespace hypermenu::hx
