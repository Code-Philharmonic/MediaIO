// Copyright Timothée Troudart. All Rights Reserved.

#include "TestImages.hpp"
#include "PNGTestData.hpp"
#include "Codec/PNGCodec.hpp"

using namespace MediaIOTest;
using namespace MediaIOTest::PNGData;

TEST_CASE("MediaIO.Codec.PNG.Interlace.Adam7", "[MediaIO][Codec][PNG]")
{
    const PNGCodec Codec;

    MediaImage Image;

    SECTION("Gray 8 bits")
    {
        REQUIRE(Codec.Decode(PNGGray8Interlaced, sizeof(PNGGray8Interlaced), Image) == MediaCodecResult::Success);

        REQUIRE(Image.GetWidth() == InterlacedWidth);
        REQUIRE(Image.GetHeight() == InterlacedHeight);
        REQUIRE(Image.GetPixelFormat() == EPixelFormat::R8_UNORM);

        for (uint32 Y = 0; Y < InterlacedHeight; ++Y)
        {
            for (uint32 X = 0; X < InterlacedWidth; ++X)
            {
                REQUIRE(GetPixel(Image, X, Y)[0] == Gray(X, Y, 8));
            }
        }
    }

    SECTION("RGB 8 bits")
    {
        REQUIRE(Codec.Decode(PNGRGB8Interlaced, sizeof(PNGRGB8Interlaced), Image) == MediaCodecResult::Success);

        REQUIRE(Image.GetPixelFormat() == EPixelFormat::RGBA8_SRGB);
        REQUIRE(Image.GetAlphaMode() == MediaAlphaMode::None);

        for (uint32 Y = 0; Y < InterlacedHeight; ++Y)
        {
            for (uint32 X = 0; X < InterlacedWidth; ++X)
            {
                const uint8* Pixel = GetPixel(Image, X, Y);

                REQUIRE(Pixel[0] == Color8(X, Y, 0));
                REQUIRE(Pixel[1] == Color8(X, Y, 1));
                REQUIRE(Pixel[2] == Color8(X, Y, 2));
                REQUIRE(Pixel[3] == 255);
            }
        }
    }

    SECTION("RGBA 8 bits")
    {
        REQUIRE(Codec.Decode(PNGRGBA8Interlaced, sizeof(PNGRGBA8Interlaced), Image) == MediaCodecResult::Success);

        REQUIRE(Image.GetPixelFormat() == EPixelFormat::RGBA8_SRGB);
        REQUIRE(Image.GetAlphaMode() == MediaAlphaMode::Straight);

        for (uint32 Y = 0; Y < InterlacedHeight; ++Y)
        {
            for (uint32 X = 0; X < InterlacedWidth; ++X)
            {
                const uint8* Pixel = GetPixel(Image, X, Y);

                REQUIRE(Pixel[0] == Color8(X, Y, 0));
                REQUIRE(Pixel[1] == Color8(X, Y, 1));
                REQUIRE(Pixel[2] == Color8(X, Y, 2));
                REQUIRE(Pixel[3] == Alpha8(X, Y));
            }
        }
    }

    SECTION("RGBA 16 bits")
    {
        REQUIRE(Codec.Decode(PNGRGBA16Interlaced, sizeof(PNGRGBA16Interlaced), Image) == MediaCodecResult::Success);

        REQUIRE(Image.GetPixelFormat() == EPixelFormat::RGBA16_UNORM);

        for (uint32 Y = 0; Y < InterlacedHeight; ++Y)
        {
            for (uint32 X = 0; X < InterlacedWidth; ++X)
            {
                REQUIRE(GetChannel16(Image, X, Y, 0) == Color16(X, Y, 0));
                REQUIRE(GetChannel16(Image, X, Y, 1) == Color16(X, Y, 1));
                REQUIRE(GetChannel16(Image, X, Y, 2) == Color16(X, Y, 2));
                REQUIRE(GetChannel16(Image, X, Y, 3) == Alpha16(X, Y));
            }
        }
    }

    SECTION("Palette 4 bits")
    {
        REQUIRE(Codec.Decode(PNGPalette4Interlaced, sizeof(PNGPalette4Interlaced), Image) == MediaCodecResult::Success);

        for (uint32 Y = 0; Y < InterlacedHeight; ++Y)
        {
            for (uint32 X = 0; X < InterlacedWidth; ++X)
            {
                const uint32 Index = PaletteIndex(X, Y);
                const uint8* Pixel = GetPixel(Image, X, Y);

                REQUIRE(Pixel[0] == PaletteColor(Index, 0));
                REQUIRE(Pixel[1] == PaletteColor(Index, 1));
                REQUIRE(Pixel[2] == PaletteColor(Index, 2));
                REQUIRE(Pixel[3] == 255);
            }
        }
    }
}

TEST_CASE("MediaIO.Codec.PNG.Interlace.SameAsSequential", "[MediaIO][Codec][PNG]")
{
    const PNGCodec Codec;

    MediaImage Interlaced;
    MediaImage Sequential;

    REQUIRE(Codec.Decode(PNGRGBA8Interlaced, sizeof(PNGRGBA8Interlaced), Interlaced) == MediaCodecResult::Success);
    REQUIRE(Codec.Decode(PNGRGBA8Sequential, sizeof(PNGRGBA8Sequential), Sequential) == MediaCodecResult::Success);

    REQUIRE(PixelsEqual(Interlaced, Sequential));
}
