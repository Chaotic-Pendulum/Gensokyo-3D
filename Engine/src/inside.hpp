#pragma once
#include "regions.hpp"
namespace g {
struct Station {
    wstring code,name,building,floor,search;
    V3 door;bool interior=false;
    float distance=0;
    vector<u32> spans[2];u32 count[2]{};
};
struct SitePaths{
    vector<pair<u32,u32>> ranges;
    vector<V3> samples;
    vector<Station> records;
};
struct Interior{
    vector<SitePaths> locations;
    const Navigation* survey=nullptr;
    vector<pair<float,int>> matches;
    int district=-1,pick=0;
    int roomCount=0,openCount=0;
    static constexpr int pageSize=10;
    static wstring upper(wstring value){
        for(auto&c:value)if(c>=L'a'&&c<=L'z')c-=32;
        return value;
    }
    void init(const Navigation& nav);
    void search(atlas::State& ui,int zone,V3 from);
    void populate(atlas::State& ui);
    void select(atlas::State& ui,int index);
    Path3 trace(int zone,int n,bool back)const;
    wstring validate()const;
};
}
