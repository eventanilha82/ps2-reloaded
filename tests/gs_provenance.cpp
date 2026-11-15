// Original synthetic provenance and GS-state controls; no game data.
#ifndef PS2_COPY_GPU_SOURCE
#define PS2_COPY_GPU_SOURCE "gs/gpu/gpu.cpp"
#endif
#include PS2_COPY_GPU_SOURCE
#include "gs/raster.cpp"
#include "ps2/state.hpp"
#include <stdexcept>

namespace gs=ps2::gs;
namespace gpu=gs::gpu;
constexpr unsigned words=gs::kMemorySize/4;
constexpr std::array<unsigned,13> formats{0,1,2,10,19,20,27,36,44,48,49,50,58};
unsigned checks=0;
std::uint32_t pattern(std::uint32_t v) {
    v=(v^(v>>16))*0x7FEB352Du;v=(v^(v>>15))*0x846CA68Bu;return v^(v>>16);
}
void require(bool condition,const char*why){if(!condition)throw std::runtime_error(why);}
gpu::Provenance tags(unsigned salt) {
    gpu::Provenance p;
    if(gpu::g_scale>1){p.rendered.resize(words);p.unknown.resize(words);
        for(unsigned w=0;w<words;++w){p.rendered[w]=pattern(w+salt);p.unknown[w]=pattern(w+salt+9999);}}
    return p;
}
void check_tags(const gpu::Provenance &expected) {
    gpu::Provenance actual;
    if(gpu::g_scale>1){actual.rendered.resize(words);actual.unknown.resize(words);
        gpu::read_back(gpu::g_vram,gs::kMemorySize,actual.rendered.data(),std::uint64_t(gpu::g_copy_words)*4);
        gpu::read_back(gpu::g_vram,gs::kMemorySize,actual.unknown.data(),std::uint64_t(gpu::g_copy_words)*4+gs::kMemorySize);}
    require(actual.rendered==expected.rendered&&actual.unknown==expected.unknown,"whole provenance differs");
    ++checks;
}
std::vector<std::uint32_t> zeros(){return std::vector<std::uint32_t>(std::size_t(words)*gpu::g_scale*gpu::g_scale);}
void upload_model(gpu::Provenance &p,unsigned psm,unsigned bp,unsigned bw,unsigned x,unsigned y,unsigned w,unsigned h) {
    for(auto*v:{&p.rendered,&p.unknown}){
        if(v->empty())continue;
        std::memcpy(gs::memory(),v->data(),gs::kMemorySize);
        for(unsigned yy=0;yy<h;++yy)for(unsigned xx=0;xx<w;++xx)
            gs::write_pixel(psm,bp,bw,(x+xx)&2047,(y+yy)&2047,0);
        std::memcpy(v->data(),gs::memory(),gs::kMemorySize);
    }
}
void upload(unsigned psm,unsigned bp,unsigned bw,unsigned x,unsigned y,unsigned w,unsigned h) {
    const auto bpp=gpu::bits_per_pixel(psm);std::vector<std::uint8_t> bytes((std::size_t(w)*h*bpp+7)/8,0x77);
    gs::State s{};s.bitbltbuf=(std::uint64_t(bp)<<32)|(std::uint64_t(bw)<<48)|(std::uint64_t(psm)<<56);
    s.trxpos=(std::uint64_t(x)<<32)|(std::uint64_t(y)<<48);s.trxreg=w|(std::uint64_t(h)<<32);
    gpu::image_begin(s);gpu::image_data(bytes.data(),bytes.size());
}
void uploads() {
    for(auto psm:formats){auto p=tags(psm+11);auto data=zeros();gpu::write_state(data,gpu::g_scale,{},p);
        upload(psm,0x3FFF,1,2044,2045,17,13);upload_model(p,psm,0x3FFF,1,2044,2045,17,13);
        gpu::wait_idle();check_tags(p);}
    std::puts("[provenance] native fields:13 formats, wrap and partial words passed");
}
struct Copy{unsigned sp,dp,sbp=0x123,dbp=0x234,sbw=3,dbw=1,sx=3,sy=5,dx=7,dy=9,w=13,h=11,dir=0;};
void copy_model(gpu::Provenance &p,const Copy &c){
    for(auto*v:{&p.rendered,&p.unknown}){
        if(v->empty())continue;
        std::memcpy(gs::memory(),v->data(),gs::kMemorySize);std::vector<unsigned> snapshot(std::size_t(c.w)*c.h);
        for(unsigned y=0;y<c.h;++y)for(unsigned x=0;x<c.w;++x)
            snapshot[std::size_t(y)*c.w+x]=gs::read_pixel(c.sp,c.sbp,c.sbw,(c.sx+x)&2047,(c.sy+y)&2047);
        for(unsigned y=0;y<c.h;++y)for(unsigned x=0;x<c.w;++x){
            const auto sx=(c.dir&1)?c.w-1-x:x,sy=(c.dir&2)?c.h-1-y:y;
            gs::write_pixel(c.dp,c.dbp,c.dbw,(c.dx+x)&2047,(c.dy+y)&2047,snapshot[std::size_t(sy)*c.w+sx]);}
        std::memcpy(v->data(),gs::memory(),gs::kMemorySize);
    }
}
void copy(const Copy &c){
    gs::State s{};s.bitbltbuf=c.sbp|(std::uint64_t(c.sbw)<<16)|(std::uint64_t(c.sp)<<24)|
        (std::uint64_t(c.dbp)<<32)|(std::uint64_t(c.dbw)<<48)|(std::uint64_t(c.dp)<<56);
    s.trxreg=c.w|(std::uint64_t(c.h)<<32);s.trxpos=c.sx|(std::uint64_t(c.sy)<<16)|
        (std::uint64_t(c.dx)<<32)|(std::uint64_t(c.dy)<<48)|(std::uint64_t(c.dir)<<59);gpu::local_copy(s);
}
void copies(bool cartesian){
    unsigned pairs=0;
    for(auto sp:formats)for(auto dp:formats){
        if(!cartesian&&sp!=0&&dp!=0)continue;
        auto p=tags(sp*100+dp+1);auto data=zeros();gpu::write_state(data,gpu::g_scale,{},p);
        Copy c{sp,dp};c.dir=(sp+dp)%4;copy_model(p,c);copy(c);gpu::wait_idle();check_tags(p);++pairs;
    }
    std::printf("[provenance] source/destination pairs=%u passed\n",pairs);
    for(auto dp:formats){unsigned pw,ph;gpu::page_size(dp,pw,ph);auto p=tags(dp+900);auto data=zeros();gpu::write_state(data,gpu::g_scale,{},p);
        Copy c{0,dp};c.w=2*pw;c.h=3*ph;c.dbw=pw/64;c.sbp=c.dbp=0x3FFF;c.sx=c.sy=c.dx=c.dy=2040;c.dir=3;
        copy_model(p,c);copy(c);gpu::wait_idle();check_tags(p);
    }
    auto p=tags(777);auto data=zeros();gpu::write_state(data,gpu::g_scale,{},p);
    Copy full{0,20};full.sbp=full.dbp=0x3FFE;full.sbw=16;full.dbw=16;full.w=1024;full.h=1025;full.sx=full.sy=full.dx=full.dy=0;full.dir=3;
    copy_model(p,full);copy(full);gpu::wait_idle();check_tags(p);
    std::puts("[provenance] aliased frozen copies and full physical snapshot passed");
}
void raster(){
    auto p=tags(555);auto expected=p;auto data=zeros();gpu::write_state(data,gpu::g_scale,{},p);
    std::memset(gs::memory(),0,gs::kMemorySize);
    std::vector<gs::State> states;std::vector<gs::Vertex> vertices;
    for(auto psm:{0u,1u,2u,10u})for(auto mask:{0u,0xFFFFFFFFu,0xA55A3CC3u})for(unsigned afail=0;afail<4;++afail){
        gs::State s{};s.prmodecont=s.colclamp=1;s.prim=0;auto &c=s.ctx[0];
        c.frame=(0x1000/32)|(1ull<<16)|(std::uint64_t(psm)<<24)|(std::uint64_t(mask)<<32);
        const auto zp=48u+((states.size()/4)%4==3?10u:((states.size()/4)%4));
        c.zbuf=(0x2000/32)|(std::uint64_t(zp&15)<<24);
        c.scissor=(2047ull<<16)|(2047ull<<48);c.test=1ull|(std::uint64_t(afail)<<12)|(1ull<<16)|(1ull<<17);
        gs::Vertex v{};v.x=(states.size()*3%64)*16;v.y=(states.size()*3/64)*16;v.z=0xFFFFFFFFu;v.r=v.g=v.b=v.a=255;v.q=1;
        ++gs::g_setup_generation;gs::raster::draw(s,&v,1);states.push_back(s);vertices.push_back(v);
    }
    std::vector<unsigned> mask(words);std::memcpy(mask.data(),gs::memory(),gs::kMemorySize);
    if(gpu::g_scale>1)for(unsigned i=0;i<words;++i)expected.rendered[i]|=mask[i];
    for(unsigned i=0;i<states.size();++i){++gs::g_setup_generation;gpu::draw(states[i],&vertices[i],1);}
    gpu::wait_idle();check_tags(expected);
    std::vector<unsigned> actual,clut;unsigned scale;gpu::read_state(actual,scale,clut);
    for(unsigned i=0;i<words;++i)for(unsigned k=0;k<scale*scale;++k)require(actual[std::size_t(i)*scale*scale+k]==mask[i],"raster data differs from independent CPU");
    std::printf("[provenance] raster masks and alpha-fail decisions=%zu passed\n",states.size());
}
void partial_phase(){
    if(gpu::g_scale==1)return;
    for(bool aa1:{false,true}){
        gpu::Provenance p;p.rendered.assign(words,0);p.unknown.assign(words,0xFFFFFFFFu);auto data=zeros();gpu::write_state(data,gpu::g_scale,{},p);
        gs::State s{};s.prmodecont=s.colclamp=1;s.prim=3|(aa1?0x80u:0u);s.ctx[0].frame=1ull<<16;
        s.ctx[0].zbuf=(0x2000/32)|(1ull<<32);s.ctx[0].scissor=(63ull<<16)|(63ull<<48);s.ctx[0].test=(1u<<16)|(1u<<17);
        std::array<gs::Vertex,3> v{};v[1].x=252;v[2].y=252;for(auto &a:v){a.r=a.g=a.b=a.a=255;a.q=1;a.z=100;}
        ++gs::g_setup_generation;gpu::draw(s,v.data(),3);
        std::vector<unsigned> actual,clut;unsigned scale;gpu::Provenance after;gpu::read_state(actual,scale,clut,after);
        require(after.unknown==p.unknown,"partial raster incorrectly clears aggregate unknown");
        require(after.rendered[gs::address32(0,1,1,1)/4]==0xFFFFFFFFu,"raster interior not marked rendered");
        require(after.rendered[gs::address32(0,1,30,30)/4]==0,"raster marked an untouched word");
        if(!aa1){unsigned n=0;const auto at=std::size_t(gs::address32(0,1,7,8)/4)*scale*scale;
            for(unsigned k=0;k<scale*scale;++k)n+=actual[at+k]!=0;
            require(n>0&&n<scale*scale,"partial-phase control does not have partial coverage");}
        ++checks;
    }
    std::puts("[provenance] ordinary/AA1 partial-phase unknown remains sticky");
}
void snapshot(){
    if(gpu::g_scale==1)return;
    auto p=tags(888);auto data=zeros();gpu::write_state(data,gpu::g_scale,{},p);
    gpu::dispatch_linear(gpu::kSnapshot,gpu::g_copy_words,gpu::push_params({0,gpu::g_copy_words,words,words}));gpu::wait_idle();
    auto next=tags(999);gpu::write_state(data,gpu::g_scale,{},next);
    constexpr unsigned lo=103,stride=64,run=16,rows=3;
    gpu::dispatch_linear(gpu::kSnapshot,rows*run*gpu::g_scale*gpu::g_scale,gpu::push_params({lo,rows*run*gpu::g_scale*gpu::g_scale,stride,run}));gpu::wait_idle();
    gpu::Provenance frozen;frozen.rendered.resize(words);frozen.unknown.resize(words);
    const auto offset=std::uint64_t(gpu::g_copy_words)*8;
    gpu::read_back(gpu::g_scratch,gs::kMemorySize,frozen.rendered.data(),offset);
    gpu::read_back(gpu::g_scratch,gs::kMemorySize,frozen.unknown.data(),offset+gs::kMemorySize);
    for(unsigned row=0;row<rows;++row)for(unsigned x=0;x<run;++x){const auto i=row*stride+x;p.rendered[i]=next.rendered[lo+i];p.unknown[i]=next.unknown[lo+i];}
    require(frozen.rendered==p.rendered&&frozen.unknown==p.unknown,"strided frozen provenance differs");++checks;
    std::puts("[provenance] coherent full/strided snapshot metadata passed");
}
void api_contract(){
    auto p=tags(42);auto data=zeros();std::vector<unsigned> clut(512,0xAABBCCDD);
    gpu::write_state(data,gpu::g_scale,clut,p);upload(0,0,1,0,0,2,1);
    const auto pre=gpu::g_pre.size(),commands=gpu::g_commands.size(),params=gpu::g_param_records.size(),arena=gpu::g_arena.size();const auto serial=gpu::g_serial;
    auto different=data;std::fill(different.begin(),different.end(),0xFFFFFFFFu);auto other=tags(43);
    for(unsigned n:{1u,513u})for(bool modern:{false,true}){
        bool rejected=false;try{if(modern)gpu::write_state(different,gpu::g_scale,std::vector<unsigned>(n,1),other);else gpu::write_state(different,gpu::g_scale,std::vector<unsigned>(n,1));}catch(const std::exception&){rejected=true;}
        require(rejected,"invalid CLUT accepted");require(pre==gpu::g_pre.size()&&commands==gpu::g_commands.size()&&params==gpu::g_param_records.size()&&arena==gpu::g_arena.size()&&serial==gpu::g_serial,"invalid restore changed pending work");
        check_tags(p);unsigned pixel=99;gpu::read_back(gpu::g_vram,4,&pixel);require(pixel==0,"invalid restore changed live VRAM");
        std::vector<unsigned> actual_clut(512);gpu::read_back(gpu::g_clut,2048,actual_clut.data(),std::uint64_t(gpu::g_clut_slot)*2048);require(actual_clut==clut,"invalid restore changed CLUT");
    }
    gpu::wait_idle();upload_model(p,0,0,1,0,0,2,1);check_tags(p);
    gpu::write_state(data,gpu::g_scale,clut);if(gpu::g_scale>1){p.rendered.assign(words,0);p.unknown.assign(words,0xFFFFFFFFu);}check_tags(p);
    std::vector<unsigned> native(words,0x33445566);gpu::write_state(native,1,clut);if(gpu::g_scale>1){p.rendered.assign(words,0);p.unknown.assign(words,0);}check_tags(p);
    gpu::Provenance read_tags;std::vector<unsigned> read,read_clut;unsigned scale;gpu::read_state(read,scale,read_clut,read_tags);
    require(read_tags.rendered==p.rendered&&read_tags.unknown==p.unknown,"public provenance read differs");
    gpu::write_state(read,scale,read_clut);if(scale>1)p.unknown.assign(words,0xFFFFFFFFu);check_tags(p);
    require(wgpuBufferGetSize(gpu::g_vram)==std::uint64_t(gpu::g_copy_words)*4+(scale>1?2ull*gs::kMemorySize:0),"VRAM allocation does not include exact metadata budget");
    require(wgpuBufferGetSize(gpu::g_scratch)==std::uint64_t(gpu::g_copy_words)*8+(scale>1?2ull*gs::kMemorySize:0),"scratch allocation does not preserve prefix plus metadata budget");
    std::puts("[provenance] API preflight, legacy unknown and native conversion passed");
}
void states(){
    auto p=tags(1010);auto data=zeros();gpu::write_state(data,gpu::g_scale,{},p);
    ps2::state::Writer old,modern;old.set_version(6);modern.set_version(7);gs::state(old);gs::state(modern);
    const auto extra=gpu::g_scale>1?2ull*gs::kMemorySize:0;
    require(modern.out.size()==old.out.size()+8+extra,"GS v7 extension length differs");
    require(std::equal(old.out.begin(),old.out.end(),modern.out.begin()),"legacy GS state prefix changed");
    auto other=tags(2020);gpu::write_state(data,gpu::g_scale,{},other);
    ps2::state::Reader r(modern.out.data(),modern.out.size());r.set_version(7);gs::state(r);check_tags(p);
    ps2::state::Reader legacy(old.out.data(),old.out.size());legacy.set_version(6);gs::state(legacy);
    if(gpu::g_scale>1){p.rendered.assign(words,0);p.unknown.assign(words,0xFFFFFFFFu);}check_tags(p);
    auto malformed=[&](std::size_t offset,unsigned count){auto bytes=modern.out;std::memcpy(bytes.data()+offset,&count,4);
        bool refused=false;try{ps2::state::Reader rd(bytes.data(),bytes.size());rd.set_version(7);gs::state(rd);}catch(const std::exception&){refused=true;}
        require(refused,"invalid GS vector count accepted");check_tags(p);
    };
    malformed(old.out.size(),0xFFFFFFFFu);
    malformed(old.out.size()+4+(gpu::g_scale>1?gs::kMemorySize:0),0xFFFFFFFFu);
    const auto vram_count=old.out.size()-2048-4-data.size()*4-4;
    malformed(vram_count,0xFFFFFFFFu);malformed(vram_count-4,9);malformed(old.out.size()-2048-4,513);
    bool refused=false;try{ps2::state::Reader rd(modern.out.data(),modern.out.size()-1);rd.set_version(7);gs::state(rd);}catch(const std::exception&){refused=true;}
    require(refused,"truncated GS provenance accepted");check_tags(p);
    std::puts("[provenance] GS v6/v7 roundtrip and bounded malformed counts passed");
}
int main(int argc,char**argv){
    try{gs::init();require(gpu::init(gpu::Mode::primary),"real GPU required");
        WGPUAdapterInfo info=WGPU_ADAPTER_INFO_INIT;require(wgpuAdapterGetInfo(gpu::g_adapter,&info)==WGPUStatus_Success,"adapter info");
        std::printf("[provenance] backend=%s\n",info.backendType==WGPUBackendType_Metal?"Metal":"other");wgpuAdapterInfoFreeMembers(info);
        api_contract();uploads();copies(argc>1&&std::string(argv[1])=="--cartesian");raster();partial_phase();snapshot();states();
        std::printf("[provenance] checks=%u passed scale=%u phases=%u\n",checks,gpu::g_scale,gpu::g_scale*gpu::g_scale);return 0;
    }catch(const std::exception&e){std::fprintf(stderr,"[provenance] error: %s\n",e.what());return 2;}
}
