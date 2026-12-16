    OnFoot walker;
    int floorRegion=-1;
    V3 lastGroundQuery{};
    int footSteps=0;
    int walkGear=2;
    static constexpr float walkScales[6]={.5f,.75f,1.f,1.35f,1.8f,2.4f};
    bool jumping=false;
    int jumpCount=0;
    float jumpVel=0.f;
    V3 safeFeet{};
    void releaseFooting(){
        jumping=false;jumpCount=0;jumpVel=0.f;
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
            jumping=false;jumpCount=0;jumpVel=0.f;safeFeet=walker.feet;
            road=-1;photo=-1;renderer.reset=true;renderer.state.walking=true;
            camera.p=walker.feet+V3{0,0,OnFoot::eyeHeight};
            camera.lens=0;camera.shiftX=camera.shiftY=0;camera.fov=68.f*pi/180.f;
            camera.pitch=clamp(camera.pitch,-.41f,.35f);
            notify(L"步行　·　WASD 移动　Shift 快走　滚轮调步速　空格跳跃（可二段跳）　T 起飞",4.5);
        }catch(const exception& e){groundError(e);}
    }
    void walkJump(){
        if(!jumping){
            jumping=true;
            jumpCount=1;
            jumpVel=4.8f;
            safeFeet=walker.feet;
        }else if(jumpCount<2){
            jumpCount=2;
            jumpVel=4.6f;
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
                float r=(walker.interactive&&!walker.blockedBand(walker.feet,OnFoot::walkRadius,.04f))?OnFoot::walkRadius:OnFoot::radius;
                if(jumpVel>0.f){
                    if(walker.blockedBand({walker.feet.x,walker.feet.y,nextZ},r,.05f)){
                        nextZ=prevZ;jumpVel=0.f;
                    }
                    walker.feet.z=nextZ;
                    auto traveled=walker.moveAir(velocity*dt);
                    if(traveled>.0001f)++footSteps;
                    // Uphill clamp during ascent: never allow feet below walkable grass surface at the new XY.
                    float upFloor=walker.footprintSupport(walker.feet,OnFoot::rise+.12f,.05f);
                    if(upFloor>walker.feet.z)walker.feet.z=upFloor;
                }else{
                    // Move horizontally first at prevZ, then sweep vertically down to nextZ.
                    auto traveled=walker.moveAir(velocity*dt);
                    if(traveled>.0001f)++footSteps;
                    float highZ=max(prevZ,walker.feet.z);
                    V3 above{walker.feet.x,walker.feet.y,highZ};
                    float sweepDown=max(.12f,highZ-nextZ)+.24f;
                    float floorZ=walker.footprintSupport(above,OnFoot::rise+.22f,sweepDown);
                    if(floorZ>-2000.f&&nextZ<=floorZ+.035f){
                        walker.feet.z=floorZ;
                        jumping=false;jumpCount=0;jumpVel=0.f;
                        if(!walker.blocked(walker.feet,OnFoot::radius))safeFeet=walker.feet;
                    }else if(walker.blockedBand({walker.feet.x,walker.feet.y,nextZ},OnFoot::radius,.02f)){
                        // Landed on a steep (>47 deg) bank or pitched roof: slide downhill instead of passing through.
                        bool slid=false;
                        for(int d=0;d<8;++d){
                            float a=d*pi/4.f;
                            V3 nudge{walker.feet.x+cosf(a)*.11f,walker.feet.y+sinf(a)*.11f,nextZ+.03f};
                            if(walker.footprintSupport(nudge,OnFoot::rise+.2f,220.f)>-2000.f&&
                               !walker.blockedBand(nudge,OnFoot::radius,.02f)){
                                walker.feet=nudge;jumpVel=max(jumpVel,-3.2f);slid=true;break;
                            }
                        }
                        if(!slid){
                            walker.feet.z=highZ;
                            float settleZ=walker.footprintSupport(above,OnFoot::rise+.3f,1.2f);
                            if(settleZ>-2000.f)walker.feet.z=settleZ;
                            else walker.feet=safeFeet;
                            jumping=false;jumpCount=0;jumpVel=0.f;
                        }
                    }else{
                        walker.feet.z=nextZ;
                    }
                }
            }else{
                auto traveled=walker.move(velocity*dt);
                if(traveled>.0001f){++footSteps;safeFeet=walker.feet;}
            }
            // Ultimate underground guardrail: if no floor exists anywhere below feet, lock back onto surface or safeFeet.
            if(walker.footprintSupport(walker.feet,.12f,220.f)<-2000.f){
                float surfZ=walker.lowestSupport(walker.feet,.01f,35.f);
                if(surfZ>-2000.f&&!walker.blocked({walker.feet.x,walker.feet.y,surfZ},OnFoot::radius)){
                    walker.feet.z=surfZ;
                }else{
                    walker.feet=safeFeet;
                }
                jumping=false;jumpCount=0;jumpVel=0.f;
            }
            float height=walker.feet.z+OnFoot::eyeHeight;
            float eye=last.z+(height-last.z)*(1.f-expf(-dt*(jumping?28.f:18.f)));
            if(!jumping)eye=clamp(eye,height-.164f,height+.132f);
            else eye=clamp(eye,height-.45f,height+.45f);
            camera.p={walker.feet.x,walker.feet.y,eye};
            sweep(last);
        }catch(const exception& e){groundError(e);}
    }
