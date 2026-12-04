#include <ccap_convert_c.h>

#include <cstdint>
#include <fstream>
#include <vector>

int main()
{
    if (!ccap_convert_has_avx2()) {
        std::ofstream marker("ccap_avx2_skipped.txt", std::ios::trunc);
        marker << "AVX2 is not available on this CPU\n";
        return 0;
    }
    if (!ccap_convert_set_backend(CCAP_CONVERT_BACKEND_AVX2)) {
        return 2;
    }

    constexpr int width = 64;
    constexpr int height = 32;
    constexpr int rgbaStride = width * 4;
    constexpr int rgbStride = width * 3;

    std::vector<uint8_t> rgba(rgbaStride * height);
    std::vector<uint8_t> bgr(rgbStride * height);
    for (int i = 0; i < width * height; ++i) {
        rgba[i * 4 + 0] = static_cast<uint8_t>(i);
        rgba[i * 4 + 1] = 64;
        rgba[i * 4 + 2] = 255;
        rgba[i * 4 + 3] = 255;
    }
    ccap_convert_rgba_to_bgr(rgba.data(), rgbaStride, bgr.data(), rgbStride, width, height);
    if (bgr[0] != 255 || bgr[1] != 64 || bgr[2] != 0) {
        return 3;
    }

    std::vector<uint8_t> y(static_cast<size_t>(width) * height, 100);
    std::vector<uint8_t> uv(static_cast<size_t>(width) * (height / 2), 128);
    std::vector<uint8_t> nv12Bgr(rgbStride * height);
    ccap_convert_nv12_to_bgr24(
        y.data(), width, uv.data(), width, nv12Bgr.data(), rgbStride,
        width, height, CCAP_CONVERT_FLAG_DEFAULT);

    std::ofstream marker("ccap_avx2_ok.txt", std::ios::trunc);
    if (!marker) {
        return 4;
    }
    marker << "CCAP AVX2 conversion passed with MinGW-w64 GCC 8.1.0\n";
    return 0;
}
