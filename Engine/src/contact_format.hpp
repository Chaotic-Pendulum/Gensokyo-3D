#pragma once
#include "world.hpp"
namespace g {
struct ContactTriangle{u16 xyz[3][3],flags;};
struct ContactNode{V3 minimum,maximum;u32 link,count;};
struct ContactHeader{
    char magic[8]={'G','S','K','F','L','R','0','1'};
    u64 archiveBytes=0,extent=0;
    u32 nodes=0,faces=0,version=1,flags=0;
};
static_assert(sizeof(ContactTriangle)==20&&sizeof(ContactNode)==32&&sizeof(ContactHeader)==40);
}
