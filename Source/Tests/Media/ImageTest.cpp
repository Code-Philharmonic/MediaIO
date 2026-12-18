// Copyright Timothée Troudart. All Rights Reserved.

#include "TestImages.hpp"
#include "Media/MediaImage.hpp"

using namespace MediaIOTest;

TEST_CASE("MediaIO.Media.Image.Default", "[MediaIO][Media][Image]")
{
    const MediaImage Image;

    REQUIRE(Image.IsImage());
    REQUIRE(Image.GetType() == MediaType::Image);
    REQUIRE(!Image.IsVideo());
    REQUIRE(!Image.IsAudio());
    REQUIRE(!Image.IsValid());

    REQUIRE(Image.GetWidth() == 0);
    REQUIRE(Image.GetHeight() == 0);
    REQUIRE(Image.GetPixelCount() == 0);
    REQUIRE(!Image.HasDimensions());
    REQUIRE(!Image.HasPixelFormat());
    REQUIRE(Image.GetPixelFormat() == EPixelFormat::Unknown);
    REQUIRE(Image.GetAlphaMode() == MediaAlphaMode::None);
    REQUIRE(Image.GetRowPitch() == 0);

    REQUIRE(!Image.HasData());
    REQUIRE(Image.GetData() == nullptr);
    REQUIRE(Image.GetDataSize() == 0);
    REQUIRE(!Image.IsInitialized());
    REQUIRE(!Image.IsDataLayoutValid());
    REQUIRE(!Image.HasFormat());
    REQUIRE(Image.GetMetadata().IsEmpty());
}

TEST_CASE("MediaIO.Media.Image.Construction", "[MediaIO][Media][Image]")
{
    SECTION("Description only")
    {
        const MediaImage Image(4, 3, EPixelFormat::RGBA8_UNORM, MediaAlphaMode::Straight);

        REQUIRE(Image.GetWidth() == 4);
        REQUIRE(Image.GetHeight() == 3);
        REQUIRE(Image.GetPixelFormat() == EPixelFormat::RGBA8_UNORM);
        REQUIRE(Image.GetAlphaMode() == MediaAlphaMode::Straight);
        REQUIRE(Image.GetPixelCount() == 12);
        REQUIRE(!Image.HasData());
    }

    SECTION("With a row pitch")
    {
        const MediaImage Image(4, 3, EPixelFormat::R8_UNORM, 8u);

        REQUIRE(Image.GetRowPitch() == 8);
        REQUIRE(!Image.HasData());
    }
}

TEST_CASE("MediaIO.Media.Image.SetDescription", "[MediaIO][Media][Image]")
{
    SECTION("AllocatesBuffer")
    {
        const EPixelFormat Formats[] = { EPixelFormat::R8_UNORM, EPixelFormat::R16_UNORM, EPixelFormat::RGBA8_UNORM, EPixelFormat::RGBA8_SRGB, EPixelFormat::BGRA8_UNORM, EPixelFormat::BGRA8_SRGB, EPixelFormat::RGBA16_UNORM };

        for (const EPixelFormat Format : Formats)
        {
            CAPTURE(static_cast<uint32>(Format));

            MediaImage Image;

            Image.SetDescription(5, 3, Format);

            const uint32 ExpectedPitch = 5u * GetPixelSize(Format);

            REQUIRE(Image.ComputeMinimumRowPitch() == ExpectedPitch);
            REQUIRE(Image.Allocate());

            REQUIRE(Image.GetRowPitch() == ExpectedPitch);
            REQUIRE(Image.GetDataSize() == static_cast<SIZE_T>(ExpectedPitch) * 3u);
            REQUIRE(Image.ComputeRequiredDataSize() == Image.GetDataSize());
            REQUIRE(Image.GetPixelCount() == 15);
            REQUIRE(Image.HasData());
            REQUIRE(Image.GetData() != nullptr);
            REQUIRE(Image.IsInitialized());
            REQUIRE(Image.IsDataLayoutValid());
        }
    }

    SECTION("CustomRowPitch")
    {
        MediaImage Image(5, 3, EPixelFormat::RGBA8_UNORM);

        REQUIRE(Image.Allocate(64));
        REQUIRE(Image.GetRowPitch() == 64);
        REQUIRE(Image.GetDataSize() == 64u * 3u);
        REQUIRE(Image.IsDataLayoutValid());
    }

    SECTION("RowPitchBelowTheMinimumFails")
    {
        MediaImage Image(5, 3, EPixelFormat::RGBA8_UNORM);

        REQUIRE(!Image.Allocate(19));
        REQUIRE(!Image.HasData());
    }

    SECTION("ZeroDimensionFails")
    {
        MediaImage ZeroWidth(0, 3, EPixelFormat::RGBA8_UNORM);
        MediaImage ZeroHeight(5, 0, EPixelFormat::RGBA8_UNORM);

        REQUIRE(!ZeroWidth.Allocate());
        REQUIRE(!ZeroHeight.Allocate());
        REQUIRE(!ZeroWidth.HasData());
        REQUIRE(!ZeroHeight.HasData());
    }

    SECTION("UnknownFormatFails")
    {
        MediaImage Image(5, 3, EPixelFormat::Unknown);

        REQUIRE(!Image.Allocate());
        REQUIRE(!Image.HasData());
    }

    SECTION("HugeDimensionsFailCleanly")
    {
        // The row pitch does not fit in 32 bits.
        MediaImage WideImage(0xFFFFFFFFu, 4, EPixelFormat::RGBA8_UNORM);

        REQUIRE(!WideImage.Allocate());
        REQUIRE(!WideImage.HasData());
        REQUIRE(!WideImage.IsInitialized());

        // The row pitch fits, but the image needs hundreds of terabytes.
        MediaImage TallImage(65536u, 0x40000000u, EPixelFormat::RGBA8_UNORM);

        REQUIRE(!TallImage.Allocate());
        REQUIRE(!TallImage.HasData());
        REQUIRE(!TallImage.IsInitialized());
    }

    SECTION("ResizeReleasesThePixels")
    {
        MediaImage Image = MakeImage(4, 4, EPixelFormat::RGBA8_UNORM);

        REQUIRE(Image.IsInitialized());

        Image.SetDescription(8, 8, EPixelFormat::RGBA8_UNORM);

        REQUIRE(!Image.HasData());
        REQUIRE(!Image.IsInitialized());
        REQUIRE(Image.GetRowPitch() == 0);
        REQUIRE(Image.GetWidth() == 8);

        REQUIRE(Image.Allocate());
        REQUIRE(Image.GetDataSize() == 8u * 4u * 8u);
    }

    SECTION("FormatChangeReleasesThePixels")
    {
        MediaImage Image = MakeImage(4, 4, EPixelFormat::RGBA8_UNORM);

        Image.SetDescription(4, 4, EPixelFormat::RGBA8_SRGB);

        REQUIRE(!Image.HasData());
        REQUIRE(Image.GetPixelFormat() == EPixelFormat::RGBA8_SRGB);
    }

    SECTION("AlphaChangeKeepsThePixels")
    {
        MediaImage Image = MakeImage(4, 4, EPixelFormat::RGBA8_UNORM, MediaAlphaMode::Straight, 3);

        const uint8 FirstByte = Image.GetData()[0];
        const uint32 RowPitch = Image.GetRowPitch();
        const SIZE_T DataSize = Image.GetDataSize();

        Image.SetDescription(4, 4, EPixelFormat::RGBA8_UNORM, MediaAlphaMode::Premultiplied);

        REQUIRE(Image.HasData());
        REQUIRE(Image.IsInitialized());
        REQUIRE(Image.GetAlphaMode() == MediaAlphaMode::Premultiplied);
        REQUIRE(Image.GetRowPitch() == RowPitch);
        REQUIRE(Image.GetDataSize() == DataSize);
        REQUIRE(Image.GetData()[0] == FirstByte);
    }
}

TEST_CASE("MediaIO.Media.Image.HasAlpha", "[MediaIO][Media][Image]")
{
    SECTION("Needs an alpha channel and an alpha mode")
    {
        REQUIRE(!MediaImage(1, 1, EPixelFormat::RGBA8_UNORM, MediaAlphaMode::None).HasAlpha());
        REQUIRE(MediaImage(1, 1, EPixelFormat::RGBA8_UNORM, MediaAlphaMode::Straight).HasAlpha());
        REQUIRE(MediaImage(1, 1, EPixelFormat::RGBA8_UNORM, MediaAlphaMode::Premultiplied).HasAlpha());
        REQUIRE(MediaImage(1, 1, EPixelFormat::BGRA8_SRGB, MediaAlphaMode::Straight).HasAlpha());
        REQUIRE(MediaImage(1, 1, EPixelFormat::RGBA16_UNORM, MediaAlphaMode::Straight).HasAlpha());
    }

    SECTION("A format without alpha channel never has alpha")
    {
        REQUIRE(!MediaImage(1, 1, EPixelFormat::R8_UNORM, MediaAlphaMode::Straight).HasAlpha());
        REQUIRE(!MediaImage(1, 1, EPixelFormat::R16_UNORM, MediaAlphaMode::Premultiplied).HasAlpha());
    }

    SECTION("An image without format has no alpha")
    {
        REQUIRE(!MediaImage().HasAlpha());
        REQUIRE(!MediaImage(1, 1, EPixelFormat::Unknown, MediaAlphaMode::Straight).HasAlpha());
    }
}

TEST_CASE("MediaIO.Media.Image.Reset", "[MediaIO][Media][Image]")
{
    MediaImage Image = MakeImage(4, 4, EPixelFormat::RGBA8_SRGB, MediaAlphaMode::Straight);

    Image.SetFormat(MediaFormatId(StringView(TEXT("MediaIOTestImageReset"))));
    Image.GetMetadata().Add(MediaMetadata::KeyType(StringView(TEXT("Key"))), static_cast<int32>(1));

    REQUIRE(Image.HasFormat());
    REQUIRE(!Image.GetMetadata().IsEmpty());

    Image.Reset();

    REQUIRE(Image.GetWidth() == 0);
    REQUIRE(Image.GetHeight() == 0);
    REQUIRE(Image.GetPixelFormat() == EPixelFormat::Unknown);
    REQUIRE(Image.GetAlphaMode() == MediaAlphaMode::None);
    REQUIRE(Image.GetRowPitch() == 0);
    REQUIRE(!Image.HasData());
    REQUIRE(!Image.HasFormat());
    REQUIRE(Image.GetMetadata().IsEmpty());
    REQUIRE(!Image.IsInitialized());
}

TEST_CASE("MediaIO.Media.Image.ReleaseData", "[MediaIO][Media][Image]")
{
    MediaImage Image = MakeImage(4, 4, EPixelFormat::RGBA8_UNORM);

    Image.ReleaseData();

    REQUIRE(!Image.HasData());
    REQUIRE(Image.GetData() == nullptr);
    REQUIRE(!Image.IsInitialized());

    // The description is kept, so the image can be allocated again.
    REQUIRE(Image.GetWidth() == 4);
    REQUIRE(Image.GetPixelFormat() == EPixelFormat::RGBA8_UNORM);
    REQUIRE(Image.Allocate());
    REQUIRE(Image.IsInitialized());
}

TEST_CASE("MediaIO.Media.Image.Version", "[MediaIO][Media][Image]")
{
    MediaImage Image;

    const MediaVersion Initial = Image.GetVersion();

    REQUIRE(Image.AdvanceVersion() == Initial.Next());
    REQUIRE(Image.GetVersion() == Initial.Next());
    REQUIRE(Image.AdvanceVersion().GetValue() == Initial.GetValue() + 2);
    REQUIRE(Image.GetVersion().GetValue() == Initial.GetValue() + 2);
}
