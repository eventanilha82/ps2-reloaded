// SPDX-License-Identifier: GPL-3.0-or-later
// Own physical RGBA/Z patterns; nearest-center contract and exterior guards.
void readback_center_checks() {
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
