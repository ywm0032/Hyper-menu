namespace inputfx=hx::input;
struct TouchStorage {
    // Two alternating files keep the last valid import intact on write failure.
    // Each preset owns a separate copy so replacing a style never breaks it.
    static int selected(){return std::clamp(mod()->getSavedValue<int>("touch-bank",1),1,inputfx::presetCount);}
    static std::string key(int bank){return inputfx::imagePrefix(bank)+"image";}
    static auto path(int bank,int slot){
        return mod()->getSaveDir()/(inputfx::imagePrefix(bank)+std::to_string(slot)+".img");
    }
    static int slot(int bank=0){return std::clamp(mod()->getSavedValue<int>(key(bank),0),0,2);}
    static std::vector<uint8_t> read(asp::fs::Path const& source){
        auto size=asp::fs::fileSize(source);
        if(!size.isOk()||std::move(size).unwrap()>hypermenu::maxAvatarBytes)return {};
        auto content=geode::utils::file::readBinary(source);
        if(!content.isOk())return {};
        return std::move(content).unwrap();
    }
    static void setSlot(int bank,int slot){
        mod()->setSavedValue(key(bank),slot);
        if(!bank)++touchRevision;
    }
    static bool put(std::vector<uint8_t> const& data,int bank=0){
        if(!hypermenu::decodeTouchImage(data))return false;
        int next=slot(bank)==1?2:1;
        if(!geode::utils::file::writeBinary(path(bank,next),data).isOk())return false;
        setSlot(bank,next);return true;
    }
    static bool copy(bool toPreset,int bank){
        int source=toPreset?0:bank,dest=toPreset?bank:0;
        int saved=slot(source);
        if(!saved){setSlot(dest,0);return true;}
        return put(read(path(source,saved)),dest);
    }
    static CCTexture2D* texture(){
        int saved=slot();if(!saved)return nullptr;
        auto img=hypermenu::decodeTouchImage(read(path(0,saved)));if(!img)return nullptr;
        auto tex=new CCTexture2D;
        if(!tex->initWithData(img.pixels.data(),kCCTexture2DPixelFormat_RGBA8888,img.width,img.height,
                              CCSize(float(img.width),float(img.height)))){tex->release();return nullptr;}
        tex->autorelease();return tex;
    }
};
// Render a real circle on both targets. The stock drawDot shader is square on
// some drivers. Convex outlines and explicit line segments avoid that shader.
namespace touchart {
using inputfx::pi;
inline CCPoint polar(CCPoint p,float r,float a){return {p.x+r*std::cos(a),p.y+r*std::sin(a)};}
inline void lineTo(CCDrawNode* d,CCPoint a,CCPoint b,float w,ccColor4F c){
    if(w>0&&c.a>.001f&&std::abs(a.x-b.x)+std::abs(a.y-b.y)>.001f)d->drawSegment(a,b,w*.5f,c);
}
inline void arc(CCDrawNode* d,CCPoint p,float r,float w,float fraction,ccColor4F c){
    if(r<=0||fraction<=0||c.a<=.001f)return;
    int steps=std::max(1,int(std::ceil(32*fraction)));
    auto from=polar(p,r,pi*.5f);
    for(int i=1;i<=steps;++i){
        auto to=polar(p,r,pi*(.5f-2.f*fraction*i/steps));
        lineTo(d,from,to,w,c);from=to;
    }
}
inline void shape(CCDrawNode* d,inputfx::Shape form,CCPoint p,float r,float w,ccColor4F fill,ccColor4F border,
                  inputfx::TouchOutline const* custom=nullptr){
    using Shape=inputfx::Shape;
    if(r<.1f||fill.a<=.001f)return;
    w=std::min(w,r*.8f);
    if(form==Shape::Custom&&custom){
        std::array<CCPoint,inputfx::TouchOutline::count> points;
        for(size_t i=0;i<points.size();++i){
            auto v=custom->point(int(i));
            points[i]=CCPoint(p.x+r*v.x,p.y+r*v.y);
        }
        // Each ray has one positive radius, so the centre belongs to every fan.
        for(size_t i=0;i<points.size();++i){
            CCPoint tri[]={p,points[(i+1)%points.size()],points[i]};
            d->drawPolygon(tri,3,fill,0,rgba(0,0,0,0));
        }
        if(w>0&&border.a>0)for(size_t i=0;i<points.size();++i)
            lineTo(d,points[i],points[(i+1)%points.size()],w,border);
        return;
    }
    if(form==Shape::Crosshair||form==Shape::Ring){
        if(w>0)arc(d,p,r,w+1.5f,1,border);
        arc(d,p,r,std::max(1.f,w),1,fill);
        if(form==Shape::Crosshair){
            for(int i=0;i<4;++i)lineTo(d,polar(p,r*.38f,i*pi/2),polar(p,r*1.35f,i*pi/2),std::max(1.f,w),fill);
        }
        return;
    }
    if(form==Shape::Rounded||form==Shape::Square){
        float corner=form==Shape::Rounded?r*.4f:0;
        if(w>0)rect(d,p.x-r,p.y-r,r*2,r*2,corner,border);
        r-=w;
        rect(d,p.x-r,p.y-r,r*2,r*2,corner*.85f,fill);return;
    }
    int n=form==Shape::Triangle?3:form==Shape::Diamond?4:form==Shape::Hexagon?6:form==Shape::Star?10:28;
    std::array<CCPoint,28> v;
    for(int i=0;i<n;++i)v[i]=polar(p,r*(n==10&&i%2?.49f:1.f),pi*(.5f+2.f*i/n));
    if(n==10){
        // A concave star cannot be filled with CCDrawNode's triangle fan.
        for(int i=0;i<n;++i){
            CCPoint tri[]={p,v[i],v[(i+1)%n]};
            d->drawPolygon(tri,3,fill,0,rgba(0,0,0,0));
            lineTo(d,tri[1],tri[2],w,border);
        }
    }else d->drawPolygon(v.data(),n,fill,w*.5f,border);
}
inline void trail(CCDrawNode* d,inputfx::Track const& t,inputfx::Style const& style,double now,bool reduced,int tintColour){
    float dotAt=0;
    inputfx::trailSegments(t,style,now,[&](auto a,auto b,float width,float alpha,float at){
        int c=style.rainbow?inputfx::rainbow(float(std::fmod(reduced?0.:now*.32,1.))+at*.006f):tintColour;
        CCPoint start{a.x,a.y},end{b.x,b.y};
        if(style.dots){
            float len=inputfx::distance(a,b);
            while(dotAt<=at+len){
                auto pos=inputfx::mix(a,b,std::clamp((dotAt-at)/len,0.f,1.f));
                if(style.trailGlow>0)shape(d,inputfx::Shape::Circle,{pos.x,pos.y},width,0,ink(c,alpha*.16*style.trailGlow),{});
                shape(d,inputfx::Shape::Circle,{pos.x,pos.y},width*.5f,0,ink(c,alpha),{});
                dotAt+=std::max(3.f,style.trailWidth*1.7f);
            }
        }else{
            if(style.trailGlow>0)lineTo(d,start,end,width*2.25f,ink(c,alpha*.3*style.trailGlow));
            lineTo(d,start,end,width,ink(c,alpha));
        }
    });
}
} // namespace touchart

class TouchCanvas final:public CCNodeRGBA {
    struct View {
        CCSprite* image=nullptr;
        CCProgressTimer* ring=nullptr;
        CCSprite *start=nullptr,*tip=nullptr;
        std::array<CCLabelBMFont*,10> labels{};
        void hide(){
            if(image)image->setVisible(false);
            if(ring)ring->setVisible(false);
            if(start)start->setVisible(false);
            if(tip)tip->setVisible(false);
            for(auto label:labels)if(label)label->setVisible(false);
        }
    };
    std::array<View,inputfx::slots> views{};
    inputfx::Tracks touches;
    inputfx::Style style{lab.opt(hx::TouchDots)};
    unsigned revision=0;
    CCDrawNode *canvas=nullptr,*inkLayer=nullptr;
    Ref<CCTexture2D> texture,annulus;
    CCSize bounds{};
    bool drawn=false,preview=false,reduced=false,fixedStyle=false;
    char const* face=nullptr;
    struct Stroke {CCPoint from,to;double time;};
    std::array<Stroke,192> strokes{};
    int first=0,count=0;
    double paintFade=1;
    int paintColour=0;
    float paintWidth=3;
    bool show()const{return preview||lab.cfg.enabled[hx::TouchDots];}
    bool painting()const{return !preview&&!lab.menuOpen&&lab.owner&&!lab.owner->m_isPaused&&lab.on(hx::PaintInput);}
    void sync(){
        if(fixedStyle||revision==touchRevision)return;
        clear();
        for(auto& v:views){
            if(v.image)v.image->removeFromParent();
            if(v.ring)v.ring->removeFromParent();
            if(v.start)v.start->removeFromParent();
            if(v.tip)v.tip->removeFromParent();
            for(auto label:v.labels)if(label)label->removeFromParent();
            v={};
        }
        revision=touchRevision;
        auto const& a=lab.opt(hx::TouchDots);
        style=inputfx::Style(a);face=style.simple?"studio-mono.fnt"_spr:labelFont(a);
        reduced=quietMotion();
        auto const& paint=lab.opt(hx::PaintInput);
        paintFade=paint.n("fade",1,.2,5);paintWidth=float(paint.n("size",3));paintColour=paint.color("color");
        texture=show()&&style.shape==inputfx::Shape::Image?TouchStorage::texture():nullptr;
        prepareRing();
    }
    void prepareRing(){
        annulus=nullptr;
        if(show()&&style.simple){
            auto pixels=inputfx::ringPixels(style.ringWidth);
            constexpr int side=inputfx::ringSide;
            auto mask=new CCTexture2D;
            if(mask->initWithData(pixels.data(),kCCTexture2DPixelFormat_RGBA8888,side,side,CCSize(side,side))){
                mask->setAntiAliasTexParameters();annulus=mask;
            }
            mask->release();
        }
    }
    void holdRing(View& v,CCPoint p,float turn){
        if(turn<=0)return;
        const auto width=style.ringWidth,r=inputfx::ringRadius;
        if(!v.ring&&annulus){
            if(auto sprite=CCSprite::createWithTexture(annulus)){
                sprite->setBlendFunc({GL_SRC_ALPHA,GL_ONE_MINUS_SRC_ALPHA});
                sprite->setOpacityModifyRGB(false);
                sprite->setColor(colour(style.fill));
                v.ring=CCProgressTimer::create(sprite);
                if(v.ring){
                    v.ring->setType(kCCProgressTimerTypeRadial);
                    v.ring->setReverseDirection(false);
                    v.ring->setAnchorPoint({.5f,.5f});
                    v.ring->setScale(inputfx::ringSpan/std::max(1.f,sprite->getContentSize().width));
                    addChild(v.ring,3);
                }
            }
        }
        if(v.ring){
            v.ring->setPosition(p);v.ring->setPercentage(turn*100);v.ring->setVisible(true);
        }else touchart::arc(inkLayer,p,r,width,turn,ink(style.fill));
        if(turn>=1)return;
        auto cap=[&](CCSprite*& dot,CCPoint point){
            if(!dot)dot=asset(this,"hm-dot.png"_spr,point.x,point.y,width,width,colour(style.fill),255,3);
            if(dot){dot->setPosition(point);dot->setVisible(true);}
        };
        cap(v.start,{p.x,p.y+r});
        cap(v.tip,touchart::polar(p,r,inputfx::pi*(.5f-2*turn)));
    }
    void caption(View& v,int row,char const* value,float x,float y,float size,int color,float alpha){
        auto& label=v.labels[row];
        if(!label){
            label=menuFont(value,row==0?face:"hm-ui-bold.fnt"_spr);
            if(!label)return;
            addChild(label,4);label->setAnchorPoint({.5f,.5f});
        }else if(std::strcmp(label->getString(),value))label->setString(value);
        auto dim=label->getContentSize();
        float k=std::min(hypermenu::fontScale(size,dim.height),bounds.width/std::max(1.f,dim.width));
        float w=std::min(bounds.width,dim.width*k)/2,h=std::min(bounds.height,dim.height*k)/2;
        label->setScale(k);label->setColor(colour(color));label->setOpacity(GLubyte(255*alpha));
        label->setPosition({std::clamp(x,w,bounds.width-w),std::clamp(y,h,bounds.height-h)});
        label->setVisible(true);
    }
    void annotate(View& v,inputfx::Track const& t,double now,inputfx::Pose pose,float radius){
        float x=t.head.x,y=t.head.y;
        int ms=t.millis(now);char buf[96];
        if(style.simple){
            if(!t.down)return;
            // The ring always tracks elapsed wall time, independent of the
            // optional clock, motion preferences and gameplay time scale.
            holdRing(v,{x,y},t.ring(now));
            if(style.timer){
                std::snprintf(buf,sizeof(buf),"%d.%02d s",ms/1000,(ms/10)%100);
                float gap=radius+14;
                float yy=y+gap+6<=bounds.height?y+gap:y-gap;
                caption(v,0,buf,x,yy,style.fontSize,style.timerColour,1);
            }
            return;
        }
        if(style.timer){
            auto size=style.fontSize;
            float gap=radius+size*.85f+3;
            auto side=style.side;
            float xx=x+(side==2?-1:side==3?1:0)*(gap+size*2.3f);
            float yy=y+(side==0?1:side==1?-1:0)*gap;
            if(style.timerStyle<=1){
                inputfx::timeText(buf,sizeof(buf),ms,style.timerStyle==1);
                caption(v,0,buf,xx,yy,size,style.timerColour,pose.alpha);
            }else{
                float fraction=float(std::min(1.,t.duration(now)/style.interval));
                auto c=ink(style.timerColour,pose.alpha);
                if(style.timerStyle==2){
                    float r=side==4?radius+3:size*.64f;
                    touchart::arc(inkLayer,{xx,yy},r,1.5f,1,ink(0,.48*pose.alpha));
                    touchart::arc(inkLayer,{xx,yy},r,1.5f,fraction,c);
                }else{
                    float w=size*4,h=std::max(1.8f,size*.28f);
                    rect(inkLayer,xx-w/2,yy-h/2,w,h,h/2,ink(0,.5*pose.alpha));
                    if(fraction*w>.05f)rect(inkLayer,xx-w/2,yy-h/2,w*fraction,h,h/2,c);
                }
            }
        }
        if(t.key){
            if(t.id==32)std::snprintf(buf,sizeof(buf),"Space");
            else if(t.id>=33&&t.id<=90)std::snprintf(buf,sizeof(buf),"%c",t.id);
            else std::snprintf(buf,sizeof(buf),"K%d",t.id);
            caption(v,1,buf,x,y,8,0xffffff,pose.alpha);
        }
        if(!style.info)return;
        const char* phase=!t.down?"Released":pose.phase==inputfx::Phase::Press?"Pressed":"Holding";
        int row=2;
        auto info=[&](unsigned bit,const char* format,auto... values){
            if(!(style.info&(1u<<bit)))return;
            std::snprintf(buf,sizeof(buf),format,values...);
            int col=(row-2)%2,idx=(row-2)/2;
            float width=std::min(111.f,bounds.width-2);
            float left=std::clamp(x-width/2,0.f,std::max(0.f,bounds.width-width));
            float origin=y-radius-9-(style.timer&&style.side==1?style.fontSize*2:0);
            if(origin<32)origin=std::min(bounds.height-6,y+radius+38+(style.timer&&style.side==0?style.fontSize*2:0));
            if(col==0)rect(inkLayer,left,origin-idx*9-4.5f,width,9,1.5f,ink(0x0a0612,.78*pose.alpha));
            caption(v,row,buf,left+width*(col?.75f:.25f),origin-idx*9,6.8f,0xffffff,pose.alpha);
            ++row;
        };
        info(0,"%.0f, %.0f",x,y);info(1,t.key?"Key %d":"ID %d",t.id);
        info(2,"%d ms",ms);info(3,"%u total",touches.presses);
        info(4,t.gap<0?"First tap":"%.0f ms gap",t.gap*1000);
        info(5,"%.0f pt/s",now-t.head.t>.12?0.:double(t.speed));
        info(6,"%s",phase);info(7,"%d active",touches.held);
    }
    void paint(int index,double now){
        auto& t=touches.list[index];auto& view=views[index];view.hide();
        if(!t.used||!show()||(!t.key&&!style.pointers))return;
        auto pose=inputfx::pose(t,style,now,reduced);
        int c=style.separate?inputfx::rainbow(float(t.ordinal%24)*.618034f):pose.colour;
        touchart::trail(canvas,t,style,now,reduced,style.separate?c:style.trailColour);
        if(pose.alpha<=0)return;
        t.shown=true;
        float alpha=style.alpha*pose.alpha;
        auto pos=CCPoint{t.head.x,t.head.y};
        bool image=style.shape==inputfx::Shape::Image&&texture;
        float r=style.size*pose.scale*(image?style.imageScale:1);
        auto form=style.shape;
        if(pose.wave>0)touchart::arc(canvas,pos,r*(1+pose.wave*1.5f*style.amount),1.3f,1,ink(c,alpha*(1-pose.wave)));
        if(style.shadow&&!image)touchart::shape(canvas,form,{pos.x+1,pos.y-1.6f},r,0,ink(0,alpha*.5),{},&style.custom);
        if(style.glow>0)for(int i=3;i>=1;--i)
            touchart::shape(canvas,form,pos,r*(1+i*.18f),0,ink(c,style.glow*alpha*(4-i)*.09f),{},&style.custom);
        if(style.simple){
            if(!view.image)view.image=asset(this,"hm-dot.png"_spr,pos.x,pos.y,2*r,2*r,colour(c),GLubyte(255*alpha),2);
            if(view.image){view.image->setPosition(pos);view.image->setVisible(true);}
            else touchart::shape(canvas,form,pos,r,0,ink(c,alpha),{});
        }else if(image){
            if(!view.image){
                view.image=CCSprite::createWithTexture(texture);
                if(view.image){
                    view.image->setBlendFunc({GL_SRC_ALPHA,GL_ONE_MINUS_SRC_ALPHA});
                    view.image->setOpacityModifyRGB(false);addChild(view.image,2);
                }
            }
            if(auto sprite=view.image){
                auto dim=sprite->getContentSize();
                sprite->setPosition(pos);sprite->setScale(2*r/std::max({dim.width,dim.height,1.f}));
                sprite->setRotation(style.imageAngle);sprite->setOpacity(GLubyte(255*alpha));
                sprite->setColor(colour(style.tint?(style.separate?c:style.imageColour):0xffffff));
                sprite->setVisible(true);
            }
        }else{
            touchart::shape(canvas,form,pos,r,style.stroke,ink(c,alpha),ink(style.outline,alpha),&style.custom);
            if(style.stateColours&&!style.separate&&form!=inputfx::Shape::Ring&&form!=inputfx::Shape::Crosshair)
                touchart::shape(canvas,form,pos,r*.48f,0,ink(style.fill,alpha),{},&style.custom);
        }
        annotate(view,t,now,pose,r);
    }
public:
    static TouchCanvas* make(CCNode* parent,CCSize size,bool preview,hx::Bag const* example=nullptr){
        auto self=new TouchCanvas;
        if(!self->init()){delete self;return nullptr;}
        self->autorelease();self->setCascadeOpacityEnabled(true);
        self->preview=preview;self->bounds=size;
        if(example){
            self->fixedStyle=true;self->style=inputfx::Style(*example);
            self->face=self->style.simple?"studio-mono.fnt"_spr:labelFont(*example);self->reduced=quietMotion();
            self->prepareRing();
        }
        self->canvas=CCDrawNode::create();self->inkLayer=CCDrawNode::create();
        if(!self->canvas||!self->inkLayer)return nullptr;
        self->addChild(self->canvas,1);self->addChild(self->inkLayer,3);
        parent->addChild(self,preview?5:10100);self->sync();
        if(preview)self->scheduleUpdate();
        return self;
    }
    bool inside(CCPoint p)const{return p.x>=0&&p.y>=0&&p.x<=bounds.width&&p.y<=bounds.height;}
    bool hasImage()const{return bool(texture);}
    void clear(){
        touches.clear();first=count=0;
        canvas->clear();inkLayer->clear();drawn=false;
        for(auto& v:views)v.hide();
    }
    bool accepts(){
        if(preview)return true;
        auto director=CCDirector::sharedDirector();
        return getParent()&&director&&getParent()==director->getRunningScene()&&!director->isPaused()&&
            !lab.capturing&&!cleanCapture()&&(show()||painting());
    }
    void visit()override{
        // Gameplay can pause or step its scheduler. Sample once at render time
        // after the queued touch events, independent of all physics substeps.
        if(!preview)update(0);
        CCNodeRGBA::visit();
    }
    void onExit()override{
        clear();CCNodeRGBA::onExit();
    }
    void keyEvent(int code,bool down){
        if(!accepts())return;
        sync();
        if(!show()||!style.keys||code<0)return;
        auto now=nowSeconds();
        if(!down){touches.release(code,true,now);return;}
        if(touches.find(code,true))return;
        float step=std::max(32.f,style.size*2+10);
        int columns=std::max(1,int(bounds.width/step));
        for(int i=0;i<inputfx::slots;++i){
            float x=bounds.width/2+(i%columns-(columns-1)*.5f)*step;
            float y=std::min(bounds.height-8,style.size+9+i/columns*step);
            bool free=true;
            for(auto& t:touches.list)if(t.down&&t.key&&t.used&&t.head.x==x&&t.head.y==y)free=false;
            if(free){touches.begin(code,true,{x,y,now});return;}
        }
    }
    bool pointer(CCTouch* touch,int phase){
        if(!accepts())return false;
        sync();
        auto pos=convertToNodeSpace(touch->getLocation());
        int id=touch->getID();
        auto now=nowSeconds();
        if(!phase){
            if(!preview){
                auto size=CCDirector::sharedDirector()->getWinSize();
                if(bounds.width!=size.width||bounds.height!=size.height){bounds=size;clear();}
            }
            if((preview&&!inside(pos))||(!style.pointers&&!painting()))return false;
            return touches.begin(id,false,{pos.x,pos.y,now})!=nullptr;
        }
        auto track=touches.find(id,false);if(!track)return false;
        if(phase>=2)return touches.release(id,false,now,phase==3);
        if(preview){
            pos.x=std::clamp(pos.x,0.f,bounds.width);pos.y=std::clamp(pos.y,0.f,bounds.height);
        }
        auto old=track->head;
        if(!touches.move(id,false,{pos.x,pos.y,now}))return false;
        if(painting()&&inputfx::distance(old,track->head)>.3f){
            if(count==int(strokes.size())){first=(first+1)%int(strokes.size());--count;}
            strokes[(first+count++)%strokes.size()]={{old.x,old.y},pos,now};
        }
        return true;
    }
    void update(float)override{
        if(!accepts()){if(drawn||touches.held||count||touches.presses)clear();return;}
        if(!preview){
            auto size=CCDirector::sharedDirector()->getWinSize();
            if(size.width!=bounds.width||size.height!=bounds.height){bounds=size;clear();}
        }
        sync();
        if(!drawn&&!touches.held&&!count&&touches.presses==0)return;
        double now=nowSeconds();
        bool visible=touches.prune(now,style,reduced);
        if(!painting())count=0;
        while(count&&now-strokes[first].time>=paintFade){first=(first+1)%int(strokes.size());--count;}
        if(!visible&&!count&&!drawn)return;
        canvas->clear();inkLayer->clear();
        for(int i=0;i<count;++i){
            auto& seg=strokes[(first+i)%strokes.size()];
            touchart::lineTo(canvas,seg.from,seg.to,paintWidth,ink(paintColour,reduced?1:1-(now-seg.time)/paintFade));
        }
        for(int i=0;i<inputfx::slots;++i)paint(i,now);
        drawn=visible||count;
    }
};
