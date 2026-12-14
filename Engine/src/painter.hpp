#pragma once
#include "renderer.hpp"
namespace g {
// The height chart, camera previews and CJK glyphs are CPU-rendered. Keep
// the potentially cold font/image caches off the frame and input thread.
// A completed panel and its mouse hit regions are always published together.
class PanelPainter {
    struct Job {
        atlas::State state{};
        unsigned sequence=0;
        int face=0;
    };
    struct Product {
        vector<uint32_t> pixels;
        vector<atlas::Hit> hits;
        atlas::Chart chart{};
        int w=0,h=0,face=0;
        unsigned serial=0;
    };
    mutex protect;
    condition_variable cv;
    thread artist;
    bool stopping=false,waiting=false,completed=false;
    unsigned requested=0,visible=0;
    Job next;
    Product staged,spare;
    string error;
    int faceWanted=-1;
    static int face(const atlas::State& s){
        if(s.directory)return 5+s.category;
        if(s.menu)return 1;
        if(s.hidden)return 2;
        if(s.help)return 3;
        return 0;
    }
    void paint(){
        SetThreadPriority(GetCurrentThread(),THREAD_PRIORITY_BELOW_NORMAL);
        const auto initialized=CoInitializeEx(nullptr,COINIT_MULTITHREADED);
        try{
            Product frame;
            for(;;){
                Job job;
                {
                    unique_lock<mutex> guard(protect);
                    cv.wait(guard,[&]{return stopping||waiting;});
                    if(stopping)break;
                    job=std::move(next);waiting=false;
                    if(frame.pixels.empty()&&!spare.pixels.empty())swap(frame,spare);
                }
                frame.serial=job.sequence;frame.face=job.face;
                frame.w=job.state.w;frame.h=job.state.h;frame.chart={};
                frame.pixels.assign(size_t(frame.w)*frame.h,0);
                job.state.chart=&frame.chart;
                atlas::draw(job.state,frame.pixels.data(),frame.hits);
                {
                    lock_guard<mutex> guard(protect);
                    if(stopping)break;
                    swap(staged,frame);completed=true;
                }
            }
        }catch(const exception& e){
            lock_guard<mutex> lock(protect);error=e.what();
        }catch(...){
            lock_guard<mutex> lock(protect);error="panel build failed";
        }
        if(SUCCEEDED(initialized))CoUninitialize();
    }
public:
    void begin(){if(!artist.joinable())artist=thread([this]{paint();});}
    void stop(){
        if(!artist.joinable())return;
        {lock_guard<mutex> guard(protect);stopping=true;}
        cv.notify_all();artist.join();
    }
    ~PanelPainter(){stop();}
    void post(Renderer& r){
        auto& state=r.state;
        int kind=face(state);
        if(kind!=faceWanted){
            r.hits.clear();if(state.chart)*state.chart={};faceWanted=kind;
        }
        state.metrics.resident=int(r.storage.resident>>20);
        Job q{state,++requested,kind};
        {
            lock_guard<mutex> lock(protect);
            next=std::move(q);waiting=true;
        }
        cv.notify_one();
    }
    bool transfer(Renderer& r){
        Product frame;
        {
            lock_guard<mutex> guard(protect);
            if(!error.empty())throw runtime_error(error);
            if(!completed)return false;
            swap(frame,staged);completed=false;
        }
        auto& state=r.state;
        bool current=frame.w==state.w&&frame.h==state.h&&frame.face==face(state)&&frame.serial>visible;
        // Discard obsolete pages before accepting any hit target on them.
        if(state.directory&&frame.serial!=requested)current=false;
        if(current){
            r.d->updateUI(frame.pixels);
            if(state.chart)*state.chart=frame.chart;
            r.hits.swap(frame.hits);visible=frame.serial;
        }
        {
            lock_guard<mutex> lock(protect);
            swap(spare,frame);
        }
        return current;
    }
};
}
