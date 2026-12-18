// Copyright Timothée Troudart. All Rights Reserved.

#include "TestImages.hpp"
#include "JPEGTestData.hpp"
#include "Codec/JPEGCodec.hpp"

using namespace MediaIOTest;
using namespace MediaIOTest::JPEGData;

namespace
{
    /** Largest difference JPEG compression may introduce on the solid colors of the test files. */
    constexpr uint32 SolidTolerance = 6;

    /** Largest difference JPEG compression may introduce on the gradient. */
    constexpr uint32 GradientTolerance = 12;

    /**
     * Decodes an embedded JPEG file.
     */
    template<SIZE_T Size>
    MediaCodecResult DecodeJPEG(const uint8 (&InData)[Size], MediaImage& OutImage)
    {
        const JPEGCodec Codec;

        return Codec.Decode(InData, Size, OutImage);
    }

    /**
     * Returns the absolute difference between two values.
     */
    uint32 Difference(uint32 InA, uint32 InB)
    {
        return InA > InB ? InA - InB : InB - InA;
    }

    /**
     * Checks that every pixel of an image is the given color, within a tolerance, with an opaque alpha.
     */
    bool IsSolidColor(const MediaImage& InImage, const uint8 (&InColor)[3], uint32 InTolerance)
    {
        for (uint32 Y = 0; Y < InImage.GetHeight(); ++Y)
        {
            for (uint32 X = 0; X < InImage.GetWidth(); ++X)
            {
                const uint8* Pixel = GetPixel(InImage, X, Y);

                if (Difference(Pixel[0], InColor[0]) > InTolerance || Difference(Pixel[1], InColor[1]) > InTolerance || Difference(Pixel[2], InColor[2]) > InTolerance || Pixel[3] != 255)
                {
                    return false;
                }
            }
        }

        return true;
    }

    /**
     * Checks that a decoded image has the description every JPEG is decoded to.
     */
    bool HasJPEGDescription(const MediaImage& InImage, uint32 InWidth, uint32 InHeight)
    {
        return InImage.GetWidth() == InWidth
            && InImage.GetHeight() == InHeight
            && InImage.GetPixelFormat() == EPixelFormat::RGBA8_SRGB
            && InImage.GetAlphaMode() == MediaAlphaMode::None
            && !InImage.HasAlpha()
            && InImage.IsInitialized()
            && InImage.IsDataLayoutValid();
    }
}

TEST_CASE("MediaIO.Codec.JPEG.Decode.Color", "[MediaIO][Codec][JPEG]")
{
    MediaImage Image;

    SECTION("Baseline")
    {
        REQUIRE(DecodeJPEG(JPEGColorBaseline, Image) == MediaCodecResult::Success);
        REQUIRE(HasJPEGDescription(Image, SolidSize, SolidSize));
        REQUIRE(IsSolidColor(Image, SolidColor, SolidTolerance));
    }

    SECTION("Progressive")
    {
        REQUIRE(DecodeJPEG(JPEGColorProgressive, Image) == MediaCodecResult::Success);
        REQUIRE(HasJPEGDescription(Image, SolidSize, SolidSize));
        REQUIRE(IsSolidColor(Image, ProgressiveColor, SolidTolerance));
    }

    SECTION("Grayscale is expanded to equal red, green and blue")
    {
        REQUIRE(DecodeJPEG(JPEGGrayscale, Image) == MediaCodecResult::Success);
        REQUIRE(HasJPEGDescription(Image, SolidSize, SolidSize));

        for (uint32 Y = 0; Y < SolidSize; ++Y)
        {
            for (uint32 X = 0; X < SolidSize; ++X)
            {
                const uint8* Pixel = GetPixel(Image, X, Y);

                REQUIRE(Difference(Pixel[0], GrayLevel) <= SolidTolerance);
                REQUIRE(Pixel[1] == Pixel[0]);
                REQUIRE(Pixel[2] == Pixel[0]);
                REQUIRE(Pixel[3] == 255);
            }
        }
    }

    SECTION("The pixels keep their position")
    {
        REQUIRE(DecodeJPEG(JPEGGradient, Image) == MediaCodecResult::Success);
        REQUIRE(HasJPEGDescription(Image, GradientSize, GradientSize));

        for (uint32 Y = 0; Y < GradientSize; ++Y)
        {
            for (uint32 X = 0; X < GradientSize; ++X)
            {
                const uint8* Pixel = GetPixel(Image, X, Y);

                REQUIRE(Difference(Pixel[0], GradientColor(X, Y, 0)) <= GradientTolerance);
                REQUIRE(Difference(Pixel[1], GradientColor(X, Y, 1)) <= GradientTolerance);
                REQUIRE(Difference(Pixel[2], GradientColor(X, Y, 2)) <= GradientTolerance);
                REQUIRE(Pixel[3] == 255);
            }
        }
    }
}

TEST_CASE("MediaIO.Codec.JPEG.Decode.Size", "[MediaIO][Codec][JPEG]")
{
    MediaImage Image;

    SECTION("One pixel")
    {
        REQUIRE(DecodeJPEG(JPEGOneByOne, Image) == MediaCodecResult::Success);
        REQUIRE(HasJPEGDescription(Image, 1, 1));
        REQUIRE(IsSolidColor(Image, SolidColor, SolidTolerance));
    }

    SECTION("Odd dimensions")
    {
        REQUIRE(DecodeJPEG(JPEGOddSize, Image) == MediaCodecResult::Success);
        REQUIRE(HasJPEGDescription(Image, OddWidth, OddHeight));
        REQUIRE(IsSolidColor(Image, SolidColor, SolidTolerance));
    }

    SECTION("The rows are tightly packed")
    {
        REQUIRE(DecodeJPEG(JPEGOddSize, Image) == MediaCodecResult::Success);
        REQUIRE(Image.GetRowPitch() == OddWidth * 4u);
        REQUIRE(Image.GetDataSize() == static_cast<SIZE_T>(OddWidth) * 4u * OddHeight);
    }
}

TEST_CASE("MediaIO.Codec.JPEG.Decode.Result", "[MediaIO][Codec][JPEG]")
{
    const JPEGCodec Codec;

    SECTION("The image receives the JPEG format and a new version")
    {
        MediaImage Image;

        const MediaVersion Before = Image.GetVersion();

        REQUIRE(Codec.Decode(JPEGColorBaseline, sizeof(JPEGColorBaseline), Image) == MediaCodecResult::Success);

        REQUIRE(Image.HasFormat());
        REQUIRE(Image.GetFormat() == Codec.GetFormatId());
        REQUIRE(Image.GetVersion() != Before);
    }

    SECTION("A decoded image can be reused")
    {
        MediaImage Image;

        REQUIRE(DecodeJPEG(JPEGGradient, Image) == MediaCodecResult::Success);
        REQUIRE(HasJPEGDescription(Image, GradientSize, GradientSize));

        REQUIRE(DecodeJPEG(JPEGOddSize, Image) == MediaCodecResult::Success);
        REQUIRE(HasJPEGDescription(Image, OddWidth, OddHeight));
        REQUIRE(IsSolidColor(Image, SolidColor, SolidTolerance));

        REQUIRE(DecodeJPEG(JPEGGradient, Image) == MediaCodecResult::Success);
        REQUIRE(HasJPEGDescription(Image, GradientSize, GradientSize));
    }

    SECTION("The metadata of the image is left untouched")
    {
        MediaImage Image;

        Image.GetMetadata().Add(MediaMetadata::KeyType(StringView(TEXT("Key"))), static_cast<int32>(5));

        REQUIRE(Codec.Decode(JPEGColorBaseline, sizeof(JPEGColorBaseline), Image) == MediaCodecResult::Success);
        REQUIRE(Image.GetMetadata().Num() == 1);
    }

    SECTION("The output metadata is left untouched")
    {
        MediaImage Image;
        MediaMetadata Metadata;

        Metadata.Add(MediaMetadata::KeyType(StringView(TEXT("Key"))), static_cast<int32>(5));

        REQUIRE(Codec.Decode(JPEGColorBaseline, sizeof(JPEGColorBaseline), Image, &Metadata) == MediaCodecResult::Success);
        REQUIRE(Metadata.Num() == 1);
    }

    SECTION("Decoding twice gives the same pixels")
    {
        MediaImage First;
        MediaImage Second;

        REQUIRE(DecodeJPEG(JPEGGradient, First) == MediaCodecResult::Success);
        REQUIRE(DecodeJPEG(JPEGGradient, Second) == MediaCodecResult::Success);

        REQUIRE(PixelsEqual(First, Second));
    }
}
