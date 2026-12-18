// Copyright Timothée Troudart. All Rights Reserved.

#include "TestImages.hpp"
#include "PNGTestData.hpp"
#include "Codec/PNGCodec.hpp"

using namespace MediaIOTest;
using namespace MediaIOTest::PNGData;

namespace
{
    /**
     * Returns the 8-bit channel of a premultiplied pixel converted to straight alpha, as the encoder does.
     */
    uint8 Unpremultiply8(uint32 InPremultiplied, uint32 InAlpha)
    {
        if (InAlpha == 0)
        {
            return 0;
        }

        const uint32 Value = (InPremultiplied * 255u + InAlpha / 2u) / InAlpha;

        return static_cast<uint8>(Value > 255u ? 255u : Value);
    }

    /**
     * Returns the 16-bit channel of a premultiplied pixel converted to straight alpha, as the encoder does.
     */
    uint32 Unpremultiply16(uint32 InPremultiplied, uint32 InAlpha)
    {
        if (InAlpha == 0)
        {
            return 0;
        }

        const uint32 Value = (InPremultiplied * 65535u + InAlpha / 2u) / InAlpha;

        return Value > 65535u ? 65535u : Value;
    }

    /**
     * Checks whether a pixel format is a single gray channel.
     */
    bool IsGrayFormat(EPixelFormat InFormat)
    {
        return InFormat == EPixelFormat::R8_UNORM || InFormat == EPixelFormat::R16_UNORM;
    }

    /**
     * Encodes an image and decodes the result.
     */
    MediaCodecResult EncodeAndDecode(const MediaImage& InImage, MediaImage& OutDecoded)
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
}

TEST_CASE("MediaIO.Codec.PNG.Encode.Formats", "[MediaIO][Codec][PNG]")
{
    const PNGCodec Codec;

    for (const EPixelFormat Format : PNGFormats)
    {
        const MediaAlphaMode AlphaModes[] = { MediaAlphaMode::None, MediaAlphaMode::Straight };
        const uint32 AlphaModeCount = IsGrayFormat(Format) ? 1u : 2u;

        for (uint32 AlphaIndex = 0; AlphaIndex < AlphaModeCount; ++AlphaIndex)
        {
            CAPTURE(static_cast<uint32>(Format), AlphaIndex);

            const MediaImage Source = MakeImage(5, 4, Format, AlphaModes[AlphaIndex], 1);

            REQUIRE(Source.IsInitialized());
            REQUIRE(Codec.CanEncode(Source));

            Array<uint8> Data;

            REQUIRE(Codec.Encode(Source, Data) == MediaCodecResult::Success);
            REQUIRE(Data.Num() > 8);
            REQUIRE(Codec.Probe(Data.Data(), Data.Num()));

            // The header chunk describes the image.
            uint32 Length = 0;

            const uint8* Header = FindChunk(Data.Data(), Data.Num(), "IHDR", Length);

            REQUIRE(Header != nullptr);
            REQUIRE(Length == 13);
            REQUIRE(ReadBigEndian32(Header) == 5);
            REQUIRE(ReadBigEndian32(Header + 4) == 4);

            const bool bSixteenBit = Format == EPixelFormat::R16_UNORM || Format == EPixelFormat::RGBA16_UNORM;
            const uint8 ExpectedColorType = IsGrayFormat(Format) ? 0 : (AlphaModes[AlphaIndex] == MediaAlphaMode::None ? 2 : 6);

            REQUIRE(Header[8] == (bSixteenBit ? 16 : 8));
            REQUIRE(Header[9] == ExpectedColorType);

            // Writing then reading gives the same pixels, whatever the format.
            MediaImage Decoded;

            REQUIRE(Codec.Decode(Data.Data(), Data.Num(), Decoded) == MediaCodecResult::Success);

            const MediaImage Reference = MakePNGReference(Source);

            REQUIRE(Reference.IsInitialized());
            REQUIRE(HaveSameDescription(Decoded, Reference));
            REQUIRE(PixelsEqual(Decoded, Reference));
        }
    }
}

TEST_CASE("MediaIO.Codec.PNG.Encode.Alpha", "[MediaIO][Codec][PNG]")
{
    SECTION("Premultiplied 8-bit pixels are written with straight alpha")
    {
        const EPixelFormat Formats[] = { EPixelFormat::RGBA8_UNORM, EPixelFormat::BGRA8_UNORM };

        // Red, green, blue and alpha of each pixel, in RGBA order.
        const uint8 Pixels[5][4] =
        {
            { 64, 32, 16, 128 },
            { 10, 20, 30, 0 },
            { 50, 60, 70, 255 },
            { 100, 50, 25, 200 },
            { 200, 10, 0, 100 },
        };

        for (const EPixelFormat Format : Formats)
        {
            CAPTURE(static_cast<uint32>(Format));

            MediaImage Source(5, 1, Format, MediaAlphaMode::Premultiplied);

            REQUIRE(Source.Allocate());

            const bool bBGR = Format == EPixelFormat::BGRA8_UNORM;

            for (uint32 X = 0; X < 5; ++X)
            {
                uint8* Pixel = Source.GetData() + X * 4u;

                Pixel[bBGR ? 2 : 0] = Pixels[X][0];
                Pixel[1] = Pixels[X][1];
                Pixel[bBGR ? 0 : 2] = Pixels[X][2];
                Pixel[3] = Pixels[X][3];
            }

            MediaImage Decoded;

            REQUIRE(EncodeAndDecode(Source, Decoded) == MediaCodecResult::Success);
            REQUIRE(Decoded.GetPixelFormat() == EPixelFormat::RGBA8_UNORM);
            REQUIRE(Decoded.GetAlphaMode() == MediaAlphaMode::Straight);

            for (uint32 X = 0; X < 5; ++X)
            {
                const uint8* Pixel = GetPixel(Decoded, X, 0);

                REQUIRE(Pixel[0] == Unpremultiply8(Pixels[X][0], Pixels[X][3]));
                REQUIRE(Pixel[1] == Unpremultiply8(Pixels[X][1], Pixels[X][3]));
                REQUIRE(Pixel[2] == Unpremultiply8(Pixels[X][2], Pixels[X][3]));
                REQUIRE(Pixel[3] == Pixels[X][3]);
            }
        }
    }

    SECTION("Premultiplied 16-bit pixels are written with straight alpha")
    {
        const uint32 Pixels[4][4] =
        {
            { 0x4000, 0x2000, 0x1000, 0x8000 },
            { 0x0100, 0x0200, 0x0300, 0x0000 },
            { 0x1234, 0x5678, 0x9ABC, 0xFFFF },
            { 0xF000, 0x0010, 0x0001, 0x4000 },
        };

        MediaImage Source(4, 1, EPixelFormat::RGBA16_UNORM, MediaAlphaMode::Premultiplied);

        REQUIRE(Source.Allocate());

        for (uint32 X = 0; X < 4; ++X)
        {
            uint8* Pixel = Source.GetData() + X * 8u;

            for (uint32 Channel = 0; Channel < 4; ++Channel)
            {
                Pixel[Channel * 2u] = static_cast<uint8>(Pixels[X][Channel] & 0xFFu);
                Pixel[Channel * 2u + 1u] = static_cast<uint8>(Pixels[X][Channel] >> 8);
            }
        }

        MediaImage Decoded;

        REQUIRE(EncodeAndDecode(Source, Decoded) == MediaCodecResult::Success);
        REQUIRE(Decoded.GetAlphaMode() == MediaAlphaMode::Straight);

        for (uint32 X = 0; X < 4; ++X)
        {
            REQUIRE(GetChannel16(Decoded, X, 0, 0) == Unpremultiply16(Pixels[X][0], Pixels[X][3]));
            REQUIRE(GetChannel16(Decoded, X, 0, 1) == Unpremultiply16(Pixels[X][1], Pixels[X][3]));
            REQUIRE(GetChannel16(Decoded, X, 0, 2) == Unpremultiply16(Pixels[X][2], Pixels[X][3]));
            REQUIRE(GetChannel16(Decoded, X, 0, 3) == Pixels[X][3]);
        }
    }

    SECTION("The source image is not modified")
    {
        MediaImage Source = MakeImage(4, 4, EPixelFormat::RGBA8_UNORM, MediaAlphaMode::Premultiplied, 2);

        const MediaImage Copy = Source;

        MediaImage Decoded;

        REQUIRE(EncodeAndDecode(Source, Decoded) == MediaCodecResult::Success);
        REQUIRE(PixelsEqual(Source, Copy));
    }

    SECTION("The alpha of an image without alpha mode is not written")
    {
        const MediaImage Source = MakeImage(4, 4, EPixelFormat::RGBA8_UNORM, MediaAlphaMode::None, 3);

        MediaImage Decoded;

        REQUIRE(EncodeAndDecode(Source, Decoded) == MediaCodecResult::Success);
        REQUIRE(Decoded.GetAlphaMode() == MediaAlphaMode::None);
        REQUIRE(!Decoded.HasAlpha());

        for (uint32 Y = 0; Y < 4; ++Y)
        {
            for (uint32 X = 0; X < 4; ++X)
            {
                REQUIRE(GetPixel(Decoded, X, Y)[3] == 255);
            }
        }
    }
}

TEST_CASE("MediaIO.Codec.PNG.Encode.Layout", "[MediaIO][Codec][PNG]")
{
    SECTION("Padded rows")
    {
        const MediaImage Source = MakeImage(5, 4, EPixelFormat::RGBA8_UNORM, MediaAlphaMode::Straight, 4, 12);

        REQUIRE(Source.GetRowPitch() == 32);

        MediaImage Decoded;

        REQUIRE(EncodeAndDecode(Source, Decoded) == MediaCodecResult::Success);
        REQUIRE(PixelsEqual(Decoded, MakePNGReference(Source)));
    }

    SECTION("Sizes")
    {
        const uint32 Sizes[][2] = { { 1, 1 }, { 1, 100 }, { 100, 1 }, { 2, 3 }, { 17, 31 }, { 257, 3 } };

        for (const uint32 (&Size)[2] : Sizes)
        {
            CAPTURE(Size[0], Size[1]);

            const MediaImage Source = MakeImage(Size[0], Size[1], EPixelFormat::RGBA8_SRGB, MediaAlphaMode::Straight, 6);

            MediaImage Decoded;

            REQUIRE(EncodeAndDecode(Source, Decoded) == MediaCodecResult::Success);
            REQUIRE(PixelsEqual(Decoded, MakePNGReference(Source)));
        }
    }
}

TEST_CASE("MediaIO.Codec.PNG.Encode.Output", "[MediaIO][Codec][PNG]")
{
    const PNGCodec Codec;

    const MediaImage Source = MakeImage(16, 16, EPixelFormat::RGBA8_SRGB, MediaAlphaMode::Straight, 7);

    SECTION("The output array is replaced")
    {
        Array<uint8> Data;

        Data.Add(1);
        Data.Add(2);
        Data.Add(3);

        REQUIRE(Codec.Encode(Source, Data) == MediaCodecResult::Success);
        REQUIRE(Codec.Probe(Data.Data(), Data.Num()));

        MediaImage Decoded;

        REQUIRE(Codec.Decode(Data.Data(), Data.Num(), Decoded) == MediaCodecResult::Success);
        REQUIRE(PixelsEqual(Decoded, MakePNGReference(Source)));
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

    SECTION("Repetitive pixels are compressed")
    {
        MediaImage Flat(64, 64, EPixelFormat::RGBA8_UNORM, MediaAlphaMode::Straight);

        REQUIRE(Flat.Allocate());

        Memory::Memset(Flat.GetData(), 0x40, Flat.GetDataSize());

        Array<uint8> Data;

        REQUIRE(Codec.Encode(Flat, Data) == MediaCodecResult::Success);
        REQUIRE(Data.Num() < Flat.GetDataSize() / 8);
    }
}

TEST_CASE("MediaIO.Codec.PNG.Encode.Invalid", "[MediaIO][Codec][PNG]")
{
    const PNGCodec Codec;

    Array<uint8> Data;

    Data.Add(1);
    Data.Add(2);

    SECTION("An image without pixels")
    {
        const MediaImage Source(4, 4, EPixelFormat::RGBA8_UNORM, MediaAlphaMode::Straight);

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

    SECTION("A pixel format PNG cannot store")
    {
        MediaImage Snorm(4, 4, EPixelFormat::RGBA8_SNORM);
        MediaImage Float(4, 4, EPixelFormat::RGBA32_FLOAT);

        REQUIRE(Snorm.Allocate());
        REQUIRE(Float.Allocate());

        REQUIRE(!Codec.CanEncode(Snorm));
        REQUIRE(!Codec.CanEncode(Float));
        REQUIRE(Codec.Encode(Snorm, Data) == MediaCodecResult::Unsupported);
        REQUIRE(Codec.Encode(Float, Data) == MediaCodecResult::Unsupported);
        REQUIRE(Data.IsEmpty());
    }

    SECTION("An image whose pixels are smaller than its description")
    {
        MediaImage Source = MakeImage(4, 4, EPixelFormat::RGBA8_UNORM);

        Source.GetPixelData().RemoveLast();

        REQUIRE(!Codec.CanEncode(Source));
        REQUIRE(Codec.Encode(Source, Data) == MediaCodecResult::Unsupported);
    }

    SECTION("Every format PNG stores can be encoded")
    {
        for (const EPixelFormat Format : PNGFormats)
        {
            CAPTURE(static_cast<uint32>(Format));

            REQUIRE(Codec.CanEncode(MakeImage(2, 2, Format)));
        }
    }
}
