    OnFoot walker;
    int floorRegion=-1;
    V3 lastGroundQuery{};
    int footSteps=0;
    int walkGear=2;
    static constexpr float walkScales[6]={.5f,.75f,1.f,1.35f,1.8f,2.4f};
    bool jumping=false;
    float jumpVel=0.f;
    V3 safeFeet{};
    double lastWalkSpace=-10.;
    void releaseFooting(){
        jumping=false;jumpVel=0.f;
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
            walker.interactive=!testing;
            currentGround();
            bool landed=testing?walker.land(camera.p,128.f):walker.landInteractive(camera.p);
            if(!landed){
                notify(L"附近没有可站立的位置    ·    飞近建筑或山野再按 T",4.8);
                return;
            }
            remember();stopLocal(false);resetKeys();
            jumping=false;jumpVel=0.f;safeFeet=walker.feet;
            road=-1;photo=-1;renderer.reset=true;renderer.state.walking=true;
            camera.p=walker.feet+V3{0,0,OnFoot::eyeHeight};
            camera.lens=0;camera.shiftX=camera.shiftY=0;camera.fov=68.f*pi/180.f;
            camera.pitch=clamp(camera.pitch,-.41f,.35f);
            notify(L"步行　·　WASD 移动　Shift 快走　滚轮调步速　空格跳跃　双击空格或 T 起飞",4.5);
        }catch(const exception& e){groundError(e);}
    }
    void walkJump(){
        double t=now();
        if(t-lastWalkSpace<.38||(jumping&&t-lastWalkSpace<.65)){
            lastWalkSpace=-10.;
            releaseFooting();velocity={};
            camera.p.z+=.35f;
            notify(L"自由飞行");
            return;
        }
        lastWalkSpace=t;
        if(!jumping){
            jumping=true;
            jumpVel=4.8f;
            safeFeet=walker.feet;
        }
    }
    void walkInput(float dt){
        try{
            walker.interactive=!testing;
            if(floorRegion!=renderer.primary||len2(camera.p-lastGroundQuery)>38.f*38.f)currentGround();
            float base=key[VK_SHIFT]?3.94f:key[VK_CONTROL]?.70f:1.66f;
            float speed=base*(testing?1.f:walkScales[walkGear]);
            auto& ui=renderer.state;ui.speed=speed;
            V3 direction=facing(camera.yaw,0.f)*float(key['W']-key['S'])+camera.right()*float(key['D']-key['A']);
            V3 motion=unit(direction,{})*speed;
            velocity=lerp(velocity,motion,1.f-expf(-dt*21.f));
            if(len2(velocity)<.00015f)velocity={};
            auto last=camera.p;
            if(jumping){
                float prevZ=walker.feet.z;
                jumpVel-=11.5f*dt;
                float nextZ=prevZ+jumpVel*dt;
                float r=(walker.interactive&&!walker.blocked(walker.feet,OnFoot::walkRadius))?OnFoot::walkRadius:OnFoot::radius;
                if(jumpVel>0.f&&walker.blocked({walker.feet.x,walker.feet.y,nextZ},r)){
                    nextZ=prevZ;jumpVel=0.f;
                }
                walker.feet.z=nextZ;
                auto traveled=walker.moveAir(velocity*dt);
                if(traveled>.0001f)++footSteps;
                if(jumpVel<=0.f){
                    V3 above{walker.feet.x,walker.feet.y,prevZ};
                    float floorZ=walker.support(above,OnFoot::rise*.75f,max(.08f,prevZ-nextZ)+.15f);
                    if(floorZ>-2000.f&&nextZ<=floorZ+.03f&&!walker.blocked({walker.feet.x,walker.feet.y,floorZ},OnFoot::radius)){
                        walker.feet.z=floorZ;
                        jumping=false;jumpVel=0.f;safeFeet=walker.feet;
                    }else if(nextZ<safeFeet.z-45.f&&walker.support(above,.5f,220.f)<-2000.f){
                        releaseFooting();notify(L"下方无地面，已切换到自由飞行");return;
                    }
                }
            }else{
                auto traveled=walker.move(velocity*dt);
                if(traveled>.0001f){++footSteps;safeFeet=walker.feet;}
            }
            float height=walker.feet.z+OnFoot::eyeHeight;
            float eye=last.z+(height-last.z)*(1.f-expf(-dt*(jumping?28.f:18.f)));
            if(!jumping)eye=clamp(eye,height-.164f,height+.132f);
            else eye=clamp(eye,height-.45f,height+.45f);
            camera.p={walker.feet.x,walker.feet.y,eye};
            sweep(last);
        }catch(const exception& e){groundError(e);}
    }
