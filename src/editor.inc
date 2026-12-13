    // The same Geode text input handles caret, IME, selection and scrolling on
    // both platforms. Colour its real glyphs rather than drawing a second copy.
    enum class StudioPane { Editor, Rename, Find, Snippets, More, Restore };
    StudioPane pane=StudioPane::Editor;
    hypermenu::studio::Tabs tabs;
    std::array<hypermenu::studio::History,hypermenu::studio::slots> history{};
    std::array<int,hypermenu::studio::slots> carets{};
    bool focusLayout=false, filterVisible=false, showProblems=false;
    std::string findText;
    std::size_t nextMatch=0;
    bool editorDirty=false;
    int cursorBefore=-1,firstVisible=-1,paintOpacity=-1,lineCount=1;
    float lastScroll=-1,editorPitch=8,numberX=0,inputBottom=0,inputHeight=0;
    float statusX=0,statusY=0,statusWidth=0;
    CCNodeRGBA* numbers=nullptr;
    CCNodeRGBA* statusLine=nullptr;
    CCNode* cursorBand=nullptr;
    CCNodeRGBA* liveOutput=nullptr;
    CCNodeRGBA* liveProperties=nullptr;
    float propertyX=0,propertyWidth=0;
    float outputX=0,outputY=0,outputWidth=0;
    std::string validation;
    int issueLine=0;
    bool mobileStudio()const{
#ifdef GEODE_IS_ANDROID
        return flag("studio-mobile-layout",true);
#else
        return flag("studio-mobile-layout",false);
#endif
    }
    void resetEditorView(){
        numbers=nullptr;cursorBand=nullptr;statusLine=nullptr;liveOutput=nullptr;liveProperties=nullptr;
        cursorBefore=-1;firstVisible=-1;paintOpacity=-1;lastScroll=-1;editorDirty=false;
    }
    TextInput* inputAt(float x,float y,float w,float h,std::string hint,std::string value,bool multi=false){
        auto in=multi?TextInput::createMultiline(CCSize(w,h),hint,"studio-mono.fnt"_spr)
                     :TextInput::create(CCSize(w,h),hint,"studio-mono.fnt"_spr);
        if(!in){label("Input unavailable",x+4,y+h/2,7,muted,w-8);return nullptr;}
        in->hideBG();in->setAnchorPoint({.5f,.5f});in->setPosition({x+w/2,y+h/2});
        in->setAlignment(geode::Label::Alignment::Left);
        in->setPadding({multi?2.f:4.f,multi?2.f:1.f});
        in->setDisplayEmojis(false);
        in->setCaretColor({201,112,255,255});
        in->setSelectionColor({135,54,200,135});
        in->setPlaceholderColor({167,162,184,255});
        const float pitch=multi?editorPitch:std::min(9.f,h*.58f);
        const auto face=in->getContentLabel();
        if(!face){label("Font unavailable",x+4,y+h/2,7,muted,w-8);return nullptr;}
        const float fontScale=pitch/std::max(1.f,face->getLineHeight());
        in->setFontScale(fontScale);in->setPlaceholderScale(fontScale);
        in->setMaxCharCount(multi?hypermenu::studio::maxSource:40);
        if(multi){
            in->setWrap(false);
            in->setOverflowMode(TextInput::OverflowMode::Clip);
        }
        in->setString(hx::validText(value)?value:"");
        canvas->addChild(in,4);
        editorInputs.push_back(CCRect(x,y,w,h));
        return in;
    }
    void paintSyntax(geode::Label* face,std::string const& source,bool formatting=false,bool isLabel=true){
        using Ink=hypermenu::studio::Ink;
        const auto inks=formatting?hx::formatInk(source,isLabel):hypermenu::studio::highlight(source);
        face->validate();
        const auto& glyphs=face->getGlyphInfos();
        uint32_t index=0;
        for(auto const& glyph:glyphs){
            if(glyph.kind!=geode::Label::GlyphKind::Glyph)continue;
            const auto ink=glyph.stringIndex<inks.size()?inks[glyph.stringIndex]:Ink::Plain;
            auto c=white;
            switch(ink){
                case Ink::Command:c={216,110,255};break;
                case Ink::Comment:c={157,155,176};break;
                case Ink::Variable:c={93,214,254};break;
                case Ink::Number:c={254,216,117};break;
                case Ink::Option:c={106,222,193};break;
                case Ink::String:c={255,194,221};break;
                case Ink::Invalid:c={255,131,143};break;
                default:break;
            }
            face->setCharColor(index++,{c.r,c.g,c.b,face->getDisplayedOpacity()});
        }
    }
    void refreshOutput(){
        if(!liveOutput)return;
        liveOutput->removeAllChildrenWithCleanup(true);
        std::string msg;
        if(showProblems)msg=validation.empty()?"No problems found":validation;
        else if(!studioNotice.empty())msg=studioNotice;
        else msg=validation.empty()?"Draft saved locally":validation;
        const auto c=!validation.empty()&&(showProblems||studioNotice.empty())?ccColor3B{255,151,158}:muted;
        text(liveOutput,msg,outputX,outputY,6.7f,c,true,outputWidth);
    }
    void refreshProperties(hypermenu::studio::Program const& p,std::size_t bytes){
        if(!liveProperties)return;
        liveProperties->removeAllChildrenWithCleanup(true);
        const float x=propertyX,w=propertyWidth;
        text(liveProperties,std::to_string(bytes)+" bytes",x+37,170,6.1f,white,true,w-43);
        text(liveProperties,p.error.empty()?(p.onReset?"On reset":"Manual"):"-",x+37,111,6.1f,white,true,w-43);
        text(liveProperties,p.error.empty()?"Ready to preview":"Check source",x+7,21,6.7f,
             p.error.empty()?ccColor3B{139,229,177}:ccColor3B{255,152,169},true,w-14);
    }
    void syncEditor(){
        if(!codeInput||!numbers||!statusLine)return;
        auto face=codeInput->getContentLabel();
        if(!face)return;
        auto const& source=codeInput->getString();
        const int cursor=codeInput->getCursorPos();
        const float scroll=face->getPositionY();
        const bool repaint=editorDirty||paintOpacity!=canvas->getOpacity()||face->isQuadsDirty()||face->isTextDirty();
        if(!repaint&&cursor==cursorBefore&&scroll==lastScroll)return;
        if(repaint){
            paintSyntax(face,source);
            paintOpacity=canvas->getOpacity();
        }
        if(editorDirty){
            const auto parsed=hypermenu::studio::parse(source);
            issueLine=parsed.errorLine;
            validation=parsed.error.empty()?"":(issueLine?"Line "+std::to_string(issueLine)+"   ":"")+parsed.error;
            lineCount=1+static_cast<int>(std::count(source.begin(),source.end(),'\n'));
            firstVisible=-1;
            refreshProperties(parsed,source.size());
            refreshOutput();
        }
        const auto pos=hypermenu::studio::position(source,cursor);
        const float pitch=std::max(1.f,face->getLineHeight()*face->getScale());
        const float topY=inputBottom+scroll;
        const int first=std::max(0,static_cast<int>(std::floor((scroll-inputHeight)/pitch)));
        if(first!=firstVisible){
            numbers->removeAllChildrenWithCleanup(true);
            const int end=std::min(lineCount,first+static_cast<int>(std::ceil(inputHeight/pitch))+2);
            for(int i=first;i<end;++i){
                const auto c=i+1==issueLine?ccColor3B{255,130,150}:ccColor3B{163,159,182};
                text(numbers,std::to_string(i+1),numberX,-(i+.5f)*pitch,pitch*.77f,c,false,12);
            }
            firstVisible=first;
        }
        numbers->setPositionY(topY);
        if(cursorBand){
            const float y=topY-(pos.line-.5f)*pitch;
            cursorBand->setPositionY(y);
            cursorBand->setVisible(y>=inputBottom+pitch*.5f&&y<=inputBottom+inputHeight-pitch*.5f);
        }
        if(editorDirty||cursor!=cursorBefore){
            statusLine->removeAllChildrenWithCleanup(true);
            auto value="Ln "+std::to_string(pos.line)+"   Col "+std::to_string(pos.column);
            text(statusLine,value,statusX,statusY,6.3f,muted,true,statusWidth);
            carets[scriptSlot]=cursor;
        }
        cursorBefore=cursor;lastScroll=scroll;editorDirty=false;
    }
    void showEditor(float x,float bottom,float w,float top,bool mobile){
        const float foot=mobile?14.f:11.f;
        const float gutter=mobile?21.f:16.f;
        inputBottom=bottom+foot+2;inputHeight=top-inputBottom-2;
        editorPitch=(mobile?9.9f:6.65f)*(flag("studio-large-type")?1.22f:1.f);
        numberX=x+gutter*.5f;
        separator(x+3,bottom+foot,w-6);
        draw->drawSegment({x+gutter,inputBottom},{x+gutter,top-2},.15f,rgba(.43f,.39f,.52f,.34f));
        auto clip=RailViewport::create(CCRect(x+1,inputBottom,gutter-1,inputHeight));
        if(!clip)return;
        canvas->addChild(clip,3);
        numbers=CCNodeRGBA::create();numbers->setCascadeOpacityEnabled(true);clip->addChild(numbers);
        cursorBand=asset(canvas,"hm-accent.png"_spr,x+w/2,inputBottom,w-6,editorPitch,{183,135,249},22,1);
        statusY=bottom+foot/2;statusX=x+w-81;statusWidth=76;
        label("HyperScript",x+6,statusY,6.4f,purple,52);
        label("UTF-8",x+60,statusY,6.2f,muted,31);
        if(w>210)label("LF",x+95,statusY,6.2f,muted,18);
        statusLine=CCNodeRGBA::create();statusLine->setCascadeOpacityEnabled(true);
        canvas->addChild(statusLine,3);
        codeInput=inputAt(x+gutter+2,inputBottom,w-gutter-6,inputHeight,"Write HyperScript...",scriptSource(scriptSlot),true);
        if(!codeInput)return;
        codeInput->setCursorPos(carets[scriptSlot]);
        const int slot=scriptSlot;
        codeInput->setCallback([this,slot](std::string const& value){
            if(closing||slot!=scriptSlot||!codeInput)return;
            storeSource(value);
            studioNotice.clear();deleteSlot=-1;editorDirty=true;nextMatch=0;
        });
        editorDirty=true;
        syncEditor();
    }
    void findNext(){
        if(!codeInput||!nameInput)return;
        const auto needle=nameInput->getString();
        if(needle.empty()){nameInput->focus();return;}
        if(needle!=findText){nextMatch=0;findText=needle;}
        auto const& src=codeInput->getString();
        const auto haystack=hypermenu::studio::lower(src);
        const auto target=hypermenu::studio::lower(needle);
        auto at=haystack.find(target,nextMatch);
        if(at==std::string::npos)at=haystack.find(target);
        if(at==std::string::npos){
            studioNotice="No match";showProblems=false;refreshOutput();
            nameInput->setSelection(0,-1);return;
        }
        nextMatch=at+target.size();
        const auto startPos=static_cast<int>(hypermenu::studio::codepoints(std::string_view(src).substr(0,at)));
        nameInput->unfocus();codeInput->focus();
        codeInput->setSelection(startPos,startPos+static_cast<int>(hypermenu::studio::codepoints(needle)));
        showProblems=false;studioNotice="Match on line "+std::to_string(hypermenu::studio::position(src,startPos).line);
        refreshOutput();
    }
