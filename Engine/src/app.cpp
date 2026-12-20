#include "renderer.hpp"
#include "arrival.hpp"
#include "inside.hpp"
#include "thermometer.hpp"
#include "painter.hpp"
#include "contact_ops.hpp"
#include <objidl.h>
#include <gdiplus.h>
#include <shellapi.h>
#include <windowsx.h>
#include <imm.h>
namespace g {
void bakeVolumes(Renderer&,const string&,int,int,bool);
struct Args{
    vector<wstring> all;
    Args(){int n=0;auto p=CommandLineToArgvW(GetCommandLineW(),&n);for(int i=1;i<n;++i)all.emplace_back(p[i]);LocalFree(p);}
    bool has(wstring name)const{return find(all.begin(),all.end(),name)!=all.end();}
    wstring get(wstring name,wstring fallback)const{auto i=find(all.begin(),all.end(),name);return i==all.end()||++i==all.end()?fallback:*i;}
    int number(wstring name,int def)const{return stoi(get(name,to_wstring(def)));}
    float scalar(wstring name,float def)const{return stof(get(name,to_wstring(def)));}
};
void initializeRoot(){
    root=arrival::content_root();
    dataDir=root/"data";cacheDir=root/"runs";fs::create_directories(cacheDir);
    check(fs::is_directory(dataDir),"data folder");
}
float qualityScale(int level,int h){
    float lines=level==0?920.f:level==1?1440.f:level==2?1800.f:2600.f;
    return clamp(lines/max(h,1),.45f,1.f);
}
struct Fence {
    Ptr<ID3D11Query> q[3];int frame=0;Display* d;
    explicit Fence(Display& display):d(&display){
        D3D11_QUERY_DESC desc{D3D11_QUERY_EVENT,0};
        for(auto& v:q)hr(d->device->CreateQuery(&desc,&v),"Fence");
    }
    void wait(int index){
        auto t=now();
        while(true){
            HRESULT r=d->cx->GetData(q[index].Get(),nullptr,0,0);
            if(r==S_OK)return;
            hr(r,"Fence query");
            if(now()-t>15.)throw runtime_error("GPU took longer than 15 seconds");
            if(!SwitchToThread())YieldProcessor();
        }
    }
    void send(){d->cx->End(q[frame%3].Get());d->cx->Flush();if(frame>=2)wait((frame+1)%3);frame++;}
    void settle(){if(frame)wait((frame-1)%3);}
};
struct Application{
    Display display;Renderer renderer;Navigation nav;Args args;
#include "walk_controls.inl"
#include "inside_controls.inl"
#include "landing.inl"
    Camera camera;HWND window=nullptr;HINSTANCE module=nullptr;
    bool running=true,active=true,dirty=true,drag=false,shot=false,resized=false,minimized=false,ready=false,testing=false;
    bool key[256]{};
    int selected=0,speed=3,photo=-1,road=-1;
    float along=0;
    bool reverse=false,welcome=true;
    V3 velocity{};
    POINT mouse{};
    double noteTime=0,lastUi=0,travelStart=0;
    int pending=-1;
    // After entering a place the screen stays covered until the view is complete,
    // so streamed pages never appear piece by piece.
    double settleStart=-1,presentSince=-1;int settleFrames=0;
    int tracked=-1;
    double lastJump=-10,headingNotice=0;
    int pendingEdge=-1;
    int lastAuto=-1;
    int selectGate(bool cycle){
        auto& r=renderer;
        const auto& ids=nav.adjacency[r.primary];
        if(ids.empty())return -1;
        auto it=find(ids.begin(),ids.end(),r.preferredDoor);
        if(it!=ids.end()){
            if(!cycle)return *it;
            ++it;return it==ids.end()?ids[0]:*it;
        }
        float dist;auto q=nav.nearest(r.primary,camera.p,dist);
        return q?int(q-nav.gates.data()):ids.front();
    }
    void locateGate(int id){
        if(id<0){notify(L"本区附近没有登记的境界口");return;}
        const auto& g=nav.gates[id];
        auto target=nav.sites[g.dest].name;
        renderer.preferredDoor=id;
        notify(g.title+L"   ·   "+target+L"   "+to_wstring(int(len(g.entry-camera.p)))+L" m    B 到门前   E 过门",6.);
    }
    void nearby(int id){
        if(id<0){locateGate(id);return;}
        auto& door=nav.gates.at(id);
        if(door.src!=renderer.primary)return;
        bool keepWalk=!testing&&walker.engaged;
        remember();stopLocal(!keepWalk);camera=threshold(door);velocity={};
        renderer.reset=true;road=-1;photo=-1;resetKeys();
        renderer.preferredDoor=id;
        if(keepWalk){
            try{
                walker.interactive=true;currentGround();
                if(walker.land(camera.p,3.2f)){
                    jumping=false;jumpCount=0;jumpVel=0.f;safeFeet=walker.feet;
                    renderer.state.walking=true;walker.engaged=true;
                    camera.p=walker.feet+V3{0,0,OnFoot::eyeHeight};
                    camera.fov=68.f*pi/180.f;camera.pitch=0.f;
                }else releaseFooting();
            }catch(const exception& e){groundError(e);}
        }
        notify(nav.sites[door.dest].name+(walker.engaged?L"    ·    走入光环或按 E 进入":L"    ·    飞过光环或按 E 进入"),4.5);
    }
    bool crossGate(int id,bool manual){
        if(id<0)return false;
        auto& door=nav.gates.at(id);
        if(door.src!=renderer.primary||!renderer.loaded(door.dest))return false;
        bool keepWalk=!testing&&walker.engaged;
        Camera originCam=camera;
        remember();stopLocal(!keepWalk);saved[door.src]=originCam;have[door.src]=true;
        if(manual){camera.p=door.exit;camera.yaw=door.angle;camera.pitch=0;velocity={};}
        else{camera=through(door,camera);velocity=pivot(velocity,door.angle-departure(door));}
        renderer.enter(door.dest,true);renderer.preferredDoor=door.reverse;
        renderer.state.selection=door.dest;renderer.state.menu=false;renderer.state.busy=false;
        lastJump=now();road=-1;photo=-1;pending=-1;dirty=true;
        if(keepWalk){
            try{
                walker.interactive=true;currentGround();
                bool placed=walker.land(camera.p,3.2f)||walker.land(door.exit,3.2f);
                if(placed){
                    jumping=false;jumpCount=0;jumpVel=0.f;safeFeet=walker.feet;
                    velocity.z=0.f;
                    renderer.state.walking=true;walker.engaged=true;
                    camera.p=walker.feet+V3{0,0,OnFoot::eyeHeight};
                    camera.pitch=clamp(camera.pitch,-.35f,.35f);
                }else{
                    releaseFooting();
                    camera.p=door.exit;camera.pitch=.04f;velocity={};
                }
            }catch(const exception& e){groundError(e);}
        }else if(!testing){
            try{
                walker.interactive=true;currentGround();
                float exitFloor=walker.footprintSupport(door.exit,1.2f,3.5f);
                if(exitFloor>-2000.f){
                    float curFloor=walker.footprintSupport(camera.p,1.2f,3.5f);
                    float baseFloor=(curFloor>-2000.f)?curFloor:exitFloor;
                    if(camera.p.z<baseFloor+OnFoot::eyeHeight)camera.p.z=baseFloor+OnFoot::eyeHeight;
                    if(camera.pitch<.05f)camera.pitch=.05f;
                    if(velocity.z<0.f)velocity.z=0.f;
                }
            }catch(...){}
        }
        notify(nav.sites[door.dest].name+L"    ·    E 可从原门返回",3.);
        logline("Passed ",door.id," -> ",nav.sites[door.dest].id," manual ",manual," walk ",walker.engaged);
        return true;
    }
    void sweep(V3 prev){
        if(now()-lastJump<.40||nav.adjacency[renderer.primary].empty())return;
        for(int id:nav.adjacency[renderer.primary]){
            const auto& g=nav.gates[id];
            float u=dot(prev-g.entry,g.heading),v=dot(camera.p-g.entry,g.heading);
            if(u>=0||v<0||v-u<1.e-6f||dot(camera.front(),g.heading)<.15f)continue;
            V3 offset=lerp(prev,camera.p,-u/(v-u))-g.entry;
            float radius=clamp(g.width*.456f,.59f,1.34f);
            float x=dot(offset,{g.heading.y,-g.heading.x,0})/radius,y=(offset.z+.40f)/1.21f;
            if(x*x+y*y<=1.f&&crossGate(id,false))return;
        }
    }
    void markGoal(int id){
        renderer.state.menu=false;renderer.state.help=false;resetKeys();
        if(id==renderer.primary){tracked=-1;notify(L"已在目标地区");return;}
        auto path=nav.routeTo(renderer.primary,id);
        if(path.empty()){notify(L"沿途还没有已登记的航路");return;}
        tracked=id;
        int leg=path.front();
        if(leg>=0){
            renderer.preferredDoor=leg;pendingEdge=-1;
            notify(L"目标 "+nav.sites[id].name+L"   ·   下一站 "+nav.sites[nav.gates[leg].dest].name+L"    B 到门前",8);
        }else{
            pendingEdge=-leg-2;auto& seam=nav.seams[pendingEdge];
            int next=seam.a==renderer.primary?seam.b:seam.a;
            notify(L"目标 "+nav.sites[id].name+L"   ·   经 "+nav.sites[next].name+L"   B 定位接境处",8);
        }
    }
    Camera pendCam;
    vector<Camera> saved;vector<bool> have;
    fs::path output;
    int nextLevel=-1;
    static constexpr float rates[10]={1.f,2.7f,7.f,15.f,35.f,75.f,140.f,270.f,460.f,720.f};
    void notify(wstring msg,double sec=3.){
        renderer.state.notice=move(msg);noteTime=now()+sec;dirty=true;
    }
    static LRESULT CALLBACK callback(HWND w,UINT m,WPARAM p,LPARAM l){
        Application* a=(Application*)GetWindowLongPtrW(w,GWLP_USERDATA);
        if(m==WM_NCCREATE){
            auto cs=(CREATESTRUCTW*)l;a=(Application*)cs->lpCreateParams;
            SetWindowLongPtrW(w,GWLP_USERDATA,(LONG_PTR)a);a->window=w;
        }
        if(a&&!a->ready&&!a->testing&&m==WM_PAINT){a->splash(w);return 0;}
        if(a&&a->ready&&!a->testing){a->imeFollow(a->renderer.state.directory);return a->event(w,m,p,l);}
        if(a&&m==WM_CLOSE){a->running=false;return 0;}
        if(m==WM_ERASEBKGND)return 1;
        return DefWindowProcW(w,m,p,l);
    }
    atlas::Relief relief;
    atlas::Chart chart;
    BoardMonitor thermal;
    FrameMeter meter;
    PanelPainter painter;
    void loadRelief(){
        ifstream stream(dataDir/"relief.map",ios::binary);
        if(!stream)return;
        u32 m[3];V3 origin;
        g::read(stream,m,3);g::read(stream,&origin,1);
        check(m[0]==0x314d4544u&&m[1]==4096&&m[2]==4608&&origin.z==4.f,"Invalid terrain survey");
        relief.w=m[1];relief.h=m[2];relief.x=origin.x;relief.y=origin.y;relief.step=origin.z;
        relief.cells.resize(size_t(m[1])*m[2]);g::read(stream,relief.cells.data(),relief.cells.size());
        renderer.state.relief=&relief;renderer.state.chart=&chart;
    }
    bool dropPin(int x,int y){
        float a,b;if(!chart.locate(float(x),float(y),a,b))return false;
        float ground=relief.sample(a,b);
        if(ground< -400){notify(L"此处超出已勘测的山界");return true;}
        float high=ground;
        for(int i=-4;i<=4;i++)for(int j=-4;j<=4;j++)
            high=max(high,relief.sample(a+i*5.f,b+j*5.f));
        V3 p{a,b,ground};int k=nav.index("02");float score=1e30f;
        for(int j=0;j<int(nav.sites.size());j++){
            auto& v=nav.sites[j];if(!v.main||v.id=="09"||v.id=="16")continue;
            float distance=nav.range(j,p);
            if(distance<score){score=distance;k=j;}
        }
        Camera next;next.p={a,b,high+54.f};next.yaw=camera.yaw;next.pitch=-1.04f;
        newPlace(k,next);return true;
    }
    void makeWindow(int w,int h,bool fullscreen){
        WNDCLASSEXW wc{sizeof(wc)};wc.hInstance=module;
        wc.style=CS_HREDRAW|CS_VREDRAW;wc.lpfnWndProc=callback;
        wc.hCursor=LoadCursorW(nullptr,IDC_ARROW);wc.hIcon=LoadIconW(module,MAKEINTRESOURCEW(1));
        wc.hIconSm=(HICON)LoadImageW(module,MAKEINTRESOURCEW(1),IMAGE_ICON,16,16,LR_DEFAULTCOLOR);
        wc.lpszClassName=L"GensokyoFreeskyWindowV1";RegisterClassExW(&wc);
        RECT r{0,0,w,h};
        DWORD style=fullscreen?WS_POPUP:WS_OVERLAPPEDWINDOW;
        AdjustWindowRect(&r,style,FALSE);
        int x=fullscreen?0:max<int>(0,(GetSystemMetrics(SM_CXSCREEN)-(r.right-r.left))/2);
        int y=fullscreen?0:max<int>(0,(GetSystemMetrics(SM_CYSCREEN)-(r.bottom-r.top))/2);
        window=CreateWindowExW(testing?WS_EX_NOACTIVATE:0,wc.lpszClassName,L"幻想乡　·　天游",style,x,y,r.right-r.left,r.bottom-r.top,
                  nullptr,nullptr,module,this);
        check(window!=nullptr,"Create window");
        ImmAssociateContextEx(window,nullptr,0);
    }
    // Keys steer the camera, so the input method stays off; it is enabled only
    // while the place directory search is open and takes typed text.
    bool imeOn=false;
    void imeFollow(bool want){
        if(imeOn==want)return;
        imeOn=want;
        ImmAssociateContextEx(window,nullptr,imeOn?IACE_DEFAULT:0);
    }
    bool pointerLook=false,rawAllowed=false;
    void turnPointer(bool enabled){
        pointerLook=enabled;
        if(window)SetCursor(enabled?nullptr:LoadCursorW(nullptr,IDC_ARROW));
    }
    void resetKeys(){
        memset(key,0,sizeof(key));drag=false;velocity={};
        if(pointerLook)turnPointer(false);
        if(window&&GetCapture()==window)ReleaseCapture();
    }
    void newPlace(int k,Camera c,bool push=true){
        if(!renderer.available(k)){notify(L"这个地点的资源尚未就绪");return;}
        if(push)remember();stopLocal();
        if(renderer.primary>=0){saved[renderer.primary]=camera;have[renderer.primary]=true;}
        pending=k;pendCam=c;travelStart=now();settleStart=-1;road=-1;photo=-1;tracked=-1;pendingEdge=-1;renderer.preferredDoor=-1;
        auto& r=renderer.state;
        r.menu=false;r.help=false;r.busy=true;r.selection=k;r.notice=nav.sites[k].name;r.load=0;
        renderer.storage.prefetch(*renderer.storage.refs[k]);renderer.storage.submit();
        resetKeys();dirty=true;
    }
    void choose(int k){newPlace(k,have[k]?saved[k]:nav.primaryView(k));}
    void action(int vk){
        auto& ui=renderer.state;
        int current=renderer.primary;
        if(vk==VK_F11){toggleScreen();return;}
        if(ui.directory){roomKey(vk);return;}
        if(vk==VK_ESCAPE){
            if(pointerLook){turnPointer(false);return;}
            if(ui.help||ui.menu){ui.help=false;ui.menu=false;dirty=true;return;}
            running=false;return;
        }
        if(vk==VK_TAB){
            resetKeys();ui.menu=!ui.menu;ui.help=false;ui.selection=current;dirty=true;return;
        }
        if(ui.menu){
            if(vk==VK_RETURN){if(key[VK_SHIFT])markGoal(ui.selection);else choose(ui.selection);return;}
            int off=vk==VK_UP?-1:vk==VK_DOWN?1:vk==VK_LEFT?-9:vk==VK_RIGHT?9:0;
            if(off){ui.selection=(ui.selection+off+int(nav.sites.size()))%int(nav.sites.size());dirty=true;}
            return;
        }
        if(vk=='T'){settleOnGround();return;}
        if(vk==VK_SPACE&&walker.engaged){walkJump();return;}
        if(vk=='O'){
            renderer.eyeMeter.lantern=!renderer.eyeMeter.lantern;
            notify(renderer.eyeMeter.lantern?L"已点亮随身灯    ·    O 熄灯":L"已熄灯");return;
        }
        if(vk=='V'){
            if(!rawAllowed){notify(L"可按住鼠标拖动环视");return;}
            turnPointer(!pointerLook);road=-1;stopLocal(false);
            notify(pointerLook?L"自由环视    ·    V 或 Esc 放开鼠标":L"按住鼠标拖动环视");return;
        }
        if(vk=='J'){focusCamera(0);return;}
        if(vk=='K'||vk=='L'){openBook(vk=='K');return;}
        if(vk=='I'){
            ui.category=1;ui.query.clear();filterRooms();
            if(addresses.matches.empty()){notify(L"附近没有登记的室内目标，按 L 浏览本区");return;}
            viewRoom(false,false);return;
        }
        if(vk==VK_BACK){
            if(visits.empty())notify(L"已在本次旅程的起点");
            else{auto previous=visits.back();visits.pop_back();newPlace(previous.first,previous.second,false);}
            return;
        }
        if(vk==VK_OEM_PLUS||vk==VK_ADD||vk==VK_OEM_MINUS||vk==VK_SUBTRACT||vk=='0'){
            renderer.exposureStops=vk=='0'?0.f:clamp(renderer.exposureStops+((vk==VK_ADD||vk==VK_OEM_PLUS)?.25f:-.25f),-2.f,2.f);
            notify(L"曝光    "+wide(num(renderer.exposureStops,2))+L" EV         0  恢复");
            return;
        }
        if(vk=='M'){ui.hidden=!ui.hidden;dirty=true;}
        else if(vk=='H'){resetKeys();ui.help=!ui.help;ui.hidden=false;dirty=true;}
        else if(vk=='P'){ui.stats=!ui.stats;dirty=true;}
        else if(vk=='R'||vk==VK_HOME){
            remember();stopLocal();camera=nav.starts[current];road=-1;photo=-1;renderer.reset=true;resetKeys();notify(L"回到起点");
        }else if(vk=='C'&&!nav.views[current].empty()){
            stopLocal();auto& cams=nav.views[current];
            int n=int(cams.size());photo=photo<0?(key[VK_SHIFT]?n-1:0):(photo+(key[VK_SHIFT]?-1:1)+n)%n;
            camera=cams[photo].second;road=-1;renderer.reset=true;resetKeys();
            notify(wide(cams[photo].first)+L"    "+to_wstring(photo+1)+L" / "+to_wstring(n));
        }else if(vk=='F'){static constexpr int next[]={3,2,0,1};nextLevel=next[renderer.level];}
        else if(vk==VK_F12){
            if(key[VK_SHIFT]&&thermal.get()<78){highShot=true;notify(L"正在以电影画质取景    ·    3840 × 2160",4.);}
            else{shot=true;dirty=true;}
        }
        else if(vk=='X'){stopLocal();road=-1;tracked=-1;pendingEdge=-1;renderer.preferredDoor=-1;notify(L"自由飞行");}
        else if(vk=='N'||vk=='G')locateGate(selectGate(true));
        else if(vk=='B'){
            if(tracked>=0&&pendingEdge>=0){
                auto& s=nav.seams[pendingEdge];auto vec=unit(s.p-camera.p);
                vec=unit({vec.x,vec.y,.0f},{0.f,1.f,0.f});
                if(len2(s.axis)>.4f)vec=s.a==renderer.primary?s.axis:-s.axis;
                remember();stopLocal();
                camera=Camera{};
                camera.p=s.p-vec*4.f+V3{0,0,abs(vec.z)>.6f?0.f:1.84f};
                camera.yaw=atan2f(vec.x,vec.y);
                camera.pitch=abs(vec.z)>.6f?copysignf(1.55f,vec.z):-.038f;
                resetKeys();renderer.reset=true;road=-1;photo=-1;
                notify(L"已到交界附近   ·   W 向前飞行");return;
            }
            nearby(selectGate(false));
        }
        else if(vk>='1'&&vk<='9'&&vk-'1'<int(nav.tracks.size())){
            int a=vk-'1';bool back=key[VK_SHIFT];auto& t=nav.tracks[a];
            float dist0=back?t.length.back():0.f;
            Camera c=travel(t,dist0,back);
            int depart=nav.index(a==7?"04":"02");
            if(back){const char* codes[]={"01","05","08","06","07","03","04","09","09"};depart=nav.index(codes[a]);}
            newPlace(depart,c);road=a;along=dist0;reverse=back;
        }else if(vk=='E'){
            float distance;auto* portal=nav.nearest(current,camera.p,distance);
            if(portal&&distance<4.2f){
                int index=int(portal-nav.gates.data());
                if(!crossGate(index,true))notify(L"对面正在载入");
            }else locateGate(selectGate(false));
        }
    }
    LRESULT event(HWND win,UINT msg,WPARAM p,LPARAM l){
        auto& ui=renderer.state;
        switch(msg){
        case WM_ERASEBKGND:return 1;
        case WM_CLOSE:running=false;return 0;
        case WM_DESTROY:running=false;return 0;
        case WM_ACTIVATEAPP:active=p!=FALSE;resetKeys();return 0;
        case WM_SIZE:resized=true;minimized=p==SIZE_MINIMIZED;return 0;
        case WM_KILLFOCUS:resetKeys();return 0;
        case WM_SETCURSOR:
            if(pointerLook&&LOWORD(l)==HTCLIENT){SetCursor(nullptr);return TRUE;}break;
        case WM_INPUT:{
            if(pointerLook&&active&&!ui.menu&&!ui.directory&&!ui.help){
                RAWINPUT input{};UINT n=sizeof(input);
                if(GetRawInputData((HRAWINPUT)l,RID_INPUT,&input,&n,sizeof(RAWINPUTHEADER))==sizeof(input)
                    &&input.header.dwType==RIM_TYPEMOUSE&&!(input.data.mouse.usFlags&MOUSE_MOVE_ABSOLUTE)){
                    camera.yaw+=float(input.data.mouse.lLastX)*.00136f;
                    camera.pitch=clamp(camera.pitch-float(input.data.mouse.lLastY)*.00136f,-1.559f,1.559f);
                }
            }
            break;
        }
        case WM_CHAR:
            if(ui.directory&&p>=32&&p!=127&&ui.query.size()<60){
                if(startingQuery&&(p==startingQuery+32||p==startingQuery)){startingQuery=false;return 0;}
                startingQuery=false;ui.query+=wchar_t(p);filterRooms();
            }
            return 0;
        case WM_KEYUP:if(p<256)key[p]=false;return 0;
        case WM_KEYDOWN:
            if(p<256)key[p]=true;
            if(!(l&(1u<<30)))action(int(p));
            return 0;
        case WM_MOUSEWHEEL:
            if(ui.directory){addresses.select(ui,addresses.pick+(GET_WHEEL_DELTA_WPARAM(p)>0?-1:1));dirty=true;return 0;}
            if(key[VK_CONTROL]||(GET_KEYSTATE_WPARAM(p)&MK_CONTROL)){
                if(camera.lens>0.f)camera.fov=2.f*atanf(18.f*display.height/(display.width*camera.lens));
                camera.lens=0;camera.shiftX=camera.shiftY=0;camera.fov=clamp(camera.fov*(GET_WHEEL_DELTA_WPARAM(p)>0?.90f:1.11111f),.22f,1.87f);renderer.reset=true;return 0;}
            if(walker.engaged){
                walkGear=clamp(walkGear+(GET_WHEEL_DELTA_WPARAM(p)>0?1:-1),0,5);
                float base=1.66f*walkScales[walkGear],fast=3.94f*walkScales[walkGear];
                notify(L"步行速度  "+wide(num(base,2))+L" m/s   ·   Shift 快走  "+wide(num(fast,2))+L" m/s",1.8);
                dirty=true;return 0;
            }
            speed=clamp(speed+(GET_WHEEL_DELTA_WPARAM(p)>0?1:-1),0,9);
            notify(L"飞行速度  "+wide(num(rates[speed],1))+L" m/s",1.5);
            dirty=true;return 0;
        case WM_LBUTTONDOWN:case WM_RBUTTONDOWN:{
            int x=GET_X_LPARAM(l),y=GET_Y_LPARAM(l);
            if(ui.directory){
                for(auto& hit:renderer.hits)if(x>=hit.x0&&x<hit.x1&&y>=hit.y0&&y<hit.y1){
                    if(hit.index<0){ui.category=-10-hit.index;filterRooms();}
                    else{addresses.select(ui,hit.index);viewRoom(key[VK_SHIFT]||key[VK_CONTROL],key[VK_CONTROL]);}
                    break;
                }
                return 0;
            }
            if(ui.menu){
                if(msg==WM_RBUTTONDOWN && dropPin(x,y))return 0;
                for(auto&hit:renderer.hits)if(x>=hit.x0&&x<hit.x1&&y>=hit.y0&&y<hit.y1&&hit.index>=0&&hit.index<(int)nav.sites.size()){
                    if(key[VK_SHIFT])markGoal(hit.index);else choose(hit.index);break;
                }
                return 0;
            }
            if(pointerLook)return 0;
            SetCapture(win);drag=true;mouse=POINT{x,y};road=-1;stopLocal(false);return 0;
        }
        case WM_LBUTTONUP:case WM_RBUTTONUP:if(drag)ReleaseCapture();drag=false;return 0;
        case WM_CAPTURECHANGED:drag=false;return 0;
        case WM_MOUSEMOVE:{
            int x=GET_X_LPARAM(l),y=GET_Y_LPARAM(l);
            if(drag&&!ui.menu){
                camera.yaw+=(x-mouse.x)*.00285f;
                camera.pitch=clamp(camera.pitch-(y-mouse.y)*.00285f,-1.559f,1.559f);
                mouse=POINT{x,y};
            }else if(ui.menu){
                for(auto&hit:renderer.hits)if(x>=hit.x0&&x<hit.x1&&y>=hit.y0&&y<hit.y1){
                    if(hit.index!=ui.selection){ui.selection=hit.index;dirty=true;}break;
                }
            }
            return 0;
        }
        }
        return DefWindowProcW(win,msg,p,l);
    }
    Camera travel(const Path3& path,float s,bool back)const{
        Camera c;
        c.p=path.at(s)+V3{0,0,1.65f};
        V3 forward=path.at(clamp(s+(back?-6.f:6.f),0.f,path.length.back()))-path.at(clamp(s+(back?2.f:-2.f),0.f,path.length.back()));
        c.yaw=atan2f(forward.x,forward.y);
        c.pitch=clamp(asinf(clamp(unit(forward).z,-1.f,1.f))+.045f,-.62f,.66f);
        return c;
    }
    void reveal(){
        auto& state=renderer.state;
        state.busy=false;state.load=1.f;settleStart=-1;settleFrames=0;dirty=true;
        if(welcome&&!testing&&road<0){notify(L"Tab  舆图　·　WASD  飞行　·　滚轮  调速　·　T  落地步行　·　H  手引",6.);welcome=false;}
        else notify(road>=0?nav.roads[road].name+L"     X 自由飞行":L"",1.7);
    }
    // Called after each rendered frame while the cover is up: the view plan of that
    // frame tells whether every visible shape is drawn at its intended detail.
    void settleView(){
        if(settleStart<0)return;
        auto& r=renderer;auto& plan=r.viewPlan;
        double t=now(),waited=t-settleStart;
        // missing: a visible shape has no resident page yet and would pop in.
        // deferred: a coarser page stands in while the finer one streams. Missing pages
        // load first, then the stand-ins clear within a second or two; a few far
        // refinements may continue on small GPUs and do not hold the cover.
        bool present=plan.missing==0;
        if(!present)presentSince=-1;else if(presentSince<0)presentSince=t;
        bool fine=present&&plan.deferred<=max<u64>(400,plan.instances/50)&&r.undergrowth.settled();
        settleFrames=fine?settleFrames+1:0;
        float target=present?.9f+.08f*float(min(1.,(t-presentSince)/3.)):.62f+.28f*float(min(1.,waited/14.));
        r.state.load=max(r.state.load,target);
        if((fine&&settleFrames>=8)||(present&&t-presentSince>3.)||waited>20.){
            logline("Settled ",r.storage.refs[r.primary]->name," in ",waited," s deferred ",plan.deferred," missing ",plan.missing," of ",plan.instances);
            reveal();
        }else if(t-lastUi>.12)dirty=true;
    }
    void updateFlight(float dt){
        auto& state=renderer.state;
        float rate=rates[speed]*(key[VK_SHIFT]?3.f:1.f);state.speed=rate;
        if(pending>=0){
            auto& z=*renderer.storage.refs[pending];
            state.load=.62f*float(z.loadedPins)/max(1u,z.pinnedCount);
            if(renderer.loaded(pending)||now()-travelStart>7.0){
                renderer.enter(pending,true);
                camera=pendCam;state.load=.62f;pending=-1;
                settleStart=now();presentSince=-1;settleFrames=0;dirty=true;
            }else if(now()-lastUi>.12)dirty=true;
        }
        if(noteTime>0&&now()>noteTime&&pending<0){noteTime=0;state.notice.clear();dirty=true;}
        if(pending>=0||settleStart>=0||state.menu||state.help||state.directory)return;
        if(lastAuto!=renderer.primary){
            lastAuto=renderer.primary;
            if(tracked>=0)markGoal(tracked);
            dirty=true;
        }
        if(!noteTime&&now()-headingNotice>6.){
            float dist;auto g=nav.nearest(renderer.primary,camera.p,dist);
            if(g&&dist<5.5f){
                headingNotice=now();notify(nav.sites[g->dest].name+L"    ·    E 过门    N 选择其他境界",3.8);
            }
        }
        if(key['W']||key['S']||key['A']||key['D']||key[VK_SPACE]||key[VK_CONTROL]||key['Q']){
            road=-1;if(passageZone>=0)stopLocal();
        }
        if(passageZone>=0){stepInside(dt);return;}
        if(road>=0){
            auto& path=nav.tracks[road];along=clamp(along+dt*rate*(reverse?-1.f:1.f),0.f,path.length.back());
            Camera goal=travel(path,along,reverse);
            camera.p=goal.p;
            camera.yaw+=remainderf(goal.yaw-camera.yaw,2*pi)*(1.f-expf(-9.f*dt));
            camera.pitch+=(goal.pitch-camera.pitch)*(1.f-expf(-5.f*dt));
            if(reverse?along<=.001f:along>=path.length.back()-.001f){road=-1;notify(L"已抵达线路终点");}
            return;
        }
        camera.yaw+=dt*1.36f*(key[VK_RIGHT]-key[VK_LEFT]);
        camera.pitch=clamp(camera.pitch+dt*1.11f*(key[VK_UP]-key[VK_DOWN]),-1.559f,1.559f);
        if(walker.engaged){walkInput(dt);return;}
        V3 desired=camera.front()*float(key['W']-key['S'])+camera.right()*float(key['D']-key['A']);
        desired.z+=float(key[VK_SPACE])-(key[VK_CONTROL]||key['Q']);
        velocity=lerp(velocity,unit(desired,{})*rate,1-expf(-17.f*dt));
        if(len2(velocity)<.00001f)velocity={};
        V3 previous=camera.p;camera.p+=velocity*dt;
        if(!testing){
            try{
                if(floorRegion!=renderer.primary||len2(camera.p-lastGroundQuery)>38.f*38.f)currentGround();
                bool roofHit=walker.roofSweep(previous,camera.p,velocity);
                float topZ=max(previous.z,camera.p.z)-.22f;
                float lowZ=min(previous.z,camera.p.z)-1.85f;
                if(!roofHit&&topZ>lowZ){
                    float gz=walker.footprintSupport({camera.p.x,camera.p.y,topZ},0.f,topZ-lowZ);
                    if(gz>-2000.f){
                        float minEye=gz+1.45f;
                        if(camera.p.z<minEye){
                            camera.p.z=minEye;
                            if(velocity.z<0.f)velocity.z=0.f;
                        }
                    }
                }
                if(walker.support(previous,.25f,420.f)>-2000.f&&
                   walker.footprintSupport(camera.p,.25f,420.f)<-2000.f){
                    float surf=walker.lowestSupport(camera.p,0.f,18.f);
                    if(surf>-2000.f){
                        camera.p.z=surf+1.45f;
                        if(velocity.z<0.f)velocity.z=0.f;
                    }
                }
            }catch(...){}
        }
        sweep(previous);
        if(len2(camera.p)>2.2e9f){camera=nav.starts[renderer.primary];velocity={};renderer.reset=true;}
    }
    void events(){MSG msg{};while(PeekMessageW(&msg,nullptr,0,0,PM_REMOVE)){if(msg.message==WM_QUIT)running=false;TranslateMessage(&msg);DispatchMessageW(&msg);}}
    void init(){
        testing=args.has(L"--bench");
        bool offscreen=testing&&!args.has(L"--window");
        bool full=!testing&&!args.has(L"--window");
        int w=full?GetSystemMetrics(SM_CXSCREEN):args.number(L"--width",1600);
        int h=full?GetSystemMetrics(SM_CYSCREEN):args.number(L"--height",1000);
        w=clamp(w,480,5120);h=clamp(h,320,3200);
        borderless=full;
        if(!offscreen)makeWindow(w,h,full);
        if(window&&!testing){
            RAWINPUTDEVICE mouseDevice{1,2,0,window};
            rawAllowed=RegisterRawInputDevices(&mouseDevice,1,sizeof(mouseDevice))!=FALSE;
            auto title=dataDir/"first-light.png";
            if(fs::exists(title))launchFrame.reset(Gdiplus::Bitmap::FromFile(title.c_str()));
            ShowWindow(window,SW_SHOW);chapter(.1f,L"正在展开舆图，登记房屋与山路");
        }
        nav.read();addresses.init(nav);loadRelief();
        chapter(.24f,L"正在准备地形与材质");
        int first=nav.index(utf8(args.get(L"--zone",L"01")));if(first<0)first=0;
        display.benchmark=testing;
        display.init(window,w,h,offscreen);
        if(!testing||args.has(L"--monitor"))thermal.monitor(display.model);
        chapter(.56f,L"正在读入森林、屋舍与光影");
        int level=clamp(args.number(L"--quality",1),0,3);
        renderer.eyeMeter.enabled=!args.has(L"--no-meter")&&!args.has(L"--inspect");
        renderer.eyeMeter.lantern=args.has(L"--lantern");
        renderer.undergrowth.enabled=!args.has(L"--no-groundcover")&&!args.has(L"--bake");
        renderer.earlyDepth=args.number(L"--z-pass",1);
        renderer.diagnostic=testing?clamp(args.number(L"--inspect",0),0,7):0;
        renderer.exposureStops=args.scalar(L"--ev",0.f);
        renderer.indirectEnergy=args.scalar(L"--bounce",1.f);
        renderer.skyWash=args.scalar(L"--haze",1.f);renderer.shaftGain=args.scalar(L"--shafts",1.f);
        renderer.allowHaze=!args.has(L"--no-mist");renderer.allowPolish=!args.has(L"--no-ssr");
        renderer.allowIndirect=!args.has(L"--no-dxr-gi");renderer.allowBakedSun=!args.has(L"--no-dxr-sun");
        if(!testing)renderer.storage.progress=[this](float f){
            if(f>.98f||f>=(launchProgress-.56f)/.38f+.086f)chapter(.56f+.38f*f,L"正在载入各地的屋舍、地形与光影");
        };
        renderer.init(display,nav,first,level,args.scalar(L"--scale",qualityScale(level,h)));
        renderer.viewPlan.enableCrowns=renderer.shadows.enableCrowns=renderer.peerPlan.enableCrowns=!args.has(L"--no-crowns");
        renderer.gateEnabled=!args.has(L"--no-gates");
        renderer.pools.enabled=!args.has(L"--no-planar");
        renderer.solo=args.has(L"--solo");renderer.enableShadows=!args.has(L"--no-shadows");
        renderer.autoBudget=!args.has(L"--fixed");
        renderer.skipPost=args.has(L"--no-taa");
        renderer.state.hidden=testing&&!args.has(L"--ui");
        renderer.state.menu=args.has(L"--menu");
        renderer.state.stats=args.has(L"--stats");
        renderer.state.busy=!testing;
        renderer.state.speed=rates[speed];
        camera=nav.starts[first];
        if(!testing)camera=nav.primaryView(first);
        saved=nav.starts;have.resize(saved.size());
        chapter(.96f,L"正在抵达第一处景点");
        if(window&&testing)ShowWindow(window,SW_SHOWNOACTIVATE);
        if(!testing){pending=first;travelStart=now();pendCam=camera;renderer.state.notice=nav.sites[first].name;}
        ready=true;launchFrame.reset();renderer.overlayUpdate();dirty=false;
    }
#include "testflight.inl"
    void live(){
        const bool paced=testing&&args.has(L"--paced");
        Timing trial;PacingClock cadence;
        if(!paced)meter.begin(output);
        bool warm=false;int recent=0;int stable=0;float slowAverage=0.f;
        int fpsCap=clamp(args.number(L"--fps",60),30,120);
        if(paced)trial.begin(*this,fpsCap);
        painter.begin();dirty=true;
        double tick=now(),target=tick;int fpsCount=0;double fpsStart=now();
        while(running){
            events();if(!running)break;
            if(!active||minimized){
                Sleep(65);tick=now();target=tick;fpsStart=tick;fpsCount=0;meter.reset();continue;
            }
            int temperature=thermal.get();renderer.state.metrics.temp=temperature;
            if(temperature>=79&&!warm){warm=true;notify(L"温度较高，已降低本程序的负载",6);}
            if(temperature>0&&temperature<=70)warm=false;
            if(resized){
                RECT rc{};GetClientRect(window,&rc);resized=false;
                if(rc.right>0&&rc.bottom>0&&(rc.right!=display.width||rc.bottom!=display.height)){
                    display.resize(rc.right,rc.bottom);renderer.size(qualityScale(renderer.level,rc.bottom));dirty=true;
                }
            }
            if(nextLevel>=0){
                renderer.change(nextLevel,qualityScale(nextLevel,display.height));
                notify(nextLevel==0?L"轻盈":nextLevel==1?L"流畅":nextLevel==2?L"精细":L"电影");nextLevel=-1;dirty=true;
            }
            if(display.latency)WaitForSingleObject(display.latency,35);
            if(renderer.gpu.total>0.f){
                slowAverage=slowAverage*.957f+.043f*renderer.gpu.total;
                if(slowAverage>(renderer.level==3?31.f:14.4f))recent++;
                else recent=max(0,recent-1);
                if(slowAverage<10.4f)stable++;else stable=0;
                float desired=qualityScale(renderer.level,display.height);
                if(warm)desired=min(desired,.58f);
                if((recent>65||renderer.scale>desired+.04f)&&renderer.scale>.55f){
                    float updated=clamp(min(desired,renderer.scale-.085f),.54f,1.f);
                    renderer.size(updated);recent=0;stable=0;slowAverage=0;dirty=true;
                }else if(stable>450&&renderer.scale<desired-.015f&&!warm){
                    renderer.size(min(desired,renderer.scale+.045f));stable=0;dirty=true;
                }
            }
            double t=now();float actualTime=float(t-tick);float dt=clamp(actualTime,.0001f,.08f);tick=t;
            if(paced)trial.script(*this);
            updateFlight(dt);
            if(t-fpsStart>=.50){
                auto& met=renderer.state.metrics;met.fps=float(fpsCount/(t-fpsStart));met.ms=renderer.gpu.total;
                if(renderer.state.stats)dirty=true;
                fpsCount=0;fpsStart=t;
            }
            if(!renderer.state.hidden&&!renderer.state.busy&&!renderer.state.menu&&!renderer.state.directory&&
                t-lastUi>.17&&(len2(camera.p-renderer.past)>.000001f||abs(camera.yaw-renderer.state.yaw)>.0002f||key[VK_SHIFT]))dirty=true;
            double panel=now();
            if(dirty){
                renderer.state.x=camera.p.x;renderer.state.y=camera.p.y;renderer.state.z=camera.p.z;renderer.state.yaw=camera.yaw;
                painter.post(renderer);dirty=false;lastUi=now();
            }
            painter.transfer(renderer);
            double overlay=1000.*(now()-panel);
            renderer.follow=road>=0&&pending<0?nav.tracks[road].atZone(along):passageZone;
            renderer.render(camera,dt);
            settleView();
            if(shot){
                display.snap(photoName(false));shot=false;notify(L"已保存到取景目录");
            }
            if(paced)trial.fence->send();
            bool shown=display.present(false);fpsCount+=shown;
            if(paced)trial.sample(*this,actualTime,t,now(),overlay,shown);
            else meter.frame(renderer,shown,actualTime);
            if(highShot){
                highShot=false;
                try{still4k(photoName(true));notify(L"4K 画面已保存到取景目录");}
                catch(const exception& err){logline("photo unavailable ",err.what());notify(L"本次 4K 取景没有保存");}
                tick=target=now();fpsStart=tick;fpsCount=0;meter.reset();
            }
            int cap=temperature>=84?24:warm?min(fpsCap,45):fpsCap;
            target+=1./cap;
            cadence.until(target);
            if(now()-target>.004)target=now();
        }
        painter.stop();
        if(paced&&trial.fence){
            trial.fence->settle();trial.csv.close();
            logline("Paced samples ",trial.frame," measured ",now()-trial.began,"s");
        }
    }
#include "captures.inl"
#include "motion.inl"
    void bench();
    #include "map_audit.inl"
    void doorAudit();
    void controlAudit();
    void walkAudit();
    void jumpAudit();
    int run(HINSTANCE h){
        module=h;initializeRoot();
        output=cacheDir/args.get(L"--out",L"current");
        check(output.parent_path()==cacheDir,"invalid capture directory");
        fs::create_directories(output);
        journal.open(output/"run.log",ios::binary|ios::trunc);
        logline("Skywalk 1.1.6 (resources 1.1.1)");init();
        if(testing&&args.has(L"--bake"))bakeVolumes(renderer,utf8(args.get(L"--sites",L"")),args.number(L"--directions",40),args.number(L"--map-size",2048),args.has(L"--replace"));
        else if(testing&&args.has(L"--map-audit"))mapAudit();
        else if(testing&&args.has(L"--gates-test"))doorAudit();
        else if(testing&&args.has(L"--catalogue"))catalogueAudit(false);
        else if(testing&&args.has(L"--route-album"))catalogueAudit(true);
        else if(testing&&args.has(L"--walk-test"))walkAudit();
        else if(testing&&args.has(L"--jump-test"))jumpAudit();
        else if(testing&&args.has(L"--controls-test"))controlAudit();
        else if(testing&&!args.has(L"--paced"))bench();else live();
        ready=false;renderer.undergrowth.finish();renderer.storage.stop();
        if(window)DestroyWindow(window);
        logline("Swap chain visible ",display.visiblePresents," occluded ",display.occludedPresents);
        logline("Closed");
        return 0;
    }
};
void Application::doorAudit(){
    auto& r=renderer;auto& s=r.storage;
    Fence fence(display);int milestones=0,failures=0;
    auto tick=[&]{
        r.render(camera,1.f/60,false);fence.send();display.present(false);
    };
    auto begin=now();
    while(!s.settled()&&now()-begin<14.){s.pump();Sleep(1);}
    ofstream file(output/"gates.csv",ios::binary);
    file<<"id,origin,destination,gate_seen,phase_ticks,entered,arrival_error,back,missing,worst_ms,over16,native_frames\n";
    int limit=args.number(L"--count",int(nav.gates.size()));
    for(int j=0;j<int(nav.gates.size())&&j<limit&&running;j++){
        auto& p=nav.gates[j];events();
        check(p.src>=0&&p.dest>=0&&p.reverse>=0,"bad pair");
        r.enter(p.src,true);pending=-1;nearby(j);r.state.notice.clear();
        int active=0;int steps=0;bool passed=false;
        for(int f=0;f<220;f++){tick();if(f>=24&&s.settled())break;}
        fence.settle();active=r.viewedDoor;
        if(!args.has(L"--no-shot"))display.snap(output/(p.id+".png"));
        while(now()-lastJump<.41)Sleep(3);
        int missing=0,over=0,n=0;double maxMs=0;float error=1.e6f;
        // This is a scripted user flight, not a forced assignment of the peer.
        // Camera motion must intercept the aperture and dispatch the live transfer.
        for(int f=0;f<65;f++){
            auto before=camera;
            auto start=now();
            if(!passed){
                camera.p+=p.heading*.064f;sweep(before.p);
                if(r.primary==p.dest){
                    passed=true;steps=f+1;
                    float d=-2.55f+.064f*float(steps);
                    V3 expected=p.exit+facing(p.angle,0.f)*d;
                    error=len(camera.p-expected);
                }
            }else camera.p+=facing(camera.yaw,0.f)*.013f;
            tick();double ms=(now()-start)*1.e3;
            maxMs=max(maxMs,ms);over+=ms>1000./60;++n;
            missing+=r.viewPlan.missing>0;
        }
        bool landed=passed&&r.primary==p.dest;
        if(landed){r.preferredDoor=p.reverse;action('E');}
        bool back=landed&&r.primary==p.src;
        tick();fence.settle();
        bool seen=active==j;
        file<<p.id<<','<<nav.sites[p.src].id<<','<<nav.sites[p.dest].id<<','<<seen<<','<<steps<<','
            <<landed<<','<<error<<','<<back<<','<<missing<<','<<maxMs<<','<<over<<','<<n<<'\n';
        file.flush();
        if(landed&&back&&seen&&error<.006f&&!missing)milestones++;
        else{failures++;logline("gate failed ",p.id," seen ",active," landed ",landed," back ",back," offset ",error," missing ",missing);}
    }
    logline("Gate trials ",milestones," OK ",failures," failed. Elapsed ",now()-begin);
    check(failures==0,"flight gates failed");
}
void Application::walkAudit(){
    auto& r=renderer;
    auto start=now();
    while(!r.storage.settled()&&now()-start<16.){r.storage.pump();Sleep(1);}
    Fence frame(display);
    auto pose=[&]{
        updateFlight(1.f/60);
        if(dirty){r.overlayUpdate();dirty=false;}
        r.render(camera,1.f/60.f,false);frame.send();
    };
    ofstream log(output/"walking.csv",ios::binary);
    log<<"zone,view,x,y,z,step_count,metres,blocked,first_landing_ms,dropped,return_to_flight\n";
    int total=0,ok=0;
    int available=0,roomCount=0,outside=0,clean=0;
    ofstream feet(output/"standing.csv",ios::binary);
    feet<<"zone,index,room,can_stand,metres_xy,vertical_correction,clearance,loaded_areas\n";
    for(int k=0;k<int(nav.sites.size());k++){
        auto& site=nav.sites[k];r.enter(k,true);pending=-1;releaseFooting();resetKeys();
        auto& points=addresses.locations[k].records;
        for(int ix=0;ix<int(points.size());++ix){
            auto path=addresses.trace(k,ix,false);auto p=path.points.back();
            camera.p=p;currentGround();++available;
            bool supported=walker.land(p,.625f);
            bool open=supported&&!walker.blocked(walker.feet);
            auto adjustment=walker.feet-p;
            float dz=adjustment.z+1.6f;
            adjustment.z=0;
            clean+=open;roomCount+=open&&points[ix].interior;outside+=open&&!points[ix].interior;
            feet<<site.id<<','<<ix<<','<<points[ix].interior<<','<<supported<<','<<len(adjustment)<<','<<dz<<','<<open<<','<<walker.active.size()<<'\n';
            releaseFooting();
        }
        auto& views=nav.moments[k];int lens=0;
        auto begin=now();double warm=-1;
        for(;lens<int(views.size());lens++){
            camera=views[lens].second;
            action('T');
            if(walker.engaged)break;
        }
        warm=(now()-begin)*1.e3;
        if(!walker.engaged){logline("No walk camera ",site.id);continue;}
        auto eye=camera.p;
        check(abs(eye.z-walker.feet.z-OnFoot::eyeHeight)<.001f,"eye offset");
        int blocked=0,missing=0;float distance=0;
        for(int j=0;j<48;j++)pose();
        footSteps=0;
        for(int j=0;j<134;j++){
            key['W']=j<65;key['S']=j>=82&&j<127;
            key[VK_RIGHT]=j>=21&&j<34;key[VK_LEFT]=j>=37&&j<50;
            auto prev=walker.feet;pose();
            if(!walker.engaged)break;
            distance+=len(walker.feet-prev);
            if(walker.blocked(walker.feet))blocked++;
            if(r.viewPlan.missing)missing++;
            if(j==52&&(site.id=="01"||site.id=="02"||site.id=="09"||site.id=="W21")&&!args.has(L"--no-shot")){
                frame.settle();display.snap(output/(site.id+".png"));
            }
        }
        bool still=walker.engaged;
        if(still)action('T');
        pose();frame.settle();
        ++total;if(!blocked&&!missing&&!walker.engaged)++ok;
        log<<site.id<<','<<lens<<','<<eye.x<<','<<eye.y<<','<<eye.z<<','<<footSteps<<','<<distance<<','<<blocked<<','<<warm<<','
           <<missing<<','<<int(!walker.engaged)<<'\n';log.flush();
    }
    feet.close();
    logline("Standing ",clean," / ",available," including ",roomCount," rooms and ",outside," public destinations");
    logline("Walking ",ok," clean paths, ",total," landed of ",nav.sites.size()," locations");
    check(total==int(nav.sites.size())&&ok==total&&clean==available&&available==4158,"walk check");
}
void Application::jumpAudit(){
    auto& r=renderer;
    auto start=now();
    while(!r.storage.settled()&&now()-start<10.){r.storage.pump();Sleep(1);}
    const char* zones[]={"05","01","02","04"};
    int totalFrames=0,totalJumps=0,doubleJumps=0,underCount=0,lostWalk=0,landings=0;
    for(const char* zid:zones){
        int k=nav.index(zid);if(k<0)continue;
        r.enter(k,true);pending=-1;settleStart=-1;r.state.busy=false;
        auto& views=nav.moments[k];
        int testedViews=0;
        for(int v=0;v<int(views.size())&&testedViews<8;++v){
            releaseFooting();resetKeys();
            camera=views[v].second;
            walker.interactive=true;
            currentGround();
            if(!walker.landInteractive(camera.p))continue;
            testedViews++;
            jumping=false;jumpCount=0;jumpVel=0.f;safeFeet=walker.feet;
            r.state.walking=true;
            camera.p=walker.feet+V3{0,0,OnFoot::eyeHeight};
            // Simulate 320 frames per viewpoint with single jumps, double jumps, sprint, yaw sweeps, and 12.5 FPS spikes!
            for(int f=0;f<320;++f){
                key['W']=true;
                key[VK_SHIFT]=(f%40>=20);
                camera.yaw+=.075f;
                bool wasJumping=jumping;
                if(f%22==0){walkJump();totalJumps++;}
                if(f%44==7){walkJump();doubleJumps++;}
                float dt=(f%7==0)?.08f:(1.f/60.f);
                // Temporarily run interactive walkInput
                bool savedTesting=testing;testing=false;
                walkInput(dt);
                testing=savedTesting;
                totalFrames++;
                if(wasJumping&&!jumping)landings++;
                if(!walker.engaged){lostWalk++;break;}
                float below=walker.footprintSupport(walker.feet,.12f,220.f);
                if(below<-2000.f){
                    underCount++;
                    logline("UNDERGROUND in ",zid," view ",v," frame ",f," feet.z ",walker.feet.z," below ",below);
                }
            }
            resetKeys();releaseFooting();
        }
        logline("JumpAudit zone ",zid," testedViews ",testedViews," frames ",totalFrames," jumps ",totalJumps," landings ",landings," under ",underCount," lostWalk ",lostWalk);
    }
    check(totalFrames>2000&&landings>100&&underCount==0&&lostWalk==0,"jump audit failed");
    logline("JUMP_AUDIT_PASSED frames=",totalFrames," jumps=",totalJumps," doubleJumps=",doubleJumps," landings=",landings);

    // Part 2: Audit all 50 barrier crossings in BOTH Walking Mode and Diving Flight Mode!
    int walkGatesTested=0,walkGateUnder=0,walkGateLost=0,flightGatesTested=0,flightGateUnder=0;
    bool savedTesting=testing;testing=false;
    for(int j=0;j<int(nav.gates.size());++j){
        const auto& door=nav.gates[j];
        // Preload destination so live crossing succeeds immediately
        r.enter(door.dest,true);
        auto waitDest=now();
        while(!r.loaded(door.dest)&&now()-waitDest<4.){r.storage.pump();Sleep(1);}
        r.enter(door.src,true);pending=-1;settleStart=-1;r.state.busy=false;
        lastJump=-10.;

        // (A) Walking crossing test on all ground-accessible portals
        releaseFooting();resetKeys();
        camera=threshold(door);
        walker.interactive=true;currentGround();
        bool srcGround=walker.land(camera.p,3.2f);
        r.enter(door.dest,true);currentGround();
        bool dstGround=walker.footprintSupport(door.exit,1.2f,3.2f)>-2000.f;
        r.enter(door.src,true);currentGround();
        if(srcGround&&dstGround){
            nearby(j);
            check(walker.engaged,"nearby dropped walk mode");
            lastJump=-10.;
            key['W']=true;key[VK_SHIFT]=true;
            bool crossed=false;
            for(int f=0;f<220;++f){
                walkInput(1.f/60.f);
                if(r.primary==door.dest)crossed=true;
                if(!walker.engaged){walkGateLost++;logline("WALK_GATE_LOST ",door.id," frame ",f);break;}
                if(walker.footprintSupport(walker.feet,.12f,220.f)<-2000.f){
                    walkGateUnder++;logline("WALK_GATE_UNDER ",door.id," z=",walker.feet.z);break;
                }
            }
            resetKeys();
            check(crossed,"walking did not cross gate");
            walkGatesTested++;
        }

        // (B) Diving Flight crossing test (15 m/s, pitch -0.35 rad downward, holding W for 3.5s)
        if(dstGround){
            releaseFooting();resetKeys();
            r.enter(door.src,true);pending=-1;settleStart=-1;r.state.busy=false;
            lastJump=-10.;
            camera=threshold(door,2.4f);
            camera.p.z+=.55f;
            camera.pitch=-.32f; // Diving downward toward portal!
            velocity={};
            key['W']=true;
            bool crossed=false;
            for(int f=0;f<220;++f){
                updateFlight(1.f/60.f);
                if(r.primary==door.dest){
                    crossed=true;
                    if(door.id=="01.spring")camera.yaw=.33f; // Steer North 19 deg right like screenshot!
                }
            }
            resetKeys();
            if(crossed){
                flightGatesTested++;
                currentGround();
                float exitBase=walker.footprintSupport(door.exit,1.2f,3.5f);
                if(camera.p.z<exitBase+.5f){
                    flightGateUnder++;
                    logline("FLIGHT_GATE_UNDER ",door.id," z=",camera.p.z," exitBase=",exitBase);
                }
                if(door.id=="01.spring"){
                    logline("SpringTo10 FlightTest endPos=(",camera.p.x,",",camera.p.y,",",camera.p.z,") pitch=",camera.pitch);
                    check(camera.p.z>-56.5f,"01.spring->10 dipped below terrace");
                }
            }
        }
    }
    testing=savedTesting;
    releaseFooting();resetKeys();
    logline("BARRIER_AUDIT_PASSED walkGates=",walkGatesTested," walkUnder=",walkGateUnder," walkLost=",walkGateLost,
            " flightGates=",flightGatesTested," flightUnder=",flightGateUnder);
    check(walkGatesTested>=45&&walkGateUnder==0&&walkGateLost==0&&flightGatesTested>=45&&flightGateUnder==0,"barrier audit failed");
}
void Application::controlAudit(){
    auto& r=renderer;Fence fence(display);int success=0;
    auto drive=[&](int n){
        for(int i=0;i<n;i++){
            updateFlight(1.f/60);
            if(dirty){r.overlayUpdate();dirty=false;}
            r.render(camera,1.f/60);fence.send();display.present(false);
        }
    };
    double start=now();
    while(!r.storage.settled()&&now()-start<14.){r.storage.pump();Sleep(1);}
    r.state.hidden=false;r.state.menu=false;r.state.busy=false;
    drive(40);
    for(int i=0;i<int(nav.sites.size());++i){
        action(VK_TAB);check(r.state.menu,"menu did not open");r.state.selection=i;dirty=true;drive(1);
        bool matched=false;
        for(auto&hit:r.hits)if(hit.index==i){matched=true;break;}
        if(!matched)logline("missing menu mark for ",nav.sites[i].id);
        check(matched,"missing location in menu");
        if(i==4||i==32){fence.settle();display.snap(output/("atlas"+to_string(i)+".png"));}
        action(VK_RETURN);drive(4);
        check(!r.state.menu&&r.primary==i,"failed direct selection");
        auto old=camera.p;key['W']=true;drive(8);key['W']=false;
        check(len(camera.p-old)>.05f,"camera did not move");
        action('R');drive(2);check(len(camera.p-nav.starts[i].p)<.001f,"home");
        action('C');drive(2);action('M');drive(1);action('M');drive(1);
        success++;
    }
    action(VK_TAB);drive(2);
    float x=chart.cx+chart.scale*(3620.f-chart.x),y=chart.cy-chart.scale*(465.f-chart.y);
    check(dropPin(int(x),int(y)),"position on map");drive(8);
    check(abs(camera.p.x-3620.f)<24.f&&abs(camera.p.y-465.f)<24.f&&camera.p.z>210,"free map placement");
    logline("Room data ",utf8(addresses.validate()));
    choose(nav.index("09"));drive(20);action('L');drive(2);
    check(r.state.directory&&r.state.totalMatches==1971,"old capital register");
    r.state.query=L"TW1-01";filterRooms();drive(3);
    check(!r.state.directoryRows.empty(),"room search");
    fence.settle();display.snap(output/"register.png");
    action(VK_RETURN);drive(5);check(!r.state.directory,"enter room");
    action(VK_BACK);drive(6);
    action('L');r.state.query=L"TW1-01";filterRooms();key[VK_SHIFT]=true;action(VK_RETURN);key[VK_SHIFT]=false;
    drive(8);check(passageZone>=0,"guided interior");action('X');drive(2);
    action('K');drive(3);check(r.state.directory&&r.state.category==3&&r.state.totalMatches>=10,"lens selection");
    fence.settle();display.snap(output/"cameras.png");
    r.state.query=L"main";filterRooms();action(VK_RETURN);drive(8);
    check(!r.state.directory,"lens jump");
    action('J');drive(2);
    check(len(camera.p-nav.primaryView(r.primary).p)<.001f,"main pose");
    if(args.has(L"--photo-test")){
        auto w=r.w,h=r.h,level=r.level;
        still4k(output/"photo.png");drive(8);
        check(w==r.w&&h==r.h&&level==r.level,"restored after photograph");
    }
    action('H');drive(4);fence.settle();display.snap(output/"help.png");
    action('H');
    int routes=0;
    for(int i=0;i<int(nav.sites.size());i++)for(int j=0;j<int(nav.sites.size());j++){
        if(i==j)continue;
        auto path=nav.routeTo(i,j);check(!path.empty(),"unreachable region");int region=i;
        for(auto l:path){
            if(l>=0){auto& gate=nav.gates[l];check(gate.src==region,"portal route");region=gate.dest;}
            else{auto& b=nav.seams[-l-2];check(b.a==region||b.b==region,"seam route");region=b.a==region?b.b:b.a;}
        }
        check(region==j,"route stops short");routes++;
    }
    for(int i=0;i<4;i++){action('F');r.change(nextLevel,1.f);nextLevel=-1;drive(5);}
    logline("Menu, motion, camera, home, overlays: ",success," locations, ",routes," paths");
    fence.settle();action(VK_ESCAPE);check(!running,"escape exit");
}
void Application::bench(){
    auto& r=renderer;auto& s=r.storage;
    auto benchFrames=max(1,args.number(L"--frames",120));
    auto warm=clamp(args.number(L"--warm",36),0,1800);
    bool coast=args.has(L"--coast");
    int route=args.number(L"--road",0)-1;
    float start=args.scalar(L"--from",0);
    float rate=args.scalar(L"--rate",6.f);
    int seconds=args.number(L"--seconds",0);
    string sequence=utf8(args.get(L"--zones",wide(nav.sites[r.primary].id)));
    replace(sequence.begin(),sequence.end(),',',' ');istringstream order(sequence);string id;
    Fence fence(display);
    ofstream csv(output/"frames.csv",ios::binary);
    csv<<"zone,frame,present_ms,cpu_plan_ms,cpu_submit_ms,gpu_ms,shadow_ms,opaque_ms,ao_ms,light_ms,water_ms,temporal_ms,finish_ms,triangles,shadow_triangles,packets,instances,deferred,missing,uploads,mb,bias,eye_x,eye_y,eye_z,region,gpu_seq\n";
    auto timeout=now()+args.number(L"--timeout",600);
    auto originTime=now();
    while(order>>id){
        int k=nav.index(id);
        if(k<0||!r.available(k)){logline("missing ",id);continue;}
        r.enter(k,true);camera=nav.starts[k];
        int shotId=args.number(L"--shot",-1);
        if(shotId>=0 && shotId<int(nav.views[k].size()))camera=nav.views[k][shotId].second;
        if(args.has(L"--main"))camera=nav.primaryView(k);
        if(args.has(L"--lens-index"))camera=nav.moments[k].at(args.number(L"--lens-index",0)).second;
        if(args.has(L"--lens-name")){
            auto key=utf8(args.get(L"--lens-name",L"main"));
            auto& v=nav.moments[k];
            auto it=find_if(v.begin(),v.end(),[&](auto& f){return f.first==key;});
            check(it!=v.end(),"unknown name in lens catalogue");camera=it->second;
        }
        if(args.has(L"--eye"))camera.p={args.scalar(L"--eye",0),args.scalar(L"--y",0),args.scalar(L"--z",0)};
        camera.yaw=args.scalar(L"--yaw",camera.yaw);camera.pitch=args.scalar(L"--pitch",camera.pitch);
        if(args.has(L"--fov")){camera.lens=0;camera.shiftX=camera.shiftY=0;}
        camera.fov=args.scalar(L"--fov",camera.fov*180/pi)*pi/180;
        if(route>=0&&route<int(nav.tracks.size()))camera=travel(nav.tracks[route],start,false);
        int doorway=-1;
        if(args.has(L"--door")){
            auto id= utf8(args.get(L"--door",L""));
            for(int i:nav.adjacency[k])if(nav.gates[i].id==id)doorway=i;
            check(doorway>=0,"door not in this area");camera=threshold(nav.gates[doorway],args.scalar(L"--offset",2.45f));
            r.preferredDoor=doorway;
        }
        auto base=camera;
        if(args.has(L"--record")){
            csv.close();recordMotion(k,base,doorway,route,start,rate,benchFrames);return;
        }
        r.state.selection=k;r.state.current=k;r.state.x=camera.p.x;r.state.y=camera.p.y;r.state.z=camera.p.z;
        r.overlayUpdate();
        auto startTime=now();
        while(!r.loaded(k)&&now()-startTime<10.){s.pump();Sleep(2);}
        unsigned j=0;
        while(running&&j<3600){
            events();r.render(camera,1.f/60,true);fence.send();display.present(false);++j;
            if(display.occludedPresents>6){logline("Visible window test deferred during occlusion");return;}
            if(j>=unsigned(warm)&&r.viewPlan.deferred==0&&r.viewPlan.missing==0&&j>10&&s.settled()&&r.undergrowth.settled())break;
            if(now()-startTime>14.&&j>unsigned(warm))break;
            if(now()>timeout)throw runtime_error("warmup timeout");
        }
        fence.settle();double at=now(),last=at;
        logline(id," ready ",at-startTime," s warm ",j," draw ",r.viewPlan.packets.size()," tris ",r.viewPlan.triangles,
                  " outstanding ",s.totalRequests-s.completed," pos ",camera.p.x,",",camera.p.y,",",camera.p.z);
        int f=0;
        for(;running&&(seconds?now()-originTime<seconds:f<benchFrames);++f){
            events();if(now()>timeout)throw runtime_error("benchmark timeout");
            auto u=float(f)/60.f;
            if(route>=0&&route<int(nav.tracks.size())){
                camera=travel(nav.tracks[route],start+rate*u,false);
                if(!args.has(L"--manual-territory"))r.follow=nav.tracks[route].atZone(start+rate*u);
            }
            else if(!coast){
                camera.yaw=base.yaw+sinf(u*.96f)*.46f;
                camera.pitch=base.pitch+sinf(u*1.45f)*.102f;
                camera.p=base.p+base.front()*(sinf(u*.57f)*rate)+base.right()*(sinf(u*.83f)*.67f);
                camera.p.z+=.61f*(1.f-cosf(u*1.67f));
            }
            if(display.latency)WaitForSingleObject(display.latency,40);
            r.render(camera,1.f/60,coast);fence.send();display.present(false);
            auto stop=now();auto& plan=r.viewPlan;
            csv<<id<<','<<f<<','<<(stop-last)*1000<<','<<r.cpuBuild<<','<<r.cpuDraw<<','<<r.gpu.total;
            for(int i=0;i<7;i++)csv<<','<<r.gpu.regionMS[i];
            csv<<','<<plan.triangles<<','<<r.shadowTriangles<<','<<plan.packets.size()<<','<<plan.instances<<','<<plan.deferred
               <<','<<plan.missing<<','<<s.totalRequests-s.completed<<','<<(s.resident>>20)<<','<<r.distanceBias<<','
               <<camera.p.x<<','<<camera.p.y<<','<<camera.p.z<<','<<nav.sites[r.primary].id<<','<<r.gpu.serial<<'\n';
            if(f%100==0)csv.flush();
            last=stop;
        }
        fence.settle();
        double ms=now()-at;csv.flush();
        logline(id," frames ",f," throughput ",f/max(.0001,ms)," gpu ",r.gpu.total,"ms, ",r.viewPlan.triangles," triangles ",r.viewPlan.packets.size()," draws");
        if(!args.has(L"--no-shot")&&running){
            camera=base;r.follow=-1;r.enter(k,true);
            if(!r.state.hidden){r.state.metrics.fps=float(f/max(.0001,ms));r.state.metrics.ms=r.gpu.total;
                r.state.x=base.p.x;r.state.y=base.p.y;r.state.z=base.p.z;r.state.yaw=base.yaw;r.overlayUpdate();}

            for(int n=0;n<22;n++){r.render(camera,0,true);fence.send();}
            fence.settle();display.snap(output/(id+".png"));
        }
    }
}
}
int WINAPI wWinMain(HINSTANCE h,HINSTANCE,LPWSTR,int){
    using namespace g;
    SetProcessDPIAware();
    CoInitializeEx(nullptr,COINIT_APARTMENTTHREADED);
    Gdiplus::GdiplusStartupInput gdi;ULONG_PTR token=0;
    Gdiplus::GdiplusStartup(&token,&gdi,nullptr);
    HANDLE single=nullptr;
    if(!Args().has(L"--bench")){
        single=CreateMutexW(nullptr,FALSE,L"Local\\GensokyoNativeFlightWindow");
        if(single&&GetLastError()==ERROR_ALREADY_EXISTS){
            auto w=FindWindowW(L"GensokyoFreeskyWindowV1",nullptr);
            if(!w)w=FindWindowW(L"GensokyoArrival",nullptr);
            if(w){if(IsIconic(w))ShowWindow(w,SW_RESTORE);SetForegroundWindow(w);}
            CloseHandle(single);CoUninitialize();return 0;
        }
    }
    timeBeginPeriod(1);int code=0;
    try {
        Args args;
        const bool offline=args.has(L"--prepare-only") || args.has(L"--verify-content");
        const int state=arrival::prepare(h, args.has(L"--prepare-only"), args.get(L"--packs",L""), args.has(L"--verify-content"), args.has(L"--repair"));
        if (state<0) code=2;
        else if(state>0 && offline) {
            initializeRoot();
            Navigation world;
            world.read();
            check(world.sites.size()==33 && world.gates.size()==50 && world.tracks.size()==9,"World catalogue incomplete");
            for (int i=0;i<int(world.gates.size());++i) {
                int j=world.gates[i].reverse;
                check(j>=0 && j<int(world.gates.size()) && world.gates[j].reverse==i,"Missing return portal");
                check(world.gates[j].src==world.gates[i].dest && world.gates[j].dest==world.gates[i].src,"Wrong return destination");
            }
            size_t views=0;
            for(int i=0;i<33;i++){
                views+=world.moments[i].size();
                for(int j=0;j<33;j++)if(i!=j)
                    check(!world.routeTo(i,j).empty(),"No path between two regions");
            }
            check(views==1780,"Camera catalogue incomplete");
            for(const auto& path:world.tracks){
                check(path.points.size()>1 && path.length.size()==path.points.size() &&
                      path.areas.size()==path.thresholds.size()+1,"Road data incomplete");
                for(float d=0;d<path.length.back();d+=1.f){
                    auto p=path.at(d);
                    check(path.atZone(d)>=0 && path.atZone(d)<33 && isfinite(p.x) &&
                          isfinite(p.y) && isfinite(p.z),"Invalid point on a route");
                }
            }
            Interior visits;
            visits.init(world);
            check(visits.roomCount==2863 && visits.openCount==1295 &&
                  visits.validate()==L"4158","Room and public-path round trips incomplete");
        } else if (state>0) {
            auto app=make_unique<Application>();
            code=app->run(h);
        }
    }
    catch(const exception& e){
        code=2;logline("Failure: ",e.what());
        if(!Args().has(L"--bench")&&!Args().has(L"--prepare-only")&&!Args().has(L"--verify-content"))MessageBoxW(nullptr,(L"启动未完成\n"+wide(e.what())).c_str(),L"天游",MB_ICONERROR|MB_OK);
    }
    timeEndPeriod(1);if(single)CloseHandle(single);
    // GDI+ objects cached in the UI are owned by this thread until process exit.
    CoUninitialize();
    return code;
}
