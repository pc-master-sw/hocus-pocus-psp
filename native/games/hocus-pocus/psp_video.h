#pragma once

#include <cstdint>

namespace hocus::psp {

inline constexpr int lcd_width = 480;
inline constexpr int lcd_height = 272;
inline constexpr int max_frame_width = 356;
inline constexpr int frame_height = 200;

struct Viewport {
    int x;
    int y;
    int width;
    int height;
};

// Match the desktop port's square-pixel view of the original framebuffer.
constexpr Viewport fit(int width) {
    const bool fill_height = width * lcd_height <= lcd_width * frame_height;
    const int out_width = fill_height ? width * lcd_height / frame_height : lcd_width;
    const int out_height = fill_height ? lcd_height : frame_height * lcd_width / width;
    return {(lcd_width - out_width) / 2, (lcd_height - out_height) / 2,
            out_width, out_height};
}

constexpr std::uint32_t gu_pixel(std::uint32_t rgb) {
    return 0xff000000u | ((rgb & 0x000000ffu) << 16) |
           (rgb & 0x0000ff00u) | ((rgb & 0x00ff0000u) >> 16);
}

} // namespace hocus::psp
