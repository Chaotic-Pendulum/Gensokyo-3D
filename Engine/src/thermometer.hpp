#pragma once
#include "core.hpp"
namespace g {
// Optional read-only board temperature from the installed NVIDIA display driver.
// No setting on the device, fans, clocks, OS or power plan is ever written.
class BoardMonitor {
    thread poller;
    atomic<bool> done{false};atomic<int> temperature{0};
public:
    int get()const{return temperature.load();}
    void monitor(const string& name){
        if(name.find("NVIDIA")==string::npos||poller.joinable())return;
        poller=thread([this]{
            SetThreadPriority(GetCurrentThread(),THREAD_PRIORITY_BELOW_NORMAL);
            auto lib=LoadLibraryExW(L"nvml.dll",nullptr,LOAD_LIBRARY_SEARCH_SYSTEM32);
            if(!lib)return;
            using Simple=int(__cdecl*)();
            using Card=int(__cdecl*)(unsigned,void**);
            using Reading=int(__cdecl*)(void*,unsigned,unsigned*);
            auto open=(Simple)GetProcAddress(lib,"nvmlInit_v2");
            auto close=(Simple)GetProcAddress(lib,"nvmlShutdown");
            auto card=(Card)GetProcAddress(lib,"nvmlDeviceGetHandleByIndex_v2");
            auto read=(Reading)GetProcAddress(lib,"nvmlDeviceGetTemperature");
            if(open&&close&&card&&read&&open()==0){
                void* pointer=nullptr;
                if(card(0,&pointer)==0&&pointer){
                    while(!done){
                        unsigned int t=0;
                        if(read(pointer,0,&t)==0&&t>0&&t<125)temperature=int(t);
                        else temperature=0;
                        for(int i=0;i<16&&!done;i++)Sleep(95);
                    }
                }
                close();
            }
            FreeLibrary(lib);
        });
    }
    ~BoardMonitor(){done=true;if(poller.joinable())poller.join();}
};
struct FrameMeter {
    ofstream log;
    unsigned total=0,shown=0,unseen=0;
    vector<float> frames;
    double start=0;
    float maximum=0;
    void begin(const fs::path& output){
        log.open(output/"live.csv",ios::binary);
        if(log)log<<"relative_second,scene,presented_fps,p95_interval_ms,p99_interval_ms,gpu_render_ms,active_mesh_mib,internal_width,internal_height,temperature_c,invisible_calls,output_width,output_height,quality,max_interval_ms\n";
        frames.reserve(256);start=now();
    }
    void reset(){start=now();frames.clear();shown=0;unseen=0;}
    void frame(Renderer& r,bool visible,double dt){
        ++total;
        if(visible){shown++;frames.push_back(float(dt*1000));}
        else ++unseen;
        if(!log||now()-start<1.8)return;
        sort(frames.begin(),frames.end());auto p=[&](float f){return frames.empty()?0.f:frames[min(frames.size()-1,size_t(f*frames.size()))];};
        const auto& name=r.storage.refs[r.primary]->name;
        log<<fixed<<setprecision(3)<<now()<<','<<name<<','<<shown/(now()-start)<<','<<p(.95f)<<','<<p(.99f)<<','<<r.gpu.total<<','<<(r.storage.resident>>20)<<','<<r.w<<','<<r.h<<','<<r.state.metrics.temp<<','<<unseen<<','<<r.d->width<<','<<r.d->height<<','<<r.level<<','<<(frames.empty()?0.f:frames.back())<<endl;
        reset();
    }
};
}
