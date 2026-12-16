inline ccColor4F ink(int c,double a=1){auto k=colour(c);return rgba(k.r/255.f,k.g/255.f,k.b/255.f,float(a));}
inline auto hudBox(hx::Item const& it){return hx::box(it);}
hx::Viewport displayGeometry(){
    auto size=CCDirector::sharedDirector()->getWinSize();
    return hx::Viewport::fit(size.width,size.height);
}
void chart(CCDrawNode* d,std::deque<double> const& samples,float x,float y,float w,float h,int col,hx::Bag const& a){
    if(samples.empty()||w<=0||h<=0)return;
    auto lo=a.n("min"),hi=a.n("max",0);
    if(hi<=lo)hi=std::max(lo+1,*std::max_element(samples.begin(),samples.end()));
    auto typ=a.get("graph","Line");float lineW=float(a.n("stroke",1,.2,6));
    if(a.yes("grid",true))for(int i=1;i<4;++i)d->drawSegment({x,y+h*i/4},{x+w,y+h*i/4},.17f,rgba(.6,.5,.8,.24));
    CCPoint prev{};int i=0;
    for(double value:samples){
        float p=float(std::clamp((value-lo)/(hi-lo),0.,1.)),t=float(i)/std::max(1.f,float(samples.size())-1);
        float ax=x+t*w,ay=y+p*h;
        if(typ=="Circular"){
            float angle=6.283185f*t-1.57f,r=std::min(w,h)*(.18f+.27f*p);
            ax=x+w/2+r*std::cos(angle);ay=y+h/2+r*std::sin(angle);
        }
        if(typ=="Bar"||typ=="Heatmap"||typ=="Area"){
            auto color=typ=="Heatmap"?hx::blend(a.color("low",0x492167),col,p):col;
            float ht=typ=="Heatmap"?h:p*h,bw=w/samples.size();
            if(ht>.01f)d->drawSegment({x+(i+.5f)*bw,y},{x+(i+.5f)*bw,y+ht},bw*.39f,ink(color,typ=="Area"?.36:.93));
        }
        if(typ!="Bar"&&typ!="Heatmap"&&i&&(ax!=prev.x||ay!=prev.y))d->drawSegment(prev,{ax,ay},lineW*.5f,ink(col));
        prev=CCPoint(ax,ay);++i;
    }
}
char const* labelFont(hx::Bag const& style){
    auto face=style.get("font");
    if(face=="GD Big"||face=="GD"||face=="bigFont"||face=="bigFont.fnt")return "bigFont.fnt";
    if(face=="GD Chat"||face=="chatFont"||face=="chatFont.fnt")return "chatFont.fnt";
    if(face=="GD Gold"||face=="goldFont"||face=="goldFont.fnt")return "goldFont.fnt";
    if(face=="GD 01")return "gjFont01.fnt";
    if(face=="GD 05")return "gjFont05.fnt";
    if(face=="GD 12")return "gjFont12.fnt";
    if(face=="Inter Light"&&!style.yes("b"))return "hm-light.fnt"_spr;
    if(face=="Inter Black")return "hm-black.fnt"_spr;
    if(face=="Roboto Mono Bold"||(face=="Roboto Mono"&&style.yes("b")))return "hm-mono-bold.fnt"_spr;
    if(face=="Roboto Mono")return "studio-mono.fnt"_spr;
    return face=="Inter Bold"||style.yes("b")?"hm-ui-bold.fnt"_spr:"hm-ui-regular.fnt"_spr;
}
void richText(CCNode* parent,hx::Rich const& rich,float w,float h,hx::Pose const& pose){
    if(!rich.error.empty()){text(parent,rich.error,3,h/2,7,{255,144,150},true,w-6);return;}
    auto body=CCNodeRGBA::create();body->setCascadeOpacityEnabled(true);parent->addChild(body,1);
    struct Line {
        CCNodeRGBA* node=nullptr;
        float low=1e6f,high=-1e6f;
        void include(float l,float r){low=std::min(low,l);high=std::max(high,r);}
    };
    std::vector<Line> lines(1);
    float pad=3,dx=0,dy=0,row=0,width=0,top=-1e6f,bottom=1e6f;int left=pose.type?int(pose.progress*rich.plain.size()):4096;
    std::string align="Left";
    for(auto const& span:rich.spans){
        auto const& a=span.style;float size=float(a.n("size",10,4,42));
        pad=float(a.n("padding",3,0,20));align=a.get("align","Left");
        auto content=span.content;
        if(pose.count)for(size_t i=0;i<content.size();++i)if(std::isdigit((unsigned char)content[i])){
            auto end=content.find_first_not_of("0123456789.",i);
            content.replace(i,end==content.npos?content.size()-i:end-i,hx::decimal(hx::number(content.substr(i,end-i))*pose.progress,0));break;
        }
        if(left<int(content.size())){
            size_t cut=std::max(0,left);while(cut&&(content[cut]&0xc0)==0x80)--cut;
            content.resize(cut);
        }
        left-=int(span.content.size());
        size_t start=0;
        while(start<content.size()){
            auto end=content.find('\n',start);auto v=content.substr(start,end-start);
            if(!v.empty()){
                auto& current=lines.back();
                if(!current.node){
                    current.node=CCNodeRGBA::create();current.node->setCascadeOpacityEnabled(true);body->addChild(current.node);
                }
                int col=pose.tint>=0?pose.tint:a.color("color");
                const char* face=labelFont(a);
                bool ascii=std::all_of(v.begin(),v.end(),[](unsigned char c){return c>=32&&c<=126;});
                float y=-dy-size*.56f;float lineW=0;
                if(ascii){
                    auto glyphs=[&](float x,float yy,int c,int z,int alpha){
                        auto bm=menuFont(v.c_str(),face);
                        if(!bm)bm=menuFont(v.c_str(),"hm-ui-regular.fnt"_spr);
                        if(!bm)return;
                        bm->setAnchorPoint({0,.5f});bm->setScale(hypermenu::fontScale(size,bm->getContentSize().height));
                        bm->setPosition({dx+x,y+yy});bm->setColor(colour(c));bm->setOpacity(GLubyte(a.n("opacity",1,0,1)*alpha));
                        if(a.yes("i"))bm->setSkewX(-12);
                        current.node->addChild(bm,z);float space=float(a.n("spacing",0,0,6));
                        if(a.yes("gradient")||space)for(size_t i=0;i<v.size();++i){
                            if(auto g=static_cast<CCSprite*>(bm->getChildByTag(int(i)))){
                                if(z==3&&a.yes("gradient"))g->setColor(colour(hx::blend(c,a.color("endColor",0xd8b4fe),double(i)/std::max<size_t>(1,v.size()-1))));
                                g->setPositionX(g->getPositionX()+space*i/bm->getScale());
                            }
                        }
                        if(z!=3)return;
                        float scale=bm->getScale(),base=y-bm->getContentSize().height*scale*.5f;
                        lineW=bm->getContentSize().width*scale+space*(v.size()-1);
                        // Measure visible glyphs, excluding shadows, the atlas margin
                        // and empty bearings. Different font baselines share one centre.
                        if(bm->getChildrenCount())for(auto glyph:CCArrayExt<CCNode>(bm->getChildren())){
                            if(!glyph||!glyph->isVisible())continue;
                            auto r=glyph->boundingBox();
                            if(r.size.width<=0||r.size.height<=0)continue;
                            current.include(dx+r.origin.x*scale,dx+(r.origin.x+r.size.width)*scale);
                            top=std::max(top,base+(r.origin.y+r.size.height)*scale);
                            bottom=std::min(bottom,base+r.origin.y*scale);
                        }
                    };
                    if(a.yes("shadow"))glyphs(1,-1,a.color("shadow.color",0),1,165);
                    if(a.yes("outline")){
                        float off=float(a.n("outline.thickness",1,.1,3))*.65f;
                        for(int k:{-1,1}){glyphs(k*off,0,a.color("outline.color",0),1,235);glyphs(0,k*off,a.color("outline.color",0),1,235);}
                    }
                    glyphs(0,0,col,3,255);
                }else if(auto n=text(current.node,v,dx,y,size,colour(col))){
                    auto r=n->boundingBox();lineW=r.size.width;
                    current.include(dx,dx+lineW);bottom=std::min(bottom,r.origin.y);top=std::max(top,r.origin.y+r.size.height);
                    if(auto label=typeinfo_cast<CCLabelTTF*>(n))label->setOpacity(GLubyte(a.n("opacity",1,0,1)*255));
                }
                if(a.yes("u")||a.yes("s")){
                    float yy=y-(a.yes("u")?size*.4f:0);auto line=CCDrawNode::create();current.node->addChild(line,4);
                    line->drawSegment({dx,yy},{dx+lineW,yy},.35f,ink(col));
                }
                dx+=lineW;width=std::max(width,current.high-current.low);row=std::max(row,size*1.12f);
            }
            if(end==content.npos)break;
            start=end+1;dy+=std::max(row,size);dx=0;row=0;
            if(lines.back().node)lines.emplace_back();
        }
    }
    if(top<bottom)return;
    float fit=std::min({1.f,w/std::max(1.f,width+pad*2),h/std::max(1.f,top-bottom)});
    for(auto& line:lines)if(line.node&&line.high>=line.low)
        line.node->setPositionX(hx::lineOrigin(w,line.low,line.high,pad,fit,align)/fit);
    body->setScale(fit);body->setPosition({0,(h-(top+bottom)*fit)*.5f});
}
hx::Rich formatWidget(hx::Item const& it,hx::Bag const& vars){
    auto copy=it;
    if(!copy.data.contains("align"))copy.put("align",hx::anchorAlignment(it));
    auto source=it.get("text",it.type()=="Button"?"Action":"FPS: {fps:0}");
    if(auto ref=lab.journal.project.find(it.link("label"));ref&&ref->kind==hx::Label)source=ref->get("text");
    // Avoid retaining a copy of the whole source in every styled span.
    copy.data.erase("text");
    return hx::format(source,vars,std::move(copy));
}
void paintWidget(CCNode* root,hx::Item const& it,hx::Bag const& vars,hx::Pose const& pose,
                 std::deque<double> const& series,hx::Rich const* prepared=nullptr,bool plainLabel=false){
    auto bounds=hudBox(it);float w=bounds.w,h=bounds.h;
    auto t=it.type();auto d=CCDrawNode::create();root->addChild(d,0);
    int c=pose.tint<0?it.color("color",t=="Text"?0xffffff:0xa855f7):pose.tint;
    float radius=float(it.n("radius",5,0,30));
    auto bg=ink(it.color("background",0x0c0912),it.n("bgOpacity",it.defaultBackdrop(),0,1));
    if(!plainLabel&&bg.a>0&&t!="Image"&&t!="Icon"&&t!="Divider"&&t!="Spacer")rect(d,0,0,w,h,radius,bg);
    if(t=="Text"||t=="Button"){
        hx::Rich local;
        if(!prepared){local=formatWidget(it,vars);prepared=&local;}
        auto const& value=*prepared;
        if(!plainLabel&&!value.spans.empty()&&value.spans.front().style.yes("panel")){
            auto& a=value.spans.front().style;rect(d,0,0,w,h,float(a.n("radius",5,0,30)),ink(a.color("background",0x141418),a.n("bgOpacity",.85,0,1)));
        }
        richText(root,value,w,h,pose);
    }else if(t=="Image"){
        auto ref=it.kind==hx::Image?&it:lab.journal.project.find(it.link("image"));
        if(!ref||ref->kind!=hx::Image||!ref->data.contains("asset")){text(root,"Choose PNG",3,h/2,8,muted,true,w-6);return;}
        auto path=mod()->getSaveDir()/("hud-"+ref->get("asset")+".png");
        auto sprite=CCSprite::create(path.string().c_str());if(!sprite)return;
        auto sz=sprite->getContentSize();float crop=float(it.n("crop",0,0,.45));
        if(crop>0)sprite->setTextureRect(CCRect(sz.width*crop,sz.height*crop,sz.width*(1-crop*2),sz.height*(1-crop*2)));
        auto final=sprite->getContentSize();
        float sx=w/std::max(1.f,final.width),sy=h/std::max(1.f,final.height);
        if(it.yes("lock",true))sx=sy=std::min(sx,sy);
        sprite->setScaleX(sx);sprite->setScaleY(sy);sprite->setOpacity(GLubyte(it.n("opacity",1,0,1)*255));
        sprite->setColor(colour(it.color("color")));sprite->setPosition({w/2,h/2});root->addChild(sprite);
    }else if(t=="Icon"){
        auto icon=it.get("icon");
        auto file=icon=="Star"?"hm-star.png"_spr:icon=="Flame"?"hm-flame.png"_spr:icon=="Shield"?"hm-shield.png"_spr:icon=="Code"?"hm-code.png"_spr:"hm-bolt.png"_spr;
        asset(root,file,w/2,h/2,std::min(w,h),std::min(w,h),colour(c),GLubyte(it.n("opacity",1,0,1)*255));
    }else if(t=="Graph")chart(d,series,3,3,w-6,h-6,c,it);
    else if(t=="Progress bar"||t=="Toggle"||t=="Slider"){
        auto value=it.get("value","progress");if(value.starts_with('{')&&value.ends_with('}'))value=value.substr(1,value.size()-2);
        hx::Expression ex(vars,value);
        double n=hx::number(ex.evaluate()),lo=it.n("min",0),hi=it.n("max",100);
        float p=float(std::clamp((n-lo)/std::max(.001,hi-lo),0.,1.));
        if(t=="Toggle")p=n>0?1:0;
        if(p>0)rect(d,0,0,w*p,h,radius,ink(c,it.n("opacity",1,0,1)));
        if(t!="Progress bar")d->drawDot({h/2+(w-h)*p,h/2},std::min(w,h)*.36f,rgba(1,1,1));
    }else if(t=="Divider")rect(d,0,h/2-1,w,2,1,ink(c));
}
bool shouldShow(hx::Item const& it,PlayLayer* l){
    auto& events=lab.events;
    if(auto h=lab.journal.project.find(it.link("hud"));h){
        int active=lab.autoHud?lab.autoHud:events.hud;
        auto patch=events.state.find(h->id);
        bool visible=patch==events.state.end()?h->visible():patch->second.props.yes("enabled",h->visible());
        if(!visible||(active&&active!=h->id))return false;
        if(!hx::condition(lab.vars,h->get("condition")))return false;
    }
    auto v=it.get("visibility","Always");
    if(!it.visible()||(it.yes("noclipOnly")&&!lab.on(hx::Noclip))||(it.yes("cheatsOnly")&&!lab.cfg.count))return false;
    if((v=="Practice"&&(!l||!l->m_isPracticeMode))||(v=="Normal"&&(!l||l->m_isPracticeMode))||
       (v=="Pause"&&(!l||!l->m_isPaused))||(v=="Editor"&&!LevelEditorLayer::get())||
       (it.yes("hideEnd")&&l&&l->m_hasCompletedLevel))return false;
    auto mode=it.get("mode","Any");
    return (mode=="Any"||mode==modeNames[lab.mode])&&hx::condition(lab.vars,it.get("condition"));
}
