// Simulate the Windows RPC SDK macro that previously broke this build.
#define hyper __int64
#include "runtime.hpp"
#include "ui_math.hpp"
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
 std::cout << "All core checks passed\n";
}
