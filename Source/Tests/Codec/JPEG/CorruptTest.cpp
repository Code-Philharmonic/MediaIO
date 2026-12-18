// Copyright Timothée Troudart. All Rights Reserved.

#include "TestImages.hpp"
#include "JPEGTestData.hpp"
#include "Codec/JPEGCodec.hpp"
#include "../PNG/PNGTestData.hpp"

using namespace MediaIOTest;
using namespace MediaIOTest::JPEGData;

namespace
{
    /**
     * Copies an embedded JPEG file so that it can be damaged.
     */
    Array<uint8> CopyOf(const uint8* InData, SIZE_T InSize)
    {
        Array<uint8> Copy;

        Copy.Append(InData, InSize);

        return Copy;
    }
}

TEST_CASE("MediaIO.Codec.JPEG.Corrupt.InvalidInput", "[MediaIO][Codec][JPEG]")
{
    const JPEGCodec Codec;

    MediaImage Image;

    SECTION("No data")
    {
        REQUIRE(Codec.Decode(nullptr, 0, Image) == MediaCodecResult::InvalidInput);
        REQUIRE(Codec.Decode(nullptr, 100, Image) == MediaCodecResult::InvalidInput);
        REQUIRE(Codec.Decode(JPEGColorBaseline, 0, Image) == MediaCodecResult::InvalidInput);
        REQUIRE(!Image.HasData());
    }

    SECTION("Not a JPEG")
    {
        REQUIRE(Codec.Decode(PNGData::PNGRGBA8, sizeof(PNGData::PNGRGBA8), Image) == MediaCodecResult::InvalidData);
        REQUIRE(Codec.Decode(JPEGColorBaseline, 1, Image) == MediaCodecResult::InvalidData);
        REQUIRE(!Image.HasData());
    }

    SECTION("A damaged signature")
    {
        Array<uint8> Data = CopyOf(JPEGColorBaseline, sizeof(JPEGColorBaseline));

        Data[0] = 0x00;

        REQUIRE(Codec.Decode(Data.Data(), Data.Num(), Image) == MediaCodecResult::InvalidData);
        REQUIRE(!Image.HasData());
    }
}

TEST_CASE("MediaIO.Codec.JPEG.Corrupt.Truncated", "[MediaIO][Codec][JPEG]")
{
    const JPEGCodec Codec;

    SECTION("Cut inside the headers")
    {
        const SIZE_T Sizes[] = { 2, 3, 4, 20, 100, 300 };

        for (const SIZE_T Size : Sizes)
        {
            CAPTURE(Size);

            MediaImage Image;

            REQUIRE(Codec.Decode(JPEGGradient, Size, Image) != MediaCodecResult::Success);
            REQUIRE(!Image.HasData());
        }
    }

    SECTION("Cut inside the pixels")
    {
        MediaImage Image;

        const SIZE_T Size = GradientScanOffset + (sizeof(JPEGGradient) - GradientScanOffset) / 2;

        REQUIRE(Codec.Decode(JPEGGradient, Size, Image) != MediaCodecResult::Success);
        REQUIRE(!Image.HasData());
    }

    SECTION("Cut inside the pixels of a progressive image")
    {
        MediaImage Image;

        REQUIRE(Codec.Decode(JPEGColorProgressive, sizeof(JPEGColorProgressive) * 3 / 4, Image) != MediaCodecResult::Success);
        REQUIRE(!Image.HasData());
    }
}

TEST_CASE("MediaIO.Codec.JPEG.Corrupt.Data", "[MediaIO][Codec][JPEG]")
{
    const JPEGCodec Codec;

    MediaImage Image;

    SECTION("An unsupported frame type")
    {
        Array<uint8> Data = CopyOf(JPEGGradient, sizeof(JPEGGradient));

        // Turn the baseline frame marker (FF C0) into a lossless frame marker (FF C3), which libjpeg does not decode.
        bool bFound = false;

        for (SIZE_T Index = 0; Index + 1 < Data.Num(); ++Index)
        {
            if (Data[Index] == 0xFF && Data[Index + 1] == 0xC0)
            {
                Data[Index + 1] = 0xC3;
                bFound = true;

                break;
            }
        }

        REQUIRE(bFound);
        REQUIRE(Codec.Decode(Data.Data(), Data.Num(), Image) != MediaCodecResult::Success);
        REQUIRE(!Image.HasData());
    }

    SECTION("Only a signature")
    {
        const uint8 Data[] = { 0xFF, 0xD8 };

        REQUIRE(Codec.Decode(Data, sizeof(Data), Image) != MediaCodecResult::Success);
        REQUIRE(!Image.HasData());
    }

    SECTION("Markers without content")
    {
        const uint8 Data[] = { 0xFF, 0xD8, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF };

        REQUIRE(Codec.Decode(Data, sizeof(Data), Image) != MediaCodecResult::Success);
        REQUIRE(!Image.HasData());
    }

    SECTION("A start of scan marker without frame")
    {
        const uint8 Data[] = { 0xFF, 0xD8, 0xFF, 0xDA, 0x00, 0x08, 0x01, 0x01, 0x00, 0x00, 0x3F, 0x00, 0xFF, 0xD9 };

        REQUIRE(Codec.Decode(Data, sizeof(Data), Image) != MediaCodecResult::Success);
        REQUIRE(!Image.HasData());
    }
}
