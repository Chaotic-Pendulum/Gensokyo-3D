    bool highShot=false;
    // Reserve full 16:9 output only while taking the high resolution still.
    // The window and its swap chain never resize or enter exclusive mode.
    void still4k(const fs::path& dest){
        auto& r=renderer;auto& d=display;
        const int width=d.width,height=d.height,level=r.level;
        float scale=r.scale,bias=r.distanceBias;
        auto outputTexture=d.output;auto target=d.outputView;auto screenUI=d.uiSrv;
        auto pose=camera;
        Fence fence(d);
        auto restore=[&]{
            d.cx->OMSetRenderTargets(0,nullptr,nullptr);forgetSRV(d.cx.Get());
            d.output=outputTexture;d.outputView=target;d.uiSrv=screenUI;
            d.width=width;d.height=height;r.change(level,scale);
            r.distanceBias=bias;r.reset=true;r.overlayUpdate();dirty=true;
        };
        try{
            d.cx->OMSetRenderTargets(0,nullptr,nullptr);forgetSRV(d.cx.Get());
            D3D11_TEXTURE2D_DESC desc{};d.output->GetDesc(&desc);
            desc.Width=3840;desc.Height=2160;desc.MiscFlags=0;desc.BindFlags=D3D11_BIND_RENDER_TARGET;
            d.output.Reset();d.outputView.Reset();d.uiSrv.Reset();
            hr(d.device->CreateTexture2D(&desc,nullptr,&d.output),"photo texture");
            hr(d.device->CreateRenderTargetView(d.output.Get(),nullptr,&d.outputView),"photo output");
            d.width=3840;d.height=2160;r.change(3,1.f);
            int good=0;double started=now();
            while(good<34&&now()-started<7.){
                r.render(pose,0.f,true);fence.send();
                good+=1;
                if((r.viewPlan.deferred||r.viewPlan.missing)&&now()-started<4.)good=0;
                if(!testing&&thermal.get()>=80)break;
            }
            fence.settle();d.snap(dest);
            logline("4K still ",utf8(dest.filename().wstring())," frames ",good," seconds ",now()-started);
        }catch(...){restore();throw;}
        restore();
    }
    fs::path photoName(bool full){
        auto dir=root/L"取景";fs::create_directories(dir);
        SYSTEMTIME t{};GetLocalTime(&t);
        wchar_t stamp[80]{};
        swprintf(stamp,80,L"%04d-%02d-%02d_%02d-%02d-%02d-%03d",t.wYear,t.wMonth,t.wDay,t.wHour,t.wMinute,t.wSecond,t.wMilliseconds);
        auto k=wide(nav.sites[renderer.primary].id);
        return dir/(k+L"_"+stamp+(full?L"_4K.png":L".png"));
    }
    // Automated inspection resolves the same renderer to a stable view.
    // Snapshot calls are kept completely separate from frame-time benchmarks.
    void catalogueAudit(bool roads){
        auto& r=renderer;
        Fence fence(display);auto& stream=r.storage;
        ofstream list(output/(roads?"traces.tsv":"poses.tsv"),ios::binary);
        list<<"location\tindex\tname\tfilename\tx\ty\tz\tyaw\tpitch\tmm\tinternal_x\tinternal_y\twaited\tmissing\tdelay\tmetres\n";
        int shots=0;auto start=now();
        int target=clamp(args.number(L"--samples",13),5,60);
        while(!stream.settled()&&now()-start<16.){stream.pump();Sleep(2);}
        auto sample=[&](int k,Camera c,int m,string label,string title,float metres){
            if(!running)return;
            camera=c;
            r.enter(k,true);r.follow=k;r.reset=true;
            auto before=now();int frames=0,good=0;
            while(good<target){
                if(!(frames%16))events();
                r.render(camera,0.f,true);fence.send();++frames;
                bool ready=!r.viewPlan.missing&&!r.viewPlan.deferred&&r.undergrowth.settled();
                if(ready||now()-before>1.4)++good;else good=0;
                check(now()-before<15.,"catalogue load");
            }
            fence.settle();
            ostringstream file;file<<label<<'-'<<setw(4)<<setfill('0')<<m<<".png";
            display.snap(output/file.str());
            list<<nav.sites[k].id<<'\t'<<m<<'\t'<<title<<'\t'<<file.str()<<fixed<<setprecision(6)<<'\t'<<c.p.x<<'\t'
                <<c.p.y<<'\t'<<c.p.z<<'\t'<<c.yaw<<'\t'<<c.pitch<<'\t'<<c.lens<<'\t'<<r.w<<'\t'<<r.h<<'\t'
                <<frames<<'\t'<<r.viewPlan.missing<<'\t'<<r.viewPlan.deferred<<'\t'<<metres<<'\n';
            ++shots;if(shots%8==0)list.flush();
        };
        if(!roads){
            int low=args.number(L"--first-lens",0),high=args.number(L"--last-lens",6000);
            string filter=","+utf8(args.get(L"--zones",L""))+",";
            for(int k=0;k<int(nav.sites.size());k++){
                auto& name=nav.sites[k].id;
                if(filter!=",,"&&filter.find(","+name+",")==string::npos)continue;
                if(!r.loaded(k))continue;
                for(int j=0;j<int(nav.moments[k].size());j++){
                    if(j<low||j>high)continue;
                    auto& view=nav.moments[k][j];
                    sample(k,view.second,j,name,view.first,0.f);
                }
                logline("Surveyed cameras ",name," cumulative ",shots," time ",now()-start);
            }
        }else{
            float stride=clamp(args.scalar(L"--stride",125.f),2.f,1000.f);
            int leg=args.number(L"--road",0);
            for(int j=0;j<int(nav.tracks.size());j++){
                if(leg&&leg!=j+1)continue;
                const auto& path=nav.tracks[j];float length=path.length.back();
                vector<float> stations{0.f,length};
                for(float v=stride;v<length;v+=stride)stations.push_back(v);
                for(float v:path.thresholds)for(float ahead:{-15.f,-1.f,.7f,12.f})stations.push_back(clamp(v+ahead,0.f,length));
                sort(stations.begin(),stations.end());int m=0;
                for(float v:stations){
                    int k=path.atZone(v);
                    sample(k,travel(path,v,false),m++,"leg"+to_string(j+1),utf8(nav.roads[j].name),v);
                }
            }
        }
        list.close();
        logline("Survey completed ",shots," images in ",now()-start," s");
    }
