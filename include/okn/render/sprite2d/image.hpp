#pragma once

// RGBA8 image + a dependency-free 24-bit BMP writer. Used as both the software
// render target and as a CPU texture source for the 2D sprite path.

#include <cstdint>
#include <vector>
#include <string>
#include <fstream>

namespace okn::render::sprite2d {

struct Rgba8 {
    std::uint8_t r = 0;
    std::uint8_t g = 0;
    std::uint8_t b = 0;
    std::uint8_t a = 255;
};

[[nodiscard]] constexpr auto rgba(std::uint8_t r, std::uint8_t g, std::uint8_t b,
                                  std::uint8_t a = 255) noexcept -> Rgba8 {
    return {r, g, b, a};
}

class Image {
public:
    Image() = default;
    Image(int w, int h, Rgba8 fill = {0, 0, 0, 255})
        : width_(w), height_(h),
          pixels_(static_cast<std::size_t>(w) * static_cast<std::size_t>(h), fill) {}

    [[nodiscard]] auto width() const noexcept -> int { return width_; }
    [[nodiscard]] auto height() const noexcept -> int { return height_; }
    [[nodiscard]] auto in_bounds(int x, int y) const noexcept -> bool {
        return x >= 0 && y >= 0 && x < width_ && y < height_;
    }
    [[nodiscard]] auto at(int x, int y) const noexcept -> Rgba8 {
        return pixels_[index(x, y)];
    }
    void set(int x, int y, Rgba8 c) noexcept {
        if (in_bounds(x, y)) { pixels_[index(x, y)] = c; }
    }
    [[nodiscard]] auto pixels() const noexcept -> const std::vector<Rgba8>& { return pixels_; }

    // 24-bit, bottom-up BMP. Returns false on file error.
    [[nodiscard]] auto save_bmp(const std::string& path) const -> bool {
        std::ofstream out(path, std::ios::binary);
        if (!out) { return false; }

        const int row_bytes = width_ * 3;
        const int pad = (4 - (row_bytes % 4)) % 4;
        const std::uint32_t pixel_bytes =
            static_cast<std::uint32_t>((row_bytes + pad) * height_);
        const std::uint32_t file_size = 14u + 40u + pixel_bytes;

        auto put_u16 = [&](std::uint16_t v) {
            const std::uint8_t b[2] = {static_cast<std::uint8_t>(v & 0xFF),
                                       static_cast<std::uint8_t>((v >> 8) & 0xFF)};
            out.write(reinterpret_cast<const char*>(b), 2);
        };
        auto put_u32 = [&](std::uint32_t v) {
            const std::uint8_t b[4] = {static_cast<std::uint8_t>(v & 0xFF),
                                       static_cast<std::uint8_t>((v >> 8) & 0xFF),
                                       static_cast<std::uint8_t>((v >> 16) & 0xFF),
                                       static_cast<std::uint8_t>((v >> 24) & 0xFF)};
            out.write(reinterpret_cast<const char*>(b), 4);
        };

        // BITMAPFILEHEADER
        out.put('B'); out.put('M');
        put_u32(file_size);
        put_u16(0); put_u16(0);
        put_u32(14u + 40u);                 // pixel data offset
        // BITMAPINFOHEADER
        put_u32(40u);
        put_u32(static_cast<std::uint32_t>(width_));
        put_u32(static_cast<std::uint32_t>(height_));
        put_u16(1);                          // planes
        put_u16(24);                         // bpp
        put_u32(0);                          // BI_RGB
        put_u32(pixel_bytes);
        put_u32(2835); put_u32(2835);        // ~72 DPI
        put_u32(0); put_u32(0);

        const char zero[3] = {0, 0, 0};
        for (int y = height_ - 1; y >= 0; --y) {     // bottom-up
            for (int x = 0; x < width_; ++x) {
                const Rgba8 c = at(x, y);
                const char bgr[3] = {static_cast<char>(c.b),
                                     static_cast<char>(c.g),
                                     static_cast<char>(c.r)};
                out.write(bgr, 3);
            }
            if (pad) { out.write(zero, pad); }
        }
        return static_cast<bool>(out);
    }

private:
    [[nodiscard]] auto index(int x, int y) const noexcept -> std::size_t {
        return static_cast<std::size_t>(y) * static_cast<std::size_t>(width_)
             + static_cast<std::size_t>(x);
    }
    int width_ = 0;
    int height_ = 0;
    std::vector<Rgba8> pixels_;
};

} // namespace okn::render::sprite2d
