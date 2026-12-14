#pragma once
#include "regions.hpp"
#include "contact_ops.hpp"
namespace g {
// Transient placements are shared between the beauty pass and the shadow
// cascades. There is no camera-facing grass texture or full-screen substitute.
struct Display;
class Understory {
    struct Label {string kind;V3 center,half;};
    struct Patch {int x,y;vector<Item> plants;};
    struct View {
        vector<Affine> transforms;
        vector<BoundItem> cull;
        vector<Cell> grid;
        int x=0,y=0;
    };
    vector<Label> prototypes;
    vector<uint8_t> mask;
    ContactMap land,mountain,shore;
    map<pair<int,int>,Patch> cache;
    thread worker;
    mutex lock;
    condition_variable cv;
    bool stop=false,requested=false,ready=false,valid=false;
    pair<int,int> target={-8203,-8203};
    pair<int,int> focus={-8203,-8203};
    pair<int,int> published={-8203,-8203};
    string problem;
    View staging;
    void run();
    void populate(int a,int b,Patch& patch);
    void grow(int a,int b,View& v);
    bool matchSources(Region& source);
    Region bed;
public:
    bool enabled=true,needed=false;
    void init();
    bool settled()const{return !enabled||!needed||published==target;}
    Region* update(Display* device,Region& source,V3 eye,float altitude,bool allow);
    void finish();
    ~Understory(){finish();}
};
}
