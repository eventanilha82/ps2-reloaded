// SPDX-License-Identifier: GPL-3.0-or-later
// Own cache inputs: coalescing must preserve the exact union, including
// dirty regions outside the target's currently valid rectangle.
void dirty_union_checks() {
    struct Pair {
        const char* name;
        std::array<int, 4> a, b;
        unsigned count;
    };
    const Pair inputs[]{
        {"vertical_gap", {20,60,21,64}, {20,66,21,70}, 2},
        {"horizontal_gap", {60,20,64,21}, {66,20,70,21}, 2},
        {"vertical_outside_gap", {20,70,21,74}, {20,80,21,84}, 2},
        {"horizontal_outside_gap", {70,20,74,21}, {80,20,84,21}, 2},
        {"vertical_touch", {20,60,21,64}, {20,64,21,68}, 1},
        {"horizontal_touch", {60,20,64,21}, {64,20,68,21}, 1},
        {"vertical_overlap", {20,60,21,66}, {20,64,21,70}, 1},
        {"horizontal_overlap", {60,20,66,21}, {64,20,70,21}, 1},
        {"contained", {18,58,24,72}, {20,60,21,64}, 1},
        {"outside_contained", {70,70,90,90}, {72,74,78,80}, 1},
        {"identical", {20,66,21,70}, {20,66,21,70}, 1},
        {"L_overlap", {20,60,26,64}, {24,62,28,70}, 2},
        {"diagonal", {60,60,64,64}, {66,66,70,70}, 2},
        {"inside_gap", {20,10,21,14}, {20,16,21,20}, 2},
    };
    UI ui;
    Subject subject(nullptr, 1);
    for (const auto& input : inputs) for (bool reverse : {false, true})
        for (unsigned valid_case = 0; valid_case < 3; ++valid_case) {
            subject.reset();
            GIFRegTEX0 tex{}; tex.TBW = 2; tex.PSM = PSMCT32;
            auto* target = GSTextureCache::Target::Create(tex, 64, 64, 1, GSTextureCache::RenderTarget, false);
            if (!target) throw std::runtime_error("Own dirty-union target allocation failed");
            target->m_valid = valid_case == 0 ? GSVector4i(0,0,64,64) :
                valid_case == 1 ? GSVector4i(8,8,56,56) : GSVector4i(0,0,32,32);
            target->m_drawn_since_read = target->m_valid;
            RGBAMask channels{}; channels._u32 = 15;
            const auto add = [&](const std::array<int,4>& r) {
                g_texture_cache->AddDirtyRectTarget(target, GSVector4i(r[0],r[1],r[2],r[3]), PSMCT32, 2, channels, false);
            };
            add(reverse ? input.b : input.a); add(reverse ? input.a : input.b);
            const std::string name = std::string("dirty_union_") + input.name +
                (reverse ? "_reversed_v" : "_forward_v") + std::to_string(valid_case);
            require(target->m_dirty.size() == input.count, (name + "_record_count").c_str());
            bool metadata = true;
            for (const auto& d : target->m_dirty)
                metadata &= d.psm == PSMCT32 && d.bw == 2 && d.rgba._u32 == 15 && !d.req_linear;
            require(metadata, (name + "_layout_and_channels").c_str());
            // Scalar membership in the two supplied half-open rectangles;
            // no GS geometry, clipping helper or union code is reused here.
            std::vector<u8> expected(96*96), actual(96*96);
            for (int y = 0; y < 96; ++y) for (int x = 0; x < 96; ++x) {
                const auto inside = [&](const std::array<int,4>& r) {
                    return x >= r[0] && x < r[2] && y >= r[1] && y < r[3];
                };
                expected[y*96+x] = inside(input.a) || inside(input.b);
                for (const auto& d : target->m_dirty)
                    actual[y*96+x] |= x >= d.r.x && x < d.r.z && y >= d.r.y && y < d.r.w;
            }
            equal((name + "_exact_owned_pixels").c_str(), actual, expected);
        }
}
