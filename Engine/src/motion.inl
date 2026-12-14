// Off-screen motion proofs. Copy only this renderer's own back buffer.
// The camera track is a separate time line from benchmark wall-clock timing.
struct CaptureTape{
    Display& screen;
    Ptr<ID3D11Texture2D> ring[3];
    u64 sent=0,written=0;
    ofstream raw;
    HANDLE encoder=nullptr;
    void send(const char* data,size_t bytes){
        if(!encoder){raw.write(data,bytes);return;}
        while(bytes){
            DWORD count=0;
            check(WriteFile(encoder,data,DWORD(min<size_t>(bytes,262144)),&count,nullptr)&&count>0,"encoder pipe");
            data+=count;bytes-=count;
        }
    }
    CaptureTape(Display& d,const fs::path& dest,unsigned frames,bool pipe):screen(d){
        check(d.offscreen,"capture needs an off-screen renderer");
        auto size=u64(d.width)*d.height*4*frames;
        check(frames>0&&frames<=5400,"clip duration");
        check(pipe||(size<=u64(12)*1024*1024*1024&&fs::space(dest).available>size+(10ull<<30)),"capture disk allowance");
        if(pipe){
            encoder=GetStdHandle(STD_OUTPUT_HANDLE);
            check(encoder&&encoder!=INVALID_HANDLE_VALUE&&GetFileType(encoder)==FILE_TYPE_PIPE,"expected an encoder pipe");
        }
        D3D11_TEXTURE2D_DESC desc{};d.output->GetDesc(&desc);
        check(desc.Format==DXGI_FORMAT_B8G8R8A8_UNORM,"BGRA output");
        desc.BindFlags=desc.MiscFlags=0;desc.Usage=D3D11_USAGE_STAGING;
        desc.CPUAccessFlags=D3D11_CPU_ACCESS_READ;
        for(auto& item:ring)hr(d.device->CreateTexture2D(&desc,nullptr,&item),"motion staging");
        if(encoder)return;
        check(!fs::exists(dest/"take.bgra"),"take already exists");
        raw.open(dest/"take.bgra",ios::binary);
        check(!!raw,"open recording");
    }
    void commit(){
        D3D11_MAPPED_SUBRESOURCE frame{};
        auto* staging=ring[written%3].Get();
        hr(screen.cx->Map(staging,0,D3D11_MAP_READ,0,&frame),"download rendered frame");
        unsigned stride=unsigned(screen.width)*4;
        auto* data=static_cast<const char*>(frame.pData);
        if(frame.RowPitch==stride)send(data,size_t(stride)*screen.height);
        else for(int i=0;i<screen.height;i++)send(data+size_t(i)*frame.RowPitch,stride);
        screen.cx->Unmap(staging,0);
        check(!!raw,"recording write");
        written++;
    }
    void add(){
        screen.cx->CopyResource(ring[sent%3].Get(),screen.output.Get());
        screen.cx->Flush();sent++;
        if(sent-written==3)commit();
    }
    void finish(){
        while(written<sent)commit();
        if(!encoder){raw.close();check(!!raw,"recording completed");}
    }
};
void recordMotion(int region,Camera base,int door,int route,float from,float rate,int frames){
    auto& r=renderer;
    int fps=clamp(args.number(L"--fps",30),12,120);
    float length=args.scalar(L"--dolly",0.f),side=args.scalar(L"--truck",0.f);
    float lift=args.scalar(L"--rise",0.f),pan=args.scalar(L"--pan",0.f)*pi/180;
    float tilt=args.scalar(L"--tilt",0.f)*pi/180;
    float metres=args.scalar(L"--focus",0.f);
    float centre=args.scalar(L"--center",0.f);
    float step=1.f/fps;
    float easeInOut=clamp(args.scalar(L"--ease",.225f),0.f,1.f);
    bool barrier=door>=0;
    bool line=route>=0&&route<int(nav.tracks.size());
    auto filmCam=[&](float s){
        Camera eye=base;
        eye.p=base.p+base.right()*(side*s)+base.front()*(length*s);
        eye.p.z+=lift*s;
        if(metres>0){
            auto direction=unit(base.p+base.front()*metres-eye.p);
            eye.yaw=atan2f(direction.x,direction.y);
            eye.pitch=asinf(clamp(direction.z,-1.f,1.f));
        }
        eye.yaw+=pan*s;eye.pitch=clamp(eye.pitch+tilt*s,-1.553f,1.553f);
        return eye;
    };
    CaptureTape tape(display,output,unsigned(frames),args.has(L"--record-to-pipe"));
    ofstream poses(output/"take.csv",ios::binary);
    poses<<"index,seconds,region,x,y,z,yaw,pitch,lens,triangles,peer_triangles,missing,door,render_w,render_h\n";
    camera=barrier||line?base:filmCam(-centre);
    r.enter(region,true);r.state.busy=false;
    Fence fence(display);
    auto warmStart=now();
    while(running){
        events();r.render(camera,0.f,true);fence.send();
        if((fence.frame>=62&&r.storage.settled()&&r.undergrowth.settled()&&!r.viewPlan.deferred&&!r.viewPlan.missing)||now()-warmStart>12.)break;
    }
    fence.settle();lastJump=-100;
    if(barrier)check(r.viewedDoor==door,"inactive first portal");
    int interval=max(0,args.number(L"--keyframes",0));
    int defects=0;
    for(int f=0;f<frames&&running;f++){
        events();float sc=float(f)/max(1,frames-1);
        float s=sc*(1.f-easeInOut)+ease(sc)*easeInOut;
        float prior=float(max(0,f-1))/max(1,frames-1);
        prior=prior*(1.f-easeInOut)+ease(prior)*easeInOut;
        if(barrier){
            auto prev=camera.p;auto& p=nav.gates[door];
            camera.p+=(r.primary==region?p.heading:facing(p.angle,0.f))*(length*(s-prior));
            if(r.primary==region)sweep(prev);
        }else if(line){
            auto& path=nav.tracks[route];float along=from+float(f)*step*rate;
            Camera c=travel(path,along,rate<0.f);
            camera.p=c.p;
            camera.yaw+=remainderf(c.yaw-camera.yaw,pi*2)*(1.f-expf(-step*5.2f));
            camera.pitch+=(c.pitch-camera.pitch)*(1.f-expf(-step*3.1f));
            r.follow=path.atZone(along);
        }else camera=filmCam(s-centre);
        r.render(camera,step,false);tape.add();
        if((interval&&!(f%interval))||(args.has(L"--contact")&&(f==0||f==frames/4||f==frames/2||f==3*frames/4||f==frames-1)))
            display.snap(output/("moment"+to_string(f)+".png"));
        auto peer=r.viewedDoor>=0;
        auto missing=r.viewPlan.missing+(peer?r.peerPlan.missing:0);defects+=missing>0;
        poses<<f<<','<<fixed<<setprecision(6)<<f*step<<','<<nav.sites[r.primary].id<<','
             <<camera.p.x<<','<<camera.p.y<<','<<camera.p.z<<','<<camera.yaw<<','<<camera.pitch<<','<<camera.lens<<','
             <<r.viewPlan.triangles<<','<<(peer?r.peerPlan.triangles:0)<<','<<missing<<','
             <<(peer?nav.gates[r.viewedDoor].id:"")<<','<<r.w<<','<<r.h<<'\n';
        if(f%60==0)poses.flush();
    }
    tape.finish();poses.close();
    logline("Recorded ",tape.written," frames at ",fps," samples/s into ",display.width,"x",display.height,
            " missing frames ",defects," end zone ",nav.sites[r.primary].id);
    check(tape.written==unsigned(frames)&&!defects,"incomplete take");
    if(barrier&&args.has(L"--cross"))check(r.primary==nav.gates[door].dest,"did not pass gate in take");
}
