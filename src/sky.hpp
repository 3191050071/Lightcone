#pragma once
#include <fstream>
namespace lc {
// A compact catalog, retained as raw read-only resource in the release.
// The development build can also read data/sky.lc beside the source tree.
inline void stellarCatalog(ID3D11Device* dev,ID3D11ShaderResourceView** diffuse,ID3D11ShaderResourceView** points){
    HMODULE module=GetModuleHandleW(nullptr);
    HRSRC res=FindResourceW(module,MAKEINTRESOURCEW(201),RT_RCDATA);
    const unsigned char* bytes=nullptr;
    size_t length=0;
    std::vector<unsigned char> file;
    if(res){
        length=SizeofResource(module,res);
        bytes=static_cast<const unsigned char*>(LockResource(LoadResource(module,res)));
    }else{
        std::ifstream in("data/sky.lc",std::ios::binary|std::ios::ate);
        if(in){
            length=size_t(in.tellg());
            if(length<128u*1024*1024){
                file.resize(length);in.seekg(0);
                if(in.read((char*)file.data(),std::streamsize(file.size())))bytes=file.data();
            }
        }
    }
    if(!bytes||length<16||std::memcmp(bytes,"LCG1",4))throw std::runtime_error("Missing sky catalog");
    uint32_t header[4];
    std::memcpy(header,bytes,sizeof header);
    if(header[1]!=4096||header[2]!=2048||length!=16ull+4096*2048*2+8ull*header[3])
        throw std::runtime_error("Invalid sky data size");
    auto make=[&](UINT w,UINT h,DXGI_FORMAT format,UINT row,const void* memory,ID3D11ShaderResourceView** slot){
        D3D11_TEXTURE2D_DESC info{};
        info.Width=w;info.Height=h;info.ArraySize=info.MipLevels=info.SampleDesc.Count=1;
        info.Format=format;info.BindFlags=D3D11_BIND_SHADER_RESOURCE;
        info.Usage=D3D11_USAGE_IMMUTABLE;
        D3D11_SUBRESOURCE_DATA s{memory,row,0};
        ComPtr<ID3D11Texture2D> tex;
        LC_CHECK(dev->CreateTexture2D(&info,&s,&tex));
        LC_CHECK(dev->CreateShaderResourceView(tex.Get(),nullptr,slot));
    };
    make(4096,2048,DXGI_FORMAT_R16_UINT,8192,bytes+16,diffuse);
    std::vector<uint32_t> packed(1024*512*4);
    const unsigned char* record=bytes+16+4096*2048*2;
    for(uint32_t j=0;j<header[3];j++,record+=8){
        uint32_t item[2];std::memcpy(item,record,8);
        if(item[0]>=1024*512)throw std::runtime_error("Invalid source tile");
        auto* v=packed.data()+4*item[0];int k=0;
        while(k<4&&v[k])k++;
        if(k<4)v[k]=item[1];
    }
    make(1024,512,DXGI_FORMAT_R32G32B32A32_UINT,16384,packed.data(),points);
}
} // namespace lc
