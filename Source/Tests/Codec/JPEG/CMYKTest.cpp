// Copyright Timothée Troudart. All Rights Reserved.

#include "TestImages.hpp"
#include "JPEGTestData.hpp"
#include "Codec/JPEGCodec.hpp"

using namespace MediaIOTest;
using namespace MediaIOTest::JPEGData;

namespace
{
    /** Largest difference JPEG compression may introduce on the solid colors of the test files. */
    constexpr uint32 Tolerance = 6;

    /**
     * Decodes an embedded CMYK JPEG file and checks that every pixel is the given color, with an opaque alpha.
     */
    template<SIZE_T Size>
    bool DecodesToColor(const uint8 (&InData)[Size], uint8 InRed, uint8 InGreen, uint8 InBlue)
    {
        const JPEGCodec Codec;

        MediaImage Image;

        if (Codec.Decode(InData, Size, Image) != MediaCodecResult::Success)
        {
            return false;
        }

        if (Image.GetWidth() != SolidSize || Image.GetHeight() != SolidSize || Image.GetPixelFormat() != EPixelFormat::RGBA8_SRGB || Image.GetAlphaMode() != MediaAlphaMode::None)
        {
            return false;
        }

        const uint8 Expected[4] = { InRed, InGreen, InBlue, 255 };

        for (uint32 Y = 0; Y < SolidSize; ++Y)
        {
            for (uint32 X = 0; X < SolidSize; ++X)
            {
                if (!PixelNear(Image, X, Y, Expected, Tolerance))
                {
                    return false;
                }
            }
        }

        return true;
    }
}

TEST_CASE("MediaIO.Codec.JPEG.CMYK", "[MediaIO][Codec][JPEG]")
{
    // The files are Adobe CMYK JPEGs, which store inverted values, as the files written by Photoshop do.
    SECTION("No ink is white")
    {
        REQUIRE(DecodesToColor(JPEGCMYKWhite, 255, 255, 255));
    }

    SECTION("Cyan ink removes red")
    {
        REQUIRE(DecodesToColor(JPEGCMYKCyan, 0, 255, 255));
    }

    SECTION("Black ink is black")
    {
        REQUIRE(DecodesToColor(JPEGCMYKBlack, 0, 0, 0));
    }
}
