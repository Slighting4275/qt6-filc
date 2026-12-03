#include <algorithm>
#include <array>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <memory>

#include <jpeglib.h>
#include <libyuv/cpu_id.h>
#include <libyuv/mjpeg_decoder.h>

int main()
{
    constexpr int side = 16;
    constexpr uint8_t intensity = 125;
    jpeg_compress_struct compressor{};
    jpeg_error_mgr error{};
    compressor.err = jpeg_std_error(&error);
    jpeg_create_compress(&compressor);

    unsigned char *encoded = nullptr;
    unsigned long encodedSize = 0;
    jpeg_mem_dest(&compressor, &encoded, &encodedSize);
    compressor.image_width = side;
    compressor.image_height = side;
    compressor.input_components = 1;
    compressor.in_color_space = JCS_GRAYSCALE;
    jpeg_set_defaults(&compressor);
    jpeg_start_compress(&compressor, TRUE);
    std::array<JSAMPLE, side> pixels;
    pixels.fill(intensity);
    while (compressor.next_scanline < compressor.image_height) {
        auto *row = pixels.data();
        jpeg_write_scanlines(&compressor, &row, 1);
    }
    jpeg_finish_compress(&compressor);
    jpeg_destroy_compress(&compressor);
    const std::unique_ptr<unsigned char, decltype(&std::free)> frame(encoded, std::free);

    libyuv::MJpegDecoder decoder;
    std::array<uint8_t, side * side> plane{};
    uint8_t *output[] = {plane.data()};
    if (!decoder.LoadFrame(frame.get(), encodedSize) || decoder.GetWidth() != side
        || decoder.GetHeight() != side || decoder.GetNumComponents() != 1
        || decoder.GetColorSpace() != libyuv::MJpegDecoder::kColorSpaceGrayscale
        || decoder.GetComponentSize(0) != static_cast<int>(plane.size())
        || !decoder.DecodeToBuffers(output, side, side)
        || output[0] != plane.data() + plane.size()
        || !std::ranges::all_of(plane, [](uint8_t value) { return value == intensity; })) {
        std::fputs("libyuv MJPEG round trip failed\n", stderr);
        return 1;
    }
#if defined(__x86_64__) || defined(__i386__)
    const auto flags = libyuv::InitCpuFlags();
    if (flags != (libyuv::kCpuInitialized | libyuv::kCpuHasX86)) {
        std::fputs("Fil-C libyuv selected x86 assembly kernels\n", stderr);
        return 1;
    }
#endif
    std::puts("Fil-C libyuv and staged JPEG decoded 256 matching grayscale samples");
}
