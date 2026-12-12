    void studioModes(float x,float y,float w,float h,bool mobile){
        static constexpr std::array<char const*,3> titles={"Design","Logic","Code"};
        static const std::array<char const*,3> icons={"hm-design.png"_spr,"hm-logic.png"_spr,"hm-code.png"_spr};
        const float gap=mobile?5.f:3.f,bw=(w-gap*2)/3;
        for(int i=0;i<3;++i){
            const float left=x+(bw+gap)*i;
            plate(left,y,bw,h,studio==i,mobile?7.f:5.f);
            const float size=mobile?8.6f:6.8f;
            glyph(icons[i],left+bw*.24f,y+h/2,size*1.44f);
            text(canvas,titles[i],left+bw*.4f,y+h/2,size,white,true,bw*.55f,true);
            actions.push_back({CCRect(left,y,bw,h),700+i});
        }
    }
    void studioHeader(bool mobile){
        const float cy=mobile?226.f:230.f;
        iconButton("hm-back.png"_spr,9,cy-9,18,18,100);
        brand(canvas,43,cy,.86f);
        heading("Hyper Studio",56,cy+(mobile?4.f:0.f),mobile?10.6f:9.3f,white,mobile?116.f:83.f);
        if(mobile){
            label("Build, design and code your interface.",56,cy-7,6.8f,muted,fullWidth-244);
            command("hm-phone.png"_spr,"Mobile",fullWidth-183,cy-10,61,20,704);
            iconButton("hm-play.png"_spr,fullWidth-117,cy-10,20,20,732,true);
            iconButton("hm-save.png"_spr,fullWidth-92,cy-10,20,20,730);
            iconButton("hm-more.png"_spr,fullWidth-67,cy-10,20,20,709);
        }else{
            const float span=std::min(200.f,fullWidth-274);
            studioModes((fullWidth-span)/2,cy-8,span,16,false);
            command("hm-monitor.png"_spr,"Desktop",fullWidth-127,cy-8,56,16,704,false,6.4f);
            plainIcon("hm-more.png"_spr,fullWidth-60,cy,11,709,17);
        }
        if(!expanded)glyph("hm-move.png"_spr,fullWidth*.5f,mobile?240:242,7,muted);
        iconButton(expanded?"hm-compact.png"_spr:"hm-expand.png"_spr,fullWidth-(mobile?43:48),cy-8,16,16,190);
        iconButton("hm-close.png"_spr,fullWidth-(mobile?25:28),cy-8,16,16,191);
    }
    void studioFooter(bool mobile){
        if(!mobile)return;
        const float footerEnd=std::clamp(fullWidth*.27f,112.f,151.f);
        surface(9,10,fullWidth-18,32);
        glyph("hm-code.png"_spr,24,26,14,purple);
        heading("Hyper Studio",36,30,8.2f,white,footerEnd-41);
        liveOutput=CCNodeRGBA::create();liveOutput->setCascadeOpacityEnabled(true);canvas->addChild(liveOutput,3);
        outputX=36;outputY=20;outputWidth=footerEnd-40;
        studioModes(footerEnd,15,fullWidth-footerEnd-15,22,true);
    }
    void explorer(hypermenu::studio::Layout const& l,bool mobile){
        if(!l.filesWidth)return;
        const float x=l.filesX,w=l.filesWidth,top=l.top,base=mobile?l.bottom:84.f;
        surface(x,base,w,top-base);
        const float cy=top-(mobile?12.f:9.f);
        glyph("hm-folder.png"_spr,x+10,cy,mobile?11:8,purple);
        heading(mobile?"Files":"Project Explorer",x+18,cy,mobile?9.5f:6.8f,white,w-(mobile?56:34));
        plainIcon("hm-plus.png"_spr,x+w-(mobile?29:10),cy,mobile?11:8,738,mobile?18:14);
        if(mobile)plainIcon("hm-search.png"_spr,x+w-10,cy,10,718,18,filterVisible?purple:white);
        float sy=cy-(mobile?14.f:10.f);
        separator(x+5,sy,w-10);
        if(!mobile||filterVisible){
            const float h=mobile?17:13;
            sy-=h+4;
            plate(x+4,sy,w-8,h,false,4);
            searchInput=inputAt(x+5,sy,w-23,h,"Search files",fileSearch);
            if(searchInput){
                searchInput->setMaxCharCount(30);
                searchInput->setCallback([this](std::string const& v){fileSearch=v;filesPage=0;});
            }
            plainIcon("hm-search.png"_spr,x+w-11,sy+h/2,mobile?9:7,737,h,muted);
            sy-=2;
        }
        const float rootY=sy-(mobile?11.f:7.5f);
        glyph("hm-chevron.png"_spr,x+9,rootY,7,muted);
        glyph("hm-folder.png"_spr,x+19,rootY,mobile?10:8,purple);
        heading(onlyStars?"Favourites":"Local HUDs",x+27,rootY,mobile?7.5f:6.5f,white,w-40);
        const float row=mobile?18.f:12.f;
        const int perPage=mobile?(filterVisible?3:4):4;
        std::vector<int> shown;
        const auto filter=hypermenu::studio::lower(fileSearch);
        for(int i=0;i<hypermenu::studio::slots;++i){
            if(!hasFile(i)||(onlyStars&&!flag(hypermenu::studio::fileKey(i,"star"))))continue;
            if(hypermenu::studio::lower(scriptName(i)).find(filter)!=std::string::npos)shown.push_back(i);
        }
        const int count=static_cast<int>(shown.size());
        const int pages=std::max(1,(count+perPage-1)/perPage);
        filesPage=std::clamp(filesPage,0,pages-1);
        if(!count)label("No matching files",x+9,rootY-row,7,muted,w-17);
        for(int j=0;j<perPage&&filesPage*perPage+j<count;++j){
            const int i=shown[filesPage*perPage+j];
            const float y=rootY-(j+1)*row;
            if(i==scriptSlot)plate(x+4,y-row/2+1,w-8,row-2,true,4);
            glyph("hm-file.png"_spr,x+14,y,mobile?10:8);
            text(canvas,scriptName(i),x+22,y,mobile?7.9f:6.2f,white,true,w-44,i==scriptSlot);
            actions.push_back({CCRect(x+3,y-row/2,w-22,row),900+i});
            star(canvas,x+w-12,y,mobile?3.7f:3.f,flag(hypermenu::studio::fileKey(i,"star")));
            actions.push_back({CCRect(x+w-19,y-row/2,16,row),920+i});
        }
        const float py=base+(mobile?30.f:25.f);
        plainIcon("hm-left.png"_spr,x+14,py,9,741,14,filesPage?white:muted);
        plainIcon("hm-right.png"_spr,x+w-14,py,9,742,14,filesPage+1<pages?white:muted);
        text(canvas,std::to_string(filesPage+1)+" / "+std::to_string(pages),x+w/2,py,6.6f,muted,false,28);
        separator(x+5,base+(mobile?21:17),w-10);
        const float by=base+(mobile?10.5f:8.5f),sz=mobile?10.f:8.f;
        plainIcon("hm-star.png"_spr,x+w*.19f,by,sz,739,sz+6,onlyStars?ccColor3B{255,207,103}:muted);
        plainIcon("hm-edit.png"_spr,x+w*.5f,by,sz,743,sz+6);
        plainIcon("hm-trash.png"_spr,x+w*.81f,by,sz,740,sz+6,deleteSlot==scriptSlot?ccColor3B{255,133,142}:muted);
        if(!mobile)snippets(x,l.bottom,w,69,false);
    }
    void snippets(float x,float y,float w,float h,bool mobile){
        surface(x,y,w,h);
        glyph("hm-braces.png"_spr,x+11,y+h-10,9,purple);
        heading("Snippets",x+20,y+h-10,7.8f);
        static constexpr std::array<char const*,3> titles={"Attempt label","Progress bar","Reset event"};
        const float row=(h-21)/3;
        for(int i=0;i<3;++i){
            const float cy=y+h-18-(i+.5f)*row;
            glyph("hm-code.png"_spr,x+11,cy,mobile?10:8,purple);
            label(titles[i],x+20,cy,mobile?8:6.7f,white,w-25);
            actions.push_back({CCRect(x+3,cy-row/2,w-6,row),720+i});
        }
    }
    void inspector(hypermenu::studio::Layout const& l){
        const float x=l.side,w=l.sideWidth;
        if(!w)return;
        surface(x,151,w,65);
        glyph("hm-settings.png"_spr,x+11,206,9,purple);
        heading("Properties",x+20,206,7.7f);
        separator(x+6,198,w-12);
        auto field=[&](const char* title,std::string const& value,float y){
            label(title,x+7,y,6.1f,muted,29);
            label(value,x+37,y,6.1f,white,w-43);
        };
        field("File",scriptName(scriptSlot),190);
        field("Language","HyperScript",180);
        label("Size",x+7,170,6.1f,muted,29);
        field("Storage","Local",160);
        surface(x,74,w,72);
        glyph("hm-build.png"_spr,x+11,136,9,purple);
        heading("Build",x+20,136,7.7f);
        field("Target","GD HUD",121);
        label("Refresh",x+7,111,6.1f,muted,29);
        command("hm-build.png"_spr,"Build HUD",x+6,93,w-12,14,731,true,6.6f);
        command("hm-download.png"_spr,"Export .hui",x+6,77,w-12,13,733,false,6.3f);
        surface(x,10,w,59);
        glyph("hm-terminal.png"_spr,x+11,59,9,purple);
        heading("Output",x+20,59,7.7f);
        separator(x+6,51,w-12);
        label("Local workspace",x+7,43,6.3f,muted,w-14);
        label(flag("studio-hud")?"HUD installed":"Default HUD",x+7,32,6.3f,muted,w-14);
        propertyX=x;propertyWidth=w;
        liveProperties=CCNodeRGBA::create();liveProperties->setCascadeOpacityEnabled(true);
        canvas->addChild(liveProperties,3);
    }
    void desktopControls(hypermenu::studio::Layout const& l){
        const float x=l.centre,w=l.editorWidth;
        const float buttonW=std::min(42.f,(w-54)/5);
        static const std::array<char const*,5> files={"hm-play.png"_spr,"hm-build.png"_spr,"hm-save.png"_spr,"hm-search.png"_spr,"hm-eye.png"_spr};
        static constexpr std::array<int,5> ids={732,731,730,707,703};
        static constexpr std::array<char const*,5> names={"Run","Build","Save","Find","Preview"};
        for(int i=0;i<5;++i)
            command(files[i],names[i],x+i*(buttonW+1.6f),202,buttonW,13,ids[i],i==0,6.2f);
        plainIcon("hm-undo.png"_spr,x+w-36,208.5f,8,710,13,history[scriptSlot].past.empty()?muted:white);
        plainIcon("hm-redo.png"_spr,x+w-22,208.5f,8,711,13,history[scriptSlot].future.empty()?muted:white);
        plainIcon("hm-columns.png"_spr,x+w-8,208.5f,9,705,13,focusLayout?purple:white);
        surface(x,10,w,41);
        command("hm-terminal.png"_spr,"Console",x+4,36,49,12,713,!showProblems,6.3f);
        command("hm-bug.png"_spr,"Problems",x+56,36,49,12,714,showProblems,6.3f);
        command("hm-search.png"_spr,"Find",x+108,36,37,12,707,pane==StudioPane::Find,6.2f);
        plainIcon("hm-reset.png"_spr,x+w-10,42,8,719,12,muted);
        separator(x+4,33,w-8);
        label(showProblems?"HyperScript validation":"Hyper Studio   /   "+scriptName(scriptSlot),x+7,26,6.3f,purple,w-12);
        liveOutput=CCNodeRGBA::create();liveOutput->setCascadeOpacityEnabled(true);canvas->addChild(liveOutput,3);
        outputX=x+7;outputY=16.5f;outputWidth=w-14;
    }
    void mobileTools(hypermenu::studio::Layout const& l){
        const float cx=l.side+l.sideWidth/2;
        surface(l.side,l.bottom,l.sideWidth,l.top-l.bottom);
        iconButton("hm-play.png"_spr,cx-10.5f,l.top-28,21,21,732,true);
        static const std::array<char const*,5> files={"hm-bug.png"_spr,"hm-search.png"_spr,"hm-braces.png"_spr,"hm-columns.png"_spr,"hm-settings.png"_spr};
        static constexpr std::array<int,5> ids={731,707,708,705,709};
        for(int i=0;i<5;++i){
            const float cy=l.top-43-i*25;
            separator(cx-8,cy+12,16);
            plainIcon(files[i],cx,cy,12,ids[i],23,
                (i==3&&focusLayout)||(i==1&&pane==StudioPane::Find)?purple:white);
        }
    }
    void openTabs(float x,float y,float w,bool mobile){
        const float h=mobile?19.f:13.f;
        const float title=mobile?0.f:36.f;
        if(!mobile)heading("Open files",x+5,y+h/2,6.2f,muted,31);
        const float tw=std::min(mobile?81.f:66.f,(w-title-23)/static_cast<float>(tabs.open.size()));
        for(std::size_t j=0;j<tabs.open.size();++j){
            const int slot=tabs.open[j];
            const float left=x+title+4+tw*j;
            const bool selected=slot==scriptSlot;
            plate(left,y,tw-2,h,selected,4);
            const bool showIcon=tw>=56.f;
            if(showIcon)glyph("hm-file.png"_spr,left+8,y+h/2,mobile?9:7);
            const float pad=showIcon?15.f:4.f;
            text(canvas,scriptName(slot),left+pad,y+h/2,mobile?7.4f:6.f,white,true,tw-pad-16,selected);
            actions.push_back({CCRect(left,y,tw-15,h),900+slot});
            if(tabs.open.size()>1)plainIcon("hm-close.png"_spr,left+tw-9,y+h/2,7,750+slot,mobile?14:12);
        }
        plainIcon("hm-plus.png"_spr,x+w-10,y+h/2,9,738,mobile?16:13);
    }
    void workPane(float x,float y,float w,float h,bool mobile,hypermenu::studio::Program const& program){
        const float top=y+h;
        if(pane==StudioPane::Snippets){
            snippets(x+6,y+9,w-12,h-18,mobile);
            plainIcon("hm-close.png"_spr,x+w-17,top-19,9,716,16);
            return;
        }
        if(pane==StudioPane::Rename){
            heading("Rename file",x+13,top-18,10);
            plate(x+13,top-51,w-26,22);
            nameInput=inputAt(x+14,top-51,w-28,22,"File name",scriptName(scriptSlot));
            if(nameInput)nameInput->setMaxCharCount(30);
            command("hm-check.png"_spr,"Save",x+13,top-79,64,20,744,true);
            command("hm-close.png"_spr,"Cancel",x+82,top-79,66,20,716);
            return;
        }
        if(pane==StudioPane::Restore){
            heading("Restore starter?",x+13,top-20,10);
            label("Replace the contents of "+scriptName(scriptSlot)+"?",x+13,top-39,7.5f,muted,w-26);
            command("hm-reset.png"_spr,"Restore",x+13,top-72,70,20,734,true);
            command("hm-close.png"_spr,"Cancel",x+88,top-72,66,20,716);
            return;
        }
        if(pane==StudioPane::More){
            heading("Editor tools",x+10,top-13,8,white,69);
            command("hm-design.png"_spr,"HUD project",x+w-116,top-21,88,16,1660,true,7);
            plainIcon("hm-close.png"_spr,x+w-13,top-13,10,716,17);
            const float bw=(w-24)/2;
            command("hm-undo.png"_spr,"Undo",x+10,top-42,bw,18,710);
            command("hm-redo.png"_spr,"Redo",x+14+bw,top-42,bw,18,711);
            command("hm-download.png"_spr,"Export .hui",x+10,top-64,bw,18,733);
            command("hm-reset.png"_spr,"Restore starter",x+14+bw,top-64,bw,18,719);
            command("hm-type.png"_spr,"Larger text",x+10,top-86,bw,18,717,flag("studio-large-type"));
            command("hm-columns.png"_spr,"Focus layout",x+14+bw,top-86,bw,18,705,focusLayout);
            command("hm-edit.png"_spr,"Rename",x+10,top-108,bw,18,743);
            command("hm-eye.png"_spr,"Preview",x+14+bw,top-108,bw,18,703);
            return;
        }
        if(studio==2){
            float start=top;
            if(pane==StudioPane::Find){
                start-=21;
                plate(x+5,start+2,w-76,17);
                nameInput=inputAt(x+6,start+2,w-78,17,"Find in file",findText);
                if(nameInput)nameInput->setCallback([this](std::string const& q){findText=q;nextMatch=0;});
                command("hm-search.png"_spr,"Next",x+w-68,start+2,45,17,712,true,7);
                plainIcon("hm-close.png"_spr,x+w-12,start+10,9,716,16);
            }
            showEditor(x,y,w,start,mobile);
            return;
        }
        if(studio==3){
            if(program.error.empty()){
                const float units=12.f+program.labels.size()*(program.size+5.f)+(program.bar?18.f:0.f);
                drawProgram(canvas,program,liveValues(),x+9,top-7,w-18,std::min(.9f,(h-39)/units));
            }else{
                heading("Fix the source before preview",x+10,top-18,9,white,w-20);
                label(validation,x+10,top-36,7.5f,{255,140,158},w-20);
            }
            command("hm-check.png"_spr,"Apply HUD",x+8,y+6,73,19,735,true);
            command("hm-power.png"_spr,"Disable",x+85,y+6,60,19,736);
            command("hm-code.png"_spr,"Code",x+w-61,y+6,53,19,702);
            return;
        }
        const float bw=(w-21)/2,rx=x+13+bw;
        if(studio==0){
            heading("Design components",x+9,top-13,9.5f);
            command("hm-columns.png"_spr,"Panel",x+9,top-43,bw,19,760,program.panel);
            command("hm-gauge.png"_spr,"Progress bar",rx,top-43,bw,19,761,program.bar);
            command("hm-type.png"_spr,"Size "+std::to_string(program.size),x+9,top-66,bw,19,762);
            command("hm-palette.png"_spr,"Cycle colour",rx,top-66,bw,19,763);
            command("hm-plus.png"_spr,"Add label",x+9,top-89,bw,19,764);
            command("hm-trash.png"_spr,"Remove label",rx,top-89,bw,19,765);
        }else{
            heading("Logic and events",x+9,top-13,9.5f);
            command("hm-logic.png"_spr,program.onReset?"Refresh on level reset":"Manual refresh",x+9,top-43,w-18,19,766,true);
            label("Progress bar",x+10,top-55,7.5f,muted);
            if(program.bar){
                command("hm-gauge.png"_spr,"Track "+program.stat,x+9,top-82,bw,20,767);
                command("hm-edit.png"_spr,"Goal "+std::to_string(program.maximum),rx,top-82,bw,20,768);
            }else command("hm-plus.png"_spr,"Add progress bar",x+9,top-82,w-18,20,761);
        }
        command("hm-eye.png"_spr,"Preview HUD",x+9,y+6,w-18,18,703,true);
    }
    void studioPage(float){
        if(!hasFile(scriptSlot))scriptSlot=0;
        tabs.visit(scriptSlot);
        const bool mobile=mobileStudio();
        const auto l=hypermenu::studio::layout(fullWidth,mobile,focusLayout);
        const auto source=scriptSource(scriptSlot);
        const auto p=hypermenu::studio::parse(source);
        validation=p.error.empty()?"":(p.errorLine?"Line "+std::to_string(p.errorLine)+"   ":"")+p.error;
        studioHeader(mobile);studioFooter(mobile);
        explorer(l,mobile);
        if(mobile)mobileTools(l);
        else {inspector(l);desktopControls(l);}
        const float top=mobile?l.top:198,bottom=mobile?l.bottom:55;
        const float strip=mobile?22.f:16.f;
        surface(l.centre,bottom,l.editorWidth,top-bottom);
        openTabs(l.centre,top-strip,l.editorWidth,mobile);
        separator(l.centre+3,top-strip-2,l.editorWidth-6);
        workPane(l.centre,bottom,l.editorWidth,top-strip-3-bottom,mobile,p);
        if(!codeInput){refreshProperties(p,source.size());refreshOutput();}
    }
