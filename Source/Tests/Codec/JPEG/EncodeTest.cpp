// Copyright Timothée Troudart. All Rights Reserved.

#include "TestImages.hpp"
#include "Codec/JPEGCodec.hpp"

using namespace MediaIOTest;

namespace
{
    /** Largest difference JPEG compression may introduce on the smooth gradients of these tests. */
    constexpr uint32 Tolerance = 16;

    /**
     * Returns the absolute difference between two values.
     */
    uint32 Difference(uint32 InA, uint32 InB)
    {
        return InA > InB ? InA - InB : InB - InA;
    }

    /**
     * Returns the color MakeGradientImage() gives to a pixel of an image of RGBA or BGRA format: red, green and blue.
     */
    uint8 GradientChannel(uint32 InX, uint32 InY, uint32 InWidth, uint32 InHeight, uint32 InChannel)
    {
        switch (InChannel)
        {
            case 0: 
            return static_cast<uint8>((InX * 255u) / (InWidth > 1 ? InWidth - 1u : 1u));

            case 1: 
            return static_cast<uint8>((InY * 255u) / (InHeight > 1 ? InHeight - 1u : 1u));

            default: 
            return 128;
        }
    }

    /**
     * Checks that a decoded image is the gradient written by MakeGradientImage(), within the tolerance of JPEG compression.
     */
    bool IsGradient(const MediaImage& InImage, EPixelFormat InSourceFormat)
    {
        const bool bGray = InSourceFormat == EPixelFormat::R8_UNORM;

        for (uint32 Y = 0; Y < InImage.GetHeight(); ++Y)
        {
            for (uint32 X = 0; X < InImage.GetWidth(); ++X)
            {
                const uint8* Pixel = GetPixel(InImage, X, Y);

                const uint32 Red = GradientChannel(X, Y, InImage.GetWidth(), InImage.GetHeight(), 0);
                const uint32 Green = GradientChannel(X, Y, InImage.GetWidth(), InImage.GetHeight(), 1);
                const uint32 Blue = GradientChannel(X, Y, InImage.GetWidth(), InImage.GetHeight(), 2);

                if (bGray)
                {
                    // A gray source holds the average of red and green in its only channel.
                    const uint32 Gray = (Red + Green) / 2u;

                    if (Difference(Pixel[0], Gray) > Tolerance || Pixel[1] != Pixel[0] || Pixel[2] != Pixel[0])
                    {
                        return false;
                    }
                }
                else if (Difference(Pixel[0], Red) > Tolerance || Difference(Pixel[1], Green) > Tolerance || Difference(Pixel[2], Blue) > Tolerance)
                {
                    return false;
                }

                if (Pixel[3] != 255)
                {
                    return false;
                }
            }
        }

        return true;
    }
}

TEST_CASE("MediaIO.Codec.JPEG.Encode.Formats", "[MediaIO][Codec][JPEG]")
{
    const JPEGCodec Codec;

    for (const EPixelFormat Format : JPEGFormats)
    {
        CAPTURE(static_cast<uint32>(Format));

        const MediaImage Source = MakeGradientImage(32, 32, Format);

        REQUIRE(Source.IsInitialized());
        REQUIRE(Codec.CanEncode(Source));

        Array<uint8> Data;

        REQUIRE(Codec.Encode(Source, Data) == MediaCodecResult::Success);

        // A JPEG file starts with the start of image marker and ends with the end of image marker.
        REQUIRE(Data.Num() > 4);
        REQUIRE(Data[0] == 0xFF);
        REQUIRE(Data[1] == 0xD8);
        REQUIRE(Data[Data.Num() - 2] == 0xFF);
        REQUIRE(Data[Data.Num() - 1] == 0xD9);
        REQUIRE(Codec.Probe(Data.Data(), Data.Num()));

        // The encoded image is smaller than the pixels.
        REQUIRE(Data.Num() < Source.GetDataSize());

        MediaImage Decoded;

        REQUIRE(Codec.Decode(Data.Data(), Data.Num(), Decoded) == MediaCodecResult::Success);
        REQUIRE(Decoded.GetWidth() == 32);
        REQUIRE(Decoded.GetHeight() == 32);
        REQUIRE(Decoded.GetPixelFormat() == EPixelFormat::RGBA8_SRGB);
        REQUIRE(Decoded.GetAlphaMode() == MediaAlphaMode::None);
        REQUIRE(IsGradient(Decoded, Format));
    }
}

TEST_CASE("MediaIO.Codec.JPEG.Encode.Alpha", "[MediaIO][Codec][JPEG]")
{
    const JPEGCodec Codec;

    SECTION("The alpha channel is ignored")
    {
        MediaImage Opaque = MakeGradientImage(32, 32, EPixelFormat::RGBA8_UNORM);
        MediaImage Transparent = Opaque;

        Transparent.SetAlphaMode(MediaAlphaMode::Straight);

        for (uint32 Y = 0; Y < 32; ++Y)
        {
            for (uint32 X = 0; X < 32; ++X)
            {
                Transparent.GetData()[static_cast<SIZE_T>(Y) * Transparent.GetRowPitch() + X * 4u + 3u] = static_cast<uint8>(X * 7u);
            }
        }

        Array<uint8> OpaqueData;
        Array<uint8> TransparentData;

        REQUIRE(Codec.Encode(Opaque, OpaqueData) == MediaCodecResult::Success);
        REQUIRE(Codec.Encode(Transparent, TransparentData) == MediaCodecResult::Success);

        REQUIRE(OpaqueData.Num() == TransparentData.Num());
        REQUIRE(Memory::Memcompare(OpaqueData.Data(), TransparentData.Data(), OpaqueData.Num()) == 0);
    }

    SECTION("The transfer function does not change the file")
    {
        const MediaImage Linear = MakeGradientImage(16, 16, EPixelFormat::RGBA8_UNORM);
        const MediaImage Srgb = MakeGradientImage(16, 16, EPixelFormat::RGBA8_SRGB);

        Array<uint8> LinearData;
        Array<uint8> SrgbData;

        REQUIRE(Codec.Encode(Linear, LinearData) == MediaCodecResult::Success);
        REQUIRE(Codec.Encode(Srgb, SrgbData) == MediaCodecResult::Success);

        REQUIRE(LinearData.Num() == SrgbData.Num());
        REQUIRE(Memory::Memcompare(LinearData.Data(), SrgbData.Data(), LinearData.Num()) == 0);
    }
}

TEST_CASE("MediaIO.Codec.JPEG.Encode.Layout", "[MediaIO][Codec][JPEG]")
{
    const JPEGCodec Codec;

    SECTION("Padded rows give the same file as packed rows")
    {
        const MediaImage Packed = MakeGradientImage(32, 32, EPixelFormat::RGBA8_SRGB);

        MediaImage Padded(32, 32, EPixelFormat::RGBA8_SRGB);

        REQUIRE(Padded.Allocate(32u * 4u + 16u));

        for (uint32 Y = 0; Y < 32; ++Y)
        {
            Memory::Memcopy(Padded.GetData() + static_cast<SIZE_T>(Y) * Padded.GetRowPitch(), GetPixel(Packed, 0, Y), 32u * 4u);
        }

        Array<uint8> PackedData;
        Array<uint8> PaddedData;

        REQUIRE(Codec.Encode(Packed, PackedData) == MediaCodecResult::Success);
        REQUIRE(Codec.Encode(Padded, PaddedData) == MediaCodecResult::Success);

        REQUIRE(PackedData.Num() == PaddedData.Num());
        REQUIRE(Memory::Memcompare(PackedData.Data(), PaddedData.Data(), PackedData.Num()) == 0);
    }

    SECTION("Sizes")
    {
        const uint32 Sizes[][2] = { { 1, 1 }, { 1, 40 }, { 40, 1 }, { 17, 9 }, { 33, 31 }, { 640, 480 } };

        for (const uint32 (&Size)[2] : Sizes)
        {
            CAPTURE(Size[0], Size[1]);

            const MediaImage Source = MakeGradientImage(Size[0], Size[1], EPixelFormat::RGBA8_SRGB);

            Array<uint8> Data;

            REQUIRE(Codec.Encode(Source, Data) == MediaCodecResult::Success);

            MediaImage Decoded;

            REQUIRE(Codec.Decode(Data.Data(), Data.Num(), Decoded) == MediaCodecResult::Success);
            REQUIRE(Decoded.GetWidth() == Size[0]);
            REQUIRE(Decoded.GetHeight() == Size[1]);
            REQUIRE(IsGradient(Decoded, EPixelFormat::RGBA8_SRGB));
        }
    }
}

TEST_CASE("MediaIO.Codec.JPEG.Encode.Output", "[MediaIO][Codec][JPEG]")
{
    const JPEGCodec Codec;

    const MediaImage Source = MakeGradientImage(32, 32, EPixelFormat::RGBA8_SRGB);

    SECTION("The output array is replaced")
    {
        Array<uint8> Data;

        Data.Add(1);
        Data.Add(2);
        Data.Add(3);

        REQUIRE(Codec.Encode(Source, Data) == MediaCodecResult::Success);
        REQUIRE(Data[0] == 0xFF);
        REQUIRE(Data[1] == 0xD8);
    }

    SECTION("The same image gives the same file")
    {
        Array<uint8> First;
        Array<uint8> Second;

        REQUIRE(Codec.Encode(Source, First) == MediaCodecResult::Success);
        REQUIRE(Codec.Encode(Source, Second) == MediaCodecResult::Success);

        REQUIRE(First.Num() == Second.Num());
        REQUIRE(Memory::Memcompare(First.Data(), Second.Data(), First.Num()) == 0);
    }

    SECTION("The metadata is ignored")
    {
        MediaMetadata Metadata;

        Metadata.Add(MediaMetadata::KeyType(StringView(TEXT("Key"))), static_cast<int32>(1));

        Array<uint8> WithMetadata;
        Array<uint8> WithoutMetadata;

        REQUIRE(Codec.Encode(Source, WithMetadata, &Metadata) == MediaCodecResult::Success);
        REQUIRE(Codec.Encode(Source, WithoutMetadata) == MediaCodecResult::Success);

        REQUIRE(WithMetadata.Num() == WithoutMetadata.Num());
    }

    SECTION("The source image is not modified")
    {
        const MediaImage Copy = Source;

        Array<uint8> Data;

        REQUIRE(Codec.Encode(Source, Data) == MediaCodecResult::Success);
        REQUIRE(PixelsEqual(Source, Copy));
    }
}

TEST_CASE("MediaIO.Codec.JPEG.Encode.Invalid", "[MediaIO][Codec][JPEG]")
{
    const JPEGCodec Codec;

    Array<uint8> Data;

    Data.Add(1);
    Data.Add(2);

    SECTION("An image without pixels")
    {
        const MediaImage Source(4, 4, EPixelFormat::RGBA8_UNORM);

        REQUIRE(!Codec.CanEncode(Source));
        REQUIRE(Codec.Encode(Source, Data) == MediaCodecResult::Unsupported);
        REQUIRE(Data.IsEmpty());
    }

    SECTION("An empty image")
    {
        const MediaImage Source;

        REQUIRE(!Codec.CanEncode(Source));
        REQUIRE(Codec.Encode(Source, Data) == MediaCodecResult::Unsupported);
        REQUIRE(Data.IsEmpty());
    }

    SECTION("A pixel format JPEG cannot store")
    {
        const MediaImage Gray16 = MakeImage(4, 4, EPixelFormat::R16_UNORM);
        const MediaImage Rgba16 = MakeImage(4, 4, EPixelFormat::RGBA16_UNORM);

        REQUIRE(!Codec.CanEncode(Gray16));
        REQUIRE(!Codec.CanEncode(Rgba16));
        REQUIRE(Codec.Encode(Gray16, Data) == MediaCodecResult::Unsupported);
        REQUIRE(Codec.Encode(Rgba16, Data) == MediaCodecResult::Unsupported);
        REQUIRE(Data.IsEmpty());
    }

    SECTION("An image whose pixels are smaller than its description")
    {
        MediaImage Source = MakeGradientImage(4, 4, EPixelFormat::RGBA8_UNORM);

        Source.GetPixelData().RemoveLast();

        REQUIRE(!Codec.CanEncode(Source));
        REQUIRE(Codec.Encode(Source, Data) == MediaCodecResult::Unsupported);
    }

    SECTION("Every format JPEG stores can be encoded")
    {
        for (const EPixelFormat Format : JPEGFormats)
        {
            CAPTURE(static_cast<uint32>(Format));

            REQUIRE(Codec.CanEncode(MakeImage(2, 2, Format)));
        }
    }
}
