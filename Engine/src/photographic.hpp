#pragma once
#include "core.hpp"
namespace g {
struct SpatialExposure {
    Mat4 projection{};
    V4 sunParams{},sourceDir{},sourceRGB{},rangeMin{},inverseRange{},probeBias{},strength{},lens{},reflection{},anchors[4]{},hazeMin{},hazeInv{},hazeParams{},waterPlane{},observer{},weather{};
};
struct Irradiance {
    SpatialExposure info{};
    Ptr<ID3D11ShaderResourceView> sun,energy,direction,specular,medium;
    float exposure=1.f;
    void readFiles(ID3D11Device* dev,const string& tag);
};
Ptr<ID3D11ShaderResourceView> gradeLut(ID3D11Device* dev);
}
