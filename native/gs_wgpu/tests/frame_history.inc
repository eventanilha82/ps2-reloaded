// SPDX-License-Identifier: GPL-3.0-or-later
// Own draw -> idle VSync -> save/load, with a missing-history counterfactual.
namespace frame_history_fixture {
u32 word(const std::vector<u8>& data, std::size_t at) {
    u32 value = 0;
    for (unsigned i = 0; i < 4; ++i) value |= u32(data.at(at + i)) << (8 * i);
    return value;
}
void hash(std::vector<u8>& data) {
    const u64 value = XXH3_64bits(data.data(), data.size() - 8);
    for (unsigned i = 0; i < 8; ++i) data[data.size() - 8 + i] = u8(value >> (8 * i));
}
void scenario(gswgpu::AotSession& session, bool transfer_only) {
    session.reset(true);
    struct alignas(16) Word { u64 value, reg; };
    const std::array<Word, 13> packet{{
        {12ULL | (1ULL << 15) | (1ULL << 60), GIF_REG_A_D},
        {1, GIF_A_D_REG_PRMODECONT}, {1ULL << 16, GIF_A_D_REG_FRAME_1},
        {1ULL << 32, GIF_A_D_REG_ZBUF_1}, {0, GIF_A_D_REG_XYOFFSET_1},
        {(63ULL << 16) | (63ULL << 48), GIF_A_D_REG_SCISSOR_1},
        {0x30000, GIF_A_D_REG_TEST_1}, {1, GIF_A_D_REG_COLCLAMP},
        {3, GIF_A_D_REG_PRIM}, {0x3f80000080553311ULL, GIF_A_D_REG_RGBAQ},
        {0, GIF_A_D_REG_XYZ2}, {128ULL * 16, GIF_A_D_REG_XYZ2},
        {(128ULL * 16) << 16, GIF_A_D_REG_XYZ2},
    }};
    gswgpu::AotSession::Frame frame;
    // Establish the original previous-frame latches before the own stimulus.
    session.frame(frame);
    const auto prior_draw = GSState::s_n, prior_transfer = GSState::s_transfer_n;
    if (transfer_only) {
        g_texture_cache->GetTargetSize(0, 1, 0, 64, 64, false);
        const std::array<Word, 5> setup{{
            {4ULL | (1ULL << 15) | (1ULL << 60), GIF_REG_A_D},
            {(512ULL << 32) | (1ULL << 48), GIF_A_D_REG_BITBLTBUF},
            {0, GIF_A_D_REG_TRXPOS}, {2ULL | (2ULL << 32), GIF_A_D_REG_TRXREG},
            {0, GIF_A_D_REG_TRXDIR},
        }};
        const std::array<Word, 2> image{{
            {1ULL | (1ULL << 15) | (2ULL << 58), 0},
            {0x8055331180553311ULL, 0x8055331180553311ULL},
        }};
        session.transfer(3, {reinterpret_cast<const u8*>(setup.data()), sizeof(setup)});
        session.transfer(3, {reinterpret_cast<const u8*>(image.data()), sizeof(image)});
    } else {
        frame.registers[0] = 1;
        frame.registers[1] = (32ULL << 3) | (2ULL << 21);
        frame.registers[7] = 1ULL << 9;
        frame.registers[8] = (63ULL << 32) | (63ULL << 44);
        session.transfer(3, {reinterpret_cast<const u8*>(packet.data()), sizeof(packet)});
    }
    frame.number = 1; session.frame(frame);
    frame.number = 2; session.frame(frame);
    require(transfer_only ? GSState::s_n == prior_draw && GSState::s_transfer_n > prior_transfer
                          : GSState::s_n > prior_draw && GSState::s_transfer_n == prior_transfer,
        transfer_only ? "frame_history_IMAGE_changes_only_transfer_epoch" : "frame_history_draw_changes_only_draw_epoch");
    const auto ages = [] {
        std::vector<u32> values;
        for (const auto& entry : g_texture_cache->GetTargetSizeHistory()) values.push_back(entry.age);
        return values;
    };
    require(ages() == std::vector<u32>{1}, "frame_history_idle_keeps_original_age1");
    const auto history = g_gs_renderer->GetSnapshotFrameHistory();
    require(history.last_draw == GSState::s_n && history.last_transfer == GSState::s_transfer_n &&
        (transfer_only ? history.last_transfer != 0 : history.last_draw != 0) && g_gs_renderer->IsIdleFrame(),
        "frame_history_has_real_epochs_and_idle_latches");
    const auto saved = session.save();
    require(saved.at(8) == 5, "frame_history_native_writes_GS5");
    frame.number = 3; session.frame(frame);
    const auto continuous = session.save();
    session.load(saved);
    const auto restored = g_gs_renderer->GetSnapshotFrameHistory();
    require(restored.last_draw == history.last_draw && restored.last_transfer == history.last_transfer,
        "frame_history_restores_both_original_u64_fields");
    require(g_gs_renderer->IsIdleFrame(), "frame_history_restore_keeps_next_frame_idle");
    session.frame(frame);
    require(session.save() == continuous, "frame_history_future_whole_envelope_equals_continuous");
    require(ages() == std::vector<u32>{1}, "frame_history_restore_does_not_age_idle_cache");

    // Same binary, bytes and input: omit only the latch for this stimulus.
    session.load(saved);
    auto missing = history;
    if (transfer_only) missing.last_transfer = 0;
    else missing.last_draw = 0;
    g_gs_renderer->SetSnapshotFrameHistory(missing);
    require(!g_gs_renderer->IsIdleFrame(), "frame_history_omission_detects_false_busy_frame");
    session.frame(frame);
    require(ages() == std::vector<u32>{2}, "frame_history_omission_reproduces_extra_cache_age");
    require(session.save() != continuous, "frame_history_omission_changes_whole_envelope");
    session.load(saved); session.frame(frame);
    require(session.save() == continuous, "frame_history_reversal_restores_whole_envelope");

    std::size_t at = 260 + word(saved, 256);
    at += 4 + word(saved, at) * 16;
    at += 4 + word(saved, at);
    auto short_history = saved;
    short_history.resize(at + 15 + 8); hash(short_history);
    session.load(saved);
    rejected("frame_history_checksum_footer_cannot_supply_missing_u64", [&] { session.load(short_history); });
    require(session.save() == saved, "frame_history_truncation_preserves_whole_session");
    auto trailing = saved;
    trailing.insert(trailing.end() - 8, 0); hash(trailing);
    rejected("frame_history_trailing_data_stays_rejected", [&] { session.load(trailing); });
    require(session.save() == saved, "frame_history_trailing_rejection_preserves_whole_session");

    // Legacy formats lack these fields. Keep their reader and missing-history
    // semantics; a legacy load must not be presented as recovering the latches.
    auto legacy = saved;
    legacy[8] = 4;
    legacy.erase(legacy.begin() + at, legacy.begin() + at + 16); hash(legacy);
#ifdef PS2_RELOADED_GS_D3D12
    // This backend starts at GS5; no D3D12 GS4 format was ever written.
    rejected("frame_history_D3D12_GS4_stays_rejected", [&] { session.load(legacy); });
    require(session.save() == saved, "frame_history_GS4_rejection_preserves_whole_session");
#else
    session.load(legacy);
    const auto upgraded = session.save();
    require(upgraded.at(8) == 5, "frame_history_legacy_GS4_loads_and_rewrites_GS5");
    const auto bytes = word(saved, 256);
    require(std::equal(saved.begin() + 260, saved.begin() + 260 + bytes, upgraded.begin() + 260),
        "frame_history_legacy_read_preserves_original_frontend_bytes");
#endif
}
void checks(gswgpu::AotSession& session) {
    scenario(session, false);
    scenario(session, true);
}
}
