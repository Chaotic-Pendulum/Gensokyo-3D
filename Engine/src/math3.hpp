#pragma once
#include <cmath>
#include <algorithm>
#include <cstdint>
#include <cstring>
#include <limits>
#include <array>
#include <string>
#include <vector>
#include <utility>
namespace g {
constexpr float pi=3.14159265358979323846f;
struct V3{
 float x=0,y=0,z=0;
 float& operator[](size_t i){return (&x)[i];}
 float operator[](size_t i) const{return (&x)[i];}
 V3 operator+(V3 a)const{return {x+a.x,y+a.y,z+a.z};}
 V3 operator-(V3 a)const{return {x-a.x,y-a.y,z-a.z};}
 V3 operator-()const{return {-x,-y,-z};}
 V3 operator*(float q)const{return {x*q,y*q,z*q};}
 V3 operator*(V3 q)const{return {x*q.x,y*q.y,z*q.z};}
 V3 operator/(float q)const{return *this*(1.f/q);}
 V3& operator+=(V3 a){*this=*this+a;return *this;}
 V3& operator-=(V3 a){*this=*this-a;return *this;}
 V3& operator*=(float p){*this=*this*p;return *this;}
};
inline V3 lo(V3 a,V3 b){return {std::min(a.x,b.x),std::min(a.y,b.y),std::min(a.z,b.z)};}
inline V3 hi(V3 a,V3 b){return {std::max(a.x,b.x),std::max(a.y,b.y),std::max(a.z,b.z)};}
inline V3 abs3(V3 a){return {std::abs(a.x),std::abs(a.y),std::abs(a.z)};}
inline float max3(V3 a){return std::max(std::max(a.x,a.y),a.z);}
inline V3 lerp(V3 a,V3 b,float t){return a+(b-a)*t;}
inline V3 operator*(float v,V3 a){return a*v;}
inline float dot(V3 a,V3 b){return a.x*b.x+a.y*b.y+a.z*b.z;}
inline V3 cross(V3 a,V3 b){return {a.y*b.z-a.z*b.y,a.z*b.x-a.x*b.z,a.x*b.y-a.y*b.x};}
inline float len2(V3 a){return dot(a,a);}
inline float len(V3 a){return sqrtf(len2(a));}
inline V3 unit(V3 a,V3 d={0,0,1}){float t=len2(a);return t>1e-18f?a/sqrtf(t):d;}
inline float sat(float x){return std::min(1.f,std::max(x,0.f));}
inline V3 facing(float yaw,float pitch){return {sinf(yaw)*cosf(pitch),cosf(yaw)*cosf(pitch),sinf(pitch)};}
inline float ease(float x){x=sat(x);return x*x*(3.f-2.f*x);}
struct V4{
 float x=0,y=0,z=0,w=0;
 V4()=default;
 constexpr V4(float a,float b,float c,float d):x(a),y(b),z(c),w(d){}
 V4(V3 a,float d):x(a.x),y(a.y),z(a.z),w(d){}
 V3 xyz()const{return {x,y,z};}
 float& operator[](size_t i){return (&x)[i];}
 float operator[](size_t i)const{return (&x)[i];}
 V4 operator+(V4 v)const{return {x+v.x,y+v.y,z+v.z,w+v.w};}
 V4 operator-(V4 v)const{return {x-v.x,y-v.y,z-v.z,w-v.w};}
 V4 operator*(float a)const{return {x*a,y*a,z*a,w*a};}
};
struct Affine{
 V4 a{1,0,0,0},b{0,1,0,0},c{0,0,1,0};
 V3 point(V3 p)const{return {dot(a.xyz(),p)+a.w,dot(b.xyz(),p)+b.w,dot(c.xyz(),p)+c.w};}
 V3 half(V3 p)const{return {dot(abs3(a.xyz()),p),dot(abs3(b.xyz()),p),dot(abs3(c.xyz()),p)};}
 V3 rotate(V3 p)const{return {dot(a.xyz(),p),dot(b.xyz(),p),dot(c.xyz(),p)};}
 Affine normals()const{
    V3 x=cross(b.xyz(),c.xyz()),y=cross(c.xyz(),a.xyz()),z=cross(a.xyz(),b.xyz());
    float sign=dot(x,a.xyz())<0?-1.f:1.f;
    return {{x*sign,0},{y*sign,0},{z*sign,0}};
 }
};
struct Bounds{
 V3 low={1e35f,1e35f,1e35f}, high={-1e35f,-1e35f,-1e35f};
 void add(V3 v){low=lo(low,v);high=hi(high,v);}
 void add(V3 p,V3 h){add(p-h);add(p+h);}
 V3 center()const{return (low+high)*.5f;}
 V3 size()const{return high-low;}
 V3 half()const{return size()*.5f;}
};
struct Mat4{
 V4 m[4]{};
 V4& operator[](int j){return m[j];} const V4& operator[](int j)const{return m[j];}
 static Mat4 identity(){Mat4 r{};for(int i=0;i<4;++i)r[i][i]=1;return r;}
 Mat4 operator*(const Mat4& b)const{Mat4 r;for(int i=0;i<4;++i) for(int j=0;j<4;++j) for(int k=0;k<4;++k)r[i][j]+=m[i][k]*b[k][j];return r;}
 V4 operator*(V4 v)const{V4 t;for(int i=0;i<4;++i)t[i]=dot(m[i].xyz(),v.xyz())+m[i].w*v.w;return t;}
 Mat4 inverse()const{
    double a[4][8]={};
    for(int i=0;i<4;++i){for(int j=0;j<4;++j)a[i][j]=m[i][j];a[i][i+4]=1;}
    for(int i=0;i<4;++i){
      int j=i;for(int k=i+1;k<4;++k)if(fabs(a[k][i])>fabs(a[j][i]))j=k;
      if(fabs(a[j][i])<1.e-20)return identity();
      if(j!=i)for(int k=0;k<8;++k)std::swap(a[i][k],a[j][k]);
      double q=1./a[i][i];for(double& f:a[i])f*=q;
      for(int k=0;k<4;++k)if(k!=i){double f=a[k][i];for(int t=0;t<8;++t)a[k][t]-=f*a[i][t];}
    }
    Mat4 r;for(int i=0;i<4;++i)for(int j=0;j<4;++j)r[i][j]=float(a[i][j+4]);return r;
 }
};
inline Mat4 viewMatrix(V3 pos,V3 forward,V3 up={0,0,1}){
 V3 right=unit(cross(forward,up),{1,0,0});
 up=unit(cross(right,forward));
 Mat4 v=Mat4::identity();
 v[0]={right,-dot(right,pos)};v[1]={up,-dot(up,pos)};v[2]={forward,-dot(forward,pos)};
 return v;
}
// Reversed depth. Transforms act on column vectors, HLSL uses row_major matrices.
inline Mat4 projection(float fovy,float aspect,float nearP,float farP){
 Mat4 p;float y=1.f/tanf(fovy*.5f);
 p[0].x=y/aspect;p[1].y=y;p[2].z=-nearP/(farP-nearP);p[2].w=nearP*farP/(farP-nearP);p[3].z=1.f;return p;
}
inline Mat4 orthographic(float extent,float depth){
 Mat4 p=Mat4::identity();p[0].x=p[1].y=1.f/extent;p[2].z=1.f/depth;return p;
}
struct Frustum{
 V4 planes[6];V3 magnitudes[6];
 void set(const Mat4& m){
  planes[0]=m[3]+m[0];planes[1]=m[3]-m[0];planes[2]=m[3]+m[1];planes[3]=m[3]-m[1];planes[4]=m[2];planes[5]=m[3]-m[2];
  for(int i=0;i<6;++i){float q=std::max(len(planes[i].xyz()),1e-12f);planes[i]=planes[i]*(1.f/q);magnitudes[i]=abs3(planes[i].xyz());}
 }
 bool visible(V3 center,V3 half)const{
  for(int i=0;i<6;++i)if(dot(planes[i].xyz(),center)+planes[i].w+dot(magnitudes[i],half)<0)return false;
  return true;
 }
};
inline float boxDistance(V3 p,V3 center,V3 half){return len(hi(abs3(p-center)-half,{0,0,0}));}
}
