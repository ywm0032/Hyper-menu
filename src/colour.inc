    struct Picker {
        hx::ColourWheel hsv;
        CCPoint origin{};
        float radius=58,left=0,span=0;
        int drag=0;
        bool updating=false;
        CCSprite *wheel=nullptr,*cursor=nullptr,*ramp=nullptr,*knob=nullptr,*ring=nullptr,*sample=nullptr;
        CCNode* invalid=nullptr;
        std::array<CCPoint,8> presets{};
    } picker;
    bool choosingColour()const{return fieldIndex>=0&&editing.options=="color";}
    void paintChoice(bool write){
        auto& c=picker;
        if(!c.wheel||!c.cursor||!c.ramp||!c.knob||!c.sample||!c.ring)return;
        int rgb=c.hsv.rgb();
        if(c.invalid)c.invalid->setVisible(false);
        c.sample->setColor(colour(rgb));
        auto v=GLubyte(std::round(255*c.hsv.value));
        c.wheel->setColor({v,v,v});
        c.cursor->setPosition({c.origin.x+c.hsv.x()*c.radius,c.origin.y+c.hsv.y()*c.radius});
        c.ramp->setColor(colour(c.hsv.rgbAt(1)));
        c.knob->setPositionX(c.left+float(c.hsv.value)*c.span);
        c.ring->setVisible(false);
        for(int i=0;i<8;++i)if(rgb==hx::swatches[i]){
            c.ring->setPosition(c.presets[i]);c.ring->setVisible(true);break;
        }
        if(write){
            auto value=hx::hex(rgb);
            if(fieldDraft!=value){
                fieldDraft=value;c.updating=true;
                if(nameInput)nameInput->setString(value);
                c.updating=false;
            }
        }
    }
    void colourMove(CCPoint pos){
        auto& c=picker;
        if(c.drag==1)c.hsv.pick((pos.x-c.origin.x)/c.radius,(pos.y-c.origin.y)/c.radius);
        else if(c.drag==2)c.hsv.brightness((pos.x-c.left)/c.span);
        else return;
        paintChoice(true);
    }
    bool colourStart(CCPoint pos){
        if(!choosingColour())return false;
        auto& c=picker;
        if(std::hypot(pos.x-c.origin.x,pos.y-c.origin.y)<=c.radius+4)c.drag=1;
        else if(pos.x>=c.left-6&&pos.x<=c.left+c.span+6&&std::abs(pos.y-108)<10)c.drag=2;
        if(!c.drag)return false;
        if(nameInput)nameInput->unfocus();
        colourMove(pos);return true;
    }
    void colourDialog(){
        actions.clear();pressTargets.clear();editorInputs.clear();
        auto& c=picker;
        constexpr float w=338,h=193;
        const float x=(fullWidth-w)*.5f,rx=x+154;
        asset(canvas,"hm-dim.png"_spr,fullWidth/2,height/2,fullWidth,height,white,184,0);
        roundedAsset(canvas,"hm-accent.png"_spr,fullWidth/2,119,w,h,12,{17,14,23});
        glyph("hm-palette.png"_spr,x+18,197,13,purple);
        heading(editing.name,x+32,197,11,white,w-65);
        plainIcon("hm-close.png"_spr,x+w-16,197,12,1181,22);
        auto initial=hx::rgb(fieldDraft,0xffffff);
        c.hsv.load(initial);c.origin=CCPoint(x+75,117);
        c.left=rx+4;c.span=166;
        c.wheel=asset(canvas,"hm-wheel.png"_spr,c.origin.x,c.origin.y,116,116,white,255,2);
        c.cursor=asset(canvas,"hm-ring.png"_spr,0,0,12,12,white,255,4);
        label("HEX or RGB",rx,171,7.7f,muted);
        plate(rx,136,171,25);
        nameInput=inputAt(rx+2,137,139,23,"#A855F7",fieldDraft);
        c.sample=asset(canvas,"hm-dot.png"_spr,rx+157,148.5f,16,16,colour(initial),255,3);
        c.invalid=text(canvas,"Invalid colour",rx+88,171,7.4f,{255,114,144},true,78);
        label("Brightness",rx,124,7.6f,muted);
        c.ramp=asset(canvas,"hm-value.png"_spr,c.left+c.span/2,108,c.span,7,white,255,2);
        c.knob=asset(canvas,"hm-ring.png"_spr,0,108,13,13,white,255,4);
        for(int i=0;i<8;++i){
            float px=rx+9+22*i;
            c.presets[i]=CCPoint(px,81);dot(px,81,15,colour(hx::swatches[i]));
            actions.push_back({CCRect(px-10.5f,70,21,22),1290+i});
        }
        c.ring=asset(canvas,"hm-ring.png"_spr,0,81,21,21,white,255,4);
        command("hm-reset.png"_spr,"Original",x+14,32,122,21,1298);
        command("hm-close.png"_spr,"Cancel",rx,32,81,21,1181);
        command("hm-check.png"_spr,"Apply",rx+87,32,84,21,1180,true);
        if(nameInput){
            nameInput->setMaxCharCount(24);
            nameInput->setCallback([this](std::string const& s){
                if(!choosingColour()||picker.updating)return;
                fieldDraft=s;int col=hx::rgb(hx::clean(s));
                if(col<0){
                    if(picker.invalid)picker.invalid->setVisible(true);
                    if(picker.ring)picker.ring->setVisible(false);
                    return;
                }
                picker.hsv.load(col);paintChoice(false);
            });
        }
        paintChoice(false);
    }
