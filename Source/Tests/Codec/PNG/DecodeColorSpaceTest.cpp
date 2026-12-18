// Copyright Timothée Troudart. All Rights Reserved.

#include "TestImages.hpp"
#include "PNGTestData.hpp"
#include "Codec/PNGCodec.hpp"

using namespace MediaIOTest;
using namespace MediaIOTest::PNGData;

namespace
{
    /**
     * Decodes an embedded PNG file and checks that the pixels are the Color8 formula, whatever the color space.
     */
    template<SIZE_T Size>
    EPixelFormat DecodeColorSpaceImage(const uint8 (&InData)[Size])
    {
        const PNGCodec Codec;

        MediaImage Image;

        if (Codec.Decode(InData, Size, Image) != MediaCodecResult::Success)
        {
            return EPixelFormat::Unknown;
        }

        for (uint32 Y = 0; Y < ColorSpaceSize; ++Y)
        {
            for (uint32 X = 0; X < ColorSpaceSize; ++X)
            {
                const uint8* Pixel = GetPixel(Image, X, Y);

                if (Pixel[0] != Color8(X, Y, 0) || Pixel[1] != Color8(X, Y, 1) || Pixel[2] != Color8(X, Y, 2) || Pixel[3] != 255)
                {
                    return EPixelFormat::Unknown;
                }
            }
        }

        return Image.GetPixelFormat();
    }
}

TEST_CASE("MediaIO.Codec.PNG.Decode.ColorSpace", "[MediaIO][Codec][PNG]")
{
    SECTION("No color information is sRGB")
    {
        REQUIRE(DecodeColorSpaceImage(PNGColorNoInfo) == EPixelFormat::RGBA8_SRGB);
    }

    SECTION("A gamma of 1.0 is linear")
    {
        REQUIRE(DecodeColorSpaceImage(PNGColorGammaLinear) == EPixelFormat::RGBA8_UNORM);
    }

    SECTION("An sRGB chunk is sRGB")
    {
        REQUIRE(DecodeColorSpaceImage(PNGColorSRGBChunk) == EPixelFormat::RGBA8_SRGB);
    }

    SECTION("The usual sRGB gamma is sRGB")
    {
        REQUIRE(DecodeColorSpaceImage(PNGColorGammaSRGBCurve) == EPixelFormat::RGBA8_SRGB);
    }

    SECTION("An sRGB chunk wins over a linear gamma")
    {
        REQUIRE(DecodeColorSpaceImage(PNGColorGammaAndSRGB) == EPixelFormat::RGBA8_SRGB);
    }

    SECTION("Alpha does not change the color space")
    {
        const PNGCodec Codec;

        MediaImage Image;

        REQUIRE(Codec.Decode(PNGRGBA8, sizeof(PNGRGBA8), Image) == MediaCodecResult::Success);
        REQUIRE(Image.GetPixelFormat() == EPixelFormat::RGBA8_SRGB);
    }
}
