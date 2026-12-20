#pragma once
#include "world.hpp"
namespace g::repairs {
enum Site { Other, Village, Temple, Canal, Hall };
inline Site identify(const std::string& code,u64 size){
    if(code=="02" && size==1244760720)return Village;
    if(code=="08" && size==1508166220)return Temple;
    if(code=="15" && size==557751516)return Canal;
    if(code=="W27" && size==103091300)return Hall;
    return Other;
}
// These are the six ground quads exported as foliage by the scene converter.
// Keep the stairwell (240.8..245.2 by 535..546) open all the way down.
struct Pad {float x0,y0,x1,y1,z;};
inline constexpr Pad pads[]={
    {174,434,193,560,7.939f},{257,434,276,560,7.939f},
    {193,535,240.8f,546,7.962f},{245.2f,535,257,546,7.962f},
    {193,546,257,560,7.962f},{174,560,276,579,7.938f}
};
inline bool sedge(V3 a,V3 b,V3 c){
    V3 l=lo(a,lo(b,c)),h=hi(a,hi(b,c));
    return l.x>5 && h.x<16 && l.y>-777 && h.y<-376 && h.y-l.y>90 && h.y-l.y<98;
}
inline bool post(V3 p){
    return fabsf(p.z-20.707f)<.025f && fabsf(fabsf(p.y-126)-9.1f)<.21f &&
        fabsf(p.x)<11.31f && fabsf(remainderf(p.x,3.7f))<.22f;
}
struct Roof {
    float a,b,left,ridge,right,eave,peak;
    int axis;
    float height(float s)const{
        float t=(s-ridge)/(s<ridge?left-ridge:right-ridge);
        return peak+(eave-peak)*t;
    }
};
inline constexpr Roof roofs[]={
#include "village_roofs.inl"
};
// The six short posts in a house share a top height, including the two
// under the ridge. Trim only the corners whose tops meet a sloping deck.
// Test the same narrow coordinate band for the quantized contact vertices.
inline bool cap(V3& p){
    if(p.z<3.f||p.z>8.f||fabsf(p.x)>60||fabsf(p.y)>60)return false;
    for(const auto& roof:roofs){
        if(fabsf(p.z-roof.eave-.463f)>.005f)continue;
        float u=roof.axis?p.x:p.y,s=roof.axis?p.y:p.x;
        if(u<roof.a||u>roof.b||s<roof.left||s>roof.right)continue;
        float edge=roof.axis?std::min(u-roof.a,roof.b-u):std::min(s-roof.left,roof.right-s);
        if(edge<.205f||edge>.421f)continue;
        float deck=roof.height(s);
        if(p.z>deck-.018f){p.z=deck-.018f;return true;}
    }
    return false;
}
inline void trim(V3& p){
    if(p.z<1.50f||p.z>14||fabsf(p.x)>110||fabsf(p.y)>61)return;
    if(cap(p))return;
    for(const auto& roof:roofs){
        if(roof.axis||p.x<roof.left||p.x>roof.right)continue;
        float along=std::min(p.y-roof.a,roof.b-p.y);
        if(along<.5f||along>1.45f)continue;
        float deck=roof.height(p.x);
        if(p.z>deck-.20f&&p.z<deck+.18f){p.z=deck-.205f;return;}
    }
    for(const auto& roof:roofs){
        float u=roof.axis?p.x:p.y,s=roof.axis?p.y:p.x;
        if(s<roof.left-.16f||s>roof.right+.16f||
            std::min(fabsf(u-roof.a),fabsf(u-roof.b))>.22f)continue;
        float z=roof.height(s);
        if(p.z>z-.025f&&p.z<z+.21f){p.z=z-.026f;return;}
    }
}
inline void patchPage(Site site,Vertex* v,u32 n){
    if(site!=Village&&site!=Hall)return;
    for(u32 j=0;j<n;++j){
        auto tag=v[j].material&65535u;
        V3& p=v[j].p;
        if(site==Hall && tag==9 && post(p))p.z-=.48f;
        if(site==Village && ((tag>=16 && tag<=18)||tag==20))trim(p);
    }
}
}
