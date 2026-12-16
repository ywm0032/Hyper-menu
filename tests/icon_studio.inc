{
    namespace px=hypermenu::icons;
    auto cube=px::starter();
    auto code=px::encode(cube);
    CHECK(code.size()==134&&code.starts_with("HMI1 ")&&px::decode(code)==cube);
    CHECK(!px::decode(px::encode({}))&&px::decode(px::encode({}),true)->empty());
    CHECK(!px::decode(code+"A")&&!px::decode(std::string(300,'A'))&&!px::decode(code.substr(0,133)));
    auto lower=code;
    for(auto& ch:lower){
        if(ch==' ')ch='\n';
        else if(ch>='A'&&ch<='Z')ch=char(ch+32);
    }
    CHECK(px::decode(lower)==cube);
    for(size_t i=0;i<code.size();++i)if(code[i]!=' '){
        auto partial=code;partial[i]=code[i]=='A'?'Z':'A';CHECK(!px::decode(partial));
    }
    unsigned state=912;
    for(int trial=0;trial<500;++trial){
        px::Cube art;
        auto next=[&](){state=state*1664525u+1013904223u;return state;};
        for(auto& rgb:art.palette)rgb=int(next()&0xffffff);
        for(auto& ink:art.pixels)ink=px::Byte(next()>>30);
        CHECK(px::decode(px::encode(art))==art);
        auto raw=art.rgba();
        CHECK(raw.size()==1024);
        for(int i=0;i<256;++i)CHECK(raw[4*i+3]==(art.pixels[i]?255:0));
    }
    px::Editor editor;
    CHECK(!editor.point(-1,1)&&!editor.point(2,16)&&!editor.finish());
    CHECK(editor.point(0,0)&&editor.point(15,15)&&editor.finish());
    for(int y=0;y<16;++y)for(int x=0;x<16;++x)CHECK(editor.cube.pixels[16*y+x]==(x==y));
    CHECK(editor.undo()&&editor.cube.empty()&&editor.undo(true));
    auto before=editor.cube;
    editor.mirror=true;editor.ink=2;
    CHECK(editor.point(1,5)&&editor.cube.pixels[94]==2);
    editor.cancel();CHECK(editor.cube==before);
    editor.fill=true;
    CHECK(editor.point(0,8)&&!editor.point(5,5)&&editor.finish());
    for(int i=0;i<256;++i)CHECK(editor.cube.pixels[i]==(i%17?2:1));
    CHECK(editor.undo()&&editor.cube==before&&editor.replace(cube)&&!editor.undo(true));
    for(int i=0;i<4;++i)editor.rotate();
    CHECK(editor.cube==cube);
    for(int i=0;i<40;++i){auto changed=editor.cube;changed.palette[1]=i;CHECK(editor.replace(changed));}
    for(int i=0;i<32;++i)CHECK(editor.undo());
    CHECK(!editor.undo());
    px::Gallery gallery;
    gallery.read(12,13,1,code,false);gallery.read(12,12,2,code,true);gallery.read(12,12,3,"bad",false);
    CHECK(!gallery.get(12));
    gallery.read(12,0,4,code,false);
    auto newer=cube;newer.palette[2]=8;
    gallery.read(12,12,7,px::encode(newer),false);gallery.read(12,12,5,code,false);
    CHECK(gallery.get(12)&&*gallery.get(12)==newer);
    gallery.clear(12);CHECK(!gallery.get(12));
    for(int id=1;id<=65;++id)gallery.read(id,id,1,code,false);
    CHECK(!gallery.get(1)&&gallery.get(2)&&gallery.get(65));
    CHECK(cube.rgba(16).size()==256*256*4&&cube.rgba(0).empty()&&cube.rgba(17).empty());
    CHECK(!px::sample({})&&!px::sample({1,1,{255,255,255,0}})&&!px::sample({1025,1,{}}));
    CHECK(!px::sample({1,1,{255,255}}));
    auto pic=px::sample({256,256,cube.rgba(16)});
    CHECK(pic&&pic->rgba()==cube.rgba());
    auto thin=px::sample({2,1,{255,0,0,255,0,255,0,255}});
    CHECK(thin&&thin->pixels[0]==0&&thin->pixels[63]==0&&thin->pixels[64]!=0&&thin->pixels[192]==0);
    CHECK(thin->rgba()[64*4]==255&&thin->rgba()[79*4+1]==255);
}
