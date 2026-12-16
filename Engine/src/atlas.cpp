// The viewer owns GDI+ and clears the destination before each dirty call.
// Geometry is in design pixels, Hit is in physical pixels. No input is consumed here.
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <objidl.h>
#include <gdiplus.h>
#include "atlas.hpp"

#include <algorithm>
#include <initializer_list>
#include <cmath>
#include <cstring>
#include <cwchar>
#include <limits>
#include <memory>
#include <utility>

namespace atlas {
namespace {
using namespace Gdiplus;
using std::wstring;
using std::vector;
using P = PointF;
using R = RectF;
using U = uint32_t;
constexpr float pi = 3.141592654f;
constexpr U ink=0x0d1c23, paper=0xf4eddc, gold=0xe1c187, jade=0x84e0ca,
            muted=0xa4bab9, vermilion=0xcc5038, charcoal=0x182b30;

bool finiteNumber(float v) { // Also under -ffast-math.
    U bits;
    std::memcpy(&bits,&v,sizeof(bits));
    return (bits & 0x7f800000u) != 0x7f800000u;
}
float valid(float v) { return finiteNumber(v) ? v : 0.f; }
float clamp(float f,float lo,float hi){return std::max(lo,std::min(hi,f));}
int px(float f){return int(std::lround(f));}
float right(R a){return a.X+a.Width;}
float bottom(R a){return a.Y+a.Height;}
R grow(R r,float n){return {r.X-n,r.Y-n,r.Width+2*n,r.Height+2*n};}
R square(P c,float r){return {c.X-r,c.Y-r,2*r,2*r};}
bool touches(R a,R b){
    return a.X<right(b) && right(a)>b.X && a.Y<bottom(b) && bottom(a)>b.Y;
}
bool inside(R a,R r){
    return r.X>=a.X && r.Y>=a.Y && right(r)<=right(a) && bottom(r)<=bottom(a);
}
Color dye(U rgb,int a=255){return Color((U(a)<<24)|(rgb & 0xffffff));}
const Site* at(const State& s,int i){
    return s.sites && i>=0 && size_t(i)<s.sites->size()? &(*s.sites)[i] : nullptr;
}
wstring idText(const Site& site){
    if(site.id.empty())return L"";
    wchar_t out[32]={};
    int n=MultiByteToWideChar(CP_UTF8,MB_ERR_INVALID_CHARS,site.id.data(),
                              int(std::min<size_t>(site.id.size(),31)),out,31);
    return n>0 ? wstring(out,n) : L"";
}
wstring title(const Site& site){return site.name.empty()?idText(site):site.name;}
wstring number(float v,int decimals=0){
    if(!finiteNumber(v) || std::abs(v)>1.e9f)return L"—";
    wchar_t buf[48]={};
    if(std::abs(v)<(decimals?.05f:.5f))v=0;
    std::swprintf(buf,48,L"%.*f",decimals,double(v));
    return buf;
}
wstring metres(float v){return std::abs(v)>=1000 ? number(v*.001f,1)+L" km" : number(v)+L" m";}
int bearing(float rad){
    int deg=px(std::fmod(valid(rad),2*pi)*180/pi);
    return (deg%360+360)%360;
}
const wchar_t* compass(int deg){
    static const wchar_t* const words[]={L"北",L"东北",L"东",L"东南",L"南",L"西南",L"西",L"西北"};
    return words[((deg+22)/45)%8];
}
wstring quality(int n){
    static const wchar_t* const levels[]={L"轻盈",L"流畅",L"精细",L"电影"};
    return wstring(L"画质  ")+levels[std::clamp(n,0,3)];
}

// The only persistent objects below are CPU pixel buffers, numbers and rectangles.
// In particular, no GDI+ object survives the host's GdiplusShutdown.
struct Hash {
    uint64_t h=14695981039346656037ull;
    void bytes(const void* data,size_t size){
        const auto* p=static_cast<const unsigned char*>(data);
        while(size--)h=(h^*p++)*1099511628211ull;
    }
    template<class T> void add(T v){bytes(&v,sizeof(v));}
    void add(const wstring& w){add(w.size());bytes(w.data(),w.size()*sizeof(wchar_t));}
    void add(const std::string& w){add(w.size());bytes(w.data(),w.size());}
};
enum Type {Face,Heading,Digits};
const wchar_t* fontName(Type type){
    static const wchar_t* const choices[][5]={
        {L"Microsoft YaHei UI",L"Microsoft YaHei",L"DengXian",L"SimSun",L"Segoe UI"},
        {L"Source Han Serif SC",L"SimSun",L"Microsoft YaHei UI",L"Yu Mincho",L"Segoe UI"},
        {L"Segoe UI",L"Arial",L"Tahoma",L"Microsoft YaHei",L"Segoe UI"}
    };
    static thread_local const wchar_t* selected[3]={};
    if(!selected[type]){
        selected[type]=choices[type][4];
        for(auto name:choices[type]){
            FontFamily f(name);
            if(f.IsAvailable() && f.IsStyleAvailable(FontStyleRegular)){selected[type]=name;break;}
        }
    }
    return selected[type];
}

struct Canvas {
    Bitmap bitmap;
    Graphics g;
    struct Entry {float size;Type kind;std::unique_ptr<Font> f;};
    vector<Entry> fonts;
    Canvas(int w,int h,U* bits,float scale)
        :bitmap(w,h,4*w,PixelFormat32bppPARGB,reinterpret_cast<BYTE*>(bits)),g(&bitmap){
        g.SetPageUnit(UnitPixel);
        g.SetCompositingMode(CompositingModeSourceOver);
        g.SetSmoothingMode(SmoothingModeAntiAlias);
        g.SetTextRenderingHint(TextRenderingHintAntiAliasGridFit);
        g.ScaleTransform(scale,scale);
    }
    const Font* font(float size,Type type){
        for(auto& i:fonts)if(i.size==size && i.kind==type)return i.f.get();
        auto f=std::make_unique<Font>(fontName(type),size,FontStyleRegular,UnitPixel);
        if(!f->IsAvailable())f=std::make_unique<Font>(FontFamily::GenericSansSerif(),size,FontStyleRegular,UnitPixel);
        fonts.push_back({size,type,std::move(f)});
        return fonts.back().f.get();
    }
    void box(R r,U rgb,int alpha=255){
        if(r.Width<=0 || r.Height<=0)return;
        SolidBrush brush(dye(rgb,alpha));
        g.FillRectangle(&brush,r);
    }
    void wash(R r,U first,int a,U last,int b,float angle=90.f){
        LinearGradientBrush brush(r,dye(first,a),dye(last,b),angle);
        g.FillRectangle(&brush,r);
    }
    void frame(R r,U rgb,int a,float width=1){
        Pen pen(dye(rgb,a),width);
        g.DrawRectangle(&pen,r);
    }
    void line(float x,float y,float u,float v,U rgb,int alpha=255,float width=1){
        Pen pen(dye(rgb,alpha),width);
        g.DrawLine(&pen,x,y,u,v);
    }
    void disk(P p,float r,U rgb,int alpha=255){
        SolidBrush brush(dye(rgb,alpha));
        g.FillEllipse(&brush,square(p,r));
    }
    void ring(P p,float r,U rgb,int alpha,float width=1){
        Pen pen(dye(rgb,alpha),width);
        g.DrawEllipse(&pen,square(p,r));
    }
    void poly(std::initializer_list<P> points,U rgb,int alpha=255){
        SolidBrush brush(dye(rgb,alpha));
        g.FillPolygon(&brush,points.begin(),int(points.size()));
    }
    void gem(P p,float r,U rgb,int alpha=255){
        poly({{p.X,p.Y-r},{p.X+r,p.Y},{p.X,p.Y+r},{p.X-r,p.Y}},rgb,alpha);
    }
    void text(const wstring& value,R r,float size,U rgb,StringAlignment align=StringAlignmentNear,
              Type face=Face,int a=255){
        if(value.empty() || r.Width<=0 || r.Height<=0)return;
        SolidBrush brush(dye(rgb,a));
        StringFormat fmt;
        fmt.SetFormatFlags(StringFormatFlagsNoWrap);
        fmt.SetAlignment(align);
        fmt.SetLineAlignment(StringAlignmentCenter);
        fmt.SetTrimming(StringTrimmingEllipsisCharacter);
        g.DrawString(value.data(),int(value.size()),font(size,face),r,&fmt,&brush);
    }
    float measure(const wstring& value,float size,Type type=Face){
        R r;
        StringFormat fmt;
        fmt.SetFormatFlags(StringFormatFlagsNoWrap);
        if(g.MeasureString(value.data(),int(value.size()),font(size,type),P(0,0),&fmt,&r)!=Ok)
            return size*(float(value.size())+.6f);
        return r.Width;
    }
};

// Repaint bounded transparent sprites on changes only. The destination may be
// a different, newly cleared upload surface every time, so always composite.
struct Layer {
    int w=0,h=0;
    float scale=0;
    uint64_t key=0;
    vector<U> bits;
    template<class Paint>
    void render(float width,float height,float z,uint64_t id,Paint paint){
        int x=std::max(1,int(std::ceil(width*z))),y=std::max(1,int(std::ceil(height*z)));
        if(w==x && h==y && scale==z && key==id && !bits.empty())return;
        w=x;h=y;scale=z;key=id;
        bits.assign(size_t(w)*h,0);
        Canvas c(w,h,bits.data(),z);
        paint(c);
    }
    void put(const State& s,U* target,int left,int top,bool over=false)const{
        int lo=std::max(0,-left),hi=std::min(w,s.w-left);
        if(lo>=hi)return;
        for(int y=std::max(0,-top);y<std::min(h,s.h-top);++y){
            U* dst=target+size_t(y+top)*s.w+(left+lo);
            const U* src=bits.data()+size_t(y)*w+lo;
            if(!over){std::memcpy(dst,src,size_t(hi-lo)*4);continue;}
            for(int i=0;i<hi-lo;++i){
                const U p=src[i],a=p>>24;
                if(!a)continue;
                if(a==255){dst[i]=p;continue;}
                // Both buffers already hold premultiplied BGRA.
                const U q=dst[i],m=255-a;
                U v=p;
                for(int shift=0;shift<32;shift+=8)
                    v+=((((q>>shift)&255)*m+127)/255)<<shift;
                dst[i]=v;
            }
        }
    }
};

constexpr auto middle=StringAlignmentCenter;
constexpr auto endText=StringAlignmentFar;
void emblem(Canvas& c,P p,float radius,U rgb){
    // A six-petal compass seal, drawn without a symbol font.
    for(int i=0;i<6;++i){
        float a=i*pi/3,dx=std::sin(a)*radius,dy=-std::cos(a)*radius;
        c.poly({{p.X+dx*.18f,p.Y+dy*.18f},
                {p.X+dx*.62f-dy*.20f,p.Y+dy*.62f+dx*.20f},
                {p.X+dx,p.Y+dy},
                {p.X+dx*.62f+dy*.20f,p.Y+dy*.62f-dx*.20f}},rgb);
    }
    c.disk(p,radius*.12f,rgb);
}
void northRose(Canvas& c,P p){
    c.ring(p,12,gold,124,.8f);
    c.line(p.X-16,p.Y,p.X+16,p.Y,gold,140);
    c.poly({{p.X,p.Y-17},{p.X+4,p.Y+6},{p.X,p.Y+2},{p.X-4,p.Y+6}},paper);
    c.poly({{p.X,p.Y+13},{p.X-2,p.Y+5},{p.X+2,p.Y+5}},gold);
    c.text(L"北",{p.X-39,p.Y-10,21,20},12,gold,middle);
}
void arrow(Canvas& c,P p,float radius,float angle,U rgb){
    float dx=std::sin(angle)*radius,dy=-std::cos(angle)*radius;
    auto point=[&](float f,float r){return P(p.X+dx*f-dy*r,p.Y+dy*f+dx*r);};
    c.poly({point(1.2f,0),point(-.82f,.85f),point(-.45f,0),point(-.82f,-.85f)},ink);
    c.poly({point(1,0),point(-.68f,.65f),point(-.35f,0),point(-.68f,-.65f)},rgb);
}
void keycap(Canvas& c,float x,float y,float w,const wstring& key){
    c.box({x,y-11,w,22},paper,13);
    c.frame({x+.5f,y-10.5f,w-1,21},paper,91,.8f);
    c.text(key,{x-1,y-11,w+2,21},12.5f,paper,middle);
}

struct Projection {
    R area{};
    double x=0,y=0,k=1;
    P point(float east,float north)const{
        return {area.X+area.Width*.5f+float((east-x)*k),
                area.Y+area.Height*.5f-float((north-y)*k)};
    }
};

Projection project(const State& s,R plot){
    double xmin=1.e30,xmax=-1.e30,ymin=1.e30,ymax=-1.e30;
    auto add=[&](float x,float y){
        if(!finiteNumber(x) || !finiteNumber(y))return;
        xmin=std::min(xmin,double(x));xmax=std::max(xmax,double(x));
        ymin=std::min(ymin,double(y));ymax=std::max(ymax,double(y));
    };
    if(s.sites)for(auto& site:*s.sites)if(site.main)add(site.x,site.y);
    if(s.roads)for(auto& road:*s.roads)
        for(size_t i=1;i<road.xy.size();i+=2)add(road.xy[i-1],road.xy[i]);
    if(xmin>xmax){xmin=ymin=-500;xmax=ymax=500;}
    return {plot,(xmin+xmax)*.5,(ymin+ymax)*.5,
        std::min((plot.Width-106.)/std::max(400.,xmax-xmin),
                 (plot.Height-46.)/std::max(400.,ymax-ymin))};
}

void reliefPlate(Canvas& c,const Projection& map,const Relief* terrain){
    if(!terrain||terrain->cells.empty())return;
    auto r=map.area;
    const int nx=px(r.Width*1.5f),ny=px(r.Height*1.5f);
    struct ShadeCache {int w=0,h=0;vector<U> pixels;};
    static thread_local ShadeCache memory;
    if(nx!=memory.w||ny!=memory.h){
        memory.w=nx;memory.h=ny;memory.pixels.resize(size_t(nx)*ny);
        for(int j=0;j<ny;j++)for(int i=0;i<nx;i++){
            float a=float(map.x)+(i+.5f-nx*.5f)/float(map.k*1.5f);
            float b=float(map.y)-(j+.5f-ny*.5f)/float(map.k*1.5f);
            auto probe=[&](float u,float v){return terrain->sample(a+u,b+v);};
            float z=probe(0,0);
            if(z< -400){memory.pixels[j*nx+i]=0;continue;}
            float dx=(probe(-22,0)-probe(22,0))*.0227f;
            float dy=(probe(0,-22)-probe(0,22))*.0227f;
            float illumination=(.69f-.38f*dx+.61f*dy)/std::sqrt(1+dx*dx+dy*dy);
            float lift=clamp(z/1670.f,0.f,1.f);
            float contour=std::abs(std::remainder(z,140.f))<5.f&&z>60.f?.18f:0.f;
            float light=clamp((illumination-.54f)*.92f+lift*.71f+contour,-.46f,1.f);
            int rr=px(23+light*52+lift*19),gg=px(53+light*65+lift*10),bb=px(57+light*54);
            memory.pixels[j*nx+i]=0xdf000000u|(std::max(3,rr)<<16)|(std::max(5,gg)<<8)|std::max(3,bb);
        }
    }
    Bitmap bitmap(nx,ny,nx*4,PixelFormat32bppPARGB,(BYTE*)memory.pixels.data());
    c.g.DrawImage(&bitmap,r.X,r.Y,r.Width,r.Height);
}
void mapGrid(Canvas& c,const Projection& map){
    R r=map.area;
    auto center=map.point(0,0);
    double target=50./map.k;
    double mag=std::pow(10.,std::floor(std::log10(target)));
    double step=mag*(target/mag<=1 ? 1 : target/mag<=2 ? 2 : target/mag<=5 ? 5 : 10);
    float d=float(step*map.k);
    auto save=c.g.Save();
    c.g.SetClip(r,CombineModeIntersect);
    float firstX=r.X+float(std::fmod(double(center.X-r.X),d));
    float firstY=r.Y+float(std::fmod(double(center.Y-r.Y),d));
    for(float x=firstX;x<=right(r);x+=d){
        c.line(x,r.Y,x,bottom(r),muted,34,.65f);
        for(float y=firstY;y<=bottom(r);y+=d){
            c.line(x-2,y,x+2,y,muted,60,.9f);
            c.line(x,y-2,x,y+2,muted,60,.9f);
        }
    }
    for(float y=firstY;y<=bottom(r);y+=d)c.line(r.X,y,right(r),y,muted,34,.65f);
    if(inside(r,square(center,1))){
        c.line(center.X,r.Y,center.X,bottom(r),jade,49);
        c.line(r.X,center.Y,right(r),center.Y,jade,49);
        for(int i=1;i<=5;++i)c.ring(center,i*d,jade,27,.8f);
    }
    c.g.Restore(save);
    // The scale is one exact division of the north-up metric grid.
    float u=right(r)-68-d,v=r.Y-25;
    c.line(u,v,u+d,v,gold,210,1.2f);
    for(int i=0;i<=4;++i)c.line(u+i*d*.25f,v-(i%2?3.f:5.f),u+i*d*.25f,v,gold,215);
    c.text(metres(float(step)),{u-10,v-24,d+20,17},12.5f,gold,middle,Digits);
}

void roads(Canvas& c,const State& s,const Projection& map){
    if(!s.roads)return;
    auto save=c.g.Save();
    c.g.SetClip(map.area,CombineModeIntersect);
    vector<P> path;
    path.reserve(1024);
    Pen border(dye(0x07171d,236),4.2f),core(dye(0xe7c998,223),1.7f);
    border.SetLineJoin(LineJoinRound);
    core.SetLineJoin(LineJoinRound);
    for(auto& road:*s.roads){
        P tail{};
        auto flush=[&]{
            if(path.empty())return;
            if(tail.X!=path.back().X || tail.Y!=path.back().Y)path.push_back(tail);
            if(path.size()>=2){
                c.g.DrawLines(&border,path.data(),int(path.size()));
                c.g.DrawLines(&core,path.data(),int(path.size()));
            }
            path.clear();
        };
        for(size_t j=1;j<road.xy.size();j+=2){
            float a=road.xy[j-1],b=road.xy[j];
            if(!finiteNumber(a) || !finiteNumber(b)){flush();continue;}
            tail=map.point(a,b);
            if(!path.empty()){
                float dx=tail.X-path.back().X,dy=tail.Y-path.back().Y;
                if(dx*dx+dy*dy<.23f)continue;
            }
            path.push_back(tail);
        }
        flush();
    }
    c.g.Restore(save);
}

struct Board {
    vector<Hit> hit;
    Projection map;
    float scale=1;
    int ox=0,oy=0;
    void target(R rect,int index){
        // x1/y1 are the outer edges. Rectangles also have a gutter for inclusive callers.
        int x=px(rect.X*scale),y=px(rect.Y*scale),a=px(right(rect)*scale),b=px(bottom(rect)*scale);
        if(a>x && b>y)hit.push_back({ox+x,oy+y,ox+a,oy+b,index});
    }
};
// A callout is cheap to move but confusing when it goes through another
// station or another callout. Score these conflicts before drawing any type.
bool through(P a,P b,R r){
    float first=0,last=1;
    auto cut=[&](float x,float d,float low,float high){
        if(std::abs(d)<.0001f)return x>=low && x<=high;
        float u=(low-x)/d,v=(high-x)/d;
        first=std::max(first,std::min(u,v));
        last=std::min(last,std::max(u,v));
        return first<=last;
    };
    return cut(a.X,b.X-a.X,r.X,right(r)) && cut(a.Y,b.Y-a.Y,r.Y,bottom(r));
}
bool crosses(P a,P b,P c,P d){
    auto side=[](P p,P q,P r){return (q.X-p.X)*(r.Y-p.Y)-(q.Y-p.Y)*(r.X-p.X);};
    return side(a,b,c)*side(a,b,d)<0 && side(c,d,a)*side(c,d,b)<0;
}
P leader(P p,R r){return {clamp(p.X,r.X,right(r)),clamp(p.Y,r.Y,bottom(r))};}

struct Station {
    int id;
    P real,mark;
    R label{},target{};
    float font;
    wstring name;
    float room=10.f;
};
bool vacant(const vector<R>& used,R plot,R r){
    if(!inside(plot,r))return false;
    for(auto other:used)if(touches(other,r))return false;
    return true;
}
void stations(Canvas& c,const State& s,Board& b,const vector<int>& main){
    R plot=b.map.area;
    vector<R> used;
    vector<Station> marks;
    // Keep the exact station centres as hit targets, even in the village cluster.
    // Only coincident (under 7 design pixels) sites need a displaced marker.
    for(int i:main){
        const auto& site=(*s.sites)[i];
        if(!finiteNumber(site.x) || !finiteNumber(site.y))continue;
        P pt=b.map.point(site.x,site.y),mark=pt;
        auto clear=[&](P q){
            for(auto& m:marks)
                if(std::max(std::abs(q.X-m.mark.X),std::abs(q.Y-m.mark.Y))<7.f)return false;
            return true;
        };
        if(!clear(pt)){
            bool found=false;
            for(int ring=1;ring<=10 && !found;++ring)for(int n=0;n<12;++n){
                float a=2*pi*n/12+ring*.23f;
                mark=P(pt.X+ring*18*std::cos(a),pt.Y+ring*18*std::sin(a));
                if(inside(plot,square(mark,10)) && clear(mark)){found=true;break;}
            }
            if(!found)continue;
        }
        used.push_back(square(mark,11));
        marks.push_back({i,pt,mark,{},{},i>=27?13.f:15.f,title(site)});
    }
    // Split each shared hit strip at the midpoint of its longer axis. Leave
    // a physical gutter so inclusive and half-open host tests agree at edges.
    for(auto& m:marks){
        float left=m.mark.X-10,top=m.mark.Y-10,x2=left+20,y2=top+20;
        for(auto& n:marks)if(m.id!=n.id){
            float dx=n.mark.X-m.mark.X,dy=n.mark.Y-m.mark.Y;
            if(std::abs(dx)>=std::abs(dy)){
                float mid=m.mark.X+dx*.5f;
                if(dx<0)left=std::max(left,mid+.8f);
                else x2=std::min(x2,mid-.8f);
            }else{
                float mid=m.mark.Y+dy*.5f;
                if(dy<0)top=std::max(top,mid+.8f);
                else y2=std::min(y2,mid-.8f);
            }
        }
        m.target=R(left,top,x2-left,y2-top);
        m.room=std::min({m.mark.X-left,m.mark.Y-top,x2-m.mark.X,y2-m.mark.Y});
    }
    // A stable order keeps labels from moving when the user changes selection.
    for(auto& m:marks){
        float w=clamp(std::ceil(c.measure(m.name,m.font))+10,38.f,164.f);
        float h=m.font+9;
        float sign=m.mark.X>plot.X+plot.Width*.5f?1.f:-1.f;
        float up=m.mark.Y<plot.Y+plot.Height*.5f?-1.f:1.f;
        // In a cluster favour the outward side of each dot. This keeps the
        // names of the temple, its approach and the village visually separate.
        float fx=0,fy=0;
        for(auto& n:marks){
            float dx=m.mark.X-n.mark.X,dy=m.mark.Y-n.mark.Y;
            if(dx*dx+dy*dy<55.f*55.f){fx+=dx;fy+=dy;}
        }
        float outward=std::hypot(fx,fy);
        float bestCost=std::numeric_limits<float>::max();
        for(int tier=0;tier<9;++tier){
            float gap=14.f+12*tier;
            if(gap>bestCost)break;
            auto place=[&](float x,float y){
                R r(x,y,w,h);
                if(!vacant(used,plot,grow(r,1.5f)))return;
                P endpoint=leader(m.mark,r);
                float dx=endpoint.X-m.mark.X,dy=endpoint.Y-m.mark.Y;
                float cost=std::hypot(dx,dy);
                if(outward>1 && cost>0)cost+=18*(1-(dx*fx+dy*fy)/(outward*cost));
                if((x+w*.5f-m.mark.X)*sign<0)cost+=5;
                if(cost>=bestCost)return;
                for(auto& n:marks)if(n.id!=m.id){
                    if(through(m.mark,endpoint,square(n.mark,std::min(7.f,n.room))))cost+=250;
                    if(n.label.Width<=0)continue;
                    P tip=leader(n.mark,n.label);
                    if(through(m.mark,endpoint,n.label) || through(n.mark,tip,r))cost+=220;
                    if(crosses(m.mark,endpoint,n.mark,tip))cost+=125;
                }
                if(cost<bestCost){bestCost=cost;m.label=r;}
            };
            for(float side:{sign,-sign}){
                float x=m.mark.X+(side>0?gap:-gap-w);
                place(x,m.mark.Y-h*.5f);
                for(float v:{up,-up})for(float dy:{h*.85f+12*tier,h*1.25f,h*1.92f})
                    place(x,m.mark.Y-h*.5f+v*dy);
            }
            for(float v:{up,-up})
                place(m.mark.X-w*.5f,m.mark.Y+(v<0?-gap-h:gap));
        }
        if(m.label.Width<=0){
            // Pathological stacks (for example, several centres with the same XY).
            float score=std::numeric_limits<float>::max();
            for(float y=plot.Y+3;y<bottom(plot)-h;y+=8)
                for(float x=plot.X+3;x<right(plot)-w;x+=12){
                    R r(x,y,w,h);
                    float d=std::hypot(x+w*.5f-m.mark.X,y+h*.5f-m.mark.Y);
                    if(d<score && vacant(used,plot,grow(r,1.5f))){score=d;m.label=r;}
                }
        }
        if(m.label.Width>0)used.push_back(grow(m.label,1.5f));
    }
    for(auto& m:marks){
        auto p=m.mark;
        U color=m.id==s.selection?gold:muted;
        if(p.X!=m.real.X || p.Y!=m.real.Y){
            c.line(m.real.X,m.real.Y,p.X,p.Y,color,179,.95f);
            c.disk(m.real,1.8f,color);
        }
        if(m.label.Width>0){
            P tip=leader(p,m.label);
            c.line(p.X,p.Y,tip.X,tip.Y,color,170,.95f);
        }
    }
    for(auto& m:marks){
        auto p=m.mark;
        bool selected=m.id==s.selection,current=m.id==s.current;
        U base=current?jade:gold;
        float room=m.room;
        float radius=std::min(6.f,room-.45f);
        c.disk(p,radius+.7f,ink);
        if(selected){
            c.disk(p,room-.2f,vermilion);
            c.ring(p,room-1,paper,245);
            if(room>=5)c.gem(p,room*.3f,paper);
        }else if(m.id>=27){
            c.gem(p,radius,base);
            if(radius>3)c.gem(p,radius*.5f,ink);
        }else{
            if(radius>4)c.ring(p,radius-.7f,base,236,1.35f);
            c.disk(p,std::min(2.7f,radius),base);
        }
        b.target(m.target,m.id);
        if(m.label.Width<=0)continue;
        R r=m.label;
        c.box(r,selected?vermilion:0x0c2229,selected?253:218);
        if(current && !selected)c.frame(r,jade,132,.9f);
        c.text(m.name,r,m.font,selected?0xfff8e6:current?jade:m.id>=27?gold:paper,middle);
        b.target(r,m.id);
    }
}

void sheet(Canvas& c,const State& s,Board& b,float w,float h){
    vector<int> main,other;
    if(s.sites)for(size_t i=0;i<s.sites->size();++i)
        ((*s.sites)[i].main?main:other).push_back(int(i));

    const float foot=h-(s.help?91.f:56.f),split=std::round(w*.52f);
    c.wash({0,0,w,h},0x14262d,247,0x101a22,248,35);
    c.frame({.5f,.5f,w-1,h-1},gold,137);
    // The chart is bounded, the rest of the frame remains transparent.
    R plate(16,16,split-27,foot-26);
    c.wash(plate,0x23424a,215,0x10272f,237,72);
    c.frame(plate,gold,63,.85f);
    for(float x:{plate.X,right(plate)})for(float y:{plate.Y,bottom(plate)}){
        c.line(x,y,x+(x==plate.X?13.f:-13.f),y,gold,182,1.25f);
        c.line(x,y,x,y+(y==plate.Y?13.f:-13.f),gold,182,1.25f);
    }
    c.box({34,30,30,30},vermilion);
    emblem(c,{49,45},12,0xffefcc);
    c.text(L"幻想乡舆图",{75,22,154,45},26,paper,StringAlignmentNear,Heading);
    if(s.sites && s.sites->size()>27){
        c.line(236,36,236,54,gold,103);
        c.text(L"27 景   ·   "+std::to_wstring(s.sites->size()-27)+L" 通道",
               {248,31,145,29},13,muted);
    }
    northRose(c,{right(plate)-31,45});
    R chart(plate.X+13,plate.Y+59,plate.Width-26,plate.Height-139);
    b.map=project(s,chart);
    reliefPlate(c,b.map,s.relief);
    mapGrid(c,b.map);
    roads(c,s,b.map);
    stations(c,s,b,main);
    if(main.empty())c.text(L"暂无主世界坐标",chart,17,muted,middle);

    float y=bottom(plate)-73;
    c.line(plate.X+14,y,right(plate)-14,y,gold,80);
    if(auto site=at(s,s.selection)){
        float x=plate.X+17;
        c.text(title(*site),{x,y+4,plate.Width-236,36},22,paper,StringAlignmentNear,Heading);
        int stars=std::clamp(site->stars,0,5);
        for(int i=0;i<stars;++i){
            float sx=right(plate)-23-(stars-1-i)*14;
            c.gem({sx,y+21},4.5f,gold);
            c.gem({sx,y+21},2,0x3e4440);
        }
        if(!stars)c.text(site->main?L"主世界":L"异境",{right(plate)-145,y+6,127,29},13,muted,endText);
        wstring desc=site->main?L"东  ":L"本地  X  ";
        desc+=number(site->x)+(site->main?L" m     北  ":L" m     Y  ")+number(site->y)+
              L" m     Z  "+number(site->z)+L" m";
        c.text(desc,{x,y+38,plate.Width-193,24},13.5f,muted);
    }

    // Columns are filled top-to-bottom in original site order within each domain.
    // The hit always carries the original index (including physical corridors).
    float x0=split+13,x1=w-25,gap=13;
    float col=(x1-x0-gap)*.5f;
    int count=int((main.size()+1)/2+(other.size()+1)/2);
    float pitch=(foot-18-9-2*34-12)/std::max(count,1);
    float rowFont=clamp(pitch*.52f,12.f,16.5f);
    auto group=[&](const vector<int>& ids,float top,const wchar_t* caption,const wchar_t* kind){
        int rows=int((ids.size()+1)/2);
        float ry=top+34;
        c.gem({x0+6,top+14},5,gold);
        c.gem({x0+6,top+14},2.2f,ink);
        c.text(caption,{x0+17,top-3,120,33},19.5f,paper,StringAlignmentNear,Heading);
        c.line(x0+100,top+14,x1-133,top+14,gold,81);
        c.text(wstring(kind)+L"   "+std::to_wstring(ids.size()),
               {x1-140,top-2,140,30},12.5f,muted,endText);
        for(int i=0;i<int(ids.size());++i){
            int j=ids[i],column=i/rows,row=i%rows;
            auto& site=(*s.sites)[j];
            bool pick=s.selection==j,here=s.current==j;
            R r(x0+column*(col+gap),ry+row*pitch+1.2f,col,pitch-2.4f);
            if(pick){
                c.wash(r,0xf3ead5,255,0xe2d5b9,255,6);
                c.box({r.X,r.Y,4,r.Height},vermilion);
            }else{
                if(here)c.box(r,jade,22);
                c.line(r.X+2,bottom(r)+.8f,right(r)-2,bottom(r)+.8f,muted,32,.8f);
            }
            c.text(idText(site),{r.X+5,r.Y,40,r.Height},12.5f,
                   pick?0x924432:here?jade:j>=27?gold:muted,middle,Digits);
            R name(r.X+47,r.Y,col-73,r.Height);
            float size=rowFont;
            if(site.name.size()>9)size=std::min(size,(name.Width-7)/float(std::min<size_t>(site.name.size(),13)));
            c.text(title(site),name,std::max(12.f,size),pick?charcoal:here?jade:paper);
            P atEnd(right(r)-14,r.Y+r.Height*.5f);
            if(here)arrow(c,atEnd,6.4f,.64f,pick?0x2c7a70:jade);
            else if(pick)c.gem(atEnd,4.6f,vermilion);
            else if(j>=27 && site.main)c.gem(atEnd,3.8f,gold,186);
            b.target(r,j);
        }
        return ry+pitch*rows;
    };
    float y2=group(main,18,L"主世界",L"聚落与通道");
    group(other,y2+12,L"异境",L"独立地域");
    c.line(21,foot,w-21,foot,gold,83);
    float cy=foot+25;
    auto key=[&](float x,float cap,const wchar_t* name,const wchar_t* desc,float span){
        keycap(c,x,cy,cap,name);
        c.text(desc,{x+cap+6,cy-13,span,26},14,paper);
    };
    key(27,40,L"Tab",L"舆图",54);
    key(126,58,L"Enter",L"前往",52);
    key(248,50,L"右键",L"飞到图上",84);
    key(412,106,L"Shift + Enter",L"标记目的地",106);
    key(646,38,L"Esc",L"收起",56);
    if(s.help){
        cy+=36;
        key(27,62,L"WASD",L"飞行",56);
        key(151,70,L"鼠标拖动",L"观察",54);
        key(284,84,L"空格 / Ctrl",L"升降",52);
        key(429,43,L"滚轮",L"调速",55);
        key(535,48,L"Shift",L"加速",50);
        key(646,28,L"R",L"复位",50);
        key(745,28,L"C",L"精选机位",85);
        key(872,28,L"M",L"隐藏",54);
        key(969,28,L"P",L"统计",52);
        key(1066,28,L"F",L"画质",54);
    }
}

uint64_t menuID(const State& s){
    Hash d;
    d.add(s.w);d.add(s.h);d.add(s.current);d.add(s.selection);d.add(s.help);
    d.add(s.sites?s.sites->size():size_t(0));
    if(s.sites)for(auto& p:*s.sites){
        d.add(p.id);d.add(p.name);d.add(p.x);d.add(p.y);d.add(p.z);d.add(p.main);d.add(p.stars);
    }
    if(s.roads)for(auto& r:*s.roads){
        d.add(r.xy.size());
        d.bytes(r.xy.data(),r.xy.size()*sizeof(float));
    }
    return d.h;
}

struct Store {
    Board board;
    Layer panel,marker,distance,bar,hud,help,stats,notice;
};

void location(Store& store,const State& s,U* pixels){
    auto& b=store.board;
    auto& m=b.map;
    auto me=at(s,s.current);
    auto selected=at(s,s.selection);
    bool onMap=me && me->main && finiteNumber(s.x) && finiteNumber(s.y);
    bool outside=false;
    int deg=bearing(s.yaw);
    if(onMap){
        auto pt=m.point(s.x,s.y);
        R r=grow(m.area,-10);
        float dx=pt.X-(r.X+r.Width*.5f),dy=pt.Y-(r.Y+r.Height*.5f);
        float factor=std::max(std::abs(dx)/(r.Width*.5f),std::abs(dy)/(r.Height*.5f));
        if(factor>1){
            outside=true;
            pt={r.X+r.Width*.5f+dx/factor,r.Y+r.Height*.5f+dy/factor};
        }
        Hash key;
        key.add(deg);key.add(outside);
        store.marker.render(68,68,b.scale,key.h,[&](Canvas& c){
            P center(34,34);
            SolidBrush light(dye(jade,60));
            c.g.FillPie(&light,square(center,29),float(deg-114),48.f);
            c.ring(center,10.5f,ink,230,3.5f);
            c.ring(center,10.5f,outside?gold:jade,248,1.2f);
            arrow(c,center,9.f,deg*pi/180.f,jade);
        });
        store.marker.put(s,pixels,b.ox+px((pt.X-34)*b.scale),b.oy+px((pt.Y-34)*b.scale),true);
    }
    wstring val;
    if(selected){
        if(!onMap)val=me ? L"镜头位于异境" : L"";
        else if(outside)val=L"镜头在图外";
        else if(!selected->main)val=L"独立坐标";
        else val=L"平距  "+metres(std::hypot(selected->x-s.x,selected->y-s.y));
    }
    if(!val.empty()){
        Hash key;key.add(val);
        store.distance.render(159,25,b.scale,key.h,[&](Canvas& c){
            c.text(val,{0,0,157,24},13.5f,jade,endText);
        });
        store.distance.put(s,pixels,b.ox+px((right(m.area)-161)*b.scale),
                           b.oy+px((bottom(m.area)+45)*b.scale),true);
    }
}

wstring performance(const Metrics& m){
    return number(m.fps)+L" FPS    GPU "+number(m.ms,1)+L" ms    "+
           (m.temp>0?std::to_wstring(m.temp)+L" °C    ":L"")+quality(m.quality)+L"    "+std::to_wstring(m.internalX)+L"×"+std::to_wstring(m.internalY);
}
wstring loading(const State& s){
    if(!s.notice.empty())return s.busy ? L"正在前往 "+s.notice : s.notice;
    if(s.busy && at(s,s.selection))return L"正在前往 "+title(*at(s,s.selection));
    return L"载入景物";
}

void menu(Store& store,const State& s,U* pixels,float scale,vector<Hit>& hits){
    float w=std::min(1410.f,s.w/scale-80),h=std::min(858.f,s.h/scale-52);
    auto& b=store.board;
    store.panel.render(w,h,scale,menuID(s),[&](Canvas& c){
        b.hit.clear();
        b.scale=scale;
        b.ox=(s.w-store.panel.w)/2;
        b.oy=(s.h-store.panel.h)/2;
        sheet(c,s,b,w,h);
    });
    store.panel.put(s,pixels,b.ox,b.oy);
    hits=b.hit;
    if(s.chart){
        auto& a=b.map.area;
        *s.chart={float(b.ox)+(a.X+a.Width*.5f)*scale,float(b.oy)+(a.Y+a.Height*.5f)*scale,
            float(b.map.x),float(b.map.y),float(b.map.k)*scale,a.Width*.5f*scale,a.Height*.5f*scale};
    }
    location(store,s,pixels);
    bool read=s.busy||s.metrics.loading;
    float progress=clamp(valid(s.load),0,1);
    int pct=px(100*progress);
    wstring value=read?loading(s):!s.notice.empty()?s.notice:
                  s.stats?performance(s.metrics):quality(s.metrics.quality);
    Hash key;key.add(value);key.add(read);key.add(pct);key.add(w);
    float bw=w-810;
    store.bar.render(bw,46,scale,key.h,[&](Canvas& c){
        c.text(value,{0,0,bw-(read?65.f:0.f),read?30.f:45.f},14,read?gold:muted,endText);
        if(read){
            c.text(std::to_wstring(pct)+L"%",{bw-62,0,62,30},15,jade,endText,Digits);
            c.box({2,34,bw-5,2},muted,82);
            c.box({2,34,(bw-5)*progress,2},jade);
        }
    });
    store.bar.put(s,pixels,b.ox+px(783*scale),b.oy+px((h-(s.help?91:56)+2)*scale),true);
}

void flying(Store& store,const State& s,U* pixels,float z){
    if(s.busy){
        // An opaque cover hides the world until every visible shape has arrived.
        Canvas c(s.w,s.h,pixels,z);
        float W=float(s.w)/z,H=float(s.h)/z;
        c.wash({0,0,W,H},0x0c1e27,255,0x061117,255,90);
        const auto* place=at(s,s.selection);
        wstring name=!s.notice.empty()?s.notice:place?title(*place):L"幻想乡";
        emblem(c,{W*.5f,H*.5f-58},15,gold);
        c.text(name,{0,H*.5f-34,W,54},30,paper,middle,Heading);
        c.line(W*.5f-90,H*.5f+28,W*.5f+90,H*.5f+28,gold,90);
    }
    int dir=bearing(s.yaw);
    auto current=at(s,s.current);
    wstring name=current?title(*current):L"幻想乡";
    if(s.walking)name+=L"　·　步行";
    // Quantise only the on-screen readout, never the simulation.
    wstring row=wstring(compass(dir))+L" "+std::to_wstring(dir)+L"°   ·   Z "+
                number(s.z)+L" m   ·   "+number(s.speed,1)+L" m/s";
    Hash key;key.add(name);key.add(row);
    store.hud.render(294,67,z,key.h,[&](Canvas& c){
        c.wash({0,0,247,67},0x07141b,184,0x07141b,101,0);
        c.wash({247,0,47,67},0x07141b,101,0x07141b,0,0);
        c.box({0,9,2,49},gold,232);
        c.ring({30,33.5f},15,paper,134,.9f);
        for(int i=0;i<4;++i){
            float a=i*pi*.5f;
            c.line(30+12*std::sin(a),33.5f+12*std::cos(a),30+17*std::sin(a),
                   33.5f+17*std::cos(a),paper,208,1.3f);
        }
        arrow(c,{30,33.5f},10,dir*pi/180.f,jade);
        c.text(name,{55,6,233,32},20,0x000000,StringAlignmentNear,Heading,158);
        c.text(name,{54,5,233,32},20,paper,StringAlignmentNear,Heading);
        c.text(row,{54,35,239,24},13,0x000000,StringAlignmentNear,Face,213);
        c.text(row,{54,34,239,24},13,0xedf5ee);
    });
    store.hud.put(s,pixels,px(20*z),px(20*z));

    if(s.stats){
        wstring metrics=performance(s.metrics);
        Hash h;h.add(metrics);
        store.stats.render(492,38,z,h.h,[&](Canvas& c){
            c.wash({0,0,66,38},ink,4,ink,163,0);
            c.wash({66,0,426,38},ink,163,ink,208,0);
            c.text(metrics,{4,0,473,38},14.5f,paper,endText);
            c.box({489,7,2,24},jade,220);
        });
        store.stats.put(s,pixels,s.w-store.stats.w-px(20*z),px(20*z));
    }
    if(s.help){
        int n=s.roads?int(std::min<size_t>(s.roads->size(),9)):0;
        Hash id;
        id.add(n);
        for(int i=0;i<n;++i)id.add((*s.roads)[i].name);
        const float width=n?716.f:366.f;
        store.help.render(width,498,z,id.h,[&](Canvas& c){
            c.wash({0,0,width,498},0x192e35,244,ink,248,65);
            c.frame({.5f,.5f,width-1,497},gold,138);
            emblem(c,{35,33},13,gold);
            c.text(L"飞行手引",{56,13,190,40},22,paper,StringAlignmentNear,Heading);
            c.text(L"H  收起",{width-115,16,95,34},13,muted,endText);
            c.line(21,63,width-21,63,gold,105);
            auto guide=[&](int i,const wchar_t* keyText,const wchar_t* text){
                float mid=84.f+30*i+(i>=8?12.f:0.f);
                c.text(keyText,{19,mid-15,142,30},14.5f,gold);
                c.text(text,{166,mid-15,194,30},15,paper);
            };
            guide(0,L"W A S D  /  T",L"移动 / 飞行·步行切换");
            guide(1,L"拖动 / 方向键 / V",L"转头 / 切换自由环视");
            guide(2,L"空格  /  Q·Ctrl",L"上升 (步行跳跃) / 下降");
            guide(3,L"滚轮  /  Shift",L"飞行·步行调速 / 加速");
            guide(4,L"R  /  J  /  C",L"起点 / 主取景 / 精选");
            guide(5,L"F  /  P",L"切换画质  /  统计");
            guide(6,L"F12 / Shift + F12",L"当前画面 / 4K 取景");
            guide(7,L"N / B / E",L"选门 / 到门前 / 过门");
            c.line(21,315,340,315,muted,70);
            guide(8,L"Tab",L"打开或收起舆图");
            guide(9,L"Shift + Enter",L"在图上标记下一段");
            guide(10,L"Enter  /  单击",L"前往所选地点");
            guide(11,L"Esc",L"关闭舆图或退出");
            if(n){
                c.text(L"循线飞行",{381,13,165,40},21,paper,StringAlignmentNear,Heading);
                c.line(361,78,361,442,muted,60);
                for(int i=0;i<n;++i){
                    float y=87.f+33*i;
                    keycap(c,387,y,25,std::to_wstring(i+1));
                    c.text((*s.roads)[i].name,{423,y-15,275,30},14.5f,paper);
                }
                c.line(386,377,width-23,377,muted,70);
                c.text(L"Shift + 数字键    反向沿线飞行",{385,386,309,28},14,gold);
                c.text(L"X    自由飞行        M    隐藏画面信息",{385,415,309,28},14,gold);
            }
            c.line(21,452,width-21,452,gold,89);
            c.text(L"K  取景簿　·　L  门牌簿　·　I  最近房间　·　退格  返回　·　F11  窗口　·　O  随身灯　·　±  曝光",{15,457,width-30,34},13,jade,middle);
        });
        store.help.put(s,pixels,(s.w-store.help.w)/2,(s.h-store.help.h)/2);
    }
    bool read=s.busy || s.metrics.loading;
    if(read || !s.notice.empty()){
        float value=clamp(valid(s.load),0,1);
        int pct=px(100*value);
        wstring msg=read?loading(s):s.notice;
        Hash h;h.add(msg);h.add(pct);h.add(read);h.add(s.busy);
        float w=read?372.f:clamp(float(msg.size())*16+73,158,660);
        float height=read?(s.busy?85.f:60.f):42.f;
        store.notice.render(w,height,z,h.h,[&](Canvas& c){
            c.wash({0,0,w,height},0x0c1e27,227,0x142c32,228,35);
            c.frame({.5f,.5f,w-1,height-1},gold,78);
            if(read){
                emblem(c,{25,23},10,gold);
                c.text(msg,{44,6,w-132,33},15,paper);
                c.text(std::to_wstring(pct)+L"%",{w-84,6,65,33},16,jade,endText,Digits);
                c.box({18,44,w-36,2.5f},muted,93);
                c.box({18,44,(w-36)*value,2.5f},jade);
                if(s.busy)c.text(L"Tab  舆图      H  飞行手引      C  精选机位",
                                 {12,50,w-24,30},13,muted,middle);
            }else{
                c.gem({17,21},3.2f,gold);
                c.gem({w-17,21},3.2f,gold);
                c.text(msg,{27,0,w-54,height},15,paper,middle);
            }
        });
        store.notice.put(s,pixels,(s.w-store.notice.w)/2,s.h-store.notice.h-px(23*z));
    }
}
void rooms(const State& s,U* pixels,float scale,vector<Hit>& hits){
    Canvas c(s.w,s.h,pixels,scale);
    const float x=(float(s.w)/scale-910)*.5f,y=(float(s.h)/scale-631)*.5f;
    const auto* site=at(s,s.current);
    auto count=[](int n){return std::to_wstring(n);};
    c.box({0,0,float(s.w)/scale,float(s.h)/scale},0x061117,126);
    c.wash({x,y,910,631},0x132e35,248,ink,251,55);
    c.frame({x,y,910,631},gold,134);
    c.box({x,y,5,65},0xc9503a);
    emblem(c,{x+39,y+36},14,gold);
    c.text((site?title(*site):L"幻想乡")+(s.category==3?L"　/　取景簿":L"　/　门牌簿"),{x+64,y+11,500,46},23,paper,StringAlignmentNear,Heading);
    c.text(s.totalMatches?count(s.focusRow+1)+L"  /  "+count(s.totalMatches):L"0  /  0",
           {x+681,y+12,196,44},16,gold,endText,Digits);
    c.box({x+29,y+73,547,40},0x0b191e,227);
    c.frame({x+29,y+73,547,40},jade,89);
    c.text(s.query.empty()?(s.category==3?L"输入机位编号或名称筛选":L"输入门牌号、建筑编号或名称筛选"):s.query+L"▏",
           {x+43,y+75,510,36},16,s.query.empty()?muted:paper);
    const wchar_t* tabs[]={L"全部",L"房间",L"街巷",L"机位"};
    for(int j=0;j<4;j++){
        auto u=x+592+j*73;
        if(s.category==j)c.box({u,y+73,67,40},gold,219);
        c.text(tabs[j],{u,y+74,67,38},15,s.category==j?ink:paper,middle);
        hits.push_back({px(u*scale),px((y+72)*scale),px((u+67)*scale),px((y+114)*scale),-10-j});
    }
    if(s.category==3&&!s.preview.empty()){
        static thread_local std::wstring loaded;
        static thread_local std::unique_ptr<Bitmap> thumbnail;
        if(loaded!=s.preview){
            thumbnail.reset(Bitmap::FromFile(s.preview.c_str()));
            if(!thumbnail||thumbnail->GetLastStatus()!=Ok||!thumbnail->GetWidth())thumbnail.reset();
            loaded=s.preview;
        }
        if(thumbnail){
            c.text(L"机位",{x+45,y+122,218,28},13,muted);
            c.text(L"焦距",{x+331,y+122,78,28},13,muted,endText);
            c.text(L"实时取景存档",{x+457,y+122,218,28},13,muted);
            for(auto& v:s.directoryRows){
                float a=y+154+(v.index-s.firstRow)*39.2f;bool focus=v.index==s.focusRow;
                if(focus){c.box({x+30,a,390,38},0x285355);c.box({x+30,a,3,38},jade);}
                else c.line(x+31,a,x+418,a,muted,70,.8f);
                c.text(count(v.index+1),{x+41,a,45,38},13,focus?gold:jade,StringAlignmentNear,Digits);
                c.text(v.name,{x+87,a,223,38},15,paper);
                c.text(v.location,{x+310,a,99,38},13.5f,focus?paper:muted,endText);
                hits.push_back({px((x+30)*scale),px(a*scale),px((x+420)*scale),px((a+38)*scale),v.index});
                if(!focus)continue;
                R view(x+455,y+154,420,236.25);
                c.g.SetInterpolationMode(InterpolationModeHighQualityBilinear);
                c.g.DrawImage(thumbnail.get(),view.X,view.Y,view.Width,view.Height);
                c.frame(view,gold,106);
                hits.push_back({px(view.X*scale),px(view.Y*scale),px((view.X+view.Width)*scale),px((view.Y+view.Height)*scale),v.index});
                c.text(v.name,{x+455,y+399,414,39},20,paper);
                c.text(v.number+L"    ·    "+v.location+L"    ·    "+metres(v.metres),
                       {x+455,y+442,418,27},14,jade);
                c.text(L"单击画面进入现场",{x+455,y+481,414,28},15,gold);
                c.text(L"到达后可用 WASD 继续飞行",{x+455,y+509,410,24},13,muted);
            }
            c.line(x+30,y+552,x+879,y+552,gold,108);
            c.text(L"回车 / 单击  前往机位　　 J  回主镜头　　 C  轮换精选　　 Ctrl + 滚轮  调整视角",
                   {x+37,y+558,839,30},15,paper);
            c.text(L"↑↓ 或滚轮  选择　　 ←→  翻页　　 Tab  换类　　 Esc  收起　　 退格  返回",
                   {x+37,y+588,845,30},13.5f,muted);
            return;
        }
    }
    c.text(s.category==3?L"编号":L"门牌",{x+45,y+122,154,28},13,muted);
    c.text(s.category==3?L"原场景机位":L"目的地",{x+241,y+122,180,28},13,muted);
    c.text(s.category==3?L"焦距":L"建筑与楼层",{x+580,y+122,200,28},13,muted);
    c.text(L"直线距离",{x+754,y+122,109,28},13,muted,endText);
    for(auto& v:s.directoryRows){
        float a=y+154+(v.index-s.firstRow)*39.2f;
        bool focus=v.index==s.focusRow;
        if(focus){c.box({x+30,a,850,38},0x285355);c.box({x+30,a,3,38},jade);}
        else c.line(x+31,a,x+876,a,muted,70,.8f);
        c.text(v.number,{x+45,a,184,38},14,v.interior?gold:jade,StringAlignmentNear,Digits);
        c.text(v.name,{x+241,a,331,38},16,paper);
        c.text(v.location,{x+580,a,177,38},14,focus?paper:muted);
        c.text(count(px(v.metres))+L" m",{x+758,a,105,38},15,paper,endText);
        hits.push_back({px((x+30)*scale),px(a*scale),px((x+880)*scale),px((a+38)*scale),v.index});
    }
    if(!s.totalMatches){
        c.text(s.query.empty()?L"本区没有这一类登记点":L"没有符合条件的记录",{x+54,y+265,802,60},21,paper,middle);
        c.text(L"按退格删除筛选词，或按 Esc 回到自由飞行。",{x+54,y+319,802,42},15,muted,middle);
    }
    c.line(x+30,y+552,x+879,y+552,gold,108);
    c.text(s.category==3?L"回车 / 单击  前往取景位置　　J  主取景　　C  精选轮换　　Ctrl + 滚轮  变焦":L"回车 / 单击  看室内　　Shift + 回车  沿原足迹进入　　Ctrl + 回车  循原路出来",{x+37,y+558,839,30},15,paper);
    c.text(L"滚轮 / ↑↓  选择　　←→  翻页　　Tab  换类　　Esc  收起　　X  停下　　退格  回上一处",{x+37,y+588,845,30},13.5f,muted);
}
} // namespace

void draw(const State& s,uint32_t* pixels,std::vector<Hit>& hits){
    hits.clear();
    if(!pixels || s.w<64 || s.h<36 || s.w>32768 || s.h>32768)return;
    if(s.hidden && !s.menu && !s.directory)return;
    const float scale=std::min({float(s.w)/1280.f,float(s.h)/720.f,4.f});
    static thread_local Store cache;
    if(s.directory)rooms(s,pixels,scale,hits);
    else if(s.menu)menu(cache,s,pixels,scale,hits);
    else flying(cache,s,pixels,scale);
}
} // namespace atlas
