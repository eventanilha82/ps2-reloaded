// Synthetic source sampling controls. CPU address tables are independent of
// the WGSL descriptors; the enhancement filter is an explicit model below.
#ifndef PS2_COPY_GPU_SOURCE
#define PS2_COPY_GPU_SOURCE "gs/gpu/gpu.cpp"
#endif
#include PS2_COPY_GPU_SOURCE
#include <stdexcept>
#include <cfenv>

namespace gs = ps2::gs;
namespace gpu = gs::gpu;
namespace ps2::gs {
void reference_source(const std::uint32_t *, unsigned, unsigned);
std::uint32_t reference_read_pixel(std::uint32_t, std::uint32_t, std::uint32_t, std::uint32_t, std::uint32_t);
}
constexpr unsigned words = gs::kMemorySize / 4;
constexpr std::array<unsigned, 13> formats{0,1,2,10,19,20,27,36,44,48,49,50,58};
unsigned phases, scale;
std::vector<unsigned> pixels, palette;
gpu::Provenance tags;
unsigned long long samples = 0, wrong = 0, physical_channels = 0, native_channels = 0;
unsigned hash(unsigned v) {
    v = (v ^ (v >> 16)) * 0x7FEB352Du;
    v = (v ^ (v >> 15)) * 0x846CA68Bu;
    return v ^ (v >> 16);
}
void require(bool p, const char *why) { if (!p) throw std::runtime_error(why); }
struct Config {
    unsigned psm, mode, bp;
    bool linear, aem, fst;
    unsigned cpsm;
    float u, v;
};
int wrap(int at, unsigned mode) {
    switch (mode) {
    case 0: return at & 15;
    case 1: return std::clamp(at, 0, 15);
    case 2: return std::clamp(at, 3, 14);
    default: return (at & 10) | 20;
    }
}
unsigned read(const std::vector<unsigned> &data, const Config &c, int x, int y, unsigned k, bool tag = false) {
    gs::reference_source(data.data(), tag ? 1 : phases, tag ? 0 : k);
    return gs::reference_read_pixel(c.psm, c.bp, 1, static_cast<unsigned>(x), static_cast<unsigned>(y));
}
unsigned expand(unsigned raw, const Config &c) {
    const unsigned alpha = (raw & 0x8000u) ? 179 : c.aem && !(raw & 0x7FFFu) ? 0 : 77;
    return ((raw & 31u) << 3) | (((raw >> 5) & 31u) << 11) |
           (((raw >> 10) & 31u) << 19) | (alpha << 24);
}
unsigned convert(unsigned raw, const Config &c) {
    switch (c.psm) {
    case 0: case 48: return raw;
    case 1: case 49: return (raw & 0xFFFFFFu) | ((c.aem && !(raw & 0xFFFFFFu) ? 0u : 77u) << 24);
    case 2: case 10: case 50: case 58: return expand(raw, c);
    case 19: case 27: return c.cpsm == 2 ? expand(palette[raw & 255], c) : palette[raw & 255];
    case 20: case 36: case 44: return c.cpsm == 2 ? expand(palette[raw & 15], c) : palette[raw & 15];
    default: throw std::runtime_error("fixture format");
    }
}
unsigned dependency(const Config &c, unsigned ch) {
    switch (c.psm) {
    case 0: case 48: return 255u << ch;
    case 1: case 49: return ch < 24 ? 255u << ch : c.aem ? 0xFFFFFFu : 0;
    case 2: case 10: case 50: case 58: return ch < 24 ? 31u << (ch / 8 * 5) : c.aem ? 65535 : 32768;
    case 19: case 27: return 255;
    case 20: case 36: case 44: return 15;
    default: return 0;
    }
}
unsigned lerp(unsigned a, unsigned b, unsigned fraction) { return (a * (16 - fraction) + b * fraction) / 16; }
unsigned blend(std::array<unsigned, 4> taps, unsigned x, unsigned y) {
    unsigned color = 0;
    for (unsigned ch = 0; ch < 32; ch += 8) {
        auto channel = [&](unsigned i) { return (taps[i] >> ch) & 255; };
        color |= lerp(lerp(channel(0), channel(1), x), lerp(channel(2), channel(3), x), y) << ch;
    }
    return color;
}
struct Tap { unsigned color, known; };
Tap physical(const Config &c, int x, int y) {
    auto axis = [&](int p) {
        if (c.mode == 1) p = std::clamp(p, 0, 16 * int(scale) - 1);
        if (c.mode == 2) p = std::clamp(p, 3 * int(scale), 15 * int(scale) - 1);
        const int native = static_cast<int>(std::floor(double(p) / scale));
        return std::array<int,2>{wrap(native, c.mode), p - native * int(scale)};
    };
    const auto a = axis(x), b = axis(y);
    const auto k = b[1] * scale + a[1];
    unsigned known = 0;
    if (scale > 1) known = read(tags.rendered,c,a[0],b[0],0,true) & ~read(tags.unknown,c,a[0],b[0],0,true);
    return {convert(read(pixels,c,a[0],b[0],k),c), known};
}
unsigned native(const Config &c, unsigned k) {
    auto fetch = [&](int x, int y) { return convert(read(pixels,c,wrap(x,c.mode),wrap(y,c.mode),k),c); };
    if (!c.linear) return fetch(int(std::floor(c.u)), int(std::floor(c.v)));
    const float u = c.u - 0.5f, v = c.v - 0.5f;
    const int x = int(std::floor(u)), y = int(std::floor(v));
    return blend({fetch(x,y),fetch(x+1,y),fetch(x,y+1),fetch(x+1,y+1)},
                 unsigned((u-x)*16),unsigned((v-y)*16));
}
unsigned expected(const Config &c, unsigned k) {
    const unsigned legacy = native(c,k);
    if (scale == 1 || !c.linear) return legacy;
    const float u = (c.u - 0.5f) * scale, v = (c.v - 0.5f) * scale;
    unsigned color, known;
    if (!c.linear) {
        const auto a = physical(c,int(std::floor(u+0.5f)),int(std::floor(v+0.5f)));
        color = a.color; known = a.known;
    } else {
        const float qu = std::nearbyint(u*16) / 16, qv = std::nearbyint(v*16) / 16;
        const int x = int(std::floor(qu)), y = int(std::floor(qv));
        const unsigned wx = unsigned((qu-x)*16), wy = unsigned((qv-y)*16);
        const std::array<Tap,4> t{physical(c,x,y),physical(c,x+1,y),physical(c,x,y+1),physical(c,x+1,y+1)};
        known=t[0].known;
        if(wx)known&=t[1].known;
        if(wy)known&=t[2].known;
        if(wx&&wy)known&=t[3].known;
        color=blend({t[0].color,t[1].color,t[2].color,t[3].color},wx,wy);
    }
    unsigned mask = 0;
    for (unsigned ch=0; ch<32; ch+=8) {
        const auto bits=dependency(c,ch);
        if(bits && (known&bits)==bits) {mask|=255u<<ch;++physical_channels;}
        else ++native_channels;
    }
    return (color&mask)|(legacy&~mask);
}
void initialize(unsigned policy) {
    pixels.resize(std::size_t(words)*phases);
    if(scale>1){tags.rendered.resize(words);tags.unknown.resize(words);}
    for(unsigned w=0;w<words;++w){
        unsigned r=0,u=0;
        switch(policy){
        case 0: break;
        case 1: r=~0u;break;
        case 2: u=~0u;break;
        case 3: r=u=~0u;break;
        case 4: r=0x00FFFFFFu;break;
        case 5: r=~0u;u=0x0F0F0F0Fu;break;
        case 6: r=0xFF00FF00u;break;
        case 7: r=(w&1)?~0u:0;break;
        }
        if(scale>1){tags.rendered[w]=r;tags.unknown[w]=u;}
        const unsigned base=w%17==0?0:hash(w+777);
        for(unsigned k=0;k<phases;++k){
            const unsigned varying=w%17==0?0:hash(w+k*1048579+1234);
            pixels[std::size_t(w)*phases+k]=(base&~(r|u))|(varying&(r|u));
        }
    }
    gpu::write_state(pixels,scale,palette,tags);
}
void matrix(){
    for(unsigned policy=0;policy<8;++policy){
        initialize(policy);
        std::vector<Config> cases;
        constexpr std::array<float,8> coords{-1.03125f,0.0f,0.5f,3.03125f,13.96875f,15.5f,18.0f,66.75f};
        for(auto psm:formats)for(bool linear:{false,true})for(unsigned mode=0;mode<4;++mode)
        for(bool aem:{false,true})for(bool fst:{false,true})for(unsigned bp:{0x100u,0x3FFFu})for(unsigned i=0;i<coords.size();++i){
            const float u=coords[i],v=coords[(i+3)%coords.size()];
            if(fst&&(u<0||v<0))continue;
            // FST carries only 1/16 native texels; keep its encoded value exact.
            cases.push_back({psm,mode,bp,linear,aem,fst,aem?2u:0u,
                fst?std::floor(u*16)/16:u, fst?std::floor(v*16)/16:v});
        }
        for(unsigned i=0;i<cases.size();++i){
            const auto &c=cases[i];gs::State s{};s.prmodecont=s.colclamp=1;
            s.prim=16u|(c.fst?256u:0u);s.texa=77ull|(179ull<<32)|(c.aem?1ull<<15:0ull);
            auto &ctx=s.ctx[0];ctx.frame=(0x3000/32)|(1ull<<16);ctx.zbuf=(0x2800/32)|(1ull<<32);
            ctx.scissor=(63ull<<16)|(255ull<<48);ctx.test=(1u<<16)|(1u<<17);
            ctx.tex0=c.bp|(1ull<<14)|(std::uint64_t(c.psm)<<20)|(4ull<<26)|(4ull<<30)|
                (1ull<<34)|(1ull<<35)|(std::uint64_t(c.cpsm)<<51);
            ctx.tex1=c.linear?(1u|(1u<<5)|(1u<<6)):0;
            const unsigned mn=c.mode==3?10:3,mx=c.mode==3?20:14;
            ctx.clamp=c.mode|(std::uint64_t(c.mode)<<2)|(std::uint64_t(mn)<<4)|
                (std::uint64_t(mx)<<14)|(std::uint64_t(mn)<<24)|(std::uint64_t(mx)<<34);
            gs::Vertex vertex{};vertex.x=i%64*16;vertex.y=i/64*16;vertex.z=100;
            vertex.r=vertex.g=vertex.b=vertex.a=128;vertex.q=1;
            if(c.fst){vertex.u=unsigned(c.u*16);vertex.v=unsigned(c.v*16);}
            vertex.s=c.u/16;vertex.t=c.v/16;
            ++gs::g_setup_generation;gpu::draw(s,&vertex,1);
        }
        std::vector<unsigned> result,clut;unsigned effective;
        gpu::read_state(result,effective,clut);require(effective==scale,"scale changed");
        for(unsigned i=0;i<cases.size();++i){
            const auto word=gs::address32(0x3000,1,i%64,i/64)/4;
            for(unsigned k=0;k<phases;++k){
                const auto want=expected(cases[i],k),got=result[std::size_t(word)*phases+k];
                if(want!=got&&wrong++<8)std::fprintf(stderr,"[sampling] policy=%u case=%u PSM=%u mode=%u linear=%u FST=%u AEM=%u u=%g v=%g k=%u got=%08X expected=%08X\n",
                    policy,i,cases[i].psm,cases[i].mode,cases[i].linear,cases[i].fst,cases[i].aem,cases[i].u,cases[i].v,k,got,want);
                ++samples;
            }
        }
        std::printf("[sampling] policy=%u cases=%zu total_samples=%llu mismatches=%llu\n",policy,cases.size(),samples,wrong);
    }
}
gs::State image_state(bool sprite,bool aa1,bool fst,bool feedback,bool linear=true) {
    gs::State s{};s.prmodecont=s.colclamp=1;
    s.prim=16u|(fst?256u:0u)|(sprite?6u:aa1?0xC3u:3u);
    auto &c=s.ctx[0];c.frame=((feedback?0x100:0x3000)/32)|(1ull<<16);
    c.zbuf=(0x2800/32)|(1ull<<32);c.scissor=(63ull<<16)|(63ull<<48);
    c.test=(1u<<16)|(1u<<17);c.tex0=0x100ull|(1ull<<14)|(6ull<<26)|(6ull<<30)|(1ull<<34)|(1ull<<35);
    c.tex1=linear?(1u|(1u<<5)|(1u<<6)):0;c.clamp=5;
    if(aa1)c.alpha=(2ull<<2)|(2ull<<4)|(2ull<<6)|(128ull<<32);
    return s;
}
void image_draw(const gs::State &s,bool sprite,bool fst,unsigned offset,unsigned color=128,
                unsigned triangle_width=32) {
    std::array<gs::Vertex,3> v{};
    for(auto &p:v){p.r=p.g=p.b=color;p.a=128;p.q=1;p.z=100;}
    if(sprite){v[1].x=v[1].y=512;}
    else{v[1].x=16*triangle_width;v[2].y=512;}
    const unsigned half=s.ctx[0].tex1?8:0;
    for(auto &p:v){p.u=p.x+half+16*offset;p.v=p.y+half;p.s=(float(p.x)/16+float(half)/16+offset)/64;p.t=(float(p.y)/16+float(half)/16)/64;}
    ++gs::g_setup_generation;gpu::draw(s,v.data(),sprite?2:3);
}
void identity(bool point=false,unsigned triangle_width=32){
    const auto before=wrong;
    const unsigned first_primitive=triangle_width==32?0:1;
    const unsigned first_pixel=triangle_width==32?2:1;
    for(unsigned primitive=first_primitive;primitive<3;++primitive)for(bool fst:{false,true}){
        const bool linear=!point;
        initialize(1);const bool sprite=primitive==0,aa1=primitive==2;
        auto s=image_state(sprite,aa1,fst,false,linear);image_draw(s,sprite,fst,0,128,triangle_width);
        require(!gpu::g_batch.prims.empty() && gpu::g_batch.aa1 == aa1, "identity raster path");
        std::vector<unsigned> result,clut;unsigned effective;gpu::read_state(result,effective,clut);
        require(effective == scale, "identity readback scale");
        for(unsigned y=first_pixel;y<11;++y)for(unsigned x=first_pixel;x<11;++x)for(unsigned k=0;k<phases;++k){
            const auto src=std::size_t(gs::address32(0x100,1,x,y)/4)*phases+k;
            const auto dst=std::size_t(gs::address32(0x3000,1,x,y)/4)*phases+k;
            if(result[dst]!=pixels[src]&&wrong++<8)
                std::fprintf(stderr,"[sampling] identity primitive=%u FST=%u linear=%u x=%u y=%u k=%u got=%08X expected=%08X\n",primitive,fst,linear,x,y,k,result[dst],pixels[src]);
            ++samples;
        }
    }
    std::printf("[sampling] %s identity STQ/FST width=%u mismatches=%llu\n",
                point?"point":"bilinear",triangle_width,wrong-before);
}
void point_perspective() {
    const auto before = wrong;
    constexpr std::array<std::array<int, 2>, 3> xy{{{4, 4}, {36, 4}, {12, 36}}};
    for (bool aa1 : {false, true}) for (bool reverse : {false, true})
    for (bool zero_q : {false, true}) for (int bias : {-1, 1}) {
        initialize(1);
        auto state = image_state(false, aa1, false, false, false);
        state.ctx[0].clamp = 0; // REPEAT, including negative S.
        std::array<gs::Vertex, 3> vertices{};
        for (unsigned i = 0; i < xy.size(); ++i) {
            auto &vertex = vertices[i];
            const auto [x, y] = xy[i];
            vertex.x = 16 * x;
            vertex.y = 16 * y;
            vertex.q = zero_q ? 0.0f : float(256 + 2 * x + y) / 256;
            vertex.s = float(256 * (x - 15) + 64 * y + bias) / (256 * 64);
            vertex.t = float(256 * (y + 5) - 64 * x - bias) / (256 * 64);
            vertex.z = 100;
            vertex.r = vertex.g = vertex.b = vertex.a = 128;
        }
        if (reverse) std::swap(vertices[1], vertices[2]);
        ++gs::g_setup_generation;
        gpu::draw(state, vertices.data(), static_cast<int>(vertices.size()));
        require(!gpu::g_batch.prims.empty() && gpu::g_batch.aa1 == aa1, "perspective raster path");
        std::vector<unsigned> result, clut;
        unsigned effective;
        gpu::read_state(result, effective, clut);
        require(effective == scale, "perspective readback scale");
        const int n = static_cast<int>(scale);
        auto floor_ratio = [](int numerator, int denominator) {
            const int quotient = numerator / denominator;
            return quotient - (numerator % denominator < 0);
        };
        for (unsigned y = 7; y < 13; ++y) for (unsigned x = 9; x < 17; ++x)
        for (unsigned k = 0; k < phases; ++k) {
            // Evaluate the vertex planes in integer phase units before S/Q and T/Q.
            const int sx = int(x) * n + int(k % scale);
            const int sy = int(y) * n + int(k / scale);
            const int q = zero_q ? 256 * n : 256 * n + 2 * sx + sy;
            const int u = floor_ratio(256 * (sx - 15 * n) + 64 * sy + bias * n, q);
            const int v = floor_ratio(256 * (sy + 5 * n) - 64 * sx - bias * n, q);
            const auto src = std::size_t(gs::address32(0x100, 1, u & 63, v & 63) / 4) * phases + k;
            const auto dst = std::size_t(gs::address32(0x3000, 1, x, y) / 4) * phases + k;
            if (result[dst] != pixels[src] && wrong++ < 8) {
                std::fprintf(stderr, "[sampling] perspective AA1=%u reverse=%u Q0=%u bias=%d x=%u y=%u k=%u got=%08X expected=%08X\n",
                             aa1, reverse, zero_q, bias, x, y, k, result[dst], pixels[src]);
            }
            ++samples;
        }
    }
    std::printf("[sampling] point perspective triangle/AA1 mismatches=%llu\n", wrong - before);
}
void feedback(){
    const auto before=wrong;
    for(bool fst:{false,true})for(bool texflush:{false,true}){
        initialize(1);const auto s=image_state(true,false,fst,true);
        image_draw(s,true,fst,1);if(texflush)gpu::texflush();image_draw(s,true,fst,1);
        std::vector<unsigned> result,clut;unsigned effective;gpu::read_state(result,effective,clut);
        std::vector<unsigned> rectangle(33u*32u*phases);
        for(unsigned y=0;y<32;++y)for(unsigned x=0;x<33;++x)for(unsigned k=0;k<phases;++k)
            rectangle[(y*33+x)*phases+k]=pixels[std::size_t(gs::address32(0x100,1,x,y)/4)*phases+k];
        for(unsigned step=0;step<(texflush?2u:1u);++step){const auto frozen=rectangle;
            for(unsigned y=0;y<32;++y)for(unsigned x=0;x<32;++x)for(unsigned k=0;k<phases;++k)
                rectangle[(y*33+x)*phases+k]=frozen[(y*33+x+1)*phases+k];}
        for(unsigned y=0;y<32;++y)for(unsigned x=0;x<32;++x)for(unsigned k=0;k<phases;++k){
            const auto want=rectangle[(y*33+x)*phases+k];
            const auto got=result[std::size_t(gs::address32(0x100,1,x,y)/4)*phases+k];
            if(got!=want&&wrong++<8)std::fprintf(stderr,"[sampling] feedback FST=%u TEXFLUSH=%u x=%u y=%u k=%u got=%08X expected=%08X\n",fst,texflush,x,y,k,got,want);
            ++samples;
        }
    }
    std::printf("[sampling] cached/texflush repeated feedback STQ/FST mismatches=%llu\n",wrong-before);
}
void own_word(){
    const auto before=wrong;
    for(unsigned policy=0;policy<4;++policy){
        initialize(policy);auto s=image_state(true,false,true,true,false);
        s.ctx[0].tex0&=~(1ull<<35); // MODULATE, same word, original point coordinates.
        image_draw(s,true,true,0,64);image_draw(s,true,true,0,96);
        std::vector<unsigned> result,clut;unsigned effective;gpu::read_state(result,effective,clut);
        for(unsigned y=0;y<32;++y)for(unsigned x=0;x<32;++x)for(unsigned k=0;k<phases;++k){
            const auto index=std::size_t(gs::address32(0x100,1,x,y)/4)*phases+k;
            const auto original=pixels[index];unsigned want=original&0xFF000000u;
            for(unsigned ch=0;ch<24;ch+=8)want|=(((((original>>ch)&255)*64/128)*96)/128)<<ch;
            if(result[index]!=want&&wrong++<8)std::fprintf(stderr,"[sampling] own-word policy=%u x=%u y=%u k=%u got=%08X expected=%08X\n",policy,x,y,k,result[index],want);
            ++samples;
        }
    }
    std::printf("[sampling] own-word non-idempotent sequence N/R/U/R+U mismatches=%llu\n",wrong-before);
}
int main(int argc,char **argv){
    try{
        std::fesetround(FE_TONEAREST);gs::init();require(gpu::init(gpu::Mode::primary),"real Metal required");
        WGPUAdapterInfo info=WGPU_ADAPTER_INFO_INIT;require(wgpuAdapterGetInfo(gpu::g_adapter,&info)==WGPUStatus_Success,"adapter info");
#if defined(__APPLE__)
        require(info.backendType==WGPUBackendType_Metal,"Metal backend required");
#endif
        wgpuAdapterInfoFreeMembers(info);
        scale=gpu::g_scale;phases=scale*scale;palette.resize(512);
        for(unsigned i=0;i<palette.size();++i)palette[i]=hash(i+55);
        const bool point=argc==2&&std::string(argv[1])=="--point-identity";
        if(!point){matrix();identity();feedback();own_word();}
        identity(true);
        // The 41×32 control exercises enhanced sampling at exact texel ties.
        if (scale > 1) identity(true,41);
        point_perspective();
        require(!wrong,"source sampling differs");
        if(scale>1&&!point)require(physical_channels&&native_channels,"both source classifications must execute");
        std::printf("[sampling] passed scale=%u samples=%llu physical_channels=%llu native_channels=%llu\n",scale,samples,physical_channels,native_channels);
        return 0;
    }catch(const std::exception &e){std::fprintf(stderr,"[sampling] error: %s\n",e.what());return 2;}
}
