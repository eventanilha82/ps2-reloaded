#include "ps2/fpu.hpp"
#include <cstdio>

int main() {
    struct Case { std::uint64_t input; std::uint32_t expected; };
    // Exact binary64 inputs: signed zero, even/odd ties, adjacent values,
    // exponent carry, EE minimum and extended-range saturation.
    constexpr Case cases[] = {
        {0x0000000000000000ull, 0x00000000u},
        {0x8000000000000000ull, 0x80000000u},
        {0x3FF0000000000000ull, 0x3F800000u},
        {0x3FF0000010000000ull, 0x3F800000u},
        {0x3FF0000010000001ull, 0x3F800001u},
        {0x3FF0000030000000ull, 0x3F800002u},
        {0xBFF0000010000000ull, 0xBF800000u},
        {0xBFF0000030000000ull, 0xBF800002u},
        {0x3FFFFFFFF0000000ull, 0x40000000u},
        {0x3810000000000000ull, 0x00800000u},
        {0x3800000000000000ull, 0x00000000u},
        {0xB800000000000000ull, 0x80000000u},
        {0x47FFFFFFE0000000ull, 0x7FFFFFFFu},
        {0x4800000000000000ull, 0x7FFFFFFFu},
        {0xC800000000000000ull, 0xFFFFFFFFu},
    };
    for (const auto &test : cases) {
        const auto actual = ps2::fp::from_double_nearest(std::bit_cast<double>(test.input));
        if (actual != test.expected) {
            std::printf("conversion: got %08X expected %08X\n", actual, test.expected);
            return 1;
        }
    }
    // Existing VU callers keep truncation; EE requests the new conversion.
    if (ps2::fp::div(0x3F800000u, 0x3FFFFFFFu).value != 0x3F000000u ||
        ps2::fp::div(0x3F800000u, 0x3FFFFFFFu, true).value != 0x3F000001u)
        return 1;
    if (ps2::fp::sqrt(0x3FFFFFFFu) != 0x3FB504F2u ||
        ps2::fp::sqrt(0x3FFFFFFFu, true) != 0x3FB504F3u)
        return 1;
    std::puts("15 conversion cases and DIV/SQRT VU/EE rounding separation passed");
}
