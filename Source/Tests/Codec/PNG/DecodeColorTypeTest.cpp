// Copyright Timothée Troudart. All Rights Reserved.

#include "TestImages.hpp"
#include "PNGTestData.hpp"
#include "Codec/PNGCodec.hpp"

using namespace MediaIOTest;
using namespace MediaIOTest::PNGData;

namespace
{
    /**
     * Decodes an embedded PNG file.
     */
    template<SIZE_T Size>
    MediaCodecResult DecodePNG(const uint8 (&InData)[Size], MediaImage& OutImage)
    {
        const PNGCodec Codec;

        return Codec.Decode(InData, Size, OutImage);
    }

    /**
     * Checks the description of a decoded image.
     */
    bool HasDescription(const MediaImage& InImage, uint32 InWidth, uint32 InHeight, EPixelFormat InFormat, MediaAlphaMode InAlphaMode)
    {
        return InImage.GetWidth() == InWidth
            && InImage.GetHeight() == InHeight
            && InImage.GetPixelFormat() == InFormat
            && InImage.GetAlphaMode() == InAlphaMode
            && InImage.IsInitialized()
            && InImage.IsDataLayoutValid();
    }

    /**
     * Checks that a decoded grayscale image holds the Gray formula, scaled to 8 bits.
     */
    bool IsGray8Image(const MediaImage& InImage, uint32 InBitDepth)
    {
        for (uint32 Y = 0; Y < InImage.GetHeight(); ++Y)
        {
            for (uint32 X = 0; X < InImage.GetWidth(); ++X)
            {
                if (GetPixel(InImage, X, Y)[0] != GrayScaledTo8(X, Y, InBitDepth))
                {
                    return false;
                }
            }
        }

        return true;
    }

    /**
     * Checks that a decoded 8-bit RGBA image holds the Color8 formula with an opaque alpha.
     */
    bool IsOpaqueRGBA8Image(const MediaImage& InImage)
    {
        for (uint32 Y = 0; Y < InImage.GetHeight(); ++Y)
        {
            for (uint32 X = 0; X < InImage.GetWidth(); ++X)
            {
                const uint8* Pixel = GetPixel(InImage, X, Y);

                if (Pixel[0] != Color8(X, Y, 0) || Pixel[1] != Color8(X, Y, 1) || Pixel[2] != Color8(X, Y, 2) || Pixel[3] != 255)
                {
                    return false;
                }
            }
        }

        return true;
    }
}

TEST_CASE("MediaIO.Codec.PNG.Decode.Gray", "[MediaIO][Codec][PNG]")
{
    MediaImage Image;

    SECTION("1 bit")
    {
        REQUIRE(DecodePNG(PNGGray1, Image) == MediaCodecResult::Success);
        REQUIRE(HasDescription(Image, GrayWidth, GrayHeight, EPixelFormat::R8_UNORM, MediaAlphaMode::None));
        REQUIRE(IsGray8Image(Image, 1));
    }

    SECTION("2 bits")
    {
        REQUIRE(DecodePNG(PNGGray2, Image) == MediaCodecResult::Success);
        REQUIRE(HasDescription(Image, GrayWidth, GrayHeight, EPixelFormat::R8_UNORM, MediaAlphaMode::None));
        REQUIRE(IsGray8Image(Image, 2));
    }

    SECTION("4 bits")
    {
        REQUIRE(DecodePNG(PNGGray4, Image) == MediaCodecResult::Success);
        REQUIRE(HasDescription(Image, GrayWidth, GrayHeight, EPixelFormat::R8_UNORM, MediaAlphaMode::None));
        REQUIRE(IsGray8Image(Image, 4));
    }

    SECTION("8 bits")
    {
        REQUIRE(DecodePNG(PNGGray8, Image) == MediaCodecResult::Success);
        REQUIRE(HasDescription(Image, GrayWidth, GrayHeight, EPixelFormat::R8_UNORM, MediaAlphaMode::None));
        REQUIRE(IsGray8Image(Image, 8));
    }

    SECTION("16 bits")
    {
        REQUIRE(DecodePNG(PNGGray16, Image) == MediaCodecResult::Success);
        REQUIRE(HasDescription(Image, GrayWidth, GrayHeight, EPixelFormat::R16_UNORM, MediaAlphaMode::None));

        for (uint32 Y = 0; Y < GrayHeight; ++Y)
        {
            for (uint32 X = 0; X < GrayWidth; ++X)
            {
                REQUIRE(GetChannel16(Image, X, Y, 0) == Gray(X, Y, 16));
            }
        }
    }
}

TEST_CASE("MediaIO.Codec.PNG.Decode.Color", "[MediaIO][Codec][PNG]")
{
    MediaImage Image;

    SECTION("RGB 8 bits gets an opaque alpha")
    {
        REQUIRE(DecodePNG(PNGRGB8, Image) == MediaCodecResult::Success);
        REQUIRE(HasDescription(Image, ColorWidth, ColorHeight, EPixelFormat::RGBA8_SRGB, MediaAlphaMode::None));
        REQUIRE(IsOpaqueRGBA8Image(Image));
    }

    SECTION("RGB 16 bits gets an opaque alpha")
    {
        REQUIRE(DecodePNG(PNGRGB16, Image) == MediaCodecResult::Success);
        REQUIRE(HasDescription(Image, ColorWidth, ColorHeight, EPixelFormat::RGBA16_UNORM, MediaAlphaMode::None));

        for (uint32 Y = 0; Y < ColorHeight; ++Y)
        {
            for (uint32 X = 0; X < ColorWidth; ++X)
            {
                REQUIRE(GetChannel16(Image, X, Y, 0) == Color16(X, Y, 0));
                REQUIRE(GetChannel16(Image, X, Y, 1) == Color16(X, Y, 1));
                REQUIRE(GetChannel16(Image, X, Y, 2) == Color16(X, Y, 2));
                REQUIRE(GetChannel16(Image, X, Y, 3) == 0xFFFF);
            }
        }
    }

    SECTION("RGBA 8 bits")
    {
        REQUIRE(DecodePNG(PNGRGBA8, Image) == MediaCodecResult::Success);
        REQUIRE(HasDescription(Image, ColorWidth, ColorHeight, EPixelFormat::RGBA8_SRGB, MediaAlphaMode::Straight));

        for (uint32 Y = 0; Y < ColorHeight; ++Y)
        {
            for (uint32 X = 0; X < ColorWidth; ++X)
            {
                const uint8* Pixel = GetPixel(Image, X, Y);

                REQUIRE(Pixel[0] == Color8(X, Y, 0));
                REQUIRE(Pixel[1] == Color8(X, Y, 1));
                REQUIRE(Pixel[2] == Color8(X, Y, 2));
                REQUIRE(Pixel[3] == Alpha8(X, Y));
            }
        }
    }

    SECTION("RGBA 16 bits")
    {
        REQUIRE(DecodePNG(PNGRGBA16, Image) == MediaCodecResult::Success);
        REQUIRE(HasDescription(Image, ColorWidth, ColorHeight, EPixelFormat::RGBA16_UNORM, MediaAlphaMode::Straight));

        for (uint32 Y = 0; Y < ColorHeight; ++Y)
        {
            for (uint32 X = 0; X < ColorWidth; ++X)
            {
                REQUIRE(GetChannel16(Image, X, Y, 0) == Color16(X, Y, 0));
                REQUIRE(GetChannel16(Image, X, Y, 1) == Color16(X, Y, 1));
                REQUIRE(GetChannel16(Image, X, Y, 2) == Color16(X, Y, 2));
                REQUIRE(GetChannel16(Image, X, Y, 3) == Alpha16(X, Y));
            }
        }
    }

    SECTION("Gray with alpha 8 bits is expanded to RGBA")
    {
        REQUIRE(DecodePNG(PNGGrayAlpha8, Image) == MediaCodecResult::Success);
        REQUIRE(HasDescription(Image, ColorWidth, ColorHeight, EPixelFormat::RGBA8_SRGB, MediaAlphaMode::Straight));

        for (uint32 Y = 0; Y < ColorHeight; ++Y)
        {
            for (uint32 X = 0; X < ColorWidth; ++X)
            {
                const uint8* Pixel = GetPixel(Image, X, Y);

                REQUIRE(Pixel[0] == Color8(X, Y, 0));
                REQUIRE(Pixel[1] == Color8(X, Y, 0));
                REQUIRE(Pixel[2] == Color8(X, Y, 0));
                REQUIRE(Pixel[3] == Alpha8(X, Y));
            }
        }
    }

    SECTION("Gray with alpha 16 bits is expanded to RGBA")
    {
        REQUIRE(DecodePNG(PNGGrayAlpha16, Image) == MediaCodecResult::Success);
        REQUIRE(HasDescription(Image, ColorWidth, ColorHeight, EPixelFormat::RGBA16_UNORM, MediaAlphaMode::Straight));

        for (uint32 Y = 0; Y < ColorHeight; ++Y)
        {
            for (uint32 X = 0; X < ColorWidth; ++X)
            {
                REQUIRE(GetChannel16(Image, X, Y, 0) == Color16(X, Y, 0));
                REQUIRE(GetChannel16(Image, X, Y, 1) == Color16(X, Y, 0));
                REQUIRE(GetChannel16(Image, X, Y, 2) == Color16(X, Y, 0));
                REQUIRE(GetChannel16(Image, X, Y, 3) == Alpha16(X, Y));
            }
        }
    }
}

TEST_CASE("MediaIO.Codec.PNG.Decode.Palette", "[MediaIO][Codec][PNG]")
{
    MediaImage Image;

    const auto CheckPalette = [&Image](bool bInTransparent)
    {
        for (uint32 Y = 0; Y < ColorHeight; ++Y)
        {
            for (uint32 X = 0; X < ColorWidth; ++X)
            {
                const uint32 Index = PaletteIndex(X, Y);
                const uint8* Pixel = GetPixel(Image, X, Y);

                if (Pixel[0] != PaletteColor(Index, 0) || Pixel[1] != PaletteColor(Index, 1) || Pixel[2] != PaletteColor(Index, 2))
                {
                    return false;
                }

                if (Pixel[3] != (bInTransparent ? PaletteAlpha(Index) : 255))
                {
                    return false;
                }
            }
        }

        return true;
    };

    SECTION("2 bits")
    {
        REQUIRE(DecodePNG(PNGPalette2, Image) == MediaCodecResult::Success);
        REQUIRE(HasDescription(Image, ColorWidth, ColorHeight, EPixelFormat::RGBA8_SRGB, MediaAlphaMode::None));
        REQUIRE(CheckPalette(false));
    }

    SECTION("4 bits")
    {
        REQUIRE(DecodePNG(PNGPalette4, Image) == MediaCodecResult::Success);
        REQUIRE(HasDescription(Image, ColorWidth, ColorHeight, EPixelFormat::RGBA8_SRGB, MediaAlphaMode::None));
        REQUIRE(CheckPalette(false));
    }

    SECTION("8 bits")
    {
        REQUIRE(DecodePNG(PNGPalette8, Image) == MediaCodecResult::Success);
        REQUIRE(HasDescription(Image, ColorWidth, ColorHeight, EPixelFormat::RGBA8_SRGB, MediaAlphaMode::None));
        REQUIRE(CheckPalette(false));
    }

    SECTION("With transparency")
    {
        REQUIRE(DecodePNG(PNGPalette8Trns, Image) == MediaCodecResult::Success);
        REQUIRE(HasDescription(Image, ColorWidth, ColorHeight, EPixelFormat::RGBA8_SRGB, MediaAlphaMode::Straight));
        REQUIRE(CheckPalette(true));
    }
}

TEST_CASE("MediaIO.Codec.PNG.Decode.Size", "[MediaIO][Codec][PNG]")
{
    MediaImage Image;

    SECTION("One pixel")
    {
        REQUIRE(DecodePNG(PNGRGBA8OneByOne, Image) == MediaCodecResult::Success);
        REQUIRE(HasDescription(Image, 1, 1, EPixelFormat::RGBA8_SRGB, MediaAlphaMode::Straight));

        const uint8* Pixel = GetPixel(Image, 0, 0);

        REQUIRE(Pixel[0] == Color8(0, 0, 0));
        REQUIRE(Pixel[1] == Color8(0, 0, 1));
        REQUIRE(Pixel[2] == Color8(0, 0, 2));
        REQUIRE(Pixel[3] == Alpha8(0, 0));
    }

    SECTION("Odd dimensions")
    {
        REQUIRE(DecodePNG(PNGGray1, Image) == MediaCodecResult::Success);
        REQUIRE(Image.GetWidth() == 7);
        REQUIRE(Image.GetHeight() == 3);
        REQUIRE(Image.GetRowPitch() == 7);
    }
}

TEST_CASE("MediaIO.Codec.PNG.Decode.Result", "[MediaIO][Codec][PNG]")
{
    const PNGCodec Codec;

    SECTION("The image receives the PNG format and a new version")
    {
        MediaImage Image;

        const MediaVersion Before = Image.GetVersion();

        REQUIRE(Codec.Decode(PNGRGBA8, sizeof(PNGRGBA8), Image) == MediaCodecResult::Success);

        REQUIRE(Image.HasFormat());
        REQUIRE(Image.GetFormat() == Codec.GetFormatId());
        REQUIRE(Image.GetVersion() != Before);
    }

    SECTION("A decoded image can be reused")
    {
        MediaImage Image;

        REQUIRE(DecodePNG(PNGRGBA16Interlaced, Image) == MediaCodecResult::Success);
        REQUIRE(HasDescription(Image, InterlacedWidth, InterlacedHeight, EPixelFormat::RGBA16_UNORM, MediaAlphaMode::Straight));

        REQUIRE(DecodePNG(PNGGray1, Image) == MediaCodecResult::Success);
        REQUIRE(HasDescription(Image, GrayWidth, GrayHeight, EPixelFormat::R8_UNORM, MediaAlphaMode::None));
        REQUIRE(IsGray8Image(Image, 1));

        REQUIRE(DecodePNG(PNGRGB8, Image) == MediaCodecResult::Success);
        REQUIRE(HasDescription(Image, ColorWidth, ColorHeight, EPixelFormat::RGBA8_SRGB, MediaAlphaMode::None));
        REQUIRE(IsOpaqueRGBA8Image(Image));
    }

    SECTION("The metadata of the image is left untouched")
    {
        MediaImage Image;

        Image.GetMetadata().Add(MediaMetadata::KeyType(StringView(TEXT("Key"))), static_cast<int32>(5));

        REQUIRE(Codec.Decode(PNGRGBA8, sizeof(PNGRGBA8), Image) == MediaCodecResult::Success);
        REQUIRE(Image.GetMetadata().Num() == 1);
    }

    SECTION("The output metadata is left untouched")
    {
        MediaImage Image;
        MediaMetadata Metadata;

        Metadata.Add(MediaMetadata::KeyType(StringView(TEXT("Key"))), static_cast<int32>(5));

        REQUIRE(Codec.Decode(PNGRGBA8, sizeof(PNGRGBA8), Image, &Metadata) == MediaCodecResult::Success);
        REQUIRE(Metadata.Num() == 1);
    }

    SECTION("The pixels do not depend on the row pitch of the image")
    {
        MediaImage Image;

        REQUIRE(DecodePNG(PNGRGBA8, Image) == MediaCodecResult::Success);
        REQUIRE(Image.GetRowPitch() == ColorWidth * 4u);
        REQUIRE(Image.GetDataSize() == static_cast<SIZE_T>(ColorWidth) * 4u * ColorHeight);
    }
}
