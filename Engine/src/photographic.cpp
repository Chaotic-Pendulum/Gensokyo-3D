#include "photographic.hpp"
namespace g {
static Ptr<ID3D11ShaderResourceView> volume(ID3D11Device* dev,DXGI_FORMAT format,u32 bpp,void* raw,u32 nx,u32 ny,u32 nz){
    D3D11_TEXTURE3D_DESC desc{};
    desc.Width=nx;desc.Height=ny;desc.Depth=nz;desc.BindFlags=D3D11_BIND_SHADER_RESOURCE;
    desc.Format=format;desc.MipLevels=1;desc.Usage=D3D11_USAGE_IMMUTABLE;
    D3D11_SUBRESOURCE_DATA initial{raw,nx*bpp,nx*ny*bpp};
    Ptr<ID3D11Texture3D> tex;hr(dev->CreateTexture3D(&desc,&initial,&tex),"Illumination texture");
    Ptr<ID3D11ShaderResourceView> srv;hr(dev->CreateShaderResourceView(tex.Get(),nullptr,&srv),"Illumination view");
    return srv;
}
Ptr<ID3D11ShaderResourceView> gradeLut(ID3D11Device* dev){
    auto raw=g::bytes(dataDir/"AgX-Look.lut");
    check(raw.size()==65*65*65*8,"unknown OCIO cube");
    return volume(dev,DXGI_FORMAT_R16G16B16A16_FLOAT,8,raw.data(),65,65,65);
}
void Irradiance::readFiles(ID3D11Device* dev,const string& tag){
    auto shadow=dataDir/(tag+".sun"),light=dataDir/(tag+".rgi");
    if(fs::exists(shadow)){
        ifstream f(shadow,ios::binary);
        u32 header[2];g::read(f,header,2);u32 n=header[1];
        check(header[0]==0x30505553u&&n>=256&&n<=12288&&fs::file_size(shadow)==120ull+2ull*n*n,"sun map");
        g::read(f,&info.projection,1);g::read(f,&info.sunParams,1);g::read(f,&info.sourceDir,1);g::read(f,&info.sourceRGB,1);
        vector<u16> z(size_t(n)*n);g::read(f,z.data(),z.size());
        D3D11_TEXTURE2D_DESC d{};d.Width=n;d.Height=n;d.MipLevels=d.ArraySize=1;
        d.Format=DXGI_FORMAT_R16_UNORM;d.SampleDesc.Count=1;
        d.Usage=D3D11_USAGE_IMMUTABLE;d.BindFlags=D3D11_BIND_SHADER_RESOURCE;
        D3D11_SUBRESOURCE_DATA data{z.data(),n*2,0};
        Ptr<ID3D11Texture2D> tex;
        hr(dev->CreateTexture2D(&d,&data,&tex),"Directional depth");
        hr(dev->CreateShaderResourceView(tex.Get(),nullptr,&sun),"Directional SRV");
        info.strength.x=1.f/n;
    }
    if(fs::exists(light)){
        ifstream f(light,ios::binary);
        u32 hdr[5];g::read(f,hdr,5);
        u32 nx=hdr[1],ny=hdr[2],nz=hdr[3];
        u64 n=u64(nx)*ny*nz;
        check(hdr[0]==0x31494752u&&n>0&&n<16777216&&fs::file_size(light)==92ull+12*n,"irradiance data");
        V3 minimum,extent;
        g::read(f,&minimum,1);g::read(f,&extent,1);
        g::read(f,&info.sourceDir,1);g::read(f,&info.sourceRGB,1);
        V4 sourceAmbient;g::read(f,&sourceAmbient,1);
        info.rangeMin={minimum,1.f};info.inverseRange={1/extent.x,1/extent.y,1/extent.z,1.f};
        info.probeBias={extent.x/nx,extent.y/ny,extent.z/nz,0.f};
        vector<char> samples(n*8);
        g::read(f,samples.data(),samples.size());
        energy=volume(dev,DXGI_FORMAT_R16G16B16A16_FLOAT,8,samples.data(),nx,ny,nz);
        g::read(f,samples.data(),n*4);
        direction=volume(dev,DXGI_FORMAT_R8G8B8A8_UNORM,4,samples.data(),nx,ny,nz);
    }
    auto radiance=dataDir/(tag+".rcube");
    if(fs::exists(radiance)){
        ifstream f(radiance,ios::binary);
        u32 header[4];g::read(f,header,4);
        u32 n=header[1],count=header[2];
        check(header[0]==0x31435053u&&count>0&&count<=4&&n>0&&n<=512,"reflection layout");
        check(fs::file_size(radiance)==16ull+16ull*count+8ull*n*n*6ull*count,"incomplete reflections");
        g::read(f,info.anchors,count);
        D3D11_TEXTURE2D_DESC t{};t.Width=n;t.Height=n;t.ArraySize=6*count;t.MipLevels=1;
        while(n>>t.MipLevels)++t.MipLevels;
        t.Format=DXGI_FORMAT_R16G16B16A16_FLOAT;t.SampleDesc.Count=1;
        t.Usage=D3D11_USAGE_DEFAULT;t.BindFlags=D3D11_BIND_SHADER_RESOURCE|D3D11_BIND_RENDER_TARGET;
        t.MiscFlags=D3D11_RESOURCE_MISC_TEXTURECUBE|D3D11_RESOURCE_MISC_GENERATE_MIPS;
        Ptr<ID3D11Texture2D> array;hr(dev->CreateTexture2D(&t,nullptr,&array),"reflection map");
        Ptr<ID3D11DeviceContext> context;dev->GetImmediateContext(&context);
        vector<char> pixels(n*n*8);
        for(unsigned j=0;j<6*count;j++){
            g::read(f,pixels.data(),pixels.size());
            context->UpdateSubresource(array.Get(),j*t.MipLevels,nullptr,pixels.data(),n*8,0);
        }
        D3D11_SHADER_RESOURCE_VIEW_DESC view{};view.Format=t.Format;
        view.ViewDimension=D3D11_SRV_DIMENSION_TEXTURECUBEARRAY;
        view.TextureCubeArray.NumCubes=count;view.TextureCubeArray.MipLevels=t.MipLevels;
        hr(dev->CreateShaderResourceView(array.Get(),&view,&specular),"reflection sampler");
        context->GenerateMips(specular.Get());
        info.reflection={float(count),float(t.MipLevels-1),0,0};
    }
    auto fog=dataDir/(tag+".atm");
    if(fs::exists(fog)){
        ifstream stream(fog,ios::binary);u32 head[4];
        g::read(stream,head,4);
        size_t n=size_t(head[1])*head[2]*head[3];
        check(head[0]==0x324d5441u&&n>0&&n<15000000&&fs::file_size(fog)==56+n*8,"atmosphere layout");
        V3 minimum,size;
        g::read(stream,&minimum,1);g::read(stream,&size,1);g::read(stream,&info.hazeParams,1);
        info.hazeMin={minimum,1.f};
        info.hazeInv={1.f/size.x,1.f/size.y,1.f/size.z,max(.015f,min(.86f,max3(size)*.0027f))};
        vector<char> data(n*8);g::read(stream,data.data(),n*8);
        medium=volume(dev,DXGI_FORMAT_R16G16B16A16_FLOAT,8,data.data(),head[1],head[2],head[3]);
    }
    ifstream exposureFile(dataDir/"exposure.tsv");
    string area;float value=1.f;
    while(exposureFile>>area>>value)if(area==tag){exposure=value;break;}
}
}
