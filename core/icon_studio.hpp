#pragma once
#include "touch_image.hpp"
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <deque>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

namespace hypermenu::icons {
using Byte=std::uint8_t;
constexpr int side=16, area=side*side;

struct Cube {
    std::array<int,3> palette{0x8f51ff,0xefdeff,0x291844};
    std::array<Byte,area> pixels{};
    bool operator==(Cube const&)const=default;
    bool empty()const{return std::none_of(pixels.begin(),pixels.end(),[](Byte i){return i!=0;});}
    std::vector<Byte> rgba(int scale=1)const{
        if(scale<1||scale>16)return {};
        int w=side*scale;
        std::vector<Byte> data(w*w*4);
        for(int y=0;y<w;++y)for(int x=0;x<w;++x){
            int index=pixels[(y/scale)*side+x/scale];
            if(index<1||index>3)continue;
            auto rgb=palette[index-1];
            int k=4*(y*w+x);
            data[k]=Byte(rgb>>16);data[k+1]=Byte(rgb>>8);data[k+2]=Byte(rgb);data[k+3]=255;
        }
        return data;
    }
};
inline Cube starter(){
    Cube c;
    for(int y=0;y<side;++y)for(int x=0;x<side;++x){
        int a=std::min(x,15-x),b=std::min(y,15-y);
        if(a+b<2)continue;
        c.pixels[y*side+x]=std::min(a,b)==0||a+b==2?3:std::min(a,b)==1?2:1;
        int d=std::abs(2*x-15);
        if(d<=9&&std::abs(2*y-13+d)<=2)c.pixels[y*side+x]=3;
        if(d<=9&&std::abs(2*y-21+d)<=2)c.pixels[y*side+x]=2;
    }
    return c;
}

// 9 RGB bytes + 64 packed pixel bytes + CRC-16/CCITT-FALSE. Exactly 120
// base32 symbols. Group the text so a profile post can wrap naturally.
using Payload=std::array<Byte,75>;
inline std::uint16_t check(Payload const& body){
    std::uint16_t v=0xffff;
    for(int i=0;i<73;++i){
        v^=std::uint16_t(body[i]<<8);
        for(int bit=0;bit<8;++bit)v=std::uint16_t((v<<1)^((v&0x8000)?0x1021:0));
    }
    return v;
}
constexpr std::string_view alphabet="ABCDEFGHIJKLMNOPQRSTUVWXYZ234567";
inline std::string encode(Cube const& c){
    Payload body{};
    for(int i=0;i<9;++i)body[i]=Byte(c.palette[i/3]>>(16-8*(i%3)));
    for(int i=0;i<area;++i)body[9+i/4]|=Byte((c.pixels[i]&3)<<(6-2*(i%4)));
    auto crc=check(body);
    body[73]=Byte(crc>>8);body[74]=Byte(crc);
    std::string out="HMI1";
    unsigned buffer=0;int bits=0,count=0;
    for(auto value:body){
        buffer=(buffer<<8)|value;bits+=8;
        while(bits>=5){
            if(count%12==0)out+=' ';
            bits-=5;
            out+=alphabet[(buffer>>bits)&31];++count;
        }
    }
    return out;
}
inline std::optional<Cube> decode(std::string_view input,bool allowBlank=false){
    if(input.size()<124||input.size()>256)return {};
    Payload body{};
    unsigned buffer=0;int bits=0,n=0,header=0;
    for(char c:input){
        if(c==' '||c=='\n'||c=='\r'||c=='\t')continue;
        if(c>='a'&&c<='z')c=char(c-'a'+'A');
        if(header<4){
            if(c!="HMI1"[header++])return {};
            continue;
        }
        auto value=alphabet.find(c);
        if(value==std::string_view::npos||n>=75)return {};
        buffer=(buffer<<5)|unsigned(value);bits+=5;
        if(bits>=8){bits-=8;body[n++]=Byte(buffer>>bits);}
    }
    if(n!=75||bits||check(body)!=((body[73]<<8)|body[74]))return {};
    Cube c;
    for(int i=0;i<3;++i)c.palette[i]=(body[3*i]<<16)|(body[3*i+1]<<8)|body[3*i+2];
    for(int i=0;i<area;++i)c.pixels[i]=(body[9+i/4]>>(6-2*(i%4)))&3;
    if(!allowBlank&&c.empty())return {};
    return c;
}

// Only profile posts already fetched by GD may establish a public design.
// A fresh first page invalidates a stale selection, including after deletion.
class Gallery {
    struct Entry {int account,comment;Cube cube;};
    std::deque<Entry> entries;
public:
    void clear(int account){
        std::erase_if(entries,[account](Entry const& e){return e.account==account;});
    }
    void read(int account,int author,int comment,std::string_view text,bool hidden){
        if(account<=0||comment<=0||hidden||(author!=0&&author!=account))return;
        for(auto& e:entries)if(e.account==account&&e.comment>=comment)return;
        auto cube=decode(text);
        if(!cube)return;
        clear(account);
        entries.push_back({account,comment,*cube});
        if(entries.size()>64)entries.pop_front();
    }
    Cube const* get(int account)const{
        for(auto& e:entries)if(e.account==account)return &e.cube;
        return nullptr;
    }
};

class Editor {
    std::deque<Cube> past,future;
    std::optional<Cube> before;
    int last=-1;
    static void keep(std::deque<Cube>& history,Cube const& design){
        if(history.size()>=32)history.pop_front();
        history.push_back(design);
    }
    void flood(int origin,Byte ink){
        Byte previous=cube.pixels[origin];
        if(previous==ink)return;
        std::array<int,area> q{};
        int head=0,end=0;
        auto add=[&](int index){
            if(cube.pixels[index]!=previous)return;
            cube.pixels[index]=ink;q[end++]=index;
        };
        add(origin);
        while(head<end){
            int k=q[head++];
            if(k%side>0)add(k-1);
            if(k%side<side-1)add(k+1);
            if(k>=side)add(k-side);
            if(k<area-side)add(k+side);
        }
    }
    void mark(int x,int y){
        auto set=[&](int k){
            if(fill)flood(k,ink);
            else cube.pixels[k]=ink;
        };
        set(y*side+x);
        if(mirror)set(y*side+side-1-x);
    }
public:
    Cube cube;
    Byte ink=1;
    bool mirror=false,fill=false;
    void cancel(){
        if(before)cube=*before;
        before.reset();last=-1;
    }
    bool finish(){
        last=-1;
        if(!before)return false;
        bool changed=*before!=cube;
        if(changed){keep(past,*before);future.clear();}
        before.reset();return changed;
    }
    bool replace(Cube const& next){
        if(before)return false;
        before=cube;cube=next;return finish();
    }
    bool rotate(){
        Cube next=cube;
        for(int y=0;y<side;++y)for(int x=0;x<side;++x)
            next.pixels[x*side+side-1-y]=cube.pixels[y*side+x];
        return replace(next);
    }
    bool undo(bool redo=false){
        if(before)return false;
        auto& from=redo?future:past;
        if(from.empty())return false;
        keep(redo?past:future,cube);cube=from.back();from.pop_back();return true;
    }
    bool point(int x,int y){
        if(x<0||y<0||x>=side||y>=side||ink>3){last=-1;return false;}
        if(last==y*side+x||(before&&fill))return false;
        if(!before)before=cube;
        int a=last<0?x:last%side,b=last<0?y:last/side;
        int dx=std::abs(x-a),dy=-std::abs(y-b),sx=x>a?1:-1,sy=y>b?1:-1,err=dx+dy;
        while(true){
            mark(a,b);
            if(a==x&&b==y)break;
            int e=2*err;
            if(e>=dy){err+=dy;a+=sx;}
            if(e<=dx){err+=dx;b+=sy;}
        }
        last=y*side+x;return true;
    }
};

// Average premultiplied source pixels, preserve the aspect ratio and then
// fit three editable inks to the occupied cells. No image bytes are shared.
inline std::optional<Cube> sample(TouchImage const& image){
    int w=image.width,h=image.height;
    if(w<1||h<1||w>1024||h>1024||image.pixels.size()!=std::size_t(w*h*4))return {};
    int span=std::max(w,h),fw=std::max(1,(w*side+span/2)/span),fh=std::max(1,(h*side+span/2)/span);
    using RGB=std::array<int,3>;
    std::array<RGB,area> cells{};
    std::array<RGB,3> inks{};
    Cube c;
    int first=-1;
    for(int y=0;y<fh;++y)for(int x=0;x<fw;++x){
        int x0=x*w/fw,x1=std::max(x0+1,(x+1)*w/fw);
        int y0=y*h/fh,y1=std::max(y0+1,(y+1)*h/fh);
        int index=(y+(side-fh)/2)*side+x+(side-fw)/2;
        RGB sum{};int alpha=0;
        for(int j=y0;j<y1;++j)for(int i=x0;i<x1;++i){
            auto p=&image.pixels[4*(j*w+i)];alpha+=p[3];
            for(int n=0;n<3;++n)sum[n]+=p[n]*p[3];
        }
        if(alpha<96*(x1-x0)*(y1-y0))continue;
        for(int n=0;n<3;++n)cells[index][n]=(sum[n]+alpha/2)/alpha;
        c.pixels[index]=1;
        if(first<0)first=index;
    }
    if(first<0)return {};
    auto distance=[](RGB a,RGB b){
        int d=0;for(int i=0;i<3;++i)d+=(a[i]-b[i])*(a[i]-b[i]);return d;
    };
    inks[0]=cells[first];
    for(int n=1;n<3;++n){
        int best=-1;
        for(int k=0;k<area;++k)if(c.pixels[k]){
            int d=distance(cells[k],inks[0]);
            if(n==2)d=std::min(d,distance(cells[k],inks[1]));
            if(d>best){best=d;inks[n]=cells[k];}
        }
    }
    for(int pass=0;pass<6;++pass){
        std::array<RGB,3> sums{};std::array<int,3> count{};
        for(int k=0;k<area;++k)if(c.pixels[k]){
            int i=0;
            for(int j=1;j<3;++j)if(distance(inks[j],cells[k])<distance(inks[i],cells[k]))i=j;
            c.pixels[k]=Byte(i+1);++count[i];
            for(int t=0;t<3;++t)sums[i][t]+=cells[k][t];
        }
        for(int i=0;i<3;++i)if(count[i]){
            for(int j=0;j<3;++j)inks[i][j]=sums[i][j]/count[i];
            c.palette[i]=(inks[i][0]<<16)|(inks[i][1]<<8)|inks[i][2];
        }
    }
    return c;
}
}
