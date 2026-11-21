// SPDX-License-Identifier: GPL-3.0-or-later
// Own cache keys/dimensions/ages and native pixels; no game data.
u32 history_word(const std::vector<u8>& bytes, size_t at) {
    u32 value = 0; for (unsigned i = 0; i < 4; ++i) value |= u32(bytes.at(at + i)) << (8 * i); return value;
}
void history_word(std::vector<u8>& bytes, size_t at, u32 value) {
    for (unsigned i = 0; i < 4; ++i) bytes.at(at + i) = u8(value >> (8 * i));
}
std::vector<u32> history_words() {
    std::vector<u32> result;
    for (const auto& entry : g_texture_cache->GetTargetSizeHistory())
        result.insert(result.end(), {entry.bits, u32(entry.width), u32(entry.height), entry.age});
    return result;
}
void target_history_draw_checks(Subject& subject) {
    subject.reset();
    for (auto [bp, height] : {std::pair{0u, 65}, {512u, 79}}) {
        g_texture_cache->GetTargetSize(bp, 1, 0, 64, height, true);
        require(!g_texture_cache->FindOverlappingTarget(bp, 1, 0, GSVector4i(0, 0, 64, 64)),
            "history_setup_has_no_GPU_target");
    }
    const auto saved = subject.save();
    const auto draw_targets = [&] {
        std::vector<u32> dimensions;
        for (unsigned bp : {0u, 512u}) {
            // Three-vertex flat triangle avoids optimized clears and feedback.
            auto packet = draw(0xff73512bu);
            for (auto& word : packet)
                if (word.hi == GIF_A_D_REG_FRAME_1) word.lo |= bp / 32;
            subject.send(3, packet); subject.session.wait();
            const auto* target = g_texture_cache->FindOverlappingTarget(bp, 1, 0, GSVector4i(0, 0, 64, 64));
            if (!target || target->m_TEX0.TBP0 != bp) throw std::runtime_error("Own history draw target missing");
            dimensions.insert(dimensions.end(), {u32(target->m_unscaled_size.x), u32(target->m_unscaled_size.y),
                u32(target->m_texture->GetWidth()), u32(target->m_texture->GetHeight())});
        }
        return dimensions;
    };
    const std::vector<u32> expected{64, 65, 64, 65, 64, 79, 64, 79};
    equal("history_continuous_draw_uses_native_dimensions", draw_targets(), expected);
    subject.load(saved);
    equal("history_restored_draw_recreates_same_GPU_targets", draw_targets(), expected);
    subject.load(saved);
    // Same binary and snapshot: omit only the size history, as in format 1.
    g_texture_cache->SetTargetSizeHistory({});
    const auto cold = draw_targets();
    equal("history_omission_recreates_cold_64x64_targets", cold, std::vector<u32>(8, 64));
    require(cold != expected, "history_draw_negative_control_detects_omission");
    subject.load(saved);
    equal("history_draw_reversal_restores_dimensions", draw_targets(), expected);
}
void target_history_checks(Subject& subject) {
#ifdef PS2_RELOADED_GS_METAL
    constexpr unsigned current_format = 5;
#else
    constexpr unsigned current_format = 2;
#endif
    subject.reset(); std::vector<u32> pixels(4096);
    for (unsigned i = 0; i < pixels.size(); ++i) pixels[i] = 0x80000000u | (i * 119 & 0xffffff);
    upload(subject, 3, pixels);
    std::vector<GSTextureCache::TargetHeightElem> history(3);
    for (unsigned i = 0; i < history.size(); ++i) {
        auto& entry = history[i]; entry.bits = 0; entry.bp = 32 + i * 64; entry.fbw = i + 1; entry.psm = i;
        entry.width = 64 * (i + 1); entry.height = 65 + 32 * i; entry.age = i == 2 ? 120 : i * 119;
    }
    g_texture_cache->SetTargetSizeHistory(history); const auto words = history_words();
    const auto saved = subject.save(); equal("history_save_does_not_change_MRU_or_age", history_words(), words);
    require(history_word(saved, 8) == current_format, "history_state_writes_current_format");
    subject.reset(); subject.load(saved);
    equal("history_restore_preserves_keys_dimensions_MRU_age", history_words(), words);
    equal("history_snapshot_roundtrip", subject.save(), saved);
    const size_t tail = 260 + history_word(saved, 256); require(history_word(saved, tail) == 3, "history_record_count");
    std::vector<std::vector<u8>> malformed;
    for (auto [offset, value] : {std::pair{tail, 65535u}, {tail + 4, words[0] | 0x04000000u},
             {tail + 8, 0xffffffffu}, {tail + 8, 16385u}, {tail + 12, 0xffffffffu},
             {tail + 12, 16385u}, {tail + 16, 121u}, {tail + 20, words[0]}}) {
        auto bad = saved; history_word(bad, offset, value); rehash(bad); malformed.push_back(std::move(bad));
    }
    auto extra = saved; extra.insert(extra.end() - 8, 0); rehash(extra); malformed.push_back(std::move(extra));
    auto short_record = saved; short_record.erase(short_record.end() - 9); rehash(short_record); malformed.push_back(std::move(short_record));
    for (const auto& bad : malformed) {
        rejected("history_invalid_record_rejected_before_mutation", [&] { subject.load(bad); });
        equal("history_rejection_preserves_whole_session", subject.save(), saved);
    }
    g_texture_cache->IncAge(); auto aged = words; aged.resize(8); aged[3] = 1; aged[7] = 120;
    equal("history_expiration_119_to_120", history_words(), aged);
    g_texture_cache->IncAge(); aged.resize(4); aged[3] = 2;
    equal("history_expiration_removes_age120", history_words(), aged);
    subject.load(saved);
    g_texture_cache->GetTargetSize(history[1].bp, history[1].fbw, history[1].psm, 0, 0, false);
    auto touched = words; std::copy_n(words.begin() + 4, 4, touched.begin()); touched[3] = 0;
    std::copy_n(words.begin(), 4, touched.begin() + 4);
    equal("history_real_query_moves_MRU_and_resets_only_queried_age", history_words(), touched);
    const auto moved = subject.save(); subject.reset(); subject.load(moved);
    equal("history_snapshot_preserves_queried_MRU", history_words(), touched);
    auto legacy = saved; history_word(legacy, 8, 1); legacy.erase(legacy.begin() + tail, legacy.end() - 8); rehash(legacy);
    subject.load(legacy); require(g_texture_cache->GetTargetSizeHistory().empty(), "history_legacy_format1_has_no_inferred_hints");
    equal("history_legacy_format1_native_pixels", read(subject, 3), pixels);
    require(history_word(subject.save(), 8) == current_format, "history_legacy_upgrade_writes_current_format");
    target_history_draw_checks(subject);
}
