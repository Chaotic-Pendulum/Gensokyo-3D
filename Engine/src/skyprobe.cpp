#include "renderer.hpp"
namespace g {
struct Hemisphere {
    Mat4 light{};
    V4 origin,cell,dim,dir;
};
// This pass runs during offline preparation. It never appears in the frame loop.
void bakeVolumes(Renderer& r,const string& filter,int count,int dimension,bool replace){
    Display& d=*r.d;auto dev=d.device.Get();auto cx=d.cx.Get();auto& storage=r.storage;
    const auto source=bytes(root/"shaders"/"SkyProbeCS.cso");
    Ptr<ID3D11ComputeShader> shader;
    hr(dev->CreateComputeShader(source.data(),source.size(),nullptr,&shader),"Sky visibility kernel");
    auto params=buffer(dev,D3D11_BIND_CONSTANT_BUFFER,sizeof(Hemisphere));auto cb=params.Get();
    cx->CSSetConstantBuffers(0,1,&cb);cx->CSSetShader(shader.Get(),nullptr,0);
    Target map;map.make(dev,dimension,dimension,DXGI_FORMAT_UNKNOWN,true);
    auto view=d.viewBuf.Get();cx->VSSetConstantBuffers(0,1,&view);cx->PSSetConstantBuffers(0,1,&view);
    cx->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);cx->IASetInputLayout(d.layout.Get());
    cx->VSSetShader(d.shadowVS.Get(),nullptr,0);cx->RSSetState(d.meshRaster.Get());
    cx->OMSetDepthStencilState(d.farDepth.Get(),0);
    ID3D11SamplerState* sampler=d.surfaceSampler.Get();cx->PSSetSamplers(0,1,&sampler);
    auto colors=d.albedoMaps.Get();cx->PSSetShaderResources(1,1,&colors);
    D3D11_QUERY_DESC qd{D3D11_QUERY_EVENT,0};Ptr<ID3D11Query> gate;
    hr(dev->CreateQuery(&qd,&gate),"Sky fence");
    auto wait=[&](){
        cx->End(gate.Get());cx->Flush();double start=now();
        while(true){
            HRESULT code=cx->GetData(gate.Get(),nullptr,0,0);
            if(code==S_OK)break;
            hr(code,"Sky occlusion synchronization");Sleep(1);
            check(now()-start<20,"Sky fence timeout");
        }
    };
    check(count>=8&&count<=60,"probe samples");
    ifstream in(dataDir/"probes.tsv");check(!!in,"probes.tsv");
    string id;V3 a,b;unsigned nx,ny,nz;
    while(in>>id>>a.x>>a.y>>a.z>>b.x>>b.y>>b.z>>nx>>ny>>nz){
        string delimited=","+filter+",";
        if(!filter.empty()&&delimited.find(","+id+",")==string::npos)continue;
        fs::path path=dataDir/(id+".svo");
        if(!replace&&fs::exists(path))continue;
        check(nx*ny*nz<22000000&&nx&&ny&&nz,"invalid grid extent");
        int k=r.nav->index(id);check(k>=0&&r.available(k),"unknown location");
        Region& z=*storage.refs[k];
        V3 cell{b.x/nx,b.y/ny,b.z/nz};
        float extent=len(b)*.547f;
        float span=max(390.f,extent*4);
        auto t0=now();
        RenderPlan plan;plan.kind=1;
        Frustum bounds;
        bounds.set(orthographic(extent,extent*2.5f)*viewMatrix(a+V3{0,0,extent*1.25f},{0,0,-1},{0,1,0}));
        float density=1.3f;
        for(int iter=0;iter<20;iter++){
            storage.pump();plan.clear();plan.heightF=dimension*.74f;
            plan.visit(z,storage,bounds,a,density,extent*1.8f);
            storage.submit();
            while(!storage.settled()&&now()-t0<35.){storage.pump();Sleep(1);}
            if(plan.triangles>10500000&&density>.21f){
                density*=max(.48f,sqrtf(9500000.f/plan.triangles));continue;
            }
            if(iter>=1&&plan.deferred==0)break;
        }
        check(plan.triangles>0&&plan.missing==0,"incomplete visibility set");plan.upload(dev,cx);
        D3D11_TEXTURE3D_DESC desc{};
        desc.Width=nx;desc.Height=ny;desc.Depth=nz;desc.Format=DXGI_FORMAT_R32_UINT;
        desc.MipLevels=1;desc.Usage=D3D11_USAGE_DEFAULT;desc.BindFlags=D3D11_BIND_UNORDERED_ACCESS;
        Ptr<ID3D11Texture3D> sum,staging;hr(dev->CreateTexture3D(&desc,nullptr,&sum),"voxel grid");
        Ptr<ID3D11UnorderedAccessView> grid;hr(dev->CreateUnorderedAccessView(sum.Get(),nullptr,&grid),"visibility receiver");
        desc.Usage=D3D11_USAGE_STAGING;desc.BindFlags=0;desc.CPUAccessFlags=D3D11_CPU_ACCESS_READ;
        hr(dev->CreateTexture3D(&desc,nullptr,&staging),"readback volume");
        unsigned clear[4]{};cx->ClearUnorderedAccessViewUint(grid.Get(),clear);
        ViewBlock constants{};
        Hemisphere value{};
        value.origin={a-b*.5f,extent*1.2f/dimension/span};
        value.cell={cell,0};value.dim={float(nx),float(ny),float(nz),float(dimension)};
        for(int j=0;j<count;j++){
            float h=(j+.5f)/count,th=(j+.51f)*2.39996323f;
            float rxy=sqrtf(1.f-h*h);
            V3 dir{rxy*cosf(th),rxy*sinf(th),h};
            value.light=orthographic(extent,span)*viewMatrix(a+dir*(span*.5f),-dir);
            constants.shadow[0]=value.light;value.dir=V4(dir,0);
            update(cx,d.viewBuf.Get(),&constants,sizeof(constants));
            cx->OMSetRenderTargets(0,nullptr,map.dsv.Get());viewport(cx,dimension,dimension);
            cx->ClearDepthStencilView(map.dsv.Get(),D3D11_CLEAR_DEPTH,1,0);
            cx->PSSetShader(nullptr,nullptr,0);plan.execute(cx,2);
            cx->PSSetShader(d.maskPS.Get(),nullptr,0);plan.execute(cx,3);
            cx->OMSetRenderTargets(0,nullptr,nullptr);
            update(cx,cb,&value,sizeof(value));
            auto srv=map.srv.Get();auto uav=grid.Get();
            cx->CSSetShaderResources(0,1,&srv);cx->CSSetUnorderedAccessViews(0,1,&uav,nullptr);
            cx->Dispatch((nx+3)/4,(ny+3)/4,(nz+3)/4);
            srv=nullptr;uav=nullptr;cx->CSSetShaderResources(0,1,&srv);cx->CSSetUnorderedAccessViews(0,1,&uav,nullptr);
            if((j%4)==3)wait();
        }
        cx->CopyResource(staging.Get(),sum.Get());wait();
        D3D11_MAPPED_SUBRESOURCE m{};hr(cx->Map(staging.Get(),0,D3D11_MAP_READ,0,&m),"read baked volume");
        auto tmp=path;tmp.replace_extension(".vtmp");
        ofstream file(tmp,ios::binary);u32 header[]={0x304f5653u,nx,ny,nz,u32(count)};g::write(file,header,5);
        V3 o=a-b*.5f;g::write(file,&o,1);g::write(file,&b,1);
        uint64_t probes=0;uint64_t brightness=0;
        for(unsigned iz=0;iz<nz;++iz)for(unsigned iy=0;iy<ny;++iy){
            auto row=(unsigned char*)m.pData+iz*m.DepthPitch+iy*m.RowPitch;
            g::write(file,row,nx*4);
            if(!(iy%5))for(unsigned ix=0;ix<nx;ix+=5){probes++;brightness+=row[ix*4];}
        }
        cx->Unmap(staging.Get(),0);file.close();check(!!file,"write volume");
        check(MoveFileExW(tmp.c_str(),path.c_str(),MOVEFILE_REPLACE_EXISTING),"commit visibility");
        logline("Sky visibility ",id," ",nx,"x",ny,"x",nz," ",plan.triangles," triangles mean openness ",
                 double(brightness)/(4.*count*probes)," time ",now()-t0);
    }
}
}
