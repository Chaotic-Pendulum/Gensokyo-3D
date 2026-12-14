    // Synthetic inputs exercise exactly the live movement, stream, UI, device
    // and pacing loop. A texture-only run never increments a visible counter.
    struct Timing {
        ofstream csv;
        unique_ptr<Fence> fence;
        int frame=0,count=0,schedule=0,rate=60;
        vector<string> order;
        double began=0;
        bool trip=false,exercise=false,walk=false;
        void begin(Application& app,int cap){
            rate=cap;
            auto& args=app.args;auto& r=app.renderer;
            count=clamp(args.number(L"--frames",3600),30,120000);
            schedule=clamp(args.number(L"--period",cap*4),60,3600);
            string list=utf8(args.get(L"--zones",L"01,04,03,06,09,W16,W22,W24,08,13,07,15,01"));
            replace(list.begin(),list.end(),',',' ');istringstream in(list);string item;
            while(in>>item){check(app.nav.index(item)>=0,"timed location");order.push_back(item);}
            check(!order.empty(),"no locations for timed input");
            int road=args.number(L"--road",0);exercise=args.has(L"--exercise");walk=args.has(L"--walk");
            if(road>0&&road<=9){
                app.speed=clamp(args.number(L"--speed",6),0,9);
                app.action('0'+road);trip=true;
            }else{
                int k=app.nav.index(order.front());
                app.newPlace(k,app.nav.primaryView(k));
            }
            csv.open(app.output/"pacing.csv",ios::binary);
            csv<<"frame,time_s,zone,start_interval_ms,submitted_ms,gpu_ms,overlay_ms,presented,internal_w,internal_h,display_w,display_h,quality,triangles,missing,pending,temp,exposure,water,door\n";
            fence=make_unique<Fence>(app.display);
            double start=now();
            for(int i=0;i<1200;i++){
                r.storage.pump();
                if(app.pending>=0&&r.loaded(app.pending)){
                    r.enter(app.pending,true);app.camera=app.pendCam;
                    r.state.busy=false;r.state.notice.clear();app.pending=-1;
                    app.dirty=true;
                }
                if(app.dirty){r.overlayUpdate();app.dirty=false;}
                r.render(app.camera,0.f,true);fence->send();
                if(app.window)app.display.present(false);
                if(app.display.occludedPresents>6){app.running=false;logline("Timed visible check unavailable during occlusion");return;}
                if(i>=60&&app.pending<0&&r.storage.settled()&&r.undergrowth.settled()&&!r.viewPlan.deferred&&!r.viewPlan.missing)break;
                check(now()-start<21.,"timed warm-up");
            }
            fence->settle();began=now();
            logline("Paced trial ",app.display.offscreen?"offscreen":"window"," target ",cap," warm ",began-start);
        }
        void script(Application& app){
            if(trip)return;
            int stage=frame/schedule;
            int within=frame%schedule;
            if(stage&&within==0){
                int id=app.nav.index(order[stage%order.size()]);
                app.newPlace(id,app.nav.primaryView(id));
            }
            if(exercise){
                if(within==schedule*3/4){
                    if(stage%4==0)app.action(VK_TAB);
                    else if(stage%4==1)app.action('K');
                    else if(stage%4==2)app.action('L');
                    else app.action('H');
                }
                if(within==schedule*7/8){
                    auto& ui=app.renderer.state;if(ui.menu||ui.directory||ui.help)app.action(VK_ESCAPE);
                }
            }
            if(walk&&within==3&&!app.walker.engaged)app.action('T');
            app.key['W']=within>=rate/3&&within<rate*2/3;
            app.key['S']=within>=rate&&within<rate*4/3;
            app.key[VK_RIGHT]=within>=rate*2&&within<rate*2+rate/6;
            app.key[VK_LEFT]=within>=rate*2+rate/2&&within<rate*2+rate/2+rate/6;
        }
        void sample(Application& app,float dt,double before,double after,double overlay,bool shown){
            auto& r=app.renderer;
            if(app.display.occludedPresents>6){app.running=false;return;}
            auto missing=r.viewPlan.missing+(r.viewedDoor>=0?r.peerPlan.missing:0)+(r.pools.active?r.pools.reflectPlan.missing:0);
            csv<<frame<<','<<fixed<<setprecision(6)<<before-began<<','<<app.nav.sites[r.primary].id<<','<<dt*1000.<<','
               <<(after-before)*1000.<<','<<r.gpu.total<<','<<overlay<<','<<int(shown)<<','<<r.w<<','<<r.h<<','
               <<app.display.width<<','<<app.display.height<<','<<r.level<<','<<r.viewPlan.triangles<<','<<missing<<','
               <<r.storage.totalRequests-r.storage.completed<<','<<app.thermal.get()<<','<<r.eyeMeter.ev<<','
               <<r.pools.active<<','<<r.viewedDoor<<'\n';
            if(++frame%120==0)csv.flush();
            if(frame>=count)app.running=false;
        }
    };
    struct PacingClock{
        HANDLE signal=CreateWaitableTimerExW(nullptr,nullptr,2,TIMER_MODIFY_STATE|SYNCHRONIZE);
        ~PacingClock(){if(signal)CloseHandle(signal);}
        void until(double target){
            double left=target-now();
            if(left<0.)return;
            if(left>.0008&&signal){
                LARGE_INTEGER due;due.QuadPart=-LONGLONG((left-.00042)*1.e7);
                if(SetWaitableTimer(signal,&due,0,nullptr,nullptr,FALSE))WaitForSingleObject(signal,44);
            }else if(left>.002)Sleep(DWORD((left-.00105)*1000));
            while(now()<target)YieldProcessor();
        }
    };
