// Simulate the Windows RPC SDK macro that previously broke this build.
#define hyper __int64
#include "runtime.hpp"
#include "ui_math.hpp"
#include "colour_wheel.hpp"
#include "overlays.hpp"
#include "welcome.hpp"
#include "editor_model.hpp"
#include "manual.hpp"
#include "workspace.hpp"
#include "telemetry.hpp"
#include "inspector.hpp"
#include "controls.hpp"
#include "quality.hpp"
#include "cosmetics.hpp"
#include "icon_studio.hpp"
#include "particles.hpp"
#include "touches.hpp"
#include "preview.hpp"
#include "format_editor.hpp"
#include <vector>
#undef hyper
#include <limits>
#include <iostream>
#define CHECK(x) do { if (!(x)) { std::cerr << "Failed at line " << __LINE__ << ": " #x << '\n'; return 1; } } while(false)
#include "garage_test.hpp"
int main(){
 CHECK(garage_test::exercise()==0);
 hypermenu::Preferences p;
 CHECK(p.practiceOnly && p.fps==240 && p.speed==1);
 CHECK(p.setFPS(360)); CHECK(p.fps==360);
 CHECK(!p.setFPS(2000)); CHECK(p.fps==1000);
 CHECK(!p.setFPS(-1)); CHECK(p.fps==30);
 CHECK(p.setSpeed(0.5)); CHECK(p.speed==0.5);
 CHECK(!p.setSpeed(std::numeric_limits<double>::infinity())); CHECK(p.speed==0.5);
 CHECK(!p.setSpeed(-1)); CHECK(p.speed==0.1);
 CHECK(!p.setSpeed(100)); CHECK(p.speed==5);
 CHECK(hypermenu::validExtensionDraft("HUD","Custom label","hud-label"));
 CHECK(!hypermenu::validExtensionDraft(" ","Custom label","hud-label"));
 CHECK(!hypermenu::validExtensionDraft("HUD","Custom label","native-code"));
 CHECK(!hypermenu::validExtensionDraft("HUD","","theme"));
 hypermenu::Stats stats; stats.attempt();stats.reset();stats.complete();
 CHECK(stats.attempts==2 && stats.resets==1 && stats.completions==1);
 CHECK(hypermenu::formatLabel("Try {attempts} / {resets}",{2,1,0})=="Try 2 / 1");
 CHECK(hypermenu::formatLabel("{completions} {unknown}",{2,1,3})=="3 {unknown}");
 CHECK(hypermenu::formatLabel("a\nb",{})=="ab");
 CHECK(hypermenu::formatLabel(std::string(200,'x'),{}).size()==120);
 CHECK(hypermenu::effectivePracticeSpeed(p,false,true)==1);
 CHECK(hypermenu::effectivePracticeSpeed(p,true,false)==1);
 CHECK(hypermenu::effectivePracticeSpeed(p,true,true)==5);
 auto p1=hypermenu::finishOrb({120,80},440,250,16,false);
 CHECK(p1.x==120 && p1.y==80);
 auto p2=hypermenu::finishOrb({120,80},440,250,16,true);CHECK(p2.x==16 && p2.y==80);
 auto p3=hypermenu::finishOrb({999,-10},440,250,16,false);CHECK(p3.x==424 && p3.y==16);
 CHECK(hypermenu::panelScale(440,245,440,245,false)==.80f);
 CHECK(hypermenu::panelScale(440,245,440,245,true)>.95f);
 std::vector<unsigned char> png={137,80,78,71,13,10,26,10,0,0,0,13,73,72,68,82,0,0,0,1,0,0,0,1,8,2,0,0,0,144,119,83,222,0,0,0,12,73,68,65,84,120,156,99,96,96,96,0,0,0,4,0,1,246,23,56,85,0,0,0,0,73,69,78,68,174,66,96,130};
 CHECK(hypermenu::validAvatarPng(png));
 auto invalid=png;invalid[16]=1;CHECK(!hypermenu::validAvatarPng(invalid));
 invalid=png;invalid[33]=255;CHECK(!hypermenu::validAvatarPng(invalid));
 invalid=png;invalid.pop_back();CHECK(!hypermenu::validAvatarPng(invalid));
 invalid=png;invalid[0]=0;CHECK(!hypermenu::validAvatarPng(invalid));
 invalid=png;invalid.resize(hypermenu::maxAvatarBytes+1);CHECK(!hypermenu::validAvatarPng(invalid));
 auto script=hypermenu::studio::parse(hypermenu::studio::starter);
 CHECK(script.error.empty()&&script.labels.size()==2&&script.bar&&script.onReset);
 CHECK(hypermenu::studio::fraction(script,{50,2,0})==.5f);
 CHECK(hypermenu::studio::parse(hypermenu::studio::serialize(script)).error.empty());
 CHECK(!hypermenu::studio::parse("label {unknown}").error.empty());
 CHECK(!hypermenu::studio::parse("size 999\nlabel X").error.empty());
 CHECK(!hypermenu::studio::parse("os.execute command").error.empty());
 CHECK(!hypermenu::studio::parse("bar attempts 0").error.empty());
 CHECK(!hypermenu::studio::parse("color #badbadx\nlabel X").error.empty());
 CHECK(!hypermenu::studio::parse(std::string(2049,'a')).error.empty());
 CHECK(!hypermenu::studio::validName("../file"));
 CHECK(hypermenu::studio::validName("My HUD.hui"));
 CHECK(!hypermenu::studio::parse("on manual\nlabel A").onReset);
 const std::string custom="# Keep this\r\nsize 8\r\n  size 16  \r\nlabel Hi\r\n# Note\r\n";
 const auto resized=hypermenu::studio::editCommand(custom,"size","18");
 CHECK(resized=="# Keep this\r\nsize 8\r\n  size 18  \r\nlabel Hi\r\n# Note\r\n");
 CHECK(hypermenu::studio::parse(resized).size==18);
 auto more=hypermenu::studio::editCommand(resized,"label","Trial {resets}");
 CHECK(hypermenu::studio::parse(more).labels.size()==2);
 CHECK(hypermenu::studio::editCommand(more,"label","")==resized);
 auto manual=hypermenu::studio::editCommand(resized,"on","manual");
 CHECK(!hypermenu::studio::parse(manual).onReset);
 auto bar=hypermenu::studio::parse(hypermenu::studio::editCommand(manual,"bar","completions 50"));
 CHECK(bar.bar&&bar.maximum==50&&bar.stat=="completions"&&bar.labels.size()==1);
 CHECK(hypermenu::studio::parse(hypermenu::studio::editCommand("bar resets 5","bar","off")).error.size()>0);
 CHECK(hypermenu::studio::editCommand("label Hi","label","").empty());
 CHECK(hypermenu::studio::editCommand("label Hi","panel","off")=="label Hi\npanel off");

 for(float full:{440.f,480.f,531.f,600.f,720.f}){
   const float w=hypermenu::dashboardWidth(full);
   const auto l=hypermenu::homeLayout(w,245.f);
   CHECK(w+42==full);
   CHECK(l.left>0&&l.left+l.leftWidth+6<=l.right);
   CHECK(l.right+l.rightWidth+9<=full-45);
   CHECK(l.menuTop+6<=l.profileBottom&&l.logTop+6<=l.menuBottom);
   CHECK(l.railTop+6<=l.welcomeBottom&&l.studioTop+6<=l.railBottom);
   CHECK(l.logTop-l.bottom>=82&&l.studioTop-l.bottom>=58);
   const auto g=hypermenu::carouselGeometry(l.right,l.rightWidth,l.railBottom);
   CHECK(g.leftPeek>=40&&g.rightPeek>g.leftPeek);
   CHECK(g.leftX>=l.right && g.leftX+g.leftPeek+4<=g.centerX);
   CHECK(g.centerX+g.cardWidth+4<=g.rightX);
   CHECK(g.rightX+g.rightPeek<=l.right+l.rightWidth);
   CHECK(g.cardWidth>2.4f*g.cardHeight);
   CHECK(g.cardY+g.cardHeight<=l.railTop-24);
   CHECK(g.cardY>=l.railBottom+13);
   const float pitch=hypermenu::railStep(g.cardWidth);
   CHECK(std::abs(g.centerX+pitch-g.rightX)<.001f);
   CHECK(g.cardWidth+g.rightPeek+6<2*pitch);
   CHECK(std::abs(hypermenu::fontScale(12,40)*40-hypermenu::fontScale(12,20)*20)<.001f);
 }
 CHECK(hypermenu::fullscreenWidth(1920,1080)==440.f);
 CHECK(hypermenu::fullscreenWidth(2560,1080)>580.f);
 CHECK(hypermenu::wrapRail(-1,4)==3);
 CHECK(hypermenu::wrapRail(4,4)==0);
 CHECK(hypermenu::swipeDirection(-35,5,.5f)==1);
 CHECK(hypermenu::swipeDirection(15,1,.05f)==-1);
 CHECK(hypermenu::swipeDirection(8,1,.04f)==0);
 CHECK(hypermenu::swipeDirection(40,50,.1f)==0);
 CHECK(hypermenu::swipeDirection(15,1,.8f)==0);

 using hypermenu::RailMotion;
 RailMotion rail;
 auto finish=[&](int fps){
   for(int i=0;i<fps&&rail.moving();++i)rail.advance(1.f/fps);
   return !rail.moving()&&rail.offset(rail.selected())==0.f;
 };
 for(int fps:{30,60,90,120,144,240}){
   for(int from=0;from<4;++from)for(int to=0;to<4;++to){
     rail.jump(from);
     rail.select(to,false);
     CHECK(rail.selected()==to);
     float before=std::abs(rail.offset(to));
     CHECK(before<=2);
     for(int i=0;i<fps/2&&rail.moving();++i){
       CHECK(rail.advance(1.f/fps));
       const float now=std::abs(rail.offset(to));
       CHECK(now<=before+.0001f);
       before=now;
     }
     CHECK(!rail.moving()&&rail.offset(to)==0.f&&!rail.advance(.01f));
   }
 }
 rail.jump(3);
 rail.step(1,false);
 rail.advance(.05f);
 CHECK(rail.position()>3.f&&rail.position()<4.f);
 const float held=rail.position();
 rail.hold();
 CHECK(!rail.advance(.5f)&&rail.position()==held);
 rail.drag(32.f,160.f,false);
 CHECK(std::abs(rail.position()-held+.2f)<.00001f);
 rail.release(32,0,.12f,160,false);
 CHECK(finish(60)&&rail.selected()==3);
 rail.step(1,false);
 rail.advance(.06f);
 rail.hold();
 rail.drag(-36.f,160.f,false);
 rail.release(-36,0,.12f,160,false);
 CHECK(finish(60)&&rail.selected()==1);
 rail.jump(3);
 rail.hold();
 rail.drag(-352.f,160.f,false);
 CHECK(std::abs(rail.offset(1)+.2f)<.00001f);
 rail.release(-352,3,.6f,160,false);
 CHECK(finish(60)&&rail.selected()==1);
 rail.hold();
 rail.drag(-35.f,160.f,false);
 rail.resume(false);
 CHECK(finish(60)&&rail.selected()==1);
 rail.step(1,false);
 rail.advance(.02f);
 rail.step(1,false);
 CHECK(finish(60)&&rail.selected()==3);
 rail.step(1,false);
 rail.advance(.03f);
 rail.step(-1,false);
 CHECK(finish(60)&&rail.selected()==3);
 rail.hold();
 rail.drag(-30,160,true);
 CHECK(!rail.moving()&&rail.position()==3);
 rail.release(-30,0,.1f,160,true);
 CHECK(!rail.moving()&&rail.position()==0);
 rail.step(-1,true);
 CHECK(!rail.moving()&&rail.position()==3);
 rail.select(1,true);
 CHECK(!rail.moving()&&rail.position()==1);
 rail.hold();
 rail.drag(std::numeric_limits<float>::quiet_NaN(),150,false);
 rail.release(9,1,.01f,150,false);
 CHECK(finish(60)&&rail.position()==1);
 for(int i=0;i<1000;++i){
   rail.step(1,false);
   CHECK(finish(60)&&rail.selected()==(i+2)%4);
 }
 // Manual protection, per-tool opt-in, and no way to unmark an attempt in flight.
 for(unsigned active=0;active<16;++active)for(unsigned triggers=0;triggers<16;++triggers)
 for(bool automatic:{false,true})for(bool manual:{false,true}){
   const hypermenu::Safety s{manual,automatic,active,triggers};
   const bool expected=manual||(automatic&&(active&triggers)!=0);
   CHECK(s.requested()==expected);
   CHECK(s.protectedRun(false,false)==expected);
   CHECK(s.protectedRun(true,false));
   CHECK(s.protectedRun(true,true)==expected);
   for(bool trigger:{false,true})for(bool assisted:{false,true}){
     hypermenu::AttemptSafety attempt;
     attempt.refresh(s,trigger,assisted,true);
     CHECK(attempt.safe==(expected||(automatic&&trigger)));
     bool local=attempt.safe||assisted;
     CHECK(attempt.local==local);
     attempt.refresh({},false,false);
     CHECK(!attempt.safe&&attempt.local==local);
     attempt.refresh({},false,false,true);
     CHECK(!attempt.local);
   }
 }
 {
   using Choice=hypermenu::SafetyChoice;
   hypermenu::SafetyPrompt dialog;
   for(auto item:{Choice::Manual,Choice::Automatic}){
     CHECK(!dialog.ask(item,false)&&!dialog.open());
     CHECK(dialog.ask(item,true)&&dialog.open());
     CHECK(dialog.finish(false)==Choice::None&&!dialog.open());
     CHECK(dialog.ask(item,true));
     CHECK(dialog.finish(true)==item&&!dialog.open());
     CHECK(dialog.finish(true)==Choice::None);
   }
 }
 for(float w:{440.f,531.f,640.f,720.f}){
   const auto bounds=hypermenu::compactBounds(w,245,352,196);
   auto pos=bounds.clamp({-150,1000});
   CHECK(pos.x==179.f&&pos.y==144.f);
   auto saved=bounds.store(pos);
   CHECK(saved.x==0&&saved.y==1);
   auto restored=bounds.restore(saved);
   CHECK(restored.x==pos.x&&restored.y==pos.y);
   restored=bounds.restore({.5f,.5f});
   CHECK(restored.x==w/2&&restored.y==122.5f);
   for(bool mobile:{false,true})for(bool focused:{false,true}){
     auto l=hypermenu::studio::layout(w,mobile,focused);
     CHECK(l.editorWidth>204&&l.centre>=l.filesX+l.filesWidth);
     CHECK(l.centre+l.editorWidth<=l.side+.001f);
     CHECK(l.side+l.sideWidth<=w-9);
     CHECK((l.filesWidth==0)==focused);
     CHECK(l.top>l.bottom+140);
   }
 }
 const auto small=hypermenu::compactBounds(320,160,352,196);
 CHECK(small.restore({0,0}).x==160&&small.restore({1,1}).y==80);
 namespace st=hypermenu::studio;
 using Ink=st::Ink;
 const std::string sample="# test\nlabel Count {resets}\nsize 12\ncustom item";
 auto syntax=st::highlight(sample);
 CHECK(syntax.size()==sample.size()&&syntax[1]==Ink::Comment);
 CHECK(syntax[sample.find("label")]==Ink::Command);
 CHECK(syntax[sample.find("Count")]==Ink::String);
 CHECK(syntax[sample.find("resets")]==Ink::Variable);
 CHECK(syntax[sample.find("12")]==Ink::Number);
 CHECK(syntax[sample.find("custom")]==Ink::Invalid);
 CHECK(st::highlight("# abc\n\n").size()==7);
 CHECK(st::highlight("# \xc3\xa9\nsize").size()==8);
 CHECK(st::position("# \xc3\xa9\nsize",5).line==2&&st::position("# \xc3\xa9\nsize",5).column==2);
 st::History history;
 history.record("a");history.record("ab");
 CHECK(history.step("abc",false)=="ab");
 CHECK(history.step("ab",true)=="abc");
 CHECK(history.step("abc",false)=="ab");
 history.record("ab");CHECK(history.future.empty());
 for(int i=0;i<60;++i)history.record(std::to_string(i));
 CHECK(history.past.size()==24);
 st::Tabs tabs;
 tabs.visit(0);tabs.visit(1);tabs.visit(1);tabs.visit(2);tabs.visit(3);
 CHECK(tabs.open.size()==3&&tabs.open.front()==1&&tabs.open.back()==3);
 CHECK(tabs.close(2,3)==3);
 CHECK(tabs.close(3,3)==1);
 CHECK(tabs.close(1,1)==0);
 CHECK(hypermenu::toastRemaining(0,3)==1);
 CHECK(hypermenu::toastRemaining(1.5,3)==.5f);
 CHECK(hypermenu::toastRemaining(5,3)==0);
 CHECK(hypermenu::toastRemaining(1,0)==0);
#include "lab.inc"
#include "interaction.inc"
#include "guides.inc"
#include "workbench.inc"
#include "stability.inc"
#include "touches.inc"
#include "preview.inc"
#include "quality.inc"
#include "icon_studio.inc"
#include "particle_test.inc"
 std::cout << "All core checks passed\n";
}
