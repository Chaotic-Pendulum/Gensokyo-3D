#pragma once
#include "world.hpp"
#include <vector>

namespace g::repairs {
// Some ground and vegetation share a Foliage draw batch. Read just the
// affected LOD0 meshes once per contact map, without changing the BVH file.
class GroundPatches {
    struct Rule {
        const char* zone;
        u64 bytes;
        u32 first,last,material;
        float minArea2;
    };
    static constexpr Rule rules[]={
        {"02",1244760720,399,399,2,1},    // field margins
        {"03",870112492,776,776,27,0},    // garden
        {"03",870112492,787,788,27,0},    // causeway banks
        {"W12",309018948,310,389,3,0},
        {"W13",185025644,454,457,4,0},
        {"W20",150140684,248,248,3,8},    // skip the small plant faces
        {"W20",150140684,265,265,3,8}
    };
    struct Face {V3 a,b,c;};
    struct Batch {V3 low,high;size_t first,end;};
    std::vector<Face> faces;
    std::vector<Batch> batches;
    void append(std::ifstream& in,const Rule& rule,const Item& item,const StreamPage& page,const Lod& lod){
        if(!lod.n)return;
        check(lod.n%3==0&&u64(lod.start)+lod.n<=page.indexCount,"ground index range");
        in.seekg(page.fileOffset+u64(page.vertexCount)*sizeof(Vertex)+u64(lod.start)*sizeof(u32));
        std::vector<u32> ix(lod.n);
        read(in,ix.data(),ix.size());
        u64 count=u64(*std::max_element(ix.begin(),ix.end()))+1;
        check(lod.base+count<=page.vertexCount,"ground vertex range");
        in.seekg(page.fileOffset+u64(lod.base)*sizeof(Vertex));
        std::vector<Vertex> v(count);
        read(in,v.data(),v.size());
        size_t first=faces.size();
        for(size_t i=0;i<ix.size();i+=3){
            if((v[ix[i]].material&65535u)!=rule.material)continue;
            V3 a=item.transform.point(v[ix[i]].p),b=item.transform.point(v[ix[i+1]].p),
               c=item.transform.point(v[ix[i+2]].p);
            if(cross(b-a,c-a).z<=rule.minArea2)continue;
            V3 l=lo(a,lo(b,c)),h=hi(a,hi(b,c));
            if((faces.size()-first)%64==0)batches.push_back({l,h,faces.size(),faces.size()});
            auto& box=batches.back();
            box.low=lo(box.low,l);box.high=hi(box.high,h);++box.end;
            faces.push_back({a,b,c});
        }
    }
public:
    void load(const fs::path& path,u64 size){
        auto code=path.stem().string();
        auto matches=[&](const Rule& r){return code==r.zone&&size==r.bytes;};
        if(std::none_of(std::begin(rules),std::end(rules),matches))return;
        std::ifstream in(path,std::ios::binary);
        DiskHeader h;read(in,&h,1);
        check(!memcmp(h.magic,"SKYWLD07",8)&&h.version==7&&h.length==size&&
              h.numPages<80000&&h.numShapes<1000000&&h.numItems<10000000&&h.table<=size&&
              size-h.table==sizeof(StreamPage)*h.numPages+sizeof(Shape)*h.numShapes+
                  sizeof(Item)*h.numItems,"ground archive");
        in.seekg(h.table);
        std::vector<StreamPage> pages(h.numPages);
        std::vector<Shape> shapes(h.numShapes);
        std::vector<Item> items(h.numItems);
        read(in,pages.data(),pages.size());read(in,shapes.data(),shapes.size());
        read(in,items.data(),items.size());
        for(const auto& r:rules)if(matches(r)){
            for(const auto& item:items){
                if(item.shape<r.first||item.shape>r.last)continue;
                const auto& s=shapes.at(item.shape);
                if(s.flags!=Foliage)continue;
                const auto& lod=s.levels[0];
                const auto& page=pages.at(lod.page);
                check(page.fileOffset<=h.table&&u64(page.vertexCount)*sizeof(Vertex)+
                    u64(page.indexCount)*sizeof(u32)<=h.table-page.fileOffset,"ground page");
                append(in,r,item,page,lod);
            }
        }
    }
    template<class Callback>bool visit(V3 l,V3 h,Callback& consume)const{
        for(const auto& box:batches){
            V3 a=box.low,b=box.high;
            if(h.x<a.x||h.y<a.y||h.z<a.z||l.x>b.x||l.y>b.y||l.z>b.z)continue;
            for(size_t i=box.first;i<box.end;++i){
                const auto& f=faces[i];
                if(!consume(f.a,f.b,f.c))return false;
            }
        }
        return true;
    }
};
}
