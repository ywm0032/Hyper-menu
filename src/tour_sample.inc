// Each card owns its example. Nothing here mounts a PlayLayer, equips an item
// or sends input to the game. Only the visible touch pad runs a frame update.
class TourSample final : public CCNodeRGBA {
    using Topic=hx::TourTopic;
    static constexpr float w=132,h=104;
    static constexpr char labelExample[]="Peak {cps.peak:0}   Avg {cps.average:0.0}";
    Topic topic=Topic::Launcher;
    CCTouch* finger=nullptr;
    CCPoint down{};
    bool tapped=false,aligned=false;
    int form=0,attempt=1;
    CCNodeRGBA* marker=nullptr;
    CCLabelBMFont* readout=nullptr;
    SimplePlayer* icon=nullptr;
    TouchCanvas* pad=nullptr;
    CCNode* padHint=nullptr;
    CCDrawNode* diagram=nullptr;
    hx::PracticeLane lane;
    wb::Plan arrangement;

    void caption(std::string const& value,ccColor3B color){
        if(!readout||value==readout->getString())return;
        readout->setString(value.c_str());
        auto size=readout->getContentSize();
        readout->setScale(std::min(hypermenu::fontScale(9,size.height),(w-12)/std::max(1.f,size.width)));
        readout->setAnchorPoint(glyphCentre(readout,nullptr));
        readout->setColor(color);
    }
    void makeMarker(bool launcher){
        marker=CCNodeRGBA::create();marker->setCascadeOpacityEnabled(true);addChild(marker,3);
        if(launcher){
            asset(marker,"hm-dot.png"_spr,0,0,27,27,{25,17,36});
            brand(marker,0,0,.69f);
            marker->setPosition({94,62});
        }else{
            roundedAsset(marker,"hm-accent.png"_spr,0,0,12,12,1.2f,{130,221,255});
            marker->setPosition({26,40});
        }
    }
    void moveProbe(CCPoint p){
        // The lane uses the same coordinates as the drawing, offset down
        // from the little stage. Dragging stops short of its caption.
        lane.place(std::clamp(p.x,7.f,w-7),std::clamp(p.y-22,18.f,69.f));
        marker->setPosition({lane.px,lane.py+22});
        caption(lane.inside?"Contact":"Clear",lane.inside?ccColor3B{255,160,141}:purple);
    }
    void showForm(){
        static constexpr char const* names[]={"Cube","Ship","Ball","UFO","Wave","Robot","Spider","Swing","Jetpack"};
        if(icon){
            icon->updatePlayerFrame(1,outfitTypes[form]);
            icon->setColor(purple);icon->setSecondColor({126,225,255});icon->updateColors();
        }
        caption(names[form],purple);
    }
    void showInput(bool held){
        hx::Bag vars;vars.set("input.held",held);
        auto value=hx::format("<color={if(input.held,'#85E1FF','#C79AFF')}>{if(input.held,'Held','Idle')}</color>",vars);
        if(!value.spans.empty())caption(value.plain,colour(value.spans.front().style.color("color")));
    }
    void showAttempt(){
        hx::Bag vars;vars.set("attempt",attempt);
        caption(hx::format("Attempt {attempt}",vars).plain,purple);
    }
    void showArrangement(){
        if(!diagram)return;
        diagram->clear();
        auto const& points=aligned?arrangement.after:arrangement.before;
        for(auto p:points)rect(diagram,p.x-4,p.y-4,8,8,1,ink(0xc79aff));
        caption(aligned?"Centre Y":"Original",purple);
    }
    void build(){
        roundedAsset(this,"hm-button.png"_spr,w/2,h/2,w,h,9,white,0);
        readout=CCLabelBMFont::create(" ","hm-ui-bold.fnt"_spr);
        if(readout){readout->setPosition({w/2,15});addChild(readout,4);}
        switch(topic){
            case Topic::Launcher:
                makeMarker(true);caption("Drag H",purple);break;
            case Topic::Practice:{
                diagram=CCDrawNode::create();
                lane.reset(1);lane.travel=175;auto o=lane.obstacle();
                if(diagram){
                    addChild(diagram,1);
                    rect(diagram,5,32,w-10,2,0,ink(0x92809e));
                    CCPoint spike[]={{o.x,22+o.y},{o.x+o.w,22+o.y},{o.x+o.w/2,22+o.y+o.h}};
                    diagram->drawPolygon(spike,3,ink(0x804bb8),.6f,ink(0xe5c7ff));
                }
                makeMarker(false);moveProbe({26,40});break;
            }
            case Topic::Cosmetics:
                icon=SimplePlayer::create(1);
                if(icon){icon->setPosition({w/2,62});addChild(icon,2);}
                showForm();break;
            case Topic::Touches:
                padHint=asset(this,"hm-ring.png"_spr,w/2,62,21,21,purple,120);
                caption("Touch here",purple);break;
            case Topic::Formatting:
                asset(this,"hm-type.png"_spr,w/2,62,26,26,purple);
                showInput(false);break;
            case Topic::Studio:
                text(this,"text Attempt {attempt}",w/2,62,8.2f,white,false,w-10);
                showAttempt();break;
            case Topic::Editor:
                diagram=CCDrawNode::create();
                if(diagram)addChild(diagram,2);
                arrangement=wb::arrange({{28,45},{51,72},{77,52},{103,67}},wb::MidY,{});
                showArrangement();break;
            case Topic::Guide:
                asset(this,"hm-copy.png"_spr,w/2,62,25,25,purple);
                caption("Copy CPS label",purple);break;
            case Topic::Count:break;
        }
    }
    void move(CCPoint p){
        if(topic==Topic::Launcher)marker->setPosition({std::clamp(p.x,15.f,w-15),std::clamp(p.y,36.f,h-15)});
        if(topic==Topic::Practice)moveProbe(p);
    }
public:
    static TourSample* make(CCNode* parent,Topic topic){
        auto sample=new TourSample;
        if(!sample->init()){delete sample;return nullptr;}
        sample->autorelease();sample->topic=topic;
        sample->setCascadeOpacityEnabled(true);
        sample->setPosition({50,-52});parent->addChild(sample,2);sample->build();
        return sample;
    }
    void deactivate(){
        finger=nullptr;tapped=false;
        if(topic==Topic::Formatting)showInput(false);
        if(pad){pad->getParent()->removeFromParent();pad=nullptr;}
        if(padHint)padHint->setVisible(true);
    }
    bool pointer(CCTouch* touch,int phase){
        auto p=convertToNodeSpace(touch->getLocation());
        bool inside=CCRect(0,0,w,h).containsPoint(p);
        if(topic==Topic::Touches){
            if(phase==0&&inside&&!pad){
                auto clip=RailViewport::create(CCRect(0,0,w,h));
                if(clip){
                    // Keep the clip with the card. Its renderer is discarded
                    // when the card leaves the screen.
                    addChild(clip,5);
                    hx::Bag options;options.put("shape","Ring");options.put("font","Roboto Mono");
                    options.set("trail",1);options.set("timer",1);options.put("side","Above");
                    pad=TouchCanvas::make(clip,{w,h},true,&options);
                    if(!pad)clip->removeFromParent();
                }
            }
            if(pad&&pad->pointer(touch,phase)){
                if(padHint)padHint->setVisible(false);
                return true;
            }
            return false;
        }
        if(phase==0){
            if(!inside||finger)return false;
            finger=touch;down=p;tapped=true;move(p);
            if(topic==Topic::Formatting)showInput(true);
            return true;
        }
        if(finger!=touch)return false;
        if(!inside||std::hypot(p.x-down.x,p.y-down.y)>8)tapped=false;
        if(phase==1){move(p);return true;}
        finger=nullptr;
        if(topic==Topic::Formatting)showInput(false);
        if(phase==2&&tapped){
            if(topic==Topic::Cosmetics){form=(form+1)%9;showForm();}
            if(topic==Topic::Studio){attempt=attempt%9999+1;showAttempt();}
            if(topic==Topic::Editor){aligned=!aligned;showArrangement();}
            if(topic==Topic::Guide)caption(geode::utils::clipboard::write(labelExample)?"Copied":"Copy unavailable",purple);
        }
        tapped=false;return true;
    }
};
