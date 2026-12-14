    Interior addresses;
    vector<pair<int,Camera>> visits;
    Path3 localWalk;
    float localTime=0;
    int passageZone=-1;
    wchar_t startingQuery=0;
    void focusCamera(int index){
        const auto& views=nav.moments.at(renderer.primary);
        if(index<0||index>=int(views.size()))return;
        remember();stopLocal();resetKeys();road=-1;photo=-1;renderer.reset=true;
        renderer.state.directory=false;renderer.state.help=false;renderer.state.menu=false;
        camera=views[index].second;
        notify(nav.sites[renderer.primary].name+L"    /    "+wide(views[index].first)+L"    "+wide(num(camera.lens,1))+L" mm    ·    K 取景簿",3.2);
    }
    void remember(){
        if(renderer.primary<0)return;
        if(!visits.empty()&&visits.back().first==renderer.primary&&len(visits.back().second.p-camera.p)<.05f)return;
        visits.emplace_back(renderer.primary,camera);
        if(visits.size()>28)visits.erase(visits.begin());
    }
    void stopLocal(bool stopFoot=true){localWalk=Path3{};localTime=0;passageZone=-1;if(stopFoot)releaseFooting();}
    void filterRooms(){
        addresses.search(renderer.state,renderer.primary,camera.p);
        dirty=true;
    }
    void openBook(bool cameras=false){
        resetKeys();auto& ui=renderer.state;
        ui.help=ui.menu=false;ui.directory=true;ui.query.clear();ui.category=cameras?3:0;
        startingQuery=cameras?L'K':L'L';filterRooms();
    }
    void viewRoom(bool follow,bool back){
        if(addresses.matches.empty())return;
        int n=addresses.matches[addresses.pick].second;
        if(renderer.state.category==3){focusCamera(n);return;}
        auto& row=addresses.locations[renderer.primary].records[n];
        auto path=addresses.trace(renderer.primary,n,back);
        if(path.points.empty())return;
        remember();resetKeys();road=-1;tracked=-1;photo=-1;
        renderer.state.directory=false;renderer.state.hidden=false;renderer.reset=true;
        stopLocal();camera.lens=0;camera.shiftX=camera.shiftY=0;camera.fov=72.f*pi/180;
        if(follow&&path.length.back()>.06f){
            localWalk=move(path);localTime=0;passageZone=renderer.primary;
            camera.p=localWalk.points.front();
            V3 facing=localWalk.at(1.f)-camera.p;
            camera.yaw=atan2f(facing.x,facing.y);camera.pitch=-.025f;
            notify(row.name+L"    ·    原始足迹引导　X 停下",4.);
        }else {
            camera.p=path.points.back();
            V3 heading=path.at(max(0.f,path.length.back()-1.4f))-camera.p;
            if(!row.interior)heading=-heading;
            if(len2(heading)<.001f)heading=row.door-camera.p;
            camera.yaw=atan2f(heading.x,heading.y);camera.pitch=-.055f;camera.fov=72.f*pi/180;
            notify(row.name+L"   "+row.code+L"   ·   退格返回   L 门牌簿",5.);
        }
    }
    void roomKey(int v){
        auto& ui=renderer.state;
        if(v==VK_ESCAPE){ui.directory=false;resetKeys();dirty=true;return;}
        if(v==VK_TAB){ui.category=(ui.category+1)%4;ui.query.clear();filterRooms();return;}
        if(v==VK_BACK){if(!ui.query.empty())ui.query.pop_back();filterRooms();return;}
        if(v==VK_RETURN){viewRoom(key[VK_SHIFT]||key[VK_CONTROL],key[VK_CONTROL]);return;}
        int delta=v==VK_UP?-1:v==VK_DOWN?1:(v==VK_LEFT||v==VK_PRIOR)?-10:(v==VK_RIGHT||v==VK_NEXT)?10:0;
        if(delta){addresses.select(ui,addresses.pick+delta);dirty=true;}
    }
    void stepInside(float dt){
        float distance=localWalk.length.back();
        localTime=min(distance,localTime+dt*(key[VK_SHIFT]?6.f:1.84f));
        auto a=localWalk.at(localTime);
        V3 b=localWalk.at(localTime+1.18f)-localWalk.at(localTime-.22f);
        camera.p={a.x,a.y,lerp(camera.p,a,1.f-expf(-dt*18.f)).z};
        if(len2(b)>.0001f){
            camera.yaw+=remainderf(atan2f(b.x,b.y)-camera.yaw,pi*2)*(1.f-expf(-dt*7.4f));
            camera.pitch+=(clamp(atan2f(b.z,max(.1f,sqrtf(b.x*b.x+b.y*b.y)))*.44f-.045f,-.41f,.37f)-camera.pitch)*(1.f-expf(-dt*5.f));
        }
        if(localTime>=distance){
            camera.p=a;stopLocal();notify(L"已到达　·　退格返回上一处");
        }
    }
