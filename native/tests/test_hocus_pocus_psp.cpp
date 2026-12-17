#include "audio.h"
#include "dat_archive.h"
#include "psp_video.h"

#include <algorithm>
#include <cassert>
#include <cstdint>
#include <stdexcept>
#include <vector>

int main() {
    using hocus::psp::fit;
    static_assert(fit(320).x == 22 && fit(320).y == 0);
    static_assert(fit(320).width == 435 && fit(320).height == 272);
    static_assert(fit(356).x == 0 && fit(356).y == 1);
    static_assert(fit(356).width == 480 && fit(356).height == 269);
    static_assert(hocus::psp::gu_pixel(0x00123456) == 0xff563412);

    try {
        hocus::DatArchive invalid(std::vector<std::uint8_t>{1, 2, 3});
        assert(false && "Malformed game archive was accepted");
    } catch (const std::runtime_error&) {
    }

    // A minimal unsigned 8-bit Creative Voice block at 8 kHz.
    constexpr char signature[] = "Creative Voice File";
    std::vector<std::uint8_t> voc(signature, signature + sizeof(signature) - 1);
    voc.insert(voc.end(), {0x1a, 26, 0, 0, 0, 0, 0,
                           1, 6, 0, 0, 131, 0, 64, 128, 192, 128, 0});
    const auto wav = hocus::decode_voc_to_wav(voc);
    assert(wav.size() == 48);
    assert(std::equal(wav.begin(), wav.begin() + 4, "RIFF"));
    assert(wav[24] == 0x40 && wav[25] == 0x1f);
    assert(wav[44] == 64 && wav[45] == 128 && wav[46] == 192 && wav[47] == 128);
}
