    OnFoot walker;
    int floorRegion=-1;
    V3 lastGroundQuery{};
    int footSteps=0;
    void releaseFooting(){
        if(walker.engaged){renderer.state.walking=false;walker.engaged=false;dirty=true;}
        floorRegion=-1;
    }
    void currentGround(){
        auto& r=renderer;
        walker.clear();
        r.select(camera.p);
        for(int k:r.participating){
            auto& code=r.storage.refs[k]->name;
            if(code=="verge"||code=="forest")continue;
            walker.add(k,code);
        }
        floorRegion=r.primary;lastGroundQuery=camera.p;
    }
    void groundError(const exception& e){
        logline("Walking data unavailable ",e.what());
        releaseFooting();notify(L"此地步行数据未就绪，已切换到自由飞行");
    }
    void settleOnGround(){
        if(walker.engaged){releaseFooting();velocity={};notify(L"自由飞行");return;}
        if(pending>=0||renderer.state.busy)return;
        try{
            currentGround();
            if(!walker.land(camera.p,128.f)){
                notify(L"下方没有可站立的位置    ·    飞近地面再按 T",4.8);
                return;
            }
            remember();stopLocal(false);resetKeys();
            road=-1;photo=-1;renderer.reset=true;renderer.state.walking=true;
            camera.p=walker.feet+V3{0,0,OnFoot::eyeHeight};
            camera.lens=0;camera.shiftX=camera.shiftY=0;camera.fov=68.f*pi/180.f;
            camera.pitch=clamp(camera.pitch,-.41f,.35f);
            notify(L"步行　·　WASD 移动　Shift 快走　T 或空格起飞",4.);
        }catch(const exception& e){groundError(e);}
    }
    void walkInput(float dt){
        try{
            if(floorRegion!=renderer.primary||len2(camera.p-lastGroundQuery)>38.f*38.f)currentGround();
            float speed=key[VK_SHIFT]?3.94f:key[VK_CONTROL]?.70f:1.66f;
            auto& ui=renderer.state;ui.speed=speed;
            V3 direction=facing(camera.yaw,0.f)*float(key['W']-key['S'])+camera.right()*float(key['D']-key['A']);
            V3 motion=unit(direction,{})*speed;
            velocity=lerp(velocity,motion,1.f-expf(-dt*21.f));
            if(len2(velocity)<.00015f)velocity={};
            auto last=camera.p;
            auto traveled=walker.move(velocity*dt);
            if(traveled>.0001f)++footSteps;
            float height=walker.feet.z+OnFoot::eyeHeight;
            float eye=last.z+(height-last.z)*(1.f-expf(-dt*18.f));
            eye=clamp(eye,height-.164f,height+.132f);
            camera.p={walker.feet.x,walker.feet.y,eye};
            sweep(last);
        }catch(const exception& e){groundError(e);}
    }
