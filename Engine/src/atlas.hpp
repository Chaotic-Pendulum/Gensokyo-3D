#pragma once
#include <string>
#include <vector>
#include <cstdint>
namespace atlas {
struct Site { std::string id; std::wstring name; float x,y,z; bool main; int stars=0; };
struct Road { std::wstring name; std::vector<float> xy; }; // continuous ENU (x,y) pairs
struct Metrics {float fps=0,ms=0;int resident=0;int quality=1;bool loading=false;int temp=0,internalX=0,internalY=0;};
struct Relief{
    std::vector<uint16_t> cells;
    unsigned w=0,h=0;
    float x=0,y=0,step=4;
    float sample(float east,float north)const{
        int i=int((east-x)/step+.5f),j=int((north-y)/step+.5f);
        if(cells.empty()||i<0||j<0||i>=int(w)||j>=int(h))return -768.f;
        return float(cells[size_t(j)*w+i])*.125f-768.f;
    }
};
struct Chart{
    float cx=0,cy=0,x=0,y=0,scale=0,halfW=0,halfH=0;
    bool locate(float u,float v,float& a,float& b)const{
        if(scale<=0||u<cx-halfW||u>cx+halfW||v<cy-halfH||v>cy+halfH)return false;
        a=x+(u-cx)/scale;b=y+(cy-v)/scale;return true;
    }
};
struct Destination { std::wstring number,name,location; bool interior; float metres; int index; };
struct State {
    int w=0,h=0; // actual flat BGRA8 window in pixels
    int selection=0, current=0; // index in sites
    float x=0,y=0,z=0, yaw=0, speed=0; // yaw radians 0 +Y, positive toward +X
    bool menu=false, hidden=false, help=false, stats=false, busy=false;
    float load=0; // 0..1
    std::wstring notice;
    bool directory=false,walking=false;
    std::wstring query,preview;
    int category=0,totalMatches=0,firstRow=0,focusRow=0;
    std::vector<Destination> directoryRows;
    Metrics metrics;
    const Relief* relief=nullptr;Chart* chart=nullptr;
    const std::vector<Site> *sites=nullptr;  // 27 primary then 5 physical corridors
    const std::vector<Road> *roads=nullptr;
};
struct Hit{int x0,y0,x1,y1,index;}; // bounds in actual pixels, index in sites
// GDI+ initialized by host. Paint only when dirty; provide menu click targets.
// pixels preallocated top-down width*height BGRA8 premultiplied, initially zero.
void draw(const State&,uint32_t *pixels,std::vector<Hit>&);
}
