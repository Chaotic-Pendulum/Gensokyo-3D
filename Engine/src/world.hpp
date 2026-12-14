#pragma once
#include "math3.hpp"
#include <filesystem>
#include <fstream>
#include <stdexcept>
namespace g{
using u32=uint32_t;
using u64=uint64_t;
using u16=uint16_t;
namespace fs=std::filesystem;
inline void check(bool b,const char* message){if(!b)throw std::runtime_error(message);}
template<class T>inline void read(std::istream& f,T* p,size_t n){if(n){f.read((char*)p,n*sizeof(T));check(!!f,"incomplete read");}}
template<class T>inline void write(std::ostream& f,const T* p,size_t n){if(n){f.write((const char*)p,n*sizeof(T));check(!!f,"incomplete write");}}
constexpr int Layers=5;
enum Mask:u32 { Opaque=0, Cutout=1, Water=2, Glass=4, Foliage=8, Petals=16, Land=32, Emissive=64, Fine=128, Exclude=256, Instanced=512 };
struct Vertex{V3 p;u32 normal,uv,material;};
struct Surface{V4 base,tint,emission,misc,tex,average;}; // linear, per-zone
struct Light{V4 posRadius,colorEnergy,dirLimit;};
struct Environment{V4 sun,light,ambient,extra;};
struct MaterialFile{u32 version=1,num=0,lights=0,reserved=0;Environment env;};
struct DiskHeader{
 char magic[8]={'S','K','Y','W','L','D','0','7'};
 u32 version=7,numShapes=0,numItems=0,numPages=0;
 u32 matCount=0,spare=0;
 u64 table=0,length=0;
};
struct StreamPage{u64 fileOffset;u32 vertexCount=0,indexCount=0,level=0,pad=0;u32 bytes()const{return vertexCount*sizeof(Vertex)+indexCount*4;}};
struct Lod {u32 page=0,base=0,start=0,n=0;float error=0;};
struct Shape {u32 flags=0;float span=0;Lod levels[Layers];};
struct Item {u32 shape;V3 center,half;Affine transform;};
static_assert(sizeof(Vertex)==24 &&sizeof(Surface)==96 && sizeof(StreamPage)==24 && sizeof(Lod)==20);
static_assert(sizeof(Item)==76&&sizeof(Shape)==108&&sizeof(Affine)==48);
inline V3 unpack(u32 n){return {float(n&1023)*(2.f/1023)-1,float((n>>10)&1023)*(2.f/1023)-1,float((n>>20)&1023)*(2.f/1023)-1};}
inline u32 pack(V3 a){auto cv=[](float v){return u32(sat(v*.5f+.5f)*1023+.5f);};return cv(a.x)|(cv(a.y)<<10)|(cv(a.z)<<20);}
}
