// Synthetic GS draws; no game code, assets, BIOS or snapshots.
#include "gs/gs.hpp"
#include "gs/raster.hpp"
#include "gs/gpu/gpu.hpp"
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <iostream>
#include <fstream>
#include <vector>
int main(int argc,char**argv){
 using namespace ps2::gs;if(argc<2)return 2;std::ifstream commands(argv[1]);if(!commands)return 2;const bool gpu=argc>2;init();if(gpu&&!ps2::gs::gpu::init(ps2::gs::gpu::Mode::primary))return 2;
 if(gpu){std::vector<std::uint32_t>vram,clut;std::uint32_t scale;ps2::gs::gpu::read_state(vram,scale,clut);std::fprintf(stderr,"[gs-reference] scale=%u\n",scale);}
 int kind,mode;float xy[6];
 while(commands>>kind>>mode>>xy[0]>>xy[1]>>xy[2]>>xy[3]>>xy[4]>>xy[5]){
  State s{};s.prim=(kind==2?3u:1u)|0xC0u;s.prmodecont=1;s.colclamp=1;s.ctx[0].frame=1u<<16;s.ctx[0].zbuf=16;s.ctx[0].scissor=(63ull<<16)|(63ull<<48);s.ctx[0].test=(1u<<16)|(2u<<17);s.ctx[0].alpha=0x44;
  if(mode==1||mode==16)s.prim|=8;
  if(mode==16||mode==17)s.prim&=~0x80u;
  if(mode==2)s.prim&=~0x40u;
  if(mode==4)s.pabe=1;
  if(mode==5)s.colclamp=0;
  if(mode==6||mode==7){s.prim|=0x110;s.ctx[0].tex0=1024ull|(1ull<<14)|(3ull<<26)|(3ull<<30)|(1ull<<34)|(1ull<<35);}
  if(mode==8||mode==17){s.prim|=0x20;s.fogcol=0x505050;}
  if(mode==9||mode==13)s.ctx[0].test|=1u|(6u<<1)|(100u<<4)|(mode==13?(3u<<12):0u);
  if(mode==10)s.ctx[0].test|=(1u<<14)|(1u<<15);
  if(mode==11)s.ctx[0].fba=1;
  if(mode==12)s.ctx[0].frame|=0xFF00FF00ull<<32;
  if(mode==14)s.ctx[0].zbuf|=1ull<<32;
  if(mode==18)s.ctx[0].scissor=9ull|(20ull<<16)|(7ull<<32)|(24ull<<48);
  Vertex v[3]{};
  for(int i=0;i<3;++i){v[i].x=unsigned(xy[i*2]*16);v[i].y=unsigned(xy[i*2+1]*16);v[i].z=100;v[i].r=(mode==1||mode==16)?20+40*i:200;v[i].g=(mode==1||mode==16)?80:200;v[i].b=(mode==1||mode==16)?120:200;v[i].a=(mode==2||mode==3)?64:128;v[i].q=1;v[i].f=128;}
  std::memset(memory(),0,kMemorySize);
  for(unsigned y=0;y<64;++y)for(unsigned x=0;x<64;++x){write_pixel(PSMCT32,0,1,x,y,0xFF000000);write_pixel(PSMZ32,16*32,1,x,y,mode==15?200:0);}
  for(unsigned y=0;y<8;++y)for(unsigned x=0;x<8;++x)write_pixel(PSMCT32,1024,1,x,y,(mode==7?0x40000000:0x80000000)|0xC8C8C8);
  if(gpu){std::vector<std::uint32_t>ram(kMemorySize/4);std::memcpy(ram.data(),memory(),kMemorySize);ps2::gs::gpu::write_state(ram,1,{});++g_setup_generation;ps2::gs::gpu::draw(s,v,3);ps2::gs::gpu::download(memory());}
  else raster::draw(s,v,3);
  std::uint32_t out[8192];for(unsigned y=0;y<64;++y)for(unsigned x=0;x<64;++x){out[y*64+x]=read_pixel(PSMCT32,0,1,x,y);out[4096+y*64+x]=read_pixel(PSMZ32,16*32,1,x,y);}
  if(std::fwrite(out,sizeof(out),1,stdout)!=1)return 3;
 }
}
