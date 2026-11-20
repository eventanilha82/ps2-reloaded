// SPDX-License-Identifier: GPL-3.0-or-later
// Own physical RGBA/Z patterns; nearest-center contract and exterior guards.
void readback_center_32_checks() {
  UI ui;
  for(unsigned scale:{1u,2u,3u,4u,5u,6u,7u,8u}) {
   Subject subject(nullptr,scale);
   for(auto size:{std::pair{64u,64u},std::pair{31u,27u},std::pair{63u,61u}})
    for(unsigned kind:{0u,1u})for(unsigned pattern:{0u,1u}) {
     subject.reset();const auto [width,height]=size;
     GIFRegTEX0 tex{};tex.TBW=1;tex.TBP0=kind?1024:0;tex.PSM=kind?PSMZ32:PSMCT32;
     auto* target=GSTextureCache::Target::Create(tex,width,height,float(scale),kind,false);
     require(target!=nullptr,"point_readback_own_target_created");
     const unsigned w=width*scale,h=height*scale;std::vector<u32> physical(w*h);
     std::vector<u8> depth(kind?w*h*5:0);
     for(unsigned y=0;y<h;++y)for(unsigned x=0;x<w;++x) {
      const auto i=std::size_t(y)*w+x;
      if(kind) {
       const auto level=(x*37+y*193+pattern*971)&65535u;
       physical[i]=level<<16;const float z=float(level)/65536.0f;
       std::memcpy(depth.data()+i*4,&z,4);depth[std::size_t(w)*h*4+i]=u8(x+y);
      } else physical[i]=0x80000000u|((x*37+y*17+pattern*31)&255u)|(((x*3+y*29+pattern*73)&255u)<<8)|(((x*11+y*5+pattern*97)&255u)<<16);
     }
     if(kind)gswgpu::metal::write_depth(*target->m_texture,depth);
     else require(target->m_texture->Update(target->m_texture->GetRect(),physical.data(),w*4),"point_readback_own_color_uploaded");
     target->m_rt_alpha_scale=false;target->m_valid_rgb=true;target->m_valid_alpha_low=true;target->m_valid_alpha_high=true;
     target->m_valid=GSVector4i(0,0,width,height);target->m_drawn_since_read=target->m_valid;target->m_dirty.clear();
     const GSVector4i rects[]{GSVector4i(0,0,width,height),GSVector4i(1,1,width-1,height-1),GSVector4i(3,5,width-3,height-2),
       GSVector4i(width/2,1,width-1,height-1),GSVector4i(1,height/2,width-1,height-1),GSVector4i(5,7,12,16)};
     for(unsigned ri=0;ri<6;++ri) {
      std::memset(g_gs_renderer->m_mem.m_vm8,0x5a,GSLocalMemory::m_vmsize);
      const auto r=rects[ri];g_texture_cache->Read(target,r);
      std::vector<u32> actual,expected;actual.reserve(width*height);expected.reserve(width*height);
      for(unsigned y=0;y<height;++y)for(unsigned x=0;x<width;++x) {
       actual.push_back(kind?g_gs_renderer->m_mem.ReadPixel32Z(x,y,tex.TBP0,tex.TBW):g_gs_renderer->m_mem.ReadPixel32(x,y,tex.TBP0,tex.TBW));
       expected.push_back(x>=unsigned(r.x)&&x<unsigned(r.z)&&y>=unsigned(r.y)&&y<unsigned(r.w)?
        physical[std::size_t(y*scale+scale/2)*w+x*scale+scale/2]:0x5a5a5a5au);
      }
      std::printf("POINT_CASE scale=%u width=%u height=%u kind=%u pattern=%u rect=%u\n",scale,width,height,kind,pattern,ri);
      equal("point_readback_exact_center_and_exterior",actual,expected);
     }
    }
  }
}

// SPDX-License-Identifier: GPL-3.0-or-later
// Own target inputs. Scalar pack/center expectations; no game data.
namespace native_readback_fixture {
u32 packed(u32 rgba) { return ((rgba >> 3) & 31) | ((rgba >> 6) & 0x3e0) | ((rgba >> 9) & 0x7c00) | ((rgba >> 16) & 0x8000); }
unsigned address(unsigned psm, unsigned x, unsigned y, unsigned bp) {
    switch (psm) {
    case PSMCT16: return GSLocalMemory::PixelAddress16(x,y,bp,1);
    case PSMCT16S: return GSLocalMemory::PixelAddress16S(x,y,bp,1);
    case PSMZ16: return GSLocalMemory::PixelAddress16Z(x,y,bp,1);
    case PSMZ16S: return GSLocalMemory::PixelAddress16SZ(x,y,bp,1);
    default: return psm >= PSMZ32 ? GSLocalMemory::PixelAddress32Z(x,y,bp,1) : GSLocalMemory::PixelAddress32(x,y,bp,1);
    }
}
u32 read(unsigned psm, unsigned x, unsigned y, unsigned bp) {
    const auto& mem = g_gs_renderer->m_mem;
    switch (psm) {
    case PSMCT32: return mem.ReadPixel32(x,y,bp,1);
    case PSMCT24: return mem.ReadPixel24(x,y,bp,1);
    case PSMCT16: return mem.ReadPixel16(x,y,bp,1);
    case PSMCT16S: return mem.ReadPixel16S(x,y,bp,1);
    case PSMZ32: return mem.ReadPixel32Z(x,y,bp,1);
    case PSMZ24: return mem.ReadPixel24Z(x,y,bp,1);
    case PSMZ16: return mem.ReadPixel16Z(x,y,bp,1);
    case PSMZ16S: return mem.ReadPixel16SZ(x,y,bp,1);
    default: throw std::runtime_error("Unknown native format");
    }
}
void run() {
    UI ui; const auto old = GSConfig;
    struct Restore { Pcsx2Config::GSOptions config; ~Restore(){ GSConfig=config; } } restore{old};
    GSConfig.InterlaceMode=GSInterlaceMode::Off; GSConfig.UserHacks_ReadTCOnClose=false;
    for (unsigned scale : {1u,2u,3u,4u}) {
        Subject subject(nullptr,scale);
        for (auto size : {std::pair{64u,64u},std::pair{31u,27u}})
        for (unsigned psm : {PSMCT32,PSMCT24,PSMCT16,PSMCT16S,PSMZ32,PSMZ24,PSMZ16,PSMZ16S})
        for (unsigned pattern : {0u,1u}) {
            subject.reset(); const auto [width,height]=size;
            const bool depth = psm >= PSMZ32, bits16 = (psm & 15) == 2 || (psm & 15) == 10, bits24=(psm & 15)==1;
            const unsigned bp=depth?1024:0, w=width*scale,h=height*scale;
            const u32 mask=bits16?0xffffu:bits24?0xffffffu:0xffffffffu;
            GIFRegTEX0 tex{};tex.TBP0=bp;tex.TBW=1;tex.PSM=psm;
            auto* target=GSTextureCache::Target::Create(tex,width,height,float(scale),depth,false);
            require(target != nullptr,"native_readback_target_created"); if(!target) throw std::runtime_error("Native target missing");
            std::vector<u32> literal(w*h);
            std::vector<u8> actual_plane(std::size_t(w)*h*(depth?5:4));
            for(unsigned y=0;y<h;++y)for(unsigned x=0;x<w;++x) {
                const auto i=std::size_t(y)*w+x;
                if(depth) {
                    const auto mixed=(x*379u+y*17239u+pattern*701113u+31u)&(bits16?0xffffu:0xffffffu);
                    literal[i]=bits16||bits24?mixed:mixed<<8;
                    const float z=float(literal[i])*0x1p-32f;
                    std::memcpy(actual_plane.data()+i*4,&z,4);
                    actual_plane[std::size_t(w)*h*4+i]=u8(x*3+y*5+pattern*7);
                } else {
                    const u32 rgba=((x*37u+y*31u+pattern*127u)&255u)<<24 |
                        ((x*17u+y*3u+pattern*41u)&255u) | (((x*7u+y*29u+pattern*73u)&255u)<<8) | (((x*31u+y*11u+pattern*97u)&255u)<<16);
                    literal[i]=bits16?packed(rgba):rgba&mask;
                    std::memcpy(actual_plane.data()+i*4,&rgba,4);
                }
            }
            gswgpu::metal::wait();
            if(depth) gswgpu::metal::write_depth(*target->m_texture,actual_plane);
            else require(target->m_texture->Update(target->m_texture->GetRect(),actual_plane.data(),w*4),"native_readback_input_upload");
            auto actual_gpu=depth?gswgpu::metal::read_depth(*target->m_texture):std::vector<u8>{};
            if(!depth) {
                auto dl=g_gs_device->CreateDownloadTexture(w,h,GSTexture::Format::Color);
                if(!dl)throw std::runtime_error("Native input verification download missing");
                const auto r=target->m_texture->GetRect();dl->CopyFromTexture(r,target->m_texture,r,0,true);dl->Flush();actual_gpu.resize(actual_plane.size());
                if(!dl->ReadTexels(r,actual_gpu.data(),w*4))throw std::runtime_error("Native input verification download failed");
            }
            equal("native_readback_actual_GPU_input",actual_gpu,actual_plane);
            target->m_rt_alpha_scale=false;target->m_valid_rgb=true;target->m_valid_alpha_low=!bits16&&!bits24;target->m_valid_alpha_high=!bits24;
            target->m_valid=GSVector4i(0,0,width,height);target->m_drawn_since_read=target->m_valid;target->m_dirty.clear();
            const GSVector4i rects[]{GSVector4i(0,0,width,height),GSVector4i(1,1,width-1,height-1),GSVector4i(3,5,width-3,height-2),
                GSVector4i(width/2,1,width-1,height-1),GSVector4i(1,height/2,width-1,height-1),GSVector4i(5,7,12,16)};
            for(unsigned ri=0;ri<6;++ri) {
                std::memset(g_gs_renderer->m_mem.m_vm8,0x5a,GSLocalMemory::m_vmsize);
                const auto r=rects[ri]; std::vector<u32> expected_ram(GSLocalMemory::m_vmsize/4,0x5a5a5a5au),expected_native(width*height,0x5a5a5a5au&mask);
                for(unsigned y=r.y;y<unsigned(r.w);++y)for(unsigned x=r.x;x<unsigned(r.z);++x) {
                    const auto v=literal[std::size_t(y*scale+scale/2)*w+x*scale+scale/2];expected_native[y*width+x]=v;
                    const auto a=address(psm,x,y,bp);
                    if(bits16) reinterpret_cast<u16*>(expected_ram.data())[a]=u16(v);
                    else expected_ram[a]=(expected_ram[a]&~mask)|(v&mask);
                }
                g_texture_cache->Read(target,r);
                std::vector<u32> actual_ram(expected_ram.size()),actual_native(width*height);
                std::memcpy(actual_ram.data(),g_gs_renderer->m_mem.m_vm8,GSLocalMemory::m_vmsize);
                for(unsigned y=0;y<height;++y)for(unsigned x=0;x<width;++x)actual_native[y*width+x]=read(psm,x,y,bp);
                equal("native_readback_whole_VRAM_and_exterior",actual_ram,expected_ram);
                equal("native_readback_center_conversion_and_view",actual_native,expected_native);
                std::printf("NATIVE_READBACK scale=%u psm=%u width=%u height=%u pattern=%u rect=%u\n",scale,psm,width,height,pattern,ri);
            }
        }
    }
}
}

void readback_center_checks() {
    readback_center_32_checks();
    native_readback_fixture::run();
}
