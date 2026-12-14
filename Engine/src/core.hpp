#pragma once
#define NOMINMAX
#define WIN32_LEAN_AND_MEAN
#ifndef _WIN32_WINNT
#define _WIN32_WINNT 0x0a00
#endif
#include <windows.h>
#include <wrl/client.h>
#include <dxgi1_5.h>
#include <d3d11.h>
#include <d3dcompiler.h>
#include <wincodec.h>
#include <mmsystem.h>
#include <string>
#include <memory>
#include <functional>
#include <vector>
#include <tuple>
#include <cstdio>
#include <deque>
#include <filesystem>
#include <atomic>
#include <thread>
#include <mutex>
#include <condition_variable>
#include <ctime>
#include <chrono>
#include <algorithm>
#include <sstream>
#include <iomanip>
#include <map>
#include <unordered_map>
#include <array>
#include <fstream>
#include <stdexcept>
#include "world.hpp"
#include "atlas.hpp"
using Microsoft::WRL::ComPtr;
namespace g {
using namespace std;
template<class T>using Ptr=Microsoft::WRL::ComPtr<T>;
using Clock=std::chrono::steady_clock;
inline double now(){static auto start=Clock::now();return chrono::duration<double>(Clock::now()-start).count();}
inline void hr(HRESULT h,const char *what){if(FAILED(h)){char code[40]{};snprintf(code,sizeof(code)," (0x%08lx)",(unsigned long)h);throw runtime_error(string(what)+code);}}
inline wstring wide(string_view s){int n=int(s.size());if(n<=0)return {};int c=MultiByteToWideChar(CP_UTF8,MB_ERR_INVALID_CHARS,s.data(),n,nullptr,0);wstring a(c,0);if(c>0)MultiByteToWideChar(CP_UTF8,MB_ERR_INVALID_CHARS,s.data(),n,a.data(),c);return a;}
inline string utf8(wstring_view s){int n=int(s.size());if(n<=0)return {};int c=WideCharToMultiByte(CP_UTF8,0,s.data(),n,nullptr,0,nullptr,nullptr);string a(c,0);if(c>0)WideCharToMultiByte(CP_UTF8,0,s.data(),n,a.data(),c,nullptr,nullptr);return a;}
inline fs::path root,dataDir,cacheDir;
inline ofstream journal;
inline mutex logLock;
template<class... Ts>inline void logline(Ts&&... args){
    lock_guard<mutex> lock(logLock);
    if(journal){journal<<fixed<<setprecision(4)<<now()<<" ";(journal<<...<<std::forward<Ts>(args));journal<<endl;}
}
inline string num(double x,int digits=2){ostringstream o;o<<fixed<<setprecision(digits)<<x;return o.str();}
inline string bytes(const fs::path& path){
    ifstream f(path,ios::binary|ios::ate);
    if(!f)throw runtime_error("Missing "+utf8(path.filename().wstring()));
    auto len=f.tellg();check(len>=0 && len<streamoff(2200000000LL),"file size");
    string r((size_t)len,'\0');f.seekg(0);g::read(f,r.data(),r.size());return r;
}
struct Camera {
    V3 p{};float yaw=0,pitch=0,fov=66*pi/180,lens=0,shiftX=0,shiftY=0;
    V3 front()const{return facing(yaw,pitch);}
    V3 right()const{return {cosf(yaw),-sinf(yaw),0};}
    V3 up()const{return unit(cross(right(),front()));}
    Mat4 view()const{return viewMatrix(p,front());}
};
struct ViewBlock{
    Mat4 vp,inv,previous,shadow[4];
    V4 eyeTime,sun,sunColor,sky,dim,forward,gust,quality,etc[6];
};
static_assert(sizeof(ViewBlock)==672);
struct Target{
    Ptr<ID3D11Texture2D> texture;
    Ptr<ID3D11RenderTargetView> rtv;
    Ptr<ID3D11ShaderResourceView> srv;
    Ptr<ID3D11DepthStencilView> dsv;
    int width=0,height=0;
    void reset(){*this=Target{};}
    void make(ID3D11Device* dev,int w,int h,DXGI_FORMAT fmt,bool depth=false){
        reset();width=w;height=h;D3D11_TEXTURE2D_DESC td{};
        td.Width=w;td.Height=h;td.MipLevels=1;td.ArraySize=1;
        td.Format=depth?DXGI_FORMAT_R32_TYPELESS:fmt;td.SampleDesc.Count=1;
        td.BindFlags=(depth?D3D11_BIND_DEPTH_STENCIL:D3D11_BIND_RENDER_TARGET)|D3D11_BIND_SHADER_RESOURCE;
        hr(dev->CreateTexture2D(&td,nullptr,&texture),"Create frame layer");
        if(depth){
            D3D11_DEPTH_STENCIL_VIEW_DESC dd{};dd.Format=DXGI_FORMAT_D32_FLOAT;dd.ViewDimension=D3D11_DSV_DIMENSION_TEXTURE2D;
            hr(dev->CreateDepthStencilView(texture.Get(),&dd,&dsv),"Create depth target");
        }else hr(dev->CreateRenderTargetView(texture.Get(),nullptr,&rtv),"Create frame target");
        D3D11_SHADER_RESOURCE_VIEW_DESC sd{};sd.Format=depth?DXGI_FORMAT_R32_FLOAT:fmt;sd.ViewDimension=D3D11_SRV_DIMENSION_TEXTURE2D;sd.Texture2D.MipLevels=1;
        hr(dev->CreateShaderResourceView(texture.Get(),&sd,&srv),"Create layer SRV");
    }
};
inline Ptr<ID3D11Buffer> buffer(ID3D11Device* dev,UINT bind,UINT size,const void *src=nullptr,UINT stride=0){
    D3D11_BUFFER_DESC b{};b.ByteWidth=size;b.BindFlags=bind;
    b.Usage=src?D3D11_USAGE_IMMUTABLE:D3D11_USAGE_DYNAMIC;
    if(!src)b.CPUAccessFlags=D3D11_CPU_ACCESS_WRITE;
    if(stride){b.StructureByteStride=stride;b.MiscFlags=D3D11_RESOURCE_MISC_BUFFER_STRUCTURED;}
    D3D11_SUBRESOURCE_DATA init{};init.pSysMem=src;
    Ptr<ID3D11Buffer> ptr;hr(dev->CreateBuffer(&b,src?&init:nullptr,&ptr),"Create buffer");return ptr;
}
inline void update(ID3D11DeviceContext* cx,ID3D11Buffer* target,const void* src,size_t size){
    if(!size)return;
    D3D11_MAPPED_SUBRESOURCE mapped{};
    hr(cx->Map(target,0,D3D11_MAP_WRITE_DISCARD,0,&mapped),"Update buffer");
    memcpy(mapped.pData,src,size);cx->Unmap(target,0);
}
inline Ptr<ID3D11ShaderResourceView> structured(ID3D11Device* d,const void* raw,UINT n,UINT stride){
    auto buf=buffer(d,D3D11_BIND_SHADER_RESOURCE,n*stride,raw,stride);
    D3D11_SHADER_RESOURCE_VIEW_DESC sd{};sd.ViewDimension=D3D11_SRV_DIMENSION_BUFFER;sd.Buffer.NumElements=n;
    Ptr<ID3D11ShaderResourceView> r;hr(d->CreateShaderResourceView(buf.Get(),&sd,&r),"Structured SRV");return r;
}
inline void viewport(ID3D11DeviceContext* c,float w,float h,float x=0,float y=0){D3D11_VIEWPORT v{x,y,w,h,0.f,1.f};c->RSSetViewports(1,&v);}
inline void forgetSRV(ID3D11DeviceContext* c){ID3D11ShaderResourceView* none[32]={};c->PSSetShaderResources(0,32,none);}
inline void scalarTarget(ID3D11DeviceContext* c,const Target& t){auto r=t.rtv.Get();c->OMSetRenderTargets(1,&r,nullptr);viewport(c,float(t.width),float(t.height));}
}
