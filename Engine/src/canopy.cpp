#include "regions.hpp"
namespace g {
void Region::loadCrowns(ID3D11Device* dev){
    auto archive=dataDir/(name+".can");
    if(!fs::exists(archive))return;
    auto blob=bytes(archive);
    auto pos=blob.data(),end=pos+blob.size();
    auto take=[&](void* dst,size_t n){check(size_t(end-pos)>=n,"canopy bounds");memcpy(dst,pos,n);pos+=n;};
    u32 header[4];take(header,sizeof(header));
    check(header[0]==0x32415347u&&header[1]>0&&header[1]<=341&&header[2]==128&&header[3]==shapes.size(),"wrong crown archive");
    D3D11_TEXTURE2D_DESC desc{};
    desc.Width=desc.Height=header[2];desc.ArraySize=header[1]*6;desc.MipLevels=8;
    desc.Usage=D3D11_USAGE_IMMUTABLE;desc.BindFlags=D3D11_BIND_SHADER_RESOURCE;
    desc.Format=DXGI_FORMAT_R8G8B8A8_UNORM;desc.SampleDesc.Count=1;
    vector<D3D11_SUBRESOURCE_DATA> levels;
    vector<Vertex> v;vector<u32> indices;
    canopies.resize(shapes.size());
    for(unsigned j=0;j<header[1];j++){
        struct Crown{u32 index,slot;V3 center,half;};
        Crown q;take(&q,sizeof(q));
        check(q.index<shapes.size()&&q.slot<material.num,"bad foliage index");
        auto& lod=canopies[q.index];lod.page=UINT(resident.size());lod.start=u32(indices.size());
        lod.base=u32(v.size());
        for(int axis=0;axis<3;++axis)for(int sign:{-1,1}){
            u32 base=u32(v.size())-lod.base;int a=(axis+1)%3,b=(axis+2)%3;
            u32 slot=j*6+axis*2+(sign>0);
            for(int i=0;i<4;++i){
                V3 r{},normal{};r[axis]=float(sign)*.33f;
                r[a]=(i&1)?1.f:-1.f;r[b]=(i&2)?1.f:-1.f;
                normal=r;normal[axis]=sign*.75f;normal.z+=.27f;
                const unsigned uv=((i&1)?0x3c00u:0u)|((i&2)?0x3c000000u:0u);
                v.push_back({q.center+q.half*r,pack(unit(normal)),uv,q.slot|0x40000u|(slot<<19)});
            }
            for(int x:{0,1,3,0,3,2})indices.push_back(base+x);
            for(unsigned mip=0;mip<desc.MipLevels;++mip){
                unsigned side=desc.Width>>mip;
                check(size_t(end-pos)>=side*side*4,"truncated canopy");
                D3D11_SUBRESOURCE_DATA sd{};sd.pSysMem=pos;sd.SysMemPitch=side*4;levels.push_back(sd);pos+=side*side*4;
            }
        }
        lod.n=u32(indices.size())-lod.start;
    }
    check(pos==end,"unused canopy records");
    Ptr<ID3D11Texture2D> sheet;
    hr(dev->CreateTexture2D(&desc,levels.data(),&sheet),"Canopy texture array");
    hr(dev->CreateShaderResourceView(sheet.Get(),nullptr,&canopyTexture),"Canopy view");
    MeshPage proxy;proxy.pinned=true;
    proxy.vb=buffer(dev,D3D11_BIND_VERTEX_BUFFER,UINT(v.size()*sizeof(Vertex)),v.data());
    proxy.ib=buffer(dev,D3D11_BIND_INDEX_BUFFER,UINT(indices.size()*4),indices.data());
    // This tiny static batch has no file-stream page. Its buffers are permanent.
    resident.push_back(move(proxy));
}
}
