// SPDX-License-Identifier: GPL-3.0-or-later
// Own IMAGE streams: invalidation must cover only the pixels delivered by
// each flush, before the existing swizzler writes them once.
namespace upload_spans {
struct Event { GSVector4i rect; u64 blit; std::vector<u32> before; };
struct Recorder final : GSState {
    GSPrivRegSet registers{};
    std::vector<Event> events;
    unsigned format,width,height,left,top;
    Recorder(unsigned format=PSMCT32,unsigned width=8,unsigned height=4,unsigned left=3,unsigned top=5)
        :format(format),width(width),height(height),left(left),top(top) {
        SetRegsMem(reinterpret_cast<u8*>(&registers));ResetPCRTC();Reset(true);
        std::memset(m_mem.m_vm8,0,GSLocalMemory::m_vmsize);
    }
    std::vector<u32> pixels() const {
        const auto read=GSLocalMemory::m_psm[format].rp;std::vector<u32> result;
        for(unsigned y=0;y<height;++y)for(unsigned x=0;x<width;++x)
            result.push_back((m_mem.*read)(left+x,top+y,0,2));
        return result;
    }
    void Draw() override { throw std::runtime_error("Unexpected own span-recorder draw"); }
    void InvalidateVideoMem(const GIFRegBITBLTBUF& blit,const GSVector4i& rect) override {
        events.push_back({rect,blit.U64,pixels()});
    }
    void send(const Packet& packet) { Transfer<2>(reinterpret_cast<const u8*>(packet.data()),packet.size()); }
};
u32 value(unsigned pixel) { return 0x99a05020u + pixel*0x00010203u; }
Packet image_bytes(std::span<const u8> bytes) {
    if(bytes.empty()||bytes.size()%16)throw std::runtime_error("Own IMAGE input must contain whole qwords");
    const auto count=bytes.size()/16;Packet packet(count+1);packet[0]={u64(count)|(1ULL<<15)|(2ULL<<58),0};
    std::memcpy(packet.data()+1,bytes.data(),bytes.size());return packet;
}
Packet image(const std::vector<u32>& words) {
    return image_bytes({reinterpret_cast<const u8*>(words.data()),words.size()*4});
}
Packet transfer(unsigned x,unsigned y,unsigned width,unsigned height,unsigned format=PSMCT32) {
    return ad({{GIF_A_D_REG_BITBLTBUF,(2ULL<<48)|(u64(format)<<56)},
        {GIF_A_D_REG_TRXPOS,(u64(x)<<32)|(u64(y)<<48)},
        {GIF_A_D_REG_TRXREG,u64(width)|(u64(height)<<32)},{GIF_A_D_REG_TRXDIR,0}});
}
u32 sample(unsigned format,unsigned pixel) {
    const unsigned bits=GSLocalMemory::m_psm[format].trbpp;
    if(bits==4)return pixel%15+1;
    return value(pixel)&(bits==32?0xffffffffu:((1u<<bits)-1));
}
std::vector<u8> payload(unsigned format,unsigned first,unsigned count) {
    const unsigned bits=GSLocalMemory::m_psm[format].trbpp;std::vector<u8> result(count*bits/8);
    for(unsigned i=0;i<count;++i)for(unsigned bit=0;bit<bits;++bit)
        result[(i*bits+bit)/8]|=((sample(format,first+i)>>bit)&1u)<<((i*bits+bit)%8);
    return result;
}
void ledger_sequence(unsigned format,unsigned width,unsigned height,const std::vector<unsigned>& chunks,const std::string& label) {
        auto recorder=std::make_unique<Recorder>(format,width,height);recorder->send(transfer(3,5,width,height,format));
        std::vector<u32> expected(width*height);unsigned delivered=0;
        for(unsigned stage=0;stage<chunks.size();++stage) {
            const unsigned count=chunks[stage];
            if(delivered+count>expected.size())throw std::runtime_error("Own span input exceeds logical transfer");
            recorder->events.clear();const auto before_transfer=GSState::s_transfer_n;
            recorder->send(image_bytes(payload(format,delivered,count)));recorder->Flush(GSState::SAVESTATE);
            const std::string name=label+"_p"+std::to_string(stage);
            require(!recorder->events.empty()&&recorder->events.size()<=3,(name+"_nonempty_bounded_segments").c_str());
            std::vector<u8> actual(width*height),owned(width*height);unsigned covered=0;
            for(const auto& event:recorder->events) {
                equal((name+"_invalidation_precedes_write").c_str(),event.before,expected);
                GIFRegBITBLTBUF blit{};blit.U64=event.blit;
                require(blit.DBP==0&&blit.DBW==2&&blit.DPSM==format,(name+"_destination_layout").c_str());
                require(event.rect.x>=3&&event.rect.y>=5&&event.rect.z<=int(3+width)&&event.rect.w<=int(5+height)&&!event.rect.rempty(),(name+"_inside_logical_transfer").c_str());
                for(unsigned y=0;y<height;++y)for(unsigned x=0;x<width;++x) {
                    const bool inside=3+int(x)>=event.rect.x&&3+int(x)<event.rect.z&&5+int(y)>=event.rect.y&&5+int(y)<event.rect.w;
                    actual[y*width+x]|=inside;covered+=inside;
                }
            }
            for(unsigned i=0;i<count;++i)owned[delivered+i]=1;
            equal((name+"_exact_delivered_pixels").c_str(),actual,owned);
            require(covered==count,(name+"_no_repeated_or_extra_pixels").c_str());
            for(unsigned i=0;i<count;++i)expected[delivered+i]=sample(format,delivered+i);
            equal((name+"_logical_CPU_fields").c_str(),recorder->pixels(),expected);
            require(GSState::s_transfer_n==before_transfer+1,(name+"_one_swizzle_transfer").c_str());
            const auto event_count=recorder->events.size();recorder->Flush(GSState::SAVESTATE);
            require(recorder->events.size()==event_count&&GSState::s_transfer_n==before_transfer+1,(name+"_empty_flush_is_inert").c_str());
            delivered+=count;
        }
}
void ledger_checks() {
    struct Restore { Pcsx2Config::GSOptions options=GSConfig;~Restore(){GSConfig=options;} } restore;
    GSConfig.Renderer=GSRendererType::Null;
    require(!g_gs_device&&!g_gs_renderer&&GSIsHardwareRenderer(),"upload_spans_recorder_uses_standalone_hardware_contract");
    const std::vector<std::vector<unsigned>> patterns{{4},{12},{4,4},{4,12},{4,8},{4,16},{12,4},{12,20}};
    for(unsigned i=0;i<patterns.size();++i)ledger_sequence(PSMCT32,8,4,patterns[i],"upload_spans_CT32_s"+std::to_string(i));
    for(unsigned format:{PSMCT32,PSMCT24,PSMCT16,PSMCT16S,PSMT8,PSMT4,PSMT8H,PSMT4HL,PSMT4HH,PSMZ32,PSMZ24,PSMZ16,PSMZ16S}) {
        const unsigned bits=GSLocalMemory::m_psm[format].trbpp,unit=bits==24?16:128/bits;
        ledger_sequence(format,10,16,{unit,unit,2*unit},"upload_spans_format"+std::to_string(format));
    }
    for(unsigned format:{PSMT4,PSMT4HL,PSMT4HH}) {
        auto recorder=std::make_unique<Recorder>(format,3,64);recorder->send(transfer(3,5,3,64,format));
        recorder->send(image_bytes(payload(format,0,32)));recorder->Flush(GSState::SAVESTATE);
        require(recorder->events.size()==1&&recorder->events[0].rect.eq(GSVector4i(3,5,6,16)),"upload_spans_odd_nibble_row_keeps_legacy_invalidation");
    }
    for(unsigned change=0;change<4;++change) {
        auto recorder=std::make_unique<Recorder>(PSMCT32,32,4,0,0);recorder->send(transfer(0,0,32,4));
        std::vector<u32> first(32);for(unsigned i=0;i<first.size();++i)first[i]=value(i);
        recorder->send(image(first));recorder->Flush(GSState::SAVESTATE);recorder->events.clear();
        GIFRegBITBLTBUF blit{};blit.DBW=2;
        if(change==0)blit.DPSM=PSMCT16;else if(change==1)blit.DBP=32;else if(change==2)blit.DBW=1;
        else {blit.SBP=256;blit.SBW=1;blit.SPSM=PSMCT16;}
        recorder->send(ad({{GIF_A_D_REG_BITBLTBUF,blit.U64}}));
        std::vector<u32> second(16);for(unsigned i=0;i<second.size();++i)second[i]=value(32+i);
        recorder->send(image(second));recorder->Flush(GSState::SAVESTATE);
        const GSVector4i expected=change==3?GSVector4i(0,1,16,2):GSVector4i(0,0,32,8);
        require(recorder->events.size()==1&&recorder->events[0].rect.eq(expected)&&recorder->events[0].blit==blit.U64,
            change==3?"upload_spans_host_source_change_keeps_precise_destination":"upload_spans_changed_destination_keeps_legacy_invalidation");
        if(change==0) {
            std::vector<u32> expected16,actual16;
            for(unsigned i=0;i<32;++i) {expected16.push_back((second[i/2]>>(16*(i%2)))&65535u);actual16.push_back(recorder->m_mem.ReadPixel16(i,1,0,2));}
            equal("upload_spans_changed_dispatch_still_writes_original_32_pixel_row",actual16,expected16);
        }
    }
}
const gswgpu::target_state::Target& root(const gswgpu::target_state::State& state) {
    const gswgpu::target_state::Target* found=nullptr;
    for(const auto& target:state.targets)if(target.type==0&&(target.tex0&16383)==0) {
        if(found)throw std::runtime_error("Duplicate own span root");found=&target;
    }
    if(!found)throw std::runtime_error("Own span root absent");return *found;
}
Packet sprite(u32 color,unsigned extent=64) {
    return ad({{GIF_A_D_REG_PRMODECONT,1},{GIF_A_D_REG_FRAME_1,2ULL<<16},
        {GIF_A_D_REG_ZBUF_1,1ULL<<32},{GIF_A_D_REG_XYOFFSET_1,0},
        {GIF_A_D_REG_SCISSOR_1,(63ULL<<16)|(63ULL<<48)},{GIF_A_D_REG_TEST_1,0x30000},
        {GIF_A_D_REG_COLCLAMP,1},{GIF_A_D_REG_PRIM,6},{GIF_A_D_REG_RGBAQ,u64(color)|(0x3f800000ULL<<32)},
        {GIF_A_D_REG_XYZ2,0},{GIF_A_D_REG_XYZ2,u64(extent*16)|(u64(extent*16)<<16)}});
}
Packet detail() {
    return ad({{GIF_A_D_REG_PRIM,3},{GIF_A_D_REG_RGBAQ,0xc0d05090ULL|(0x3f800000ULL<<32)},
        {GIF_A_D_REG_XYZ2,0},{GIF_A_D_REG_XYZ2,1024},{GIF_A_D_REG_XYZ2,1024ULL<<16}});
}
Packet consume() {
    const u64 tex=(2ULL<<14)|(6ULL<<26)|(6ULL<<30)|(1ULL<<34)|(1ULL<<35);
    return ad({{GIF_A_D_REG_PRMODECONT,1},{GIF_A_D_REG_FRAME_1,(4096ULL>>5)|(1ULL<<16)},
        {GIF_A_D_REG_ZBUF_1,1ULL<<32},{GIF_A_D_REG_XYOFFSET_1,0},
        {GIF_A_D_REG_SCISSOR_1,(63ULL<<16)|(63ULL<<48)},{GIF_A_D_REG_TEST_1,0x30000},
        {GIF_A_D_REG_COLCLAMP,1},{GIF_A_D_REG_TEX0_1,tex},{GIF_A_D_REG_TEX1_1,1},
        {GIF_A_D_REG_CLAMP_1,5},{GIF_A_D_REG_TEXFLUSH,0},{GIF_A_D_REG_PRIM,6|(1<<4)|(1<<8)},
        {GIF_A_D_REG_RGBAQ,0x80808080ULL|(0x3f800000ULL<<32)},
        {GIF_A_D_REG_UV,0},{GIF_A_D_REG_XYZ2,0},
        {GIF_A_D_REG_UV,1024ULL|(1024ULL<<16)},{GIF_A_D_REG_XYZ2,1024ULL|(1024ULL<<16)}});
}
void physical_checks() {
    struct Restore { Pcsx2Config::GSOptions options=GSConfig;~Restore(){GSConfig=options;} } restore;
    const std::vector<std::vector<unsigned>> patterns{{4},{12},{4,4},{4,16},{12,20}};
    for(unsigned scale:{1u,2u,3u,4u})for(unsigned scenario=0;scenario<patterns.size();++scenario) {
        UI ui;GSConfig.UserHacks_BilinearHack=GSBilinearDirtyMode::Automatic;
        Subject subject(nullptr,scale);
        GSPrivRegSet regs{};regs.PMODE.EN1=1;regs.SMODE1.LC=32;regs.SMODE1.SPML=2;
        regs.DISP[0].DISPFB.FBW=2;regs.DISP[0].DISPLAY.DW=63;regs.DISP[0].DISPLAY.DH=63;
        gswgpu::AotSession::Frame frame;frame.number=1;frame.registers[0]=regs.PMODE.U64;frame.registers[1]=regs.SMODE1.U64;
        frame.registers[7]=regs.DISP[0].DISPFB.U64;frame.registers[8]=regs.DISP[0].DISPLAY.U64;subject.frame(frame);
        std::vector<u32> initial(128*64);
        for(unsigned y=0;y<64;++y)for(unsigned x=0;x<128;++x)initial[y*128+x]=0xa5000000u|((x*17+y*3)&255)|(((x*7+y*29)&255)<<8)|(((x*31+y*11)&255)<<16);
        subject.send(3,transfer(0,0,128,64));subject.send(3,image(initial));
        g_texture_cache->GetTargetSize(0,2,PSMCT32,64,64,true);
        subject.send(3,sprite(0xc0403020u));g_gs_renderer->Flush(GSState::SAVESTATE);
        subject.send(3,sprite(0xc0809070u,4));g_gs_renderer->Flush(GSState::SAVESTATE);
        subject.send(3,sprite(0xc0403020u,4));g_gs_renderer->Flush(GSState::SAVESTATE);
        // A triangle retains distinct GPU pixels even when the reused GS
        // mirrors an optimized sprite clear into local CPU memory.
        subject.send(3,detail());g_gs_renderer->Flush(GSState::SAVESTATE);
        const auto baseline=gswgpu::target_state::capture();const auto& before=root(baseline);
        if(before.physical_width!=64*scale||before.physical_height!=64*scale||before.flags&(1u<<6))throw std::runtime_error("Own span physical input differs");
        std::vector<u32> expected(before.pixels.size()/4);std::memcpy(expected.data(),before.pixels.data(),before.pixels.size());
        require(g_gs_renderer->m_mem.ReadPixel32(24,20,0,2)!=expected[(20*scale)*before.physical_width+24*scale],"upload_spans_stale_CPU_is_distinct_from_GPU");
        subject.send(3,transfer(20,20,8,4));unsigned delivered=0;
        for(unsigned stage=0;stage<patterns[scenario].size();++stage) {
            const unsigned count=patterns[scenario][stage];std::vector<u32> words;
            for(unsigned i=0;i<count;++i)words.push_back(value(delivered+i));
            const auto transfers_before=GSState::s_transfer_n;
            subject.send(3,image(words));g_gs_renderer->Flush(GSState::SAVESTATE);
            for(unsigned i=0;i<count;++i) {
                const unsigned x=20+(delivered+i)%8,y=20+(delivered+i)/8;
                for(unsigned sy=0;sy<scale;++sy)for(unsigned sx=0;sx<scale;++sx)expected[(y*scale+sy)*before.physical_width+x*scale+sx]=words[i];
            }
            subject.send(3,consume());g_gs_renderer->Flush(GSState::SAVESTATE);
            const auto captured=gswgpu::target_state::capture();const auto& after=root(captured);
            const std::string name="upload_spans_GPU_s"+std::to_string(scale)+"_c"+std::to_string(scenario)+"_p"+std::to_string(stage);
            require(after.physical_width==before.physical_width&&after.physical_height==before.physical_height&&after.dirty.empty()&&!(after.flags&(1u<<6)),(name+"_native_alpha_and_consumed").c_str());
            std::vector<u32> actual(after.pixels.size()/4);std::memcpy(actual.data(),after.pixels.data(),after.pixels.size());
            equal((name+"_whole_RGBA_preserves_undelivered_pixels").c_str(),actual,expected);
            require(GSState::s_transfer_n==transfers_before+1,(name+"_one_write").c_str());delivered+=count;
        }
    }
}
}
void upload_span_checks() { upload_spans::ledger_checks();upload_spans::physical_checks(); }
