// SPDX-License-Identifier: GPL-3.0-or-later
// Own transfer inputs; destination-history regression, without a GS device.
struct UploadHistoryRecorder final : GSState {
    GSPrivRegSet registers{};
    UploadHistoryRecorder() {
        SetRegsMem(reinterpret_cast<u8*>(&registers));
        ResetPCRTC(); Reset(true);
    }
    void Draw() override { throw std::runtime_error("Unexpected upload-history draw"); }
    void send(const Packet& packet) {
        Transfer<2>(reinterpret_cast<const u8*>(packet.data()), packet.size());
    }
};

void upload_history_layouts() {
    struct RestoreOptions {
        Pcsx2Config::GSOptions saved = GSConfig;
        ~RestoreOptions() { GSConfig = saved; }
    } restore;
    GSConfig.Renderer = GSRendererType::Null;
    require(!g_gs_device && !g_gs_renderer, "upload_history_starts_without_device");
    const unsigned counts[9][4]{{1,1}, {1,2}, {1,2}, {1,2}, {1,2},
        {1,2}, {1,1}, {1,2,3}, {1,2,3,4}};
    for (unsigned scenario = 0; scenario < 9; ++scenario) for (bool hwreg : {false, true}) {
        auto state = std::make_unique<UploadHistoryRecorder>();
        const unsigned transfers = scenario == 7 ? 3 : scenario == 8 ? 4 : 2;
        for (unsigned i = 0; i < transfers; ++i) {
            const unsigned psm = scenario == 1 ? (i ? PSMT8H : PSMCT32) :
                scenario == 2 ? (i ? PSMCT32 : PSMT8H) :
                scenario == 8 ? std::array<unsigned,4>{PSMT8H,PSMT4HL,PSMT4HH,PSMCT32}[i] : PSMCT32;
            const unsigned bw = scenario == 3 ? (i ? 2 : 1) :
                scenario == 4 ? (i ? 1 : 2) : scenario == 7 ? (i == 1 ? 2 : 1) : 1;
            const unsigned bp = scenario == 5 && i ? 32 : 0;
            const unsigned x = 4 + i * 8;
            GIFRegBITBLTBUF blit{}; blit.DBP = bp; blit.DBW = bw; blit.DPSM = psm;
            if (scenario == 6 && i) { blit.SBP = 256; blit.SBW = 2; blit.SPSM = PSMCT24; }
            state->send(ad({{GIF_A_D_REG_BITBLTBUF,blit.U64},
                {GIF_A_D_REG_TRXPOS,u64(x)<<32 | (7ULL<<48)},
                {GIF_A_D_REG_TRXREG,8ULL | (4ULL<<32)}, {GIF_A_D_REG_TRXDIR,0}}));
            const unsigned bytes = 32 * GSLocalMemory::m_psm[psm].trbpp / 8;
            std::vector<u8> payload(bytes);
            for (unsigned j = 0; j < bytes; ++j) payload[j] = u8(j*37 + 11 + i*13);
            if (hwreg) {
                for (unsigned j = 0; j < bytes; j += 8) {
                    u64 word; std::memcpy(&word,payload.data()+j,8);
                    state->send(ad({{GIF_A_D_REG_HWREG,word}}));
                    state->Flush(GSState::SAVESTATE);
                }
            } else {
                Packet image(1+bytes/16); image[0] = {u64(bytes/16)|(1ULL<<15)|(2ULL<<58),0};
                std::memcpy(image.data()+1,payload.data(),bytes);
                state->send(image); state->Flush(GSState::SAVESTATE);
            }
            const std::string label = "upload_history_s" + std::to_string(scenario) +
                (hwreg ? "_HWREG_" : "_IMAGE_") + std::to_string(i);
            const auto& history = state->m_draw_transfers;
            require(history.size() == counts[scenario][i], (label+"_entry_order").c_str());
            require(!history.empty() && history.back().blit.DBP == bp &&
                history.back().blit.DBW == bw && history.back().blit.DPSM == psm,
                (label+"_destination_layout").c_str());
            if ((scenario == 0 || scenario == 6) && !history.empty()) {
                require(history.back().rect.eq(GSVector4i(4,7,12+int(i)*8,11)) &&
                    history.back().blit.SBP == 0,
                    (label+"_compatible_union_ignores_host_source_fields").c_str());
            }
        }
    }
    require(!g_gs_device && !g_gs_renderer, "upload_history_finishes_without_device");
}
