#include "renderer.hpp"
namespace g{
void Display::init(HWND h,int w,int hgt,bool test){
    window=h;offscreen=test;
    Ptr<IDXGIFactory2> factory;
    hr(CreateDXGIFactory1(IID_PPV_ARGS(&factory)),"DXGI factory");
    for(UINT i=0;;++i){
        Ptr<IDXGIAdapter1> a;
        if(factory->EnumAdapters1(i,&a)==DXGI_ERROR_NOT_FOUND)break;
        DXGI_ADAPTER_DESC1 desc{};a->GetDesc1(&desc);
        if(desc.Flags&DXGI_ADAPTER_FLAG_SOFTWARE)continue;
        if(!adapter||desc.DedicatedVideoMemory>gpuBytes){
            adapter=move(a);gpuBytes=desc.DedicatedVideoMemory;model=utf8(desc.Description);
        }
    }
    check(adapter.Get()!=nullptr,"A Direct3D 11 GPU is required");
    D3D_FEATURE_LEVEL levels[]={D3D_FEATURE_LEVEL_11_1,D3D_FEATURE_LEVEL_11_0},feature{};
    hr(D3D11CreateDevice(adapter.Get(),D3D_DRIVER_TYPE_UNKNOWN,nullptr,D3D11_CREATE_DEVICE_BGRA_SUPPORT,levels,2,D3D11_SDK_VERSION,&device,&feature,&cx),"D3D11 device");
    logline("Renderer ",model," dedicated MiB ",gpuBytes>>20," level ",unsigned(feature));
    if(!test){
        Ptr<IDXGIFactory5> recent;
        if(SUCCEEDED(factory.As(&recent))){
            BOOL flag=FALSE;
            if(SUCCEEDED(recent->CheckFeatureSupport(DXGI_FEATURE_PRESENT_ALLOW_TEARING,&flag,sizeof(flag))))allowTearing=!!flag;
        }
        DXGI_SWAP_CHAIN_DESC1 desc{};
        desc.Width=w;desc.Height=hgt;desc.Format=DXGI_FORMAT_B8G8R8A8_UNORM;
        desc.SampleDesc.Count=1;desc.BufferUsage=DXGI_USAGE_RENDER_TARGET_OUTPUT;desc.BufferCount=3;
        desc.SwapEffect=DXGI_SWAP_EFFECT_FLIP_DISCARD;desc.Scaling=DXGI_SCALING_STRETCH;
        desc.AlphaMode=DXGI_ALPHA_MODE_IGNORE;
        desc.Flags=DXGI_SWAP_CHAIN_FLAG_FRAME_LATENCY_WAITABLE_OBJECT|(allowTearing?DXGI_SWAP_CHAIN_FLAG_ALLOW_TEARING:0);
        hr(factory->CreateSwapChainForHwnd(device.Get(),window,&desc,nullptr,nullptr,&swap),"Swap chain");
        factory->MakeWindowAssociation(window,DXGI_MWA_NO_ALT_ENTER);
        Ptr<IDXGISwapChain2> s2;
        if(SUCCEEDED(swap.As(&s2))){
            s2->SetMaximumFrameLatency(2);latency=s2->GetFrameLatencyWaitableObject();
        }
    }
    resize(w,hgt);
    resources();
    maps();terrain();
}
void Display::resize(int w,int h){
    if(w<1||h<1|| (w==width&&h==height))return;
    cx->OMSetRenderTargets(0,nullptr,nullptr);forgetSRV(cx.Get());
    bool had=output.Get()!=nullptr;
    outputView.Reset();output.Reset();uiSrv.Reset();ui.Reset();
    width=w;height=h;
    D3D11_TEXTURE2D_DESC td{};td.Width=w;td.Height=h;td.SampleDesc.Count=1;td.ArraySize=td.MipLevels=1;
    td.Format=DXGI_FORMAT_B8G8R8A8_UNORM;td.BindFlags=D3D11_BIND_RENDER_TARGET;
    if(offscreen)hr(device->CreateTexture2D(&td,nullptr,&output),"Offscreen output");
    else{
        if(had)hr(swap->ResizeBuffers(0,w,h,DXGI_FORMAT_UNKNOWN,DXGI_SWAP_CHAIN_FLAG_FRAME_LATENCY_WAITABLE_OBJECT|
              (allowTearing?DXGI_SWAP_CHAIN_FLAG_ALLOW_TEARING:0)),"Resize buffers");
        hr(swap->GetBuffer(0,IID_PPV_ARGS(&output)),"Back buffer");
    }
    hr(device->CreateRenderTargetView(output.Get(),nullptr,&outputView),"Output view");
    td.BindFlags=D3D11_BIND_SHADER_RESOURCE;td.Usage=D3D11_USAGE_DYNAMIC;td.CPUAccessFlags=D3D11_CPU_ACCESS_WRITE;
    hr(device->CreateTexture2D(&td,nullptr,&ui),"Atlas");
    hr(device->CreateShaderResourceView(ui.Get(),nullptr,&uiSrv),"Atlas view");
    updateUI({});
    logline("Display ",width," x ",height," swapchain ",!offscreen);
}
void Display::resources(){
    auto d=device.Get();
    auto code=[](const char* name){return bytes(root/"shaders"/(string(name)+".cso"));};
    auto vs=[&](const char* name,auto& ptr){
        auto b=code(name);hr(d->CreateVertexShader(b.data(),b.size(),nullptr,&ptr),name);
        return b;
    };
    auto ps=[&](const char* name,auto& ptr){
        auto b=code(name);hr(d->CreatePixelShader(b.data(),b.size(),nullptr,&ptr),name);
    };
    auto blob=vs("LandVS",landVS);vs("FullVS",fullVS);vs("ShadowVS",shadowVS);
    ps("LandPS",landPS);ps("CoveredPS",coveredPS);ps("CoveragePS",coveragePS);ps("MaskPS",maskPS);ps("aoPS",aoPS);ps("LightPS",lightPS);ps("SheetPS",sheetPS);
    ps("VolumetricPS",volumetricPS);ps("PolishPS",polishPS);
    ps("PassageSky",passageSky);ps("PassageLand",passageLand);ps("PassagePS",passagePS);ps("SprayPS",sprayPS);
    ps("MeasurePS",measurePS);ps("TemporalPS",temporalPS);ps("BloomPS",bloomPS);ps("FinalPS",finalPS);
    D3D11_INPUT_ELEMENT_DESC desc[]={
        {"POSITION",0,DXGI_FORMAT_R32G32B32_FLOAT,0,0,D3D11_INPUT_PER_VERTEX_DATA,0},
        {"NORMAL",0,DXGI_FORMAT_R32_UINT,0,12,D3D11_INPUT_PER_VERTEX_DATA,0},
        {"TEXCOORD",0,DXGI_FORMAT_R16G16_FLOAT,0,16,D3D11_INPUT_PER_VERTEX_DATA,0},
        {"TEXCOORD",1,DXGI_FORMAT_R32_UINT,0,20,D3D11_INPUT_PER_VERTEX_DATA,0},
        {"INSTANCE",0,DXGI_FORMAT_R32_UINT,1,0,D3D11_INPUT_PER_INSTANCE_DATA,1}
    };
    hr(d->CreateInputLayout(desc,5,blob.data(),blob.size(),&layout),"vertex declarations");
    viewBuf=buffer(d,D3D11_BIND_CONSTANT_BUFFER,sizeof(ViewBlock));
    lightBuf=buffer(d,D3D11_BIND_CONSTANT_BUFFER,sizeof(ScreenLightData));
    probeBuf=buffer(d,D3D11_BIND_CONSTANT_BUFFER,3*sizeof(V4));
    filmBuf=buffer(d,D3D11_BIND_CONSTANT_BUFFER,sizeof(SpatialExposure));
    lookCube=gradeLut(d);
    D3D11_RASTERIZER_DESC raster{};raster.CullMode=D3D11_CULL_NONE;raster.FillMode=D3D11_FILL_SOLID;raster.DepthClipEnable=TRUE;
    hr(d->CreateRasterizerState(&raster,&meshRaster),"Raster state");
    raster.DepthBias=84;raster.SlopeScaledDepthBias=.9f;raster.DepthBiasClamp=.00017f;
    hr(d->CreateRasterizerState(&raster,&sunRaster),"Shadow state");
    D3D11_DEPTH_STENCIL_DESC depth{};depth.DepthEnable=TRUE;depth.DepthWriteMask=D3D11_DEPTH_WRITE_MASK_ALL;depth.DepthFunc=D3D11_COMPARISON_GREATER;
    hr(d->CreateDepthStencilState(&depth,&nearDepth),"Depth");
    auto equal=depth;equal.DepthWriteMask=D3D11_DEPTH_WRITE_MASK_ZERO;equal.DepthFunc=D3D11_COMPARISON_EQUAL;
    hr(d->CreateDepthStencilState(&equal,&identicalDepth),"Prepass depth");
    depth.DepthFunc=D3D11_COMPARISON_LESS;hr(d->CreateDepthStencilState(&depth,&farDepth),"Light depth");
    depth.DepthEnable=FALSE;depth.DepthWriteMask=D3D11_DEPTH_WRITE_MASK_ZERO;hr(d->CreateDepthStencilState(&depth,&offDepth),"No depth");
    D3D11_SAMPLER_DESC sample{};sample.AddressU=sample.AddressV=sample.AddressW=D3D11_TEXTURE_ADDRESS_WRAP;
    sample.Filter=D3D11_FILTER_ANISOTROPIC;sample.MaxAnisotropy=8;sample.ComparisonFunc=D3D11_COMPARISON_NEVER;
    sample.MinLOD=0;sample.MaxLOD=D3D11_FLOAT32_MAX;
    hr(d->CreateSamplerState(&sample,&surfaceSampler),"Anisotropic sampler");
    sample.AddressU=sample.AddressV=sample.AddressW=D3D11_TEXTURE_ADDRESS_CLAMP;
    sample.Filter=D3D11_FILTER_MIN_MAG_MIP_LINEAR;hr(d->CreateSamplerState(&sample,&linearSampler),"Linear sampler");
    sample.Filter=D3D11_FILTER_MIN_MAG_MIP_POINT;hr(d->CreateSamplerState(&sample,&pointSampler),"Point sampler");
    sample.Filter=D3D11_FILTER_COMPARISON_MIN_MAG_LINEAR_MIP_POINT;sample.ComparisonFunc=D3D11_COMPARISON_LESS_EQUAL;
    hr(d->CreateSamplerState(&sample,&compareSampler),"Comparison sampler");
}
void Display::terrain(){
    if(fs::exists(dataDir/"shoulder.bin")){
        auto raw=bytes(dataDir/"shoulder.bin");
        check(raw.size()==16ull+2048ull*3072*4,"road shoulders");
        D3D11_TEXTURE2D_DESC spec{};
        spec.Width=2048;spec.Height=3072;spec.SampleDesc.Count=1;spec.MipLevels=1;spec.ArraySize=1;
        spec.Format=DXGI_FORMAT_R16G16_FLOAT;spec.BindFlags=D3D11_BIND_SHADER_RESOURCE;spec.Usage=D3D11_USAGE_IMMUTABLE;
        D3D11_SUBRESOURCE_DATA pixels{raw.data()+16,2048*4,0};Ptr<ID3D11Texture2D> road;
        hr(device->CreateTexture2D(&spec,&pixels,&road),"west approach");
        hr(device->CreateShaderResourceView(road.Get(),nullptr,&roadEdges),"road distance sampler");
    }
    if(fs::exists(dataDir/"leaf.bin")){
        auto raw=bytes(dataDir/"leaf.bin");
        check(raw.size()==8ull+12ull*87381*2,"maple coverage data");
        auto pointer=raw.data()+8;
        vector<D3D11_SUBRESOURCE_DATA> levels;
        for(unsigned j=0;j<12;j++)for(unsigned w=256;w>0;w/=2){
            D3D11_SUBRESOURCE_DATA block{pointer,w*2,0};levels.push_back(block);
            pointer+=w*w*2;
        }
        D3D11_TEXTURE2D_DESC spec{};
        spec.Width=spec.Height=256;spec.MipLevels=9;spec.ArraySize=12;
        spec.Format=DXGI_FORMAT_R8G8_UNORM;spec.BindFlags=D3D11_BIND_SHADER_RESOURCE;
        spec.SampleDesc.Count=1;spec.Usage=D3D11_USAGE_IMMUTABLE;
        Ptr<ID3D11Texture2D> forest;
        hr(device->CreateTexture2D(&spec,levels.data(),&forest),"maple twigs");
        hr(device->CreateShaderResourceView(forest.Get(),nullptr,&leafSprays),"maple array");
    }
    ifstream input(dataDir/"basin.mtn",ios::binary);if(!input)return;
    u32 head[4];g::read(input,head,4);
    check(head[0]==0x314d5448u&&head[1]==8192&&head[2]==8192&&head[3]==2,"basin raster");
    D3D11_TEXTURE2D_DESC desc{};
    desc.Width=desc.Height=head[1];desc.MipLevels=14;desc.ArraySize=1;
    desc.Usage=D3D11_USAGE_DEFAULT;desc.Format=DXGI_FORMAT_R16G16_UNORM;
    desc.SampleDesc.Count=1;desc.MiscFlags=D3D11_RESOURCE_MISC_GENERATE_MIPS;
    desc.BindFlags=D3D11_BIND_SHADER_RESOURCE|D3D11_BIND_RENDER_TARGET;
    Ptr<ID3D11Texture2D> terrain;
    hr(device->CreateTexture2D(&desc,nullptr,&terrain),"terrain and crowns");
    hr(device->CreateShaderResourceView(terrain.Get(),nullptr,&terrainMap),"canopy heightfield");
    constexpr UINT strip=256;
    vector<u32> cells(strip*head[1]);
    for(UINT j=0;j<head[2];j+=strip){
        g::read(input,cells.data(),cells.size());
        D3D11_BOX box{0,j,0,head[1],j+strip,1};
        cx->UpdateSubresource(terrain.Get(),0,&box,cells.data(),head[1]*4,0);
    }
    cx->GenerateMips(terrainMap.Get());
}
void Display::maps(){
    const auto all=bytes(dataDir/"maps.gtx");
    check(all.size()>=16,"texture header");
    const unsigned* h=(const unsigned*)all.data();
    check(h[0]==1&&h[1]<1024&&h[2]<=4096&&h[3]<=14,"texture bounds");
    D3D11_TEXTURE2D_DESC td{};td.ArraySize=h[1];td.Width=td.Height=h[2];td.MipLevels=h[3];
    td.Usage=D3D11_USAGE_IMMUTABLE;td.BindFlags=D3D11_BIND_SHADER_RESOURCE;td.SampleDesc.Count=1;
    vector<D3D11_SUBRESOURCE_DATA> init[2];
    size_t offset=16;
    for(unsigned k=0;k<h[1];++k)for(int kind=0;kind<2;++kind)for(unsigned i=0;i<h[3];++i){
        unsigned w=max(1u,h[2]>>i);D3D11_SUBRESOURCE_DATA e{};e.pSysMem=all.data()+offset;e.SysMemPitch=w*4;
        offset+=w*w*4;check(offset<=all.size(),"mip chain");init[kind].push_back(e);
    }
    check(offset==all.size(),"texture length");
    for(int j=0;j<2;j++){
        td.Format=j?DXGI_FORMAT_R8G8B8A8_UNORM:DXGI_FORMAT_R8G8B8A8_UNORM_SRGB;
        Ptr<ID3D11Texture2D> array;
        hr(device->CreateTexture2D(&td,init[j].data(),&array),"World material array");
        Ptr<ID3D11ShaderResourceView> srv;hr(device->CreateShaderResourceView(array.Get(),nullptr,&srv),"World material array view");
        if(j)normalMaps=move(srv);else albedoMaps=move(srv);
    }
    logline("Surface arrays ",h[1]," layers, ",h[2]," px, ",all.size()/(1024*1024)," MiB");
}
void Display::updateUI(const vector<uint32_t>& pix){
    D3D11_MAPPED_SUBRESOURCE data{};
    hr(cx->Map(ui.Get(),0,D3D11_MAP_WRITE_DISCARD,0,&data),"Overlay map");
    if(pix.empty())memset(data.pData,0,size_t(data.RowPitch)*height);
    else for(int i=0;i<height;++i)memcpy((char*)data.pData+i*data.RowPitch,pix.data()+size_t(i)*width,width*4);
    cx->Unmap(ui.Get(),0);
}
bool Display::present(bool sync){
    if(!swap){cx->Flush();return false;}
    HRESULT ret=swap->Present(sync?1:0,!sync&&allowTearing?DXGI_PRESENT_ALLOW_TEARING:0);
    if(ret==DXGI_STATUS_OCCLUDED){
        if(!occluded)logline("DXGI_STATUS_OCCLUDED (0x087a0001) at ",visiblePresents," visible presents");
        occluded=true;++occludedPresents;
        if(!benchmark)Sleep(55);
        return false;
    }
    if(occluded)logline("DXGI foreground restored after ",occludedPresents," unavailable frames");
    occluded=false;++visiblePresents;
    if(FAILED(ret)){logline("device removal ",device->GetDeviceRemovedReason());hr(ret,"Present");}
    return true;
}
void Display::snap(const fs::path& dest){
    D3D11_TEXTURE2D_DESC td{};output->GetDesc(&td);
    td.BindFlags=0;td.MiscFlags=0;td.Usage=D3D11_USAGE_STAGING;td.CPUAccessFlags=D3D11_CPU_ACCESS_READ;
    Ptr<ID3D11Texture2D> download;hr(device->CreateTexture2D(&td,nullptr,&download),"Still buffer");
    cx->CopyResource(download.Get(),output.Get());
    D3D11_MAPPED_SUBRESOURCE mapped{};hr(cx->Map(download.Get(),0,D3D11_MAP_READ,0,&mapped),"Read frame");
    vector<unsigned char> data(size_t(width)*height*4);
    for(int i=0;i<height;++i)memcpy(data.data()+size_t(width)*4*i,(char*)mapped.pData+mapped.RowPitch*i,width*4);
    cx->Unmap(download.Get(),0);
    Ptr<IWICImagingFactory> f;hr(CoCreateInstance(CLSID_WICImagingFactory,nullptr,CLSCTX_INPROC_SERVER,IID_PPV_ARGS(&f)),"WIC factory");
    Ptr<IWICStream> stream;hr(f->CreateStream(&stream),"WIC stream");hr(stream->InitializeFromFilename(dest.c_str(),GENERIC_WRITE),"Capture file");
    Ptr<IWICBitmapEncoder> encoder;hr(f->CreateEncoder(GUID_ContainerFormatPng,nullptr,&encoder),"PNG encoder");
    hr(encoder->Initialize(stream.Get(),WICBitmapEncoderNoCache),"Initialize PNG");
    Ptr<IWICBitmapFrameEncode> image;hr(encoder->CreateNewFrame(&image,nullptr),"PNG frame");
    hr(image->Initialize(nullptr),"Initialize frame");hr(image->SetSize(width,height),"PNG dimensions");auto format=GUID_WICPixelFormat32bppBGRA;
    hr(image->SetPixelFormat(&format),"PNG format");check(IsEqualGUID(format,GUID_WICPixelFormat32bppBGRA),"unsupported pixel order");
    hr(image->WritePixels(height,width*4,UINT(data.size()),data.data()),"PNG data");
    hr(image->Commit(),"Commit image");hr(encoder->Commit(),"Commit PNG");
}
void GpuTimer::init(ID3D11Device* d){
    D3D11_QUERY_DESC t{D3D11_QUERY_TIMESTAMP,0},q{D3D11_QUERY_TIMESTAMP_DISJOINT,0};
    for(auto& f:frame){
        hr(d->CreateQuery(&q,&f.disjoint),"Timestamp clock");
        for(auto& mark:f.time)hr(d->CreateQuery(&t,&mark),"GPU timestamp");
    }
}
void GpuTimer::begin(ID3D11DeviceContext* ctx){
    auto& f=frame[cursor];active=false;
    if(f.used){
        D3D11_QUERY_DATA_TIMESTAMP_DISJOINT clock{};uint64_t t[9]={};
        bool ok=ctx->GetData(f.disjoint.Get(),&clock,sizeof(clock),D3D11_ASYNC_GETDATA_DONOTFLUSH)==S_OK;
        if(ok)for(int i=0;i<f.points;i++)ok&=(ctx->GetData(f.time[i].Get(),t+i,sizeof(*t),D3D11_ASYNC_GETDATA_DONOTFLUSH)==S_OK);
        if(!ok){cursor=(cursor+1)%12;return;}
        if(!clock.Disjoint&&clock.Frequency>0&&t[f.points-1]>t[0]){
            const double coef=1000./double(clock.Frequency);
            total=float(double(t[f.points-1]-t[0])*coef);
            for(int i=1;i<f.points;++i)regionMS[i-1]=float(double(t[i]-t[i-1])*coef);
            serial++;
        }
        f.used=false;
    }
    f.points=0;active=true;ctx->Begin(f.disjoint.Get());mark(ctx);
}
void GpuTimer::mark(ID3D11DeviceContext* ctx){
    if(active){auto& f=frame[cursor];if(f.points<9)ctx->End(f.time[f.points++].Get());}
}
void GpuTimer::end(ID3D11DeviceContext* ctx){
    if(active){mark(ctx);auto& f=frame[cursor];ctx->End(f.disjoint.Get());f.used=true;cursor=(cursor+1)%12;}
}
}
