{
    namespace hx=hypermenu::hx;
    for(auto const* schema:{&hx::lookSettings,&hx::practiceSettings})
        for(auto const& f:*schema)CHECK(f.restored(f.initial)==f.initial);
    hx::Bag a;
    for(int index=0;auto const& form:hx::split(hx::lookSettings[0].options)){
        a.put("form",form);CHECK(hx::selectionIndex(hx::lookSettings[0],a)==index++);
    }
    for(int type=1;type<=5;++type){
        for(int rate:{30,60,120,240}){
            hx::PracticeLane s;s.reset(type);
            auto o=s.obstacle();
            CHECK(!s.running&&s.hits==0&&s.accuracy()==100);
            for(int i=0;i<100;++i)s.place(o.x+o.w/2,o.y+4);
            CHECK(s.inside&&s.hits==1&&s.since==0);
            s.advance(.25,2.5);
            CHECK(s.inside&&s.hits==1&&s.since==.25&&s.time==0);
            s.place(30,38);CHECK(!s.inside);
            s.place(o.x+o.w/2,o.y+4);CHECK(s.hits==2);
            s.reset(type);s.running=true;
            for(int frame=0;frame<rate*3;++frame)s.advance(1./rate,1);
            CHECK(s.hits==1&&s.accuracy()>60&&s.accuracy()<100);
            s.running=false;auto now=s.time;s.advance(.08,2);CHECK(now==s.time);
        }
    }
    hx::PracticeLane jump;jump.reset(1);jump.running=true;
    for(int i=0;i<440;++i)jump.tick();
    jump.jump();for(int i=0;i<260;++i)jump.tick();
    CHECK(!jump.hits&&jump.accuracy()==100);
    hx::Attempt attempt;
    CHECK(std::string(attempt.state())=="Idle");
    attempt.press(true,0,false);attempt.press(true,4,false);
    CHECK(attempt.cps()==2&&attempt.peak==2&&attempt.heldBy(false)&&attempt.heldBy(true));
    CHECK(attempt.heldInputs()==2&&std::string(attempt.state())=="Pressed");
    attempt.sample(.15,2,0,0,false);CHECK(std::string(attempt.state())=="Holding");
    attempt.press(false,0,false);attempt.press(false,4,false);
    CHECK(std::string(attempt.state())=="Released");
    attempt.sample(1,2,0,0,false);CHECK(!attempt.cps()&&attempt.peak==2&&attempt.inputs.empty());
    hx::Bag vars;vars.set("input.held",1);vars.set("cps",9);
    auto custom=hx::Expression(vars,"if(cps > 0, 45 / cps, 0)");
    CHECK(custom.evaluate()=="5");vars.set("cps",0);CHECK(custom.evaluate()=="0"&&custom.error.empty());
    auto code="<color={if(cps >= 8,'#FF2255','#4477FF')}>{if(input.held,'A:B','Idle')}</color>";
    auto painted=hx::format(code,vars);
    CHECK(painted.error.empty()&&painted.plain=="A:B"&&painted.spans.front().style.color("color")==0x4477ff);
    vars.set("cps",9);CHECK(hx::format(code,vars).spans.front().style.color("color")==0xff2255);
    CHECK(!hx::format("<color={cps}>X</color>",vars).error.empty());
    auto names=hx::variables;names.push_back("myCounter");
    std::string line="中 {cps.pe";
    auto c=hx::completeFormat(line,9,true,names);
    CHECK(c.list.size()==1&&c.list[0]=="cps.peak"&&c.insert(line,c.list[0])==12);
    CHECK(line=="中 {cps.peak}");
    line="myCou + 3";c=hx::completeFormat(line,5,false,names);
    CHECK(c.list.size()==1&&c.insert(line,c.list[0])==9&&line=="myCounter + 3");
    CHECK(hx::formatInk("中 {cps.peak}",true).size()==12);
    line="<if cps > cps.pe>High<else>Low</if>";
    c=hx::completeFormat(line,16,true,names);
    CHECK(c.list.size()==1&&c.insert(line,c.list[0])==18);
    CHECK(line=="<if cps > cps.peak>High<else>Low</if>");
    vars.set("cps.peak",10);CHECK(hx::format(line,vars).plain=="Low");
    auto ink=hx::formatInk(line,true);
    CHECK(ink[8]==hypermenu::studio::Ink::Option&&ink[10]==hypermenu::studio::Ink::Variable);
    auto quoted=hx::format("{if(input.held,'}','<')}",vars);
    CHECK(quoted.error.empty()&&quoted.plain=="}");
    CHECK(hx::format("<if '>' == '>'>Yes</if>",vars).plain=="Yes");
    std::cout<<"Preview forms, five sandbox shapes, input state, conditional colours and completions passed\n";
}
