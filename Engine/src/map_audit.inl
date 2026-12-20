void mapAudit(){
    OnFoot w;
    w.add(0,"08");w.add(1,"00");
    int missing=0,samples=0,original=0;
    for(auto& d:repairs::pads){
        for(float x=d.x0+.125f;x<d.x1;x+=.5f)
        for(float y=d.y0+.125f;y<d.y1;y+=.5f){
            ++samples;
            V3 q{x,y,d.z+.08f};
            w.owned[0]->site=repairs::Other;
            original+=w.support(q,0,.16f)<-2000;
            w.owned[0]->site=repairs::Temple;
            missing+=w.support(q,0,.16f)<-2000;
        }
    }
    logline("Temple samples ",samples," missing before ",original," after ",missing);
    check(!missing && original>0,"temple floor");
    for(int y=536;y<=545;++y){
        V3 q{243.f,float(y),8.f};
        float after=w.support(q,0,100);
        w.owned[0]->site=repairs::Other;
        check(after==w.support(q,0,100),"stairwell blocked");
        w.owned[0]->site=repairs::Temple;
    }
    w.clear();w.add(2,"15");
    auto count=[&](){
        int n=0;
        w.active.front()->visit({5,-777,-40},{16,-376,56},[&](V3 a,V3 b,V3 c){
            n+=repairs::sedge(a,b,c);return true;
        });return n;
    };
    int remaining=count();w.owned[2]->site=repairs::Other;
    int total=count();logline("Canal long faces before ",total," after ",remaining);
    check(total>0&&remaining==0,"canal");
    bool passed=true;
    for(int k:{3,4}){
        w.clear();w.add(k,k==3?"02":"W27");
        int hits=0,ascents=0,trials=0;
        auto test=[&](V3 start,V3 end){
            V3 v=end-start,downTarget=end;
            ++trials;
            bool down=w.roofSweep(start,downTarget,v);
            hits+=down;
            V3 up=start;
            v=end-start;v.z=-v.z;
            bool rise=w.roofSweep(end,up,v);
            ascents+=rise;
            if(!down||!rise)logline("Roof MISS x ",start.x," y ",start.y," down ",int(down)," up ",int(rise));
        };
        if(k==3){
            auto caps=[&](repairs::Site mode){
                w.owned[k]->site=mode;
                int n=0;
                w.owned[k]->visit({-60,-60,3},{60,60,8},[&](V3 a,V3 b,V3 c){
                    for(auto p:{a,b,c})if(repairs::cap(p))++n;
                    return true;
                });
                return n;
            };
            int before=caps(repairs::Other);
            int after=caps(repairs::Village);
            logline("Village protruding triangle corners before ",before," after ",after);
            passed=passed&&before>0&&after==0;
            for(auto& roof:repairs::roofs)for(float t:{.33f,.67f}){
                float s=roof.left+(roof.right-roof.left)*t,u=.5f*(roof.a+roof.b);
                V3 p=roof.axis?V3{u,s,roof.height(s)}:V3{s,u,roof.height(s)};
                test(p+V3{0,0,3},p-V3{0,0,1});
            }
        }else for(int x=-10;x<=10;x+=2)for(float y:{116.9f,135.1f})
            test({float(x),y,24},{float(x),y,19});
        logline(k==3?"Village":"Hall"," down ",hits," up ",ascents," of ",trials);
        passed=passed&&hits==trials&&ascents==trials;
        if(k==4){
            // Query the actual two rows, first without the repair, then with it.
            // Test for protruding cap vertices only, not for a uniform roof height.
            auto countCaps=[&](repairs::Site mode){
                w.owned[4]->site=mode;
                int found=0;
                for(int col=-3;col<=3;++col)for(float y:{116.9f,135.1f}){
                    float x=col*3.7f;
                    bool seen=false;
                    w.owned[4]->visit({x-.24f,y-.24f,20.66f},{x+.24f,y+.24f,20.75f},
                        [&](V3 a,V3 b,V3 c){
                            for(V3 p:{a,b,c}){
                                if(fabsf(p.x-x)<.24f&&fabsf(p.y-y)<.24f&&repairs::post(p))seen=true;
                            }
                            return !seen;
                        });
                    if(seen)++found;
                }
                return found;
            };
            int before=countCaps(repairs::Other);
            int after=countCaps(repairs::Hall);
            logline("Hall cap sites before ",before," after ",after);
            passed=passed&&before>0&&after==0;
        }
    }
    check(passed,"roof crossing");
    auto ground=[](const char* zone,V3 p){
        OnFoot test;
        test.add(0,zone);
        float z=test.support(p,.02f,.02f);
        logline("Terrain ",zone," expected ",p.z," support ",z);
        check(fabsf(z-p.z)<.02f,"terrain support");
    };
    ground("02",{-92,-5.867f,0});
    ground("03",{-1271,2294.67f,68.745f});
    ground("W12",{-72.6144f,-103.2f,26.0694f});
    ground("W13",{40.9289f,11.1613f,2.686f});
    ground("W20",{-9.68667f,-7.094f,.31933f});
    logline("Map checks passed");
}
