#include "inside.hpp"
namespace g{
void Interior::init(const Navigation& nav){
    survey=&nav;
    auto path=dataDir/"interior.gsi";ifstream f(path,ios::binary);
    if(!f)return;
    auto word=[&](){
        u32 n;g::read(f,&n,1);check(n<=16384,"path label length");
        string name(n,0);g::read(f,name.data(),n);return name;
    };
    char magic[8]{};g::read(f,magic,8);
    check(!memcmp(magic,"GSKFOOT3",8),"room atlas");
    u32 n,rooms,regions;g::read(f,&n,1);g::read(f,&rooms,1);g::read(f,&regions,1);
    check(n<=nav.sites.size() &&rooms+regions<75000,"room count");
    locations.resize(nav.sites.size());
    for(unsigned k=0;k<n;++k){
        auto id=word();int j=nav.index(id);check(j>=0,"room district");
        auto& src=locations[j];
        u32 blocks,rows;g::read(f,&blocks,1);g::read(f,&rows,1);
        check(blocks<1000000&&rows<50000,"path table");
        src.ranges.reserve(blocks);src.records.reserve(rows);src.samples.reserve(blocks*56);
        for(unsigned b=0;b<blocks;b++){
            u32 size;g::read(f,&size,1);check(size>0&&size<=200000,"group path size");
            size_t start=src.samples.size();
            src.ranges.emplace_back(u32(start),size);
            src.samples.resize(start+size);g::read(f,src.samples.data()+start,size);
        }
        for(unsigned i=0;i<rows;i++){
            Station q;q.code=wide(word());q.name=wide(word());q.building=wide(word());q.floor=wide(word());
            q.search=upper(q.code+L" "+q.name+L" "+q.building);
            u32 room;g::read(f,&room,1);q.interior=room!=0;
            if(q.interior)roomCount++;else openCount++;
            g::read(f,&q.door,1);g::read(f,&q.distance,1);
            for(int a=0;a<2;a++){
                u32 b;g::read(f,&b,1);g::read(f,&q.count[a],1);
                check(b>0&&b<100000&&q.count[a]<500000,"trail span count");
                q.spans[a].resize(b);g::read(f,q.spans[a].data(),b);
                u32 count=0;
                for(auto ix:q.spans[a]){
                    check(ix<blocks,"trail address");count+=src.ranges[ix].second;
                }
                check(count==q.count[a],"trace size");
            }
            src.records.push_back(move(q));
        }
    }
    check(roomCount==int(rooms)&&openCount==int(regions)&&f.peek()==EOF,"room totals");
    logline("Camera guides ",roomCount," rooms and open facilities, ",openCount," public paths");
}
void Interior::search(atlas::State& ui,int zone,V3 from){
    pick=0;district=zone;matches.clear();
    if(ui.category==3 && survey && zone>=0&&zone<int(survey->moments.size())){
        auto& list=survey->moments[zone];
        auto key=upper(ui.query);
        for(int i=0;i<int(list.size());++i){
            auto& v=list[i];
            if(!key.empty()&&upper(wide(v.first)+L" "+to_wstring(i+1)).find(key)==wstring::npos)continue;
            matches.emplace_back(len(v.second.p-from),i);
        }
    }else if(zone>=0&&zone<int(locations.size())){
        auto& list=locations[zone].records;
        auto key=upper(ui.query);
        for(int i=0;i<int(list.size());++i){
            auto& v=list[i];
            if(ui.category!=0&&((ui.category==1)!=v.interior))continue;
            if(!key.empty()&&v.search.find(key)==wstring::npos)continue;
            matches.emplace_back(len(v.door-from),i);
        }
        sort(matches.begin(),matches.end(),[&](auto&x,auto&y){
            if(x.first!=y.first)return x.first<y.first;
            return list[x.second].code<list[y.second].code;
        });
    }
    populate(ui);
}
void Interior::select(atlas::State& ui,int index){
    if(matches.empty())return;
    pick=(index+int(matches.size())*pageSize)%int(matches.size());
    populate(ui);
}
void Interior::populate(atlas::State& ui){
    ui.totalMatches=int(matches.size());ui.focusRow=pick;ui.firstRow=(pick/pageSize)*pageSize;
    ui.directoryRows.clear();ui.preview.clear();
    if(ui.category==3&&!matches.empty()&&survey&&district>=0){
        ostringstream key;
        key<<survey->sites[district].id<<'-'<<setw(4)<<setfill('0')<<matches[pick].second<<".png";
        ui.preview=(root/L"取景簿"/key.str()).wstring();
    }
    for(int i=ui.firstRow;i<min(ui.firstRow+pageSize,int(matches.size()));++i){
        auto [metres,n]=matches[i];
        if(ui.category==3){
            auto& v=survey->moments[district][n];auto& list=survey->views[district];
            bool pick=any_of(list.begin(),list.end(),[&](auto& a){return a.first==v.first;});
            wstring type=n==0?L"主取景":pick?L"精选":L"取景";
            ui.directoryRows.push_back({type+L"    "+to_wstring(n+1),wide(v.first),wide(num(v.second.lens,1))+L" mm",true,metres,i});
            continue;
        }
        auto& v=locations[district].records[n];
        wstring location=v.interior?(v.building+(v.floor.empty()?L"":L"  ·  "+v.floor+L" 层")):L"公共路径";
        ui.directoryRows.push_back({v.code,v.name,location,v.interior,metres,i});
    }
}
Path3 Interior::trace(int zone,int n,bool back)const{
    Path3 path;
    auto& src=locations.at(zone);
    auto& q=src.records.at(n);
    path.points.reserve(q.count[back]);path.length.reserve(q.count[back]);
    float acc=0;
    for(auto k:q.spans[back]){
        auto [start,length]=src.ranges[k];
        for(u32 j=start;j<start+length;j++){
            V3 p=src.samples[j];
            if(!path.points.empty()){
                float span=len(p-path.points.back());if(span<.000001f)continue;acc+=span;
            }
            path.points.push_back(p);path.length.push_back(acc);
        }
    }
    return path;
}
wstring Interior::validate()const{
    int records=0;u64 samples=0;
    for(int i=0;i<int(locations.size());i++){
        auto& src=locations[i];
        for(int j=0;j<int(src.records.size());j++){
            auto go=trace(i,j,false);auto back=trace(i,j,true);
            check(!go.points.empty()&&!back.points.empty(),"empty room route");
            check(len(go.points.front()-back.points.back())<.002f&&len(go.points.back()-back.points.front())<.002f,"room pair");
            ++records;samples+=src.records[j].count[0];
        }
    }
    logline("Rechecked ",records," paths ",samples," measurements each direction");
    return to_wstring(records);
}
}
