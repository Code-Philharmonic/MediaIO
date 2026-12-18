// Copyright Timothée Troudart. All Rights Reserved.

#include "TestImages.hpp"
#include "PNGTestData.hpp"
#include "Codec/PNGCodec.hpp"
#include "../JPEG/JPEGTestData.hpp"

using namespace MediaIOTest;
using namespace MediaIOTest::PNGData;

namespace
{
    /**
     * Copies an embedded PNG file so that it can be damaged.
     */
    Array<uint8> CopyOf(const uint8* InData, SIZE_T InSize)
    {
        Array<uint8> Copy;

        Copy.Append(InData, InSize);

        return Copy;
    }
}

TEST_CASE("MediaIO.Codec.PNG.Corrupt.InvalidInput", "[MediaIO][Codec][PNG]")
{
    const PNGCodec Codec;

    MediaImage Image;

    SECTION("No data")
    {
        REQUIRE(Codec.Decode(nullptr, 0, Image) == MediaCodecResult::InvalidInput);
        REQUIRE(Codec.Decode(nullptr, 100, Image) == MediaCodecResult::InvalidInput);
        REQUIRE(Codec.Decode(PNGRGBA8, 0, Image) == MediaCodecResult::InvalidInput);
        REQUIRE(!Image.HasData());
    }

    SECTION("Not a PNG")
    {
        REQUIRE(Codec.Decode(JPEGData::JPEGColorBaseline, sizeof(JPEGData::JPEGColorBaseline), Image) == MediaCodecResult::InvalidData);
        REQUIRE(Codec.Decode(PNGRGBA8, 7, Image) == MediaCodecResult::InvalidData);
        REQUIRE(!Image.HasData());
    }

    SECTION("A damaged signature")
    {
        Array<uint8> Data = CopyOf(PNGRGBA8, sizeof(PNGRGBA8));

        Data[1] = static_cast<uint8>(Data[1] + 1);

        REQUIRE(Codec.Decode(Data.Data(), Data.Num(), Image) == MediaCodecResult::InvalidData);
        REQUIRE(!Image.HasData());
    }
}

TEST_CASE("MediaIO.Codec.PNG.Corrupt.Truncated", "[MediaIO][Codec][PNG]")
{
    const PNGCodec Codec;

    SECTION("Cut inside the headers")
    {
        const SIZE_T Sizes[] = { 8, 9, 12, 20, 33, 40 };

        for (const SIZE_T Size : Sizes)
        {
            CAPTURE(Size);

            MediaImage Image;

            REQUIRE(Codec.Decode(PNGRGBA8, Size, Image) != MediaCodecResult::Success);
            REQUIRE(!Image.HasData());
        }
    }

    SECTION("Cut inside the pixels")
    {
        MediaImage Image;

        REQUIRE(Codec.Decode(PNGRGBA8, sizeof(PNGRGBA8) / 2, Image) != MediaCodecResult::Success);
        REQUIRE(!Image.HasData());
    }

    SECTION("Cut inside the pixels of an interlaced image")
    {
        MediaImage Image;

        REQUIRE(Codec.Decode(PNGRGBA16Interlaced, sizeof(PNGRGBA16Interlaced) / 2, Image) != MediaCodecResult::Success);
        REQUIRE(!Image.HasData());
    }
}

TEST_CASE("MediaIO.Codec.PNG.Corrupt.Chunks", "[MediaIO][Codec][PNG]")
{
    const PNGCodec Codec;

    MediaImage Image;

    SECTION("A wrong checksum in the header chunk")
    {
        Array<uint8> Data = CopyOf(PNGRGBA8, sizeof(PNGRGBA8));

        // The header chunk starts after the 8-byte signature: length, type, 13 bytes of data, then the 4-byte checksum.
        Data[32] = static_cast<uint8>(Data[32] ^ 0xFFu);

        REQUIRE(Codec.Decode(Data.Data(), Data.Num(), Image) != MediaCodecResult::Success);
        REQUIRE(!Image.HasData());
    }

    SECTION("A damaged header chunk type")
    {
        Array<uint8> Data = CopyOf(PNGRGBA8, sizeof(PNGRGBA8));

        Data[12] = 'X';

        REQUIRE(Codec.Decode(Data.Data(), Data.Num(), Image) != MediaCodecResult::Success);
        REQUIRE(!Image.HasData());
    }

    SECTION("No image data")
    {
        REQUIRE(Codec.Decode(PNGNoImageData, sizeof(PNGNoImageData), Image) != MediaCodecResult::Success);
        REQUIRE(!Image.HasData());
    }

    SECTION("Zero dimensions")
    {
        Array<uint8> Data = CopyOf(PNGRGBA8, sizeof(PNGRGBA8));

        // Width zero, with a checksum that no longer matches: the decoder must reject the file either way.
        Data[16] = 0;
        Data[17] = 0;
        Data[18] = 0;
        Data[19] = 0;

        REQUIRE(Codec.Decode(Data.Data(), Data.Num(), Image) != MediaCodecResult::Success);
        REQUIRE(!Image.HasData());
    }
}

TEST_CASE("MediaIO.Codec.PNG.Corrupt.HugeDimensions", "[MediaIO][Codec][PNG]")
{
    const PNGCodec Codec;

    MediaImage Image;

    // The file declares an image of 100000 by 100000 pixels and holds no pixels. The decoder must fail instead of trusting the header.
    REQUIRE(Codec.Decode(PNGHugeDimensions, sizeof(PNGHugeDimensions), Image) != MediaCodecResult::Success);
    REQUIRE(!Image.HasData());
    REQUIRE(!Image.IsInitialized());
}
