// Simulate the Windows RPC SDK macro that previously broke this build.
#define hyper __int64
#include "runtime.hpp"
#include "ui_math.hpp"
#include "studio.hpp"
#include <vector>
#undef hyper
#include <limits>
#include <iostream>
#define CHECK(x) do { if (!(x)) { std::cerr << "Failed: " #x << '\n'; return 1; } } while(false)
int main(){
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
 std::vector<unsigned char> png(33);unsigned char header[]={137,80,78,71,13,10,26,10,0,0,0,13,73,72,68,82,0,0,0,32,0,0,0,32};
 std::copy(std::begin(header),std::end(header),png.begin());
 CHECK(hypermenu::validAvatarPng(png));png[16]=1;CHECK(!hypermenu::validAvatarPng(png));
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
 for(float full:{440.f,480.f,600.f,720.f}){float w=hypermenu::dashboardWidth(full);auto l=hypermenu::homeLayout(w,245.f);
 CHECK(w+42==full);
 CHECK(l.left+l.leftWidth<l.right);
 CHECK(l.right+l.rightWidth<=w);
 CHECK(l.cardWidth>2*l.cardHeight);
 CHECK(l.cardWidth<l.rightWidth-20);
 CHECK(l.railBottom+11+l.cardHeight<=l.railTop-19);
 auto g=hypermenu::carouselGeometry(l.right,l.rightWidth,l.railBottom);
 CHECK(g.peekWidth>=33);
 CHECK(g.leftX>=l.right && g.leftX+g.peekWidth+4<=g.centerX);
 CHECK(g.centerX+g.cardWidth+4<=g.rightX);
 CHECK(g.rightX+g.peekWidth<=l.right+l.rightWidth);
 CHECK(g.cardWidth>2.4f*g.cardHeight);
 CHECK(g.cardY+g.cardHeight<=l.railTop-29);
 CHECK(std::abs(hypermenu::fontScale(12,40)*40-hypermenu::fontScale(12,20)*20)<.001f);
 }
 CHECK(hypermenu::fullscreenWidth(1920,1080)==440.f);
 CHECK(hypermenu::fullscreenWidth(2560,1080)>580.f);
 CHECK(hypermenu::wrapRail(-1,4)==3);
 CHECK(hypermenu::wrapRail(4,4)==0);
 CHECK(hypermenu::railDirection(0,3,4)==-1);
 CHECK(hypermenu::railDirection(3,0,4)==1);
 CHECK(hypermenu::railDirection(2,2,4)==0);
 CHECK(hypermenu::railDrag(0,40)==0);
 CHECK(hypermenu::railDrag(1000,40)<=40);
 CHECK(hypermenu::railDrag(-1000,40)>=-40);
 CHECK(hypermenu::swipeDirection(-35,5,.5f)==1);
 CHECK(hypermenu::swipeDirection(15,1,.05f)==-1);
 CHECK(hypermenu::swipeDirection(8,1,.04f)==0);
 CHECK(hypermenu::swipeDirection(40,50,.1f)==0);
 CHECK(hypermenu::swipeDirection(15,1,.8f)==0);
 CHECK(hypermenu::railStep(180)==188);
 CHECK(hypermenu::trackDrag(40,188)==40);
 CHECK(hypermenu::trackDrag(-300,188)==-188);
 CHECK(hypermenu::settleDuration(0,188)==.14f);
 CHECK(hypermenu::settleDuration(188,188)>.30f);
 CHECK(hypermenu::settleDuration(1000,188)<=.38f);
 for(int from=0;from<4;++from)for(int to=0;to<4;++to){
   int d=hypermenu::signedRailDelta(from,to,4);
   CHECK(std::abs(d)<=2);
   for(int j=0;j<8;++j){
     int old=hypermenu::wrapRail(j+d,8);
     CHECK(hypermenu::wrapRail(from+old-3,4)==hypermenu::wrapRail(to+j-3,4));
   }
 }
 std::cout << "All core checks passed\n";
}
