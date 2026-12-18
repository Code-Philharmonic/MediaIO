// Copyright Timothée Troudart. All Rights Reserved.

#include "TestImages.hpp"
#include "PNGTestData.hpp"
#include "Codec/PNGCodec.hpp"

using namespace MediaIOTest;
using namespace MediaIOTest::PNGData;

namespace
{
    /**
     * Encodes an image with the PNG codec.
     */
    Array<uint8> EncodePNG(const MediaImage& InImage)
    {
        const PNGCodec Codec;

        Array<uint8> Data;

        REQUIRE(Codec.Encode(InImage, Data) == MediaCodecResult::Success);

        return Data;
    }

    /**
     * Checks whether an encoded PNG file holds a chunk.
     */
    bool HasChunk(const Array<uint8>& InData, const char* InType)
    {
        uint32 Length = 0;

        return FindChunk(InData.Data(), InData.Num(), InType, Length) != nullptr;
    }
}

TEST_CASE("MediaIO.Codec.PNG.Encode.ColorSpace", "[MediaIO][Codec][PNG]")
{
    SECTION("sRGB formats get an sRGB chunk")
    {
        const Array<uint8> Rgba = EncodePNG(MakeImage(4, 4, EPixelFormat::RGBA8_SRGB, MediaAlphaMode::Straight));
        const Array<uint8> Bgra = EncodePNG(MakeImage(4, 4, EPixelFormat::BGRA8_SRGB, MediaAlphaMode::Straight));

        REQUIRE(HasChunk(Rgba, "sRGB"));
        REQUIRE(HasChunk(Bgra, "sRGB"));
    }

    SECTION("Linear 8-bit formats get a gamma of 1.0")
    {
        const Array<uint8> Data = EncodePNG(MakeImage(4, 4, EPixelFormat::RGBA8_UNORM, MediaAlphaMode::Straight));

        uint32 Length = 0;

        const uint8* Gamma = FindChunk(Data.Data(), Data.Num(), "gAMA", Length);

        REQUIRE(Gamma != nullptr);
        REQUIRE(Length == 4);
        REQUIRE(ReadBigEndian32(Gamma) == 100000);
        REQUIRE(!HasChunk(Data, "sRGB"));
    }

    SECTION("Gray and 16-bit formats carry no color space")
    {
        const EPixelFormat Formats[] = { EPixelFormat::R8_UNORM, EPixelFormat::R16_UNORM, EPixelFormat::RGBA16_UNORM };

        for (const EPixelFormat Format : Formats)
        {
            CAPTURE(static_cast<uint32>(Format));

            const Array<uint8> Data = EncodePNG(MakeImage(4, 4, Format));

            REQUIRE(!HasChunk(Data, "sRGB"));
            REQUIRE(!HasChunk(Data, "gAMA"));
        }
    }

    SECTION("The color space survives a round trip")
    {
        const PNGCodec Codec;

        const EPixelFormat Formats[] = { EPixelFormat::RGBA8_UNORM, EPixelFormat::RGBA8_SRGB, EPixelFormat::BGRA8_UNORM, EPixelFormat::BGRA8_SRGB };
        const EPixelFormat Expected[] = { EPixelFormat::RGBA8_UNORM, EPixelFormat::RGBA8_SRGB, EPixelFormat::RGBA8_UNORM, EPixelFormat::RGBA8_SRGB };

        for (uint32 Index = 0; Index < 4; ++Index)
        {
            CAPTURE(Index);

            const Array<uint8> Data = EncodePNG(MakeImage(4, 4, Formats[Index], MediaAlphaMode::Straight));

            MediaImage Decoded;

            REQUIRE(Codec.Decode(Data.Data(), Data.Num(), Decoded) == MediaCodecResult::Success);
            REQUIRE(Decoded.GetPixelFormat() == Expected[Index]);
        }
    }
}

TEST_CASE("MediaIO.Codec.PNG.Encode.Depth16", "[MediaIO][Codec][PNG]")
{
    const PNGCodec Codec;

    SECTION("Gray byte order")
    {
        const uint32 Values[] = { 0x1234, 0x00FF, 0xFF00, 0x0000, 0xFFFF, 0x8001 };

        MediaImage Source(6, 1, EPixelFormat::R16_UNORM);

        REQUIRE(Source.Allocate());

        for (uint32 X = 0; X < 6; ++X)
        {
            Source.GetData()[X * 2u] = static_cast<uint8>(Values[X] & 0xFFu);
            Source.GetData()[X * 2u + 1u] = static_cast<uint8>(Values[X] >> 8);
        }

        const Array<uint8> Data = EncodePNG(Source);

        // The file is 16 bits deep, stored most significant byte first: the header says so and the pixels come back unchanged.
        uint32 Length = 0;

        const uint8* Header = FindChunk(Data.Data(), Data.Num(), "IHDR", Length);

        REQUIRE(Header != nullptr);
        REQUIRE(Header[8] == 16);

        MediaImage Decoded;

        REQUIRE(Codec.Decode(Data.Data(), Data.Num(), Decoded) == MediaCodecResult::Success);

        for (uint32 X = 0; X < 6; ++X)
        {
            REQUIRE(GetChannel16(Decoded, X, 0, 0) == Values[X]);
        }
    }

    SECTION("RGBA byte order")
    {
        MediaImage Source(2, 1, EPixelFormat::RGBA16_UNORM, MediaAlphaMode::Straight);

        REQUIRE(Source.Allocate());

        const uint32 Values[2][4] = { { 0x1234, 0x5678, 0x9ABC, 0xDEF0 }, { 0x0102, 0x0304, 0x0506, 0x0708 } };

        for (uint32 X = 0; X < 2; ++X)
        {
            for (uint32 Channel = 0; Channel < 4; ++Channel)
            {
                Source.GetData()[X * 8u + Channel * 2u] = static_cast<uint8>(Values[X][Channel] & 0xFFu);
                Source.GetData()[X * 8u + Channel * 2u + 1u] = static_cast<uint8>(Values[X][Channel] >> 8);
            }
        }

        const Array<uint8> Data = EncodePNG(Source);

        MediaImage Decoded;

        REQUIRE(Codec.Decode(Data.Data(), Data.Num(), Decoded) == MediaCodecResult::Success);

        for (uint32 X = 0; X < 2; ++X)
        {
            for (uint32 Channel = 0; Channel < 4; ++Channel)
            {
                REQUIRE(GetChannel16(Decoded, X, 0, Channel) == Values[X][Channel]);
            }
        }
    }
}
