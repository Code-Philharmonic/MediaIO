// Copyright Timothée Troudart. All Rights Reserved.

#include "TestImages.hpp"
#include "Codec/JPEGCodec.hpp"
#include "Codec/PNGCodec.hpp"
#include "JPEG/JPEGTestData.hpp"
#include "PNG/PNGTestData.hpp"

using namespace MediaIOTest;

namespace
{
    /** Largest difference JPEG compression may introduce on the smooth gradients of these tests. */
    constexpr uint32 JPEGTolerance = 16;

    /**
     * Encodes an image with the PNG codec and decodes the result.
     */
    MediaCodecResult PNGRoundTrip(const MediaImage& InImage, MediaImage& OutDecoded)
    {
        const PNGCodec Codec;

        Array<uint8> Data;

        const MediaCodecResult EncodeResult = Codec.Encode(InImage, Data);

        if (EncodeResult != MediaCodecResult::Success)
        {
            return EncodeResult;
        }

        return Codec.Decode(Data.Data(), Data.Num(), OutDecoded);
    }

    /**
     * Encodes an image with the JPEG codec and decodes the result.
     */
    MediaCodecResult JPEGRoundTrip(const MediaImage& InImage, MediaImage& OutDecoded)
    {
        const JPEGCodec Codec;

        Array<uint8> Data;

        const MediaCodecResult EncodeResult = Codec.Encode(InImage, Data);

        if (EncodeResult != MediaCodecResult::Success)
        {
            return EncodeResult;
        }

        return Codec.Decode(Data.Data(), Data.Num(), OutDecoded);
    }
}

TEST_CASE("MediaIO.Codec.RoundTrip.PNG.Formats", "[MediaIO][Codec][RoundTrip]")
{
    for (const EPixelFormat Format : PNGFormats)
    {
        const MediaAlphaMode AlphaModes[] = { MediaAlphaMode::None, MediaAlphaMode::Straight };
        const uint32 AlphaModeCount = GetPixelSize(Format) >= 4 ? 2u : 1u;

        for (uint32 AlphaIndex = 0; AlphaIndex < AlphaModeCount; ++AlphaIndex)
        {
            CAPTURE(static_cast<uint32>(Format), AlphaIndex);

            const MediaImage Source = MakeImage(23, 17, Format, AlphaModes[AlphaIndex], 9);

            MediaImage Decoded;

            REQUIRE(PNGRoundTrip(Source, Decoded) == MediaCodecResult::Success);
            REQUIRE(PixelsEqual(Decoded, MakePNGReference(Source)));
        }
    }
}

TEST_CASE("MediaIO.Codec.RoundTrip.PNG.Sizes", "[MediaIO][Codec][RoundTrip]")
{
    const uint32 Sizes[][2] = { { 1, 1 }, { 2, 3 }, { 17, 31 }, { 64, 1 }, { 1, 64 }, { 256, 256 } };

    for (const uint32 (&Size)[2] : Sizes)
    {
        CAPTURE(Size[0], Size[1]);

        const MediaImage Rgba8 = MakeImage(Size[0], Size[1], EPixelFormat::RGBA8_SRGB, MediaAlphaMode::Straight, 2);
        const MediaImage Gray16 = MakeImage(Size[0], Size[1], EPixelFormat::R16_UNORM, MediaAlphaMode::None, 3);
        const MediaImage Rgba16 = MakeImage(Size[0], Size[1], EPixelFormat::RGBA16_UNORM, MediaAlphaMode::Straight, 4);

        MediaImage Decoded;

        REQUIRE(PNGRoundTrip(Rgba8, Decoded) == MediaCodecResult::Success);
        REQUIRE(PixelsEqual(Decoded, MakePNGReference(Rgba8)));

        REQUIRE(PNGRoundTrip(Gray16, Decoded) == MediaCodecResult::Success);
        REQUIRE(PixelsEqual(Decoded, MakePNGReference(Gray16)));

        REQUIRE(PNGRoundTrip(Rgba16, Decoded) == MediaCodecResult::Success);
        REQUIRE(PixelsEqual(Decoded, MakePNGReference(Rgba16)));
    }
}

TEST_CASE("MediaIO.Codec.RoundTrip.PNG.Alpha", "[MediaIO][Codec][RoundTrip]")
{
    SECTION("Transparent pixels keep their color")
    {
        MediaImage Source(4, 1, EPixelFormat::RGBA8_UNORM, MediaAlphaMode::Straight);

        REQUIRE(Source.Allocate());

        const uint8 Pixels[4][4] = { { 10, 20, 30, 0 }, { 200, 100, 50, 255 }, { 1, 2, 3, 1 }, { 255, 255, 255, 128 } };

        for (uint32 X = 0; X < 4; ++X)
        {
            for (uint32 Channel = 0; Channel < 4; ++Channel)
            {
                Source.GetData()[X * 4u + Channel] = Pixels[X][Channel];
            }
        }

        MediaImage Decoded;

        REQUIRE(PNGRoundTrip(Source, Decoded) == MediaCodecResult::Success);
        REQUIRE(Decoded.GetAlphaMode() == MediaAlphaMode::Straight);
        REQUIRE(PixelsEqual(Decoded, Source));
    }

    SECTION("Opaque images stay opaque")
    {
        const MediaImage Source = MakeImage(8, 8, EPixelFormat::RGBA8_SRGB, MediaAlphaMode::None, 5);

        MediaImage Decoded;

        REQUIRE(PNGRoundTrip(Source, Decoded) == MediaCodecResult::Success);
        REQUIRE(Decoded.GetAlphaMode() == MediaAlphaMode::None);
        REQUIRE(PixelsEqual(Decoded, Source));
    }
}

TEST_CASE("MediaIO.Codec.RoundTrip.PNG.Stability", "[MediaIO][Codec][RoundTrip]")
{
    const PNGCodec Codec;

    const MediaImage Source = MakeImage(31, 19, EPixelFormat::RGBA8_SRGB, MediaAlphaMode::Straight, 8);

    Array<uint8> FirstFile;

    REQUIRE(Codec.Encode(Source, FirstFile) == MediaCodecResult::Success);

    MediaImage Decoded;

    REQUIRE(Codec.Decode(FirstFile.Data(), FirstFile.Num(), Decoded) == MediaCodecResult::Success);

    Array<uint8> SecondFile;

    REQUIRE(Codec.Encode(Decoded, SecondFile) == MediaCodecResult::Success);

    // Writing the decoded image again gives the very same file.
    REQUIRE(FirstFile.Num() == SecondFile.Num());
    REQUIRE(Memory::Memcompare(FirstFile.Data(), SecondFile.Data(), FirstFile.Num()) == 0);
}

TEST_CASE("MediaIO.Codec.RoundTrip.JPEG", "[MediaIO][Codec][RoundTrip]")
{
    SECTION("Close to the original")
    {
        const EPixelFormat Formats[] = { EPixelFormat::RGBA8_SRGB, EPixelFormat::RGBA8_UNORM, EPixelFormat::BGRA8_SRGB, EPixelFormat::BGRA8_UNORM };

        const MediaImage Reference = MakeGradientImage(48, 40, EPixelFormat::RGBA8_SRGB);

        for (const EPixelFormat Format : Formats)
        {
            CAPTURE(static_cast<uint32>(Format));

            const MediaImage Source = MakeGradientImage(48, 40, Format);

            MediaImage Decoded;

            REQUIRE(JPEGRoundTrip(Source, Decoded) == MediaCodecResult::Success);
            REQUIRE(MaxChannelDifference(Decoded, Reference) <= JPEGTolerance);
        }
    }

    SECTION("Two generations stay close to the original")
    {
        const MediaImage Reference = MakeGradientImage(48, 40, EPixelFormat::RGBA8_SRGB);

        MediaImage FirstGeneration;
        MediaImage SecondGeneration;

        REQUIRE(JPEGRoundTrip(Reference, FirstGeneration) == MediaCodecResult::Success);
        REQUIRE(JPEGRoundTrip(FirstGeneration, SecondGeneration) == MediaCodecResult::Success);

        REQUIRE(MaxChannelDifference(SecondGeneration, Reference) <= JPEGTolerance * 2);
    }
}

TEST_CASE("MediaIO.Codec.RoundTrip.Convert", "[MediaIO][Codec][RoundTrip]")
{
    const PNGCodec Png;
    const JPEGCodec Jpeg;

    SECTION("JPEG to PNG is lossless")
    {
        MediaImage FromJpeg;

        REQUIRE(Jpeg.Decode(JPEGData::JPEGGradient, sizeof(JPEGData::JPEGGradient), FromJpeg) == MediaCodecResult::Success);

        MediaImage FromPng;

        REQUIRE(PNGRoundTrip(FromJpeg, FromPng) == MediaCodecResult::Success);
        REQUIRE(PixelsEqual(FromPng, FromJpeg));
    }

    SECTION("PNG to JPEG keeps the size")
    {
        MediaImage FromPng;

        REQUIRE(Png.Decode(PNGData::PNGRGBA8, sizeof(PNGData::PNGRGBA8), FromPng) == MediaCodecResult::Success);

        MediaImage FromJpeg;

        REQUIRE(JPEGRoundTrip(FromPng, FromJpeg) == MediaCodecResult::Success);
        REQUIRE(FromJpeg.GetWidth() == PNGData::ColorWidth);
        REQUIRE(FromJpeg.GetHeight() == PNGData::ColorHeight);
    }

    SECTION("The image keeps the format of its last codec")
    {
        MediaImage Image;

        REQUIRE(Png.Decode(PNGData::PNGRGBA8, sizeof(PNGData::PNGRGBA8), Image) == MediaCodecResult::Success);
        REQUIRE(Image.GetFormat() == Png.GetFormatId());

        REQUIRE(Jpeg.Decode(JPEGData::JPEGGradient, sizeof(JPEGData::JPEGGradient), Image) == MediaCodecResult::Success);
        REQUIRE(Image.GetFormat() == Jpeg.GetFormatId());
    }
}
