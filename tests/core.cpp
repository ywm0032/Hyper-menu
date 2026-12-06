#include "runtime.hpp"
#include <limits>
#include <iostream>
#define CHECK(x) do { if (!(x)) { std::cerr << "Failed: " #x << '\n'; return 1; } } while(false)
int main(){
 hyper::Preferences p;
 CHECK(p.practiceOnly && p.fps==240 && p.speed==1);
 CHECK(p.setFPS(360)); CHECK(p.fps==360);
 CHECK(!p.setFPS(2000)); CHECK(p.fps==1000);
 CHECK(!p.setFPS(-1)); CHECK(p.fps==30);
 CHECK(p.setSpeed(0.5)); CHECK(p.speed==0.5);
 CHECK(!p.setSpeed(std::numeric_limits<double>::infinity())); CHECK(p.speed==0.5);
 CHECK(!p.setSpeed(-1)); CHECK(p.speed==0.1);
 CHECK(!p.setSpeed(100)); CHECK(p.speed==5);
 CHECK(hyper::validExtensionDraft("HUD","Custom label","hud-label"));
 CHECK(!hyper::validExtensionDraft(" ","Custom label","hud-label"));
 CHECK(!hyper::validExtensionDraft("HUD","Custom label","native-code"));
 CHECK(!hyper::validExtensionDraft("HUD","","theme"));
 hyper::Stats stats; stats.attempt();stats.reset();stats.complete();
 CHECK(stats.attempts==2 && stats.resets==1 && stats.completions==1);
 CHECK(hyper::formatLabel("Try {attempts} / {resets}",{2,1,0})=="Try 2 / 1");
 CHECK(hyper::formatLabel("{completions} {unknown}",{2,1,3})=="3 {unknown}");
 CHECK(hyper::formatLabel("a\nb",{})=="ab");
 CHECK(hyper::formatLabel(std::string(200,'x'),{}).size()==120);
 CHECK(hyper::effectivePracticeSpeed(p,false,true)==1);
 CHECK(hyper::effectivePracticeSpeed(p,true,false)==1);
 CHECK(hyper::effectivePracticeSpeed(p,true,true)==5);
 std::cout << "All core checks passed\n";
}
