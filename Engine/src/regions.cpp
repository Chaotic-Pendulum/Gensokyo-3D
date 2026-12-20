#include "regions.hpp"
namespace g {
namespace {
vector<string> split(const string& s){
    vector<string> result;
    size_t first=0;
    do{size_t j=s.find('\t',first);result.push_back(s.substr(first,j-first));if(j==string::npos)break;first=j+1;}while(first<s.size());
    return result;
}
}
void Navigation::read(){
    ifstream file(dataDir/"navigation.tsv",ios::binary);check(!!file,"navigation data");
    vector<string> other;
    string line;
    vector<vector<int>> territories,turns;
    for(int input=0;input<2;++input){
    if(input==1){
        file.close();file.open(dataDir/"bridges.tsv",ios::binary);
        check(!!file,"gallery gates");
    }
    while(getline(file,line)){
        if(!line.empty()&&line.back()=='\r')line.pop_back();
        if(line.empty())continue;
        if(line[0]!='S'){other.push_back(line);continue;}
        auto t=split(line);check(t.size()>=9,"site");
        V3 p{stof(t[4]),stof(t[5]),stof(t[6])};
        sites.push_back({t[1],wide(t[2]),p.x,p.y,p.z,t[3]=="1"});
        Camera cam;cam.p=p;cam.yaw=stof(t[7]);cam.pitch=stof(t[8]);
        starts.push_back(cam);probes.push_back({p});views.emplace_back();
    }
    }
    check(sites.size()==33,"flight ledger");
    for(auto&s:other){
        auto t=split(s);
        auto v=[&](int i){return stof(t.at(i));};auto pt=[&](int i){return V3{v(i),v(i+1),v(i+2)};};
        if(t[0]=="C"){
            int k=index(t[1]);if(k<0)continue;
            Camera c;c.p=pt(3);c.yaw=v(6);c.pitch=v(7);
            c.lens=v(8);c.fov=clamp(2.f*atanf(11.25f/max(v(8),8.f)),14.f*pi/180,105.f*pi/180);
            if(views[k].empty())starts[k].lens=c.lens;
            views[k].push_back({t[2],c});probes[k].push_back(c.p);
        }
        if(t[0]=="B"){
            int a=index(t[1]),b=index(t[2]);if(a<0||b<0)continue;
            V3 p=pt(3);seams.push_back({a,b,p});probes[a].push_back(p);probes[b].push_back(p);
        }
        if(t[0]=="BASIS"){
            int a=index(t[1]),b=index(t[2]);
            for(auto& edge:seams){
                if(edge.a==a&&edge.b==b&&len(edge.p-pt(3))<.006f){edge.axis=pt(6);edge.width=v(9);}
            }
        }
        if(t[0]=="G"){
            int a=index(t[3]),b=index(t[4]);if(a<0||b<0)continue;
            Portal door;door.id=t[1];door.title=wide(t[2]);door.src=a;door.dest=b;door.entry=pt(5);
            door.heading={v(8),v(9),0};door.exit=pt(10);door.angle=atan2f(v(13),v(14));
            gates.push_back(door);
        }
        if(t[0]=="W"){
            auto record=find_if(gates.begin(),gates.end(),[&](auto&q){return q.id==t[1];});
            check(record!=gates.end(),"unregistered threshold");
            record->width=v(2);record->mate=t[3];
        }
        if(t[0]=="L"){
            auto pieces=[](string s){replace(s.begin(),s.end(),',','\t');return split(s);};
            vector<int> ids,addresses;
            for(auto&k:pieces(t[2])){int a=index(k);check(a>=0,"ground segment");ids.push_back(a);}
            for(auto&k:pieces(t[3]))addresses.push_back(stoi(k));
            check(ids.size()==addresses.size()+1,"route exchanges");territories.push_back(move(ids));turns.push_back(move(addresses));
        }
        if(t[0]=="R"){
            atlas::Road path;path.name=wide(t[1]);Path3 route;float d=0,prior=-1.e5;
            for(int i=2;i+2<int(t.size());i+=3){
                V3 p=pt(i);
                if(!route.points.empty())d+=len(p-route.points.back());
                if(d-prior>18.f||i+5>=int(t.size())){path.xy.push_back(p.x);path.xy.push_back(p.y);prior=d;}
                route.points.push_back(p);route.length.push_back(d);
            }
            roads.push_back(move(path));tracks.push_back(move(route));
        }
    }
    // All survey cameras live in a separate catalogue. Only the main 10 per
    // zone are used for automatic region selection. A telephoto survey far
    // from its subject must never move a seam in the adjacent village.
    moments.resize(sites.size());
    ifstream lenses(dataDir/"lenses.tsv",ios::binary);
    unsigned nviews=0;
    while(getline(lenses,line)){
        if(!line.empty()&&line.back()=='\r')line.pop_back();
        if(line.empty())continue;
        auto t=split(line);check(t.size()==12&&t[0]=="V","camera catalogue");
        int k=index(t[1]);check(k>=0,"lens district");
        Camera c;c.p={stof(t[3]),stof(t[4]),stof(t[5])};
        c.yaw=stof(t[6]);c.pitch=stof(t[7]);c.lens=stof(t[8]);
        c.shiftX=stof(t[9]);c.shiftY=stof(t[10]);
        c.fov=clamp(2.f*atanf(11.25f/c.lens),.18f,1.92f);
        if(t[11]=="1"){
            for(auto& q:views[k])if(q.first==t[2]){q.second=c;break;}
            if(!views[k].empty()&&views[k][0].first==t[2])starts[k]=c;
        }
        moments[k].push_back({t[2],c});
    }
    for(int k=0;k<int(sites.size());++k){
        if(moments[k].empty())moments[k]=views[k];
        nviews+=unsigned(moments[k].size());
    }
    logline("Camera index ",nviews," viewpoints");
    // Assign territory on each authored road by the actual transition points,
    // keeping entrances and exits distinct for tunnels which share an XY.
    check(territories.size()==tracks.size()&&gates.size()==50,"incomplete transport layer");
    adjacency.resize(sites.size());
    for(size_t i=0;i<gates.size();++i){
        auto& gate=gates[i];
        for(size_t j=0;j<gates.size();j++)if(gates[j].id==gate.mate)gate.reverse=int(j);
        check(gate.reverse>=0&&gates[gate.reverse].dest==gate.src,"gate partner");
        adjacency[gate.src].push_back(int(i));
    }
    for(int i=0;i<int(tracks.size())&&i<9;++i){
        float last=-100.f;auto& line=tracks[i];
        line.areas=territories[i];
        for(int n:turns[i])line.thresholds.push_back(line.length.at(n));
        for(size_t j=0;j<line.points.size();++j){
            if(line.length[j]-last<24)continue;last=line.length[j];
            V3 p=line.points[j];
            int n=int(upper_bound(turns[i].begin(),turns[i].end(),int(j))-turns[i].begin());
            int z=territories[i].at(n);
            if(z>=0)probes[z].push_back(p);
        }
    }
    logline("Navigation ",sites.size()," regions ",tracks.size()," roads ",gates.size()," entries");
}
vector<int> Navigation::routeTo(int origin,int goal)const{
    if(origin==goal)return {};
    deque<int> todo{origin};vector<int> prior(sites.size(),-1),how(sites.size(),-2);
    prior[origin]=origin;
    while(!todo.empty()&&prior[goal]<0){
        int from=todo.front();todo.pop_front();
        auto insert=[&](int next,int mode){
            if(prior[next]>=0)return;prior[next]=from;how[next]=mode;todo.push_back(next);
        };
        for(int i:adjacency[from])insert(gates[i].dest,i);
        for(int i=0;i<int(seams.size());++i){
            auto& q=seams[i];if(q.a==from)insert(q.b,-i-2);if(q.b==from)insert(q.a,-i-2);
        }
    }
    vector<int> order;
    if(prior[goal]>=0)for(int i=goal;i!=origin;i=prior[i])order.push_back(how[i]);
    reverse(order.begin(),order.end());return order;
}
float Navigation::range(int i,V3 p)const{
    float minD=1e30f;
    for(auto&v:probes[i]){
        V3 q=p-v;
        q.z*=.38f;minD=min(minD,len2(q));
    }
    return sqrtf(minD);
}
int Navigation::crossed(int cur,V3 before,V3 p)const{
    for(const auto& seam:seams){
        if(seam.a!=cur&&seam.b!=cur)continue;
        V3 axis=seam.a==cur?seam.axis:-seam.axis;
        V3 a=before-seam.p,b=p-seam.p;
        float u=dot(a,axis),v=dot(b,axis);
        if(u>.0001f||v<=.0001f||v-u<1.e-5f)continue;
        V3 cut=lerp(a,b,sat(-u/(v-u)));
        if(abs(cut.z)>max(7.f,seam.width*2.5f)||len(cut)>max(9.f,seam.width*4.5f))continue;
        return seam.a==cur?seam.b:seam.a;
    }
    return closest(cur,p);
}
int Navigation::closest(int cur,V3 p)const{
    if(!sites[cur].main)return cur;
    float best=range(cur,p)-24.f;
    int nearest=cur;
    for(int i=0;i<(int)sites.size();++i){
        if(i==cur||!sites[i].main)continue;
        if((sites[i].id=="09"||sites[i].id=="16")&&p.z>4.f)continue;
        float d=range(i,p);
        if(d<best){best=d;nearest=i;}
    }
    return nearest;
}
const Portal* Navigation::nearest(int zone,V3 p,float& d)const{
    const Portal* best=nullptr;d=1e15f;
    for(auto&v:gates)if(v.src==zone){float q=len(p-v.entry);if(q<d){best=&v;d=q;}}
    return best;
}

void Region::load(ID3D11Device* dev,const string& code,int i){
    name=code;index=i;
    auto path=dataDir/(code+".wld");
    file.open(path,ios::binary);
    if(!file)return;
    DiskHeader h;g::read(file,&h,1);
    check(!memcmp(h.magic,"SKYWLD07",8)&&h.version==7&&h.length==fs::file_size(path)&&
            h.numShapes<1000000&&h.numItems<10000000&&h.numPages<80000,"world archive");
    check(h.length==h.table+h.numShapes*sizeof(Shape)+h.numItems*sizeof(Item)+h.numPages*sizeof(StreamPage),"world table");
    pages.resize(h.numPages);shapes.resize(h.numShapes);items.resize(h.numItems);resident.resize(h.numPages);
    file.seekg(h.table);
    g::read(file,pages.data(),pages.size());g::read(file,shapes.data(),shapes.size());g::read(file,items.data(),items.size());
    if(code=="forest"&&fs::exists(dataDir/"greenbelt.gsi")){
        ifstream supplement(dataDir/"greenbelt.gsi",ios::binary);
        u32 meta[4];g::read(supplement,meta,4);
        check(meta[0]==0x31475246u&&meta[1]<2000000&&meta[2]==h.numShapes&&meta[3]==h.numItems,"woodland set");
        items.resize(h.numItems+meta[1]);g::read(supplement,items.data()+h.numItems,meta[1]);
        logline("Extended woodland ",meta[1]," stems");
    }
    for(auto&p:pages)check(p.fileOffset>=sizeof(DiskHeader)&&p.fileOffset+p.bytes()<=h.table&&p.bytes()<=512u*1024*1024,"invalid page");
    for(auto&s:shapes){
        for(auto& l:s.levels){check(l.page<pages.size()&&l.base<pages[l.page].vertexCount&&l.start+l.n<=pages[l.page].indexCount,"invalid level");}
        auto& last=resident[s.levels[Layers-1].page];if(!last.pinned){last.pinned=true;pinnedCount++;}
    }
    if(code=="verge"){
        for(auto& layer:resident)if(!layer.pinned){layer.pinned=true;pinnedCount++;}
    }
    ifstream sf(dataDir/(code+".light"),ios::binary);
    check(!!sf,"surface book");g::read(sf,&material,1);
    check(material.num==h.matCount&&material.version==1&&material.num<=65536&&material.lights<100000,"surface index");
    vector<Surface> surfaces(h.matCount);g::read(sf,surfaces.data(),surfaces.size());
    shades=structured(dev,surfaces.data(),UINT(surfaces.size()),sizeof(Surface));
    lights.resize(material.lights);g::read(sf,lights.data(),lights.size());
    repair=repairs::identify(code,h.length);
    if(repair==repairs::Canal && h.numShapes==479 && h.numItems==150813){
        // Ten chunks of the same stretched watercourse sedge, including all LODs.
        auto tail=remove_if(items.begin(),items.end(),[](const Item& it){
            u32 j=it.shape;
            return ((j>=279&&j<=283)||(j>=412&&j<=416)) &&
                it.center.x>5 && it.center.x<16 && it.center.y<-375 && it.half.y>50;
        });
        logline("Canal removed instances ",int(items.end()-tail));
        items.erase(tail,items.end());
    }
    buildGrid();loadCrowns(dev);
    if(code=="04"&&fs::exists(dataDir/"04.twig")){
        ifstream sheets(dataDir/"04.twig",ios::binary);
        u32 head[4];u64 span;g::read(sheets,head,4);g::read(sheets,&span,1);
        check(head[0]==0x31474159u&&head[1]<h.numShapes&&head[2]==h.numShapes&&head[3]==h.numItems&&span==h.length,"alpine edition differs");
        branches.resize(shapes.size());twigFlags.resize(shapes.size());
        for(u32 j=0;j<head[1];j++){
            u32 meta[4];g::read(sheets,meta,4);
            check(meta[0]<shapes.size()&&meta[1]<500000&&meta[2]<1500000&&meta[2]%3==0,"branch record");
            vector<Vertex> vertices(meta[1]);vector<u32> indices(meta[2]);
            g::read(sheets,vertices.data(),vertices.size());g::read(sheets,indices.data(),indices.size());
            MeshPage page;page.pinned=true;
            page.vb=buffer(dev,D3D11_BIND_VERTEX_BUFFER,UINT(vertices.size()*sizeof(Vertex)),vertices.data());
            page.ib=buffer(dev,D3D11_BIND_INDEX_BUFFER,UINT(indices.size()*sizeof(u32)),indices.data());
            branches[meta[0]]={UINT(resident.size()),0,0,meta[2],0.f};
            twigFlags[meta[0]]=meta[3];resident.push_back(move(page));
        }
    }
    if(code=="04"&&fs::exists(dataDir/"04.spr")&&!branches.empty()){
        ifstream file(dataDir/"04.spr",ios::binary);
        u32 h0[4];u64 size;g::read(file,h0,4);g::read(file,&size,1);
        check(h0[0]==0x31475253u&&h0[1]<h.numShapes&&h0[2]==h.numShapes&&h0[3]==h.numItems&&size==h.length,"spray edition");
        sprays.resize(shapes.size());clusters.resize(shapes.size());
        for(u32 j=0;j<h0[1];j++){
            u32 v[4];g::read(file,v,4);
            check(v[0]<shapes.size()&&v[1]<250000&&v[1]%3==0&&v[2]<v[1],"spray buffer");
            vector<Vertex> vertices(v[1]);vector<u32> ix(v[1]);g::read(file,vertices.data(),v[1]);
            for(u32 n=0;n<v[1];n++)ix[n]=n;
            MeshPage page;page.pinned=true;
            page.vb=buffer(dev,D3D11_BIND_VERTEX_BUFFER,UINT(vertices.size()*sizeof(Vertex)),vertices.data());
            page.ib=buffer(dev,D3D11_BIND_INDEX_BUFFER,UINT(ix.size()*4),ix.data());
            sprays[v[0]]={UINT(resident.size()),0,0,v[1],0.f};
            if(!v[3])clusters[v[0]]={UINT(resident.size()),0,0,v[2],0.f};
            resident.push_back(move(page));
        }
    }
    // A static transform lives on the device. Hot frame data contains only
    // visible item IDs, never copies of tens of megabytes of unchanged matrices.
    vector<Affine> matrices;matrices.reserve(items.size());cull.reserve(items.size());
    for(auto& q:items){
        matrices.push_back(q.transform);cull.push_back({q.center,len(q.half),q.half,q.shape});
    }
    transforms=structured(dev,matrices.data(),UINT(matrices.size()),sizeof(Affine));
    if(!code.empty()&&isdigit((unsigned char)code[0])&&code!="00"){
        for(unsigned i=0;i<cull.size();i++){
            auto& item=cull[i];auto& mesh=shapes[item.shape];
            if(mesh.flags&(Instanced|Foliage|Cutout|Petals|Emissive|Fine|Glass))continue;
            if(item.radius>2.1f)distant.push_back(i);
        }
    }
    vector<Item>().swap(items);
    // Reflection and ambient data are local to each original exposure.
    auto ibl=dataDir/(code+".svo");
    if(fs::exists(ibl)){
        ifstream field(ibl,ios::binary);
        u32 header[5]{};
        g::read(field,header,5);
        check(header[0]==0x304f5653u&&header[4]>=8&&header[4]<=60,"visibility volume");
        u32 x=header[1],y=header[2],z=header[3];
        V3 origin,extent;g::read(field,&origin,1);g::read(field,&extent,1);
        check(x&&y&&z&&x<=512&&y<=512&&z<=256&&fs::file_size(ibl)==44ull+4ull*x*y*z,"volume size");
        vector<u32> density(x*y*z);
        g::read(field,density.data(),density.size());
        D3D11_TEXTURE3D_DESC rec{};rec.Width=x;rec.Height=y;rec.Depth=z;
        rec.Format=DXGI_FORMAT_R8G8B8A8_UNORM;rec.MipLevels=1;
        rec.Usage=D3D11_USAGE_IMMUTABLE;rec.BindFlags=D3D11_BIND_SHADER_RESOURCE;
        D3D11_SUBRESOURCE_DATA pixels{density.data(),x*4,x*y*4};
        Ptr<ID3D11Texture3D> tex;
        hr(dev->CreateTexture3D(&rec,&pixels,&tex),"Sky aperture");
        hr(dev->CreateShaderResourceView(tex.Get(),nullptr,&openness),"Aperture sampler");
        volumeBox[0]={origin,255.f/(4.f*header[4])};
        volumeBox[1]={1.f/extent.x,1.f/extent.y,1.f/extent.z,0};
        volumeBox[2]={extent.x/x,extent.y/y,extent.z/z,0};
    }
    const UINT uid[4]={code[0]=='W'?10u+u32(atoi(code.c_str()+1)):code=="echo"?38u:code=="verge"?48u:u32(atoi(code.c_str())),0,0,0};
    identity=buffer(dev,D3D11_BIND_CONSTANT_BUFFER,sizeof(uid),uid);
    indirect.readFiles(dev,code);open=true;
}
void Region::buildGrid(){
    unordered_map<u64,int> indexByCell;
    vector<u32> ids(items.size());
    vector<Bounds> boxes;
    grid.reserve(items.size()/24+24);
    for(size_t i=0;i<items.size();++i){
        auto& it=items[i];check(it.shape<shapes.size(),"invalid instance");
        float s=max3(it.half);
        int step=name=="forest"?105:name=="verge"?(s<1.5f?12:42):s<2?16:s<18?40:s<140?160:640;
        auto key=[step](float v){return (u64(int(floorf(v/step))+524288)&0xfffff);};
        u64 code=(key(it.center.x)<<40)|(key(it.center.y)<<20)|key(it.center.z);
        code|=(s<2?0ull:s<18?1ull:s<140?2ull:3ull)<<60;
        auto[itx,fresh]=indexByCell.emplace(code,int(grid.size()));
        if(fresh){grid.emplace_back();boxes.emplace_back();}
        int j=itx->second;
        ids[i]=j;
        boxes[j].add(it.center,it.half);
        grid[j].n++;grid[j].extent=max(grid[j].extent,len(it.half));
    }
    u32 first=0;
    for(size_t j=0;j<grid.size();++j){
        Cell& c=grid[j];c.c=boxes[j].center();c.h=boxes[j].half();
        c.first=first;first+=c.n;c.n=0;
    }
    vector<Item> sorted(items.size());
    for(size_t i=0;i<items.size();++i){Cell& c=grid[ids[i]];sorted[c.first+c.n++]=items[i];}
    items.swap(sorted);
}
void RegionStream::init(ID3D11Device* d,const Navigation& nav,u64 byteLimit,int first){
    dev=d;budget=byteLimit;
    vector<string> layers;for(auto& site:nav.sites)layers.push_back(site.id);
    layers.insert(layers.end(),{"00","forest","verge"});
    for(size_t i=0;i<layers.size();++i){
        auto r=make_unique<Region>();r->load(dev,layers[i],int(i));
        refs.push_back(move(r));if(progress)progress(float(i+1)/float(layers.size()));
    }
    check(refs[first]->open,"default scene absent");
    loader=thread([this]{loop();});
    // Warm a coarse representation of every location from the start. The first
    // site and the common landscape have priority in the upload queue.
    for(auto& region:refs)if(region->index!=first&&region->index!=int(refs.size())-1)prefetch(*region);
    prefetch(*refs.back());prefetch(*refs[first]);
    submit();
    logline("Region index ready");
}
void RegionStream::request(Region& z,unsigned i,bool coarse){
    MeshPage& p=z.resident[i];p.age=stamp;
    if(p.vb||p.queued)return;
    p.queued=true;totalRequests++;z.requested++;
    if(coarse)toSubmitCoarse.push_back({&z,i});
    else toSubmit.push_back({&z,i});
}
void RegionStream::prefetch(Region& z){
    if(!z.open||z.prefetched)return;
    z.prefetched=true;
    for(unsigned j=0;j<z.resident.size();++j)if(z.resident[j].pinned)request(z,j,true);
}
void RegionStream::submit(){
    if(toSubmit.empty()&&toSubmitCoarse.empty())return;
    {
        lock_guard<mutex> l(lock);
        for(auto it:toSubmitCoarse)urgent.push_front(it);
        for(auto it:toSubmit)normal.push_back(it);
    }
    toSubmit.clear();toSubmitCoarse.clear();
    condition.notify_one();
}
void RegionStream::loop(){
    SetThreadPriority(GetCurrentThread(),THREAD_PRIORITY_BELOW_NORMAL);
    vector<char> bytes;
    while(!stopping){
        Ticket ticket;
        {
            unique_lock<mutex> l(lock);
            condition.wait(l,[&]{return stopping||((!urgent.empty()||!normal.empty())&&returned.size()<32);});
            if(stopping)return;
            deque<Ticket>& q=!urgent.empty()?urgent:normal;
            ticket=q.front();q.pop_front();
        }
        try{
            auto& z=*ticket.region;
            const auto& p=z.pages[ticket.page];
            bytes.resize(p.bytes());z.file.seekg(p.fileOffset);g::read(z.file,bytes.data(),bytes.size());
            repairs::patchPage(z.repair,reinterpret_cast<Vertex*>(bytes.data()),p.vertexCount);
            Ready ready;ready.work=ticket;
            ready.result.vb=buffer(dev,D3D11_BIND_VERTEX_BUFFER,p.vertexCount*sizeof(Vertex),bytes.data());
            ready.result.ib=buffer(dev,D3D11_BIND_INDEX_BUFFER,p.indexCount*4,bytes.data()+p.vertexCount*sizeof(Vertex));
            {
                lock_guard<mutex> l(lock);returned.push_back(move(ready));
            }
        }catch(const exception& ex){lock_guard<mutex> l(lock);error=ex.what();return;}
    }
}
void RegionStream::pump(){
    ++stamp;
    {
        lock_guard<mutex> l(lock);
        if(!error.empty())throw runtime_error(error);
        while(!returned.empty()){
            Ready& p=returned.front();
            auto& z=*p.work.region;
            MeshPage& dst=z.resident[p.work.page];
            dst.vb=move(p.result.vb);dst.ib=move(p.result.ib);dst.queued=false;dst.age=stamp;
            if(dst.pinned)++z.loadedPins;
            resident+=z.pages[p.work.page].bytes();z.requested--;completed++;changes++;
            returned.pop_front();
        }
    }
    condition.notify_one();
    if(resident>budget){
        unsigned recycled=0;
        for(u64 old:{1200ull,400ull,140ull,32ull,6ull})for(auto&z:refs){
            if(resident<=budget||recycled>28)return;
            for(unsigned n=0;n<z->resident.size();n++){
                auto& p=z->resident[n];
                if(!p.pinned&&p.vb&&p.age+old<stamp){
                    resident-=z->pages[n].bytes();p.vb.Reset();p.ib.Reset();
                    if(resident<=budget||++recycled>28)return;
                }
            }
        }
    }
}
void RegionStream::stop(){
    stopping=true;condition.notify_all();if(loader.joinable())loader.join();
}
struct Pick{u32 item,key;};
struct PickBin{u32 n=0,start=0;};
void RenderPlan::visit(Region&z,RegionStream& loader,const Frustum& fr,V3 eye,float q,float farMeters){
    if(!z.open)return;
    bool sun=kind>=0;bool landscape=z.name=="00",woods=z.name=="forest",verge=z.name=="verge",natural=z.name=="groundcover";
    static thread_local vector<PickBin> bins;
    static thread_local vector<Pick> choices;
    static thread_local vector<unsigned> touched;
    constexpr int NumBuckets=Layers+4;
    choices.clear();bins.clear();bins.resize(z.shapes.size()*NumBuckets);touched.clear();
    const float hh=heightF;
    const float small=(sun?1.62f:1.05f)/max(.4f,q);
    for(const auto& cell:z.grid){
        if(cell.c.z+cell.h.z<clipFloor||!fr.visible(cell.c,cell.h))continue;
        float d=boxDistance(eye,cell.c,cell.h);
        if(d>farMeters||(!landscape && hh*cell.extent<d*small*.68f)||(woods&&d>2120.f))continue;
        if(natural&&d>(sun?41.f:65.f))continue;
        if(verge&&(cell.extent<1.85f?d>(sun?89.f:cinema?125.f:87.f):d>(sun?249.f:998.f)))continue;
        const u32 end=cell.first+cell.n;
        for(u32 i=cell.first;i<end;++i){
            const BoundItem& item=z.cull[i];
            auto& shape=z.shapes[item.shape];u32 flags=shape.flags;
            bool leaf=flags&(Petals|Foliage|Cutout);
            if(sun&&(flags&(Glass|Water)))continue;
            if(sun&&kind>=2&&cell.extent<(kind==2?.23f:.8f))continue;
            float r=item.radius;
            float range=max(.12f,len(item.center-eye)-r*.70f);
            if(range>farMeters||r*hh<range*small)continue;
            if(range>3200.f&&flags&(Instanced|Foliage|Cutout|Petals|Emissive|Fine|Glass))continue;
            if(sun&&leaf&&kind>=2&&r<(kind==2?.46f:1.9f))continue;
            if(item.center.z+item.half.z<clipFloor||!fr.visible(item.center,item.half))continue;
            if(clipFloor>-100000.f&&flags&(Water|Glass))continue;
            if(!landscape && (flags&Fine)&&range>(sun?80:158)*q)continue;
            if(leaf&&range>(sun?270.f:(woods?2850.f:cinema?1220.f:695.f))*max(cinema?.77f:.58f,q))continue;
            if(woods && range>2120.f)continue;
            if(natural&&range>(sun?clamp(26.f*r,11.f,34.f):clamp((cinema?81.f:64.f)*r,21.f,61.f)))continue;
            if(verge){
                if(range>(r>.96f?994.f:r>.75f?145.f:cinema?82.f:59.f))continue;
                if(sun&&r<.45f&&range>38.f)continue;
            }
            if((flags&Petals)&&range>(cinema?495.f:270.f)*max(.49f,q))continue;
            float pixels=hh*r/range;
            if(!z.branches.empty()&&z.branches[item.shape].n){
                float reach=(cinema?40.f:25.f)*(.82f+.29f*float((i*7919)%145u)/145.f);
                if(sun)reach=kind<2?26.f:0.f;
                auto send=[&](int layer){
                    unsigned bin=item.shape*NumBuckets+layer;
                    if(!bins[bin].n)touched.push_back(bin);
                    bins[bin].n++;choices.push_back({i,bin});
                };
                if(range<reach&&pixels>(sun?10.f:67.f)){
                    send(Layers+1);
                    if(!z.clusters.empty()&&z.clusters[item.shape].n)send(Layers+3);
                    continue;
                }
                if(!z.sprays.empty()&&z.sprays[item.shape].n && range<(sun?92.f:145.f)&&pixels>(sun?12.f:65.f)){
                    send(Layers+2);continue;
                }
            }
            bool tree=enableCrowns&&leaf&&!z.canopies.empty()&&z.canopies[item.shape].n&&
                (woods?pixels<119.f:pixels<(flags&Petals?38.f:76.f)) && range>max(3.6f,r*2.6f);
            if(tree && (!sun||pixels<70.f)){
                unsigned bin=item.shape*NumBuckets+Layers;
                if(!bins[bin].n)touched.push_back(bin);
                bins[bin].n++;choices.push_back({i,bin});
                continue;
            }
            float goal=pixels*pixels*q*q;
            float factor=leaf?.115f:flags&(Water|Land)?.18f:.25f;
            if(sun)factor*=.44f;
            if(verge&&r<1.35f)factor*=.29f;
            if(natural)factor*=.28f;
            if(landscape)factor=.048f;
            float target=max(24.f,goal*factor*3.f);
            int requested=0;
            while(requested<Layers-1 && float(shape.levels[requested].n)>target*2.1f&&
                shape.levels[requested+1].n>0)++requested;
            // Keep the shared basin in one piece even beyond the local estate.
            if(landscape&&!sun)requested=min(requested,range<124.f?0:cinema?1:2);
            if((natural||verge)&&!sun&&range<5.f&&r<1.5f)requested=0;
            if(woods&&cinema&&!sun&&r>2.5f&&range<32.f)requested=min(requested,range<13.f?0:1);
            if(cinema&&!sun&&!(flags&Instanced)&&r>39.f&&!(flags&(Foliage|Glass|Petals|Cutout)))requested=min(requested,2);
            if(!sun&&range<.75f&&r>.18f&&shape.levels[0].n<92000)requested=0;
            if(cinema&&!sun&&!(flags&(Instanced|Land))&&range<33.f&&z.name=="01")requested=0;
            if(!sun && flags==Opaque && ((z.repair==repairs::Village&&range<19.f)||
                (z.repair==repairs::Hall&&range<48.f)))requested=0;
            unsigned ideal=shape.levels[requested].page;
            int selected=requested;
            auto& idealPage=z.resident[ideal];idealPage.age=loader.stamp;
            if(!idealPage.vb){
                loader.request(z,ideal,idealPage.pinned);
                deferred++;
                ++selected;
                while(selected<Layers&&!z.resident[shape.levels[selected].page].vb)++selected;
                if(selected==Layers){
                    selected=requested-1;
                    while(selected>=0&&!z.resident[shape.levels[selected].page].vb)--selected;
                    if(selected<0){++missing;continue;}
                }
            }
            z.resident[shape.levels[selected].page].age=loader.stamp;
            unsigned b=item.shape*NumBuckets+selected;
            if(!bins[b].n)touched.push_back(b);
            bins[b].n++;choices.push_back({i,b});
        }
    }
    ++shapes;
    unsigned count=unsigned(stream.size());
    for(auto b:touched){
        auto& bin=bins[b];auto& shape=z.shapes[b/NumBuckets];
        bool billboard=(b%NumBuckets)==Layers;
        bool fineBranch=(b%NumBuckets)==Layers+1;
        bool fineLeaf=b%NumBuckets==Layers+2,nearLeaf=b%NumBuckets==Layers+3;
        auto& lod=billboard?z.canopies[b/NumBuckets]:fineBranch?z.branches[b/NumBuckets]:
            fineLeaf?z.sprays[b/NumBuckets]:nearLeaf?z.clusters[b/NumBuckets]:shape.levels[b%NumBuckets];
        bin.start=count;count+=bin.n;
        packets.push_back({&z,lod.page,bin.start,lod,bin.n,shape.flags|((billboard||fineLeaf||nearLeaf)?u32(Cutout):fineBranch?z.twigFlags[b/NumBuckets]:0u)});
        triangles+=u64(lod.n/3)*bin.n;instances+=bin.n;
    }
    stream.resize(count);
    for(auto& x:choices)stream[bins[x.key].start++]=x.item;
}
// Every above-ground zone keeps its authored silhouette, water levels and
// terrain in the joined world. The resident coarsest pages are sufficient
// beyond the near-geometry range; never page out the lake to reveal a pit.
void RenderPlan::horizon(Region& source,RegionStream& loader,const Frustum& fr,V3 eye){
    for(u32 i:source.distant){
        auto& item=source.cull[i];
        if(!fr.visible(item.center,item.half))continue;
        auto& mesh=source.shapes[item.shape];
        float meters=max(1.f,len(item.center-eye)-item.radius*.65f);
        if(item.radius*heightF<meters*1.18f)continue;
        int tier=Layers-1;
        if(item.radius>39.f&&(mesh.flags&Water||meters<11700.f)){
            int desired=cinema?2:3;
            auto page=mesh.levels[desired].page;
            if(source.resident[page].vb)tier=desired;
            else{loader.request(source,page);deferred++;}
        }
        const auto& lod=mesh.levels[tier];
        auto& upload=source.resident[lod.page];
        upload.age=loader.stamp;
        if(!upload.vb){loader.request(source,lod.page,true);missing++;continue;}
        packets.push_back({&source,lod.page,u32(stream.size()),lod,1,mesh.flags});
        stream.push_back(i);triangles+=lod.n/3;++instances;
    }
}
void RenderPlan::upload(ID3D11Device* d,ID3D11DeviceContext* c){
    if(stream.empty())return;
    if(stream.size()>capacity){
        capacity=max(unsigned(stream.size()*1.4f),2048u);
        bufferInstances=buffer(d,D3D11_BIND_VERTEX_BUFFER,capacity*sizeof(u32));
    }
    update(c,bufferInstances.Get(),stream.data(),stream.size()*sizeof(u32));
    sort(packets.begin(),packets.end(),[](const auto&a,const auto&b){
        if(a.z!=b.z)return a.z->index<b.z->index;
        if(a.page!=b.page)return a.page<b.page;
        return a.area.start<b.area.start;
    });
}
void RenderPlan::execute(ID3D11DeviceContext* c,int pass){
    if(packets.empty()||!bufferInstances)return;
    auto instanceBuffer=bufferInstances.Get();
    UINT zero=0,stride=sizeof(u32);
    c->IASetVertexBuffers(1,1,&instanceBuffer,&stride,&zero);
    Region* prior=nullptr;u32 page=~0u;
    for(const auto& packet:packets){
        unsigned flags=packet.flags;
        if(pass==0&&flags&(Water|Glass))continue;
        if(pass==1&&!(flags&(Water|Glass)))continue;
        if(pass==2&&flags&Cutout)continue;
        if(pass==4&&(flags&(Cutout|Glass|Water)))continue;
        if(pass==5&&(!(flags&Cutout)||flags&(Glass|Water)))continue;
        if(pass==3&&!(flags&Cutout))continue;
        if(prior!=packet.z){
            prior=packet.z;page=~0u;auto srv=prior->shades.Get();
            c->PSSetShaderResources(0,1,&srv);c->VSSetShaderResources(0,1,&srv);
            auto matrices=prior->transforms.Get();c->VSSetShaderResources(18,1,&matrices);
            auto foliage=prior->canopyTexture.Get();c->PSSetShaderResources(19,1,&foliage);
            auto marker=prior->identity.Get();c->PSSetConstantBuffers(4,1,&marker);
        }
        if(page!=packet.page){
            page=packet.page;
            const auto& p=prior->resident[page];auto vb=p.vb.Get();
            UINT size=sizeof(Vertex);
            c->IASetVertexBuffers(0,1,&vb,&size,&zero);
            c->IASetIndexBuffer(p.ib.Get(),DXGI_FORMAT_R32_UINT,0);
        }
        c->DrawIndexedInstanced(packet.area.n,packet.n,packet.area.start,INT(packet.area.base),packet.first);
    }
}
}
