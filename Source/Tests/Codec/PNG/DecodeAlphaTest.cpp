// Copyright Timothée Troudart. All Rights Reserved.

#include "TestImages.hpp"
#include "PNGTestData.hpp"
#include "Codec/PNGCodec.hpp"

using namespace MediaIOTest;
using namespace MediaIOTest::PNGData;

TEST_CASE("MediaIO.Codec.PNG.Decode.Alpha.TransparencyChunk", "[MediaIO][Codec][PNG]")
{
    const PNGCodec Codec;

    MediaImage Image;

    SECTION("Gray color key")
    {
        REQUIRE(Codec.Decode(PNGGray8Trns, sizeof(PNGGray8Trns), Image) == MediaCodecResult::Success);

        REQUIRE(Image.GetPixelFormat() == EPixelFormat::RGBA8_SRGB);
        REQUIRE(Image.GetAlphaMode() == MediaAlphaMode::Straight);
        REQUIRE(Image.HasAlpha());

        const uint32 Key = Gray(0, 0, 8);

        uint32 TransparentCount = 0;

        for (uint32 Y = 0; Y < ColorHeight; ++Y)
        {
            for (uint32 X = 0; X < ColorWidth; ++X)
            {
                const uint8* Pixel = GetPixel(Image, X, Y);
                const uint32 Value = Gray(X, Y, 8);

                REQUIRE(Pixel[0] == Value);
                REQUIRE(Pixel[1] == Value);
                REQUIRE(Pixel[2] == Value);
                REQUIRE(Pixel[3] == (Value == Key ? 0 : 255));

                TransparentCount += Value == Key ? 1u : 0u;
            }
        }

        REQUIRE(TransparentCount >= 1);
    }

    SECTION("RGB color key")
    {
        REQUIRE(Codec.Decode(PNGRGB8Trns, sizeof(PNGRGB8Trns), Image) == MediaCodecResult::Success);

        REQUIRE(Image.GetPixelFormat() == EPixelFormat::RGBA8_SRGB);
        REQUIRE(Image.GetAlphaMode() == MediaAlphaMode::Straight);

        const uint8 KeyRed = Color8(1, 1, 0);
        const uint8 KeyGreen = Color8(1, 1, 1);
        const uint8 KeyBlue = Color8(1, 1, 2);

        uint32 TransparentCount = 0;

        for (uint32 Y = 0; Y < ColorHeight; ++Y)
        {
            for (uint32 X = 0; X < ColorWidth; ++X)
            {
                const uint8* Pixel = GetPixel(Image, X, Y);
                const bool bKey = Color8(X, Y, 0) == KeyRed && Color8(X, Y, 1) == KeyGreen && Color8(X, Y, 2) == KeyBlue;

                REQUIRE(Pixel[0] == Color8(X, Y, 0));
                REQUIRE(Pixel[1] == Color8(X, Y, 1));
                REQUIRE(Pixel[2] == Color8(X, Y, 2));
                REQUIRE(Pixel[3] == (bKey ? 0 : 255));

                TransparentCount += bKey ? 1u : 0u;
            }
        }

        REQUIRE(TransparentCount >= 1);
    }

    SECTION("Palette entries")
    {
        REQUIRE(Codec.Decode(PNGPalette8Trns, sizeof(PNGPalette8Trns), Image) == MediaCodecResult::Success);

        REQUIRE(Image.GetAlphaMode() == MediaAlphaMode::Straight);

        for (uint32 Y = 0; Y < ColorHeight; ++Y)
        {
            for (uint32 X = 0; X < ColorWidth; ++X)
            {
                REQUIRE(GetPixel(Image, X, Y)[3] == PaletteAlpha(PaletteIndex(X, Y)));
            }
        }
    }
}

TEST_CASE("MediaIO.Codec.PNG.Decode.Alpha.Mode", "[MediaIO][Codec][PNG]")
{
    const PNGCodec Codec;

    SECTION("Straight when the PNG can be transparent")
    {
        const uint8* const TransparentFiles[] = { PNGRGBA8, PNGRGBA16, PNGGrayAlpha8, PNGGrayAlpha16, PNGPalette8Trns, PNGGray8Trns, PNGRGB8Trns };
        const SIZE_T TransparentSizes[] = { sizeof(PNGRGBA8), sizeof(PNGRGBA16), sizeof(PNGGrayAlpha8), sizeof(PNGGrayAlpha16), sizeof(PNGPalette8Trns), sizeof(PNGGray8Trns), sizeof(PNGRGB8Trns) };

        for (uint32 Index = 0; Index < 7; ++Index)
        {
            CAPTURE(Index);

            MediaImage Image;

            REQUIRE(Codec.Decode(TransparentFiles[Index], TransparentSizes[Index], Image) == MediaCodecResult::Success);
            REQUIRE(Image.GetAlphaMode() == MediaAlphaMode::Straight);
            REQUIRE(Image.HasAlpha());
        }
    }

    SECTION("None when the PNG is opaque")
    {
        const uint8* const OpaqueFiles[] = { PNGGray1, PNGGray8, PNGGray16, PNGRGB8, PNGRGB16, PNGPalette2, PNGPalette8 };
        const SIZE_T OpaqueSizes[] = { sizeof(PNGGray1), sizeof(PNGGray8), sizeof(PNGGray16), sizeof(PNGRGB8), sizeof(PNGRGB16), sizeof(PNGPalette2), sizeof(PNGPalette8) };

        for (uint32 Index = 0; Index < 7; ++Index)
        {
            CAPTURE(Index);

            MediaImage Image;

            REQUIRE(Codec.Decode(OpaqueFiles[Index], OpaqueSizes[Index], Image) == MediaCodecResult::Success);
            REQUIRE(Image.GetAlphaMode() == MediaAlphaMode::None);
            REQUIRE(!Image.HasAlpha());
        }
    }
}
