// Copyright Timothée Troudart. All Rights Reserved.

#include "TestImages.hpp"
#include "Codec/CodecRegistry.hpp"
#include "Codec/JPEGCodec.hpp"
#include "Codec/PNGCodec.hpp"
#include "JPEG/JPEGTestData.hpp"
#include "PNG/PNGTestData.hpp"

using namespace MediaIOTest;

namespace
{
    MediaCodecId JPEGCodecId()
    {
        return MediaCodecId(StringView(TEXT("jpeg")));
    }

    MediaCodecId PNGCodecId()
    {
        return MediaCodecId(StringView(TEXT("png")));
    }

    MediaFormatId JPEGFormatId()
    {
        return MediaFormatId(StringView(TEXT("jpeg")));
    }

    MediaFormatId PNGFormatId()
    {
        return MediaFormatId(StringView(TEXT("png")));
    }

    /**
     * Fills a registry with the JPEG codec, then the PNG codec.
     */
    void RegisterBoth(CodecRegistry& InRegistry)
    {
        REQUIRE(RegisterCodec<JPEGCodec>(InRegistry));
        REQUIRE(RegisterCodec<PNGCodec>(InRegistry));
    }
}

TEST_CASE("MediaIO.Codec.Registry.Empty", "[MediaIO][Codec][Registry]")
{
    CodecRegistry Registry;

    const MediaImage Image = MakeImage(4, 4, EPixelFormat::RGBA8_UNORM);

    REQUIRE(Registry.IsEmpty());
    REQUIRE(Registry.Num() == 0);
    REQUIRE(!Registry.Contains(JPEGCodecId()));
    REQUIRE(Registry.Find(JPEGCodecId()) == nullptr);
    REQUIRE(Registry.FindByFormat(JPEGFormatId()) == nullptr);
    REQUIRE(Registry.FindByExtension(String(TEXT("jpg"))) == nullptr);
    REQUIRE(Registry.FindDecoder(JPEGData::JPEGColorBaseline, sizeof(JPEGData::JPEGColorBaseline)) == nullptr);
    REQUIRE(Registry.FindEncoder(Image) == nullptr);
}

TEST_CASE("MediaIO.Codec.Registry.Register", "[MediaIO][Codec][Registry]")
{
    CodecRegistry Registry;

    SECTION("Adds the codec")
    {
        REQUIRE(RegisterCodec<JPEGCodec>(Registry));

        REQUIRE(!Registry.IsEmpty());
        REQUIRE(Registry.Num() == 1);
        REQUIRE(Registry.Contains(JPEGCodecId()));
        REQUIRE(Registry.Find(JPEGCodecId()) != nullptr);
        REQUIRE(Registry.Find(JPEGCodecId())->GetCodecId() == JPEGCodecId());
        REQUIRE(!Registry.Contains(PNGCodecId()));
    }

    SECTION("Rejects a null codec")
    {
        REQUIRE(!Registry.Register(UniquePtr<ImageCodec>()));
        REQUIRE(Registry.IsEmpty());
    }

    SECTION("Rejects a duplicate codec")
    {
        REQUIRE(RegisterCodec<JPEGCodec>(Registry));
        REQUIRE(!RegisterCodec<JPEGCodec>(Registry));

        REQUIRE(Registry.Num() == 1);
    }

    SECTION("Keeps the registration order")
    {
        RegisterBoth(Registry);

        REQUIRE(Registry.Num() == 2);
        REQUIRE(Registry.GetCodecs()[0]->GetCodecId() == JPEGCodecId());
        REQUIRE(Registry.GetCodecs()[1]->GetCodecId() == PNGCodecId());
    }
}

TEST_CASE("MediaIO.Codec.Registry.Unregister", "[MediaIO][Codec][Registry]")
{
    CodecRegistry Registry;

    RegisterBoth(Registry);

    SECTION("Removes the right codec and keeps the order of the others")
    {
        REQUIRE(Registry.Unregister(JPEGCodecId()));

        REQUIRE(Registry.Num() == 1);
        REQUIRE(!Registry.Contains(JPEGCodecId()));
        REQUIRE(Registry.GetCodecs()[0]->GetCodecId() == PNGCodecId());
    }

    SECTION("A codec registered again goes to the end")
    {
        REQUIRE(Registry.Unregister(JPEGCodecId()));
        REQUIRE(RegisterCodec<JPEGCodec>(Registry));

        REQUIRE(Registry.GetCodecs()[0]->GetCodecId() == PNGCodecId());
        REQUIRE(Registry.GetCodecs()[1]->GetCodecId() == JPEGCodecId());
    }

    SECTION("The same codec twice")
    {
        REQUIRE(Registry.Unregister(PNGCodecId()));
        REQUIRE(!Registry.Unregister(PNGCodecId()));
    }

    SECTION("Unknown and invalid identifiers")
    {
        REQUIRE(!Registry.Unregister(MediaCodecId(StringView(TEXT("MediaIOTestUnknownCodec")))));
        REQUIRE(!Registry.Unregister(MediaCodecId()));
        REQUIRE(Registry.Num() == 2);
    }
}

TEST_CASE("MediaIO.Codec.Registry.FindByFormat", "[MediaIO][Codec][Registry]")
{
    CodecRegistry Registry;

    RegisterBoth(Registry);

    REQUIRE(Registry.FindByFormat(JPEGFormatId()) != nullptr);
    REQUIRE(Registry.FindByFormat(JPEGFormatId())->GetCodecId() == JPEGCodecId());
    REQUIRE(Registry.FindByFormat(PNGFormatId())->GetCodecId() == PNGCodecId());

    REQUIRE(Registry.FindByFormat(MediaFormatId(StringView(TEXT("MediaIOTestUnknownFormat")))) == nullptr);
    REQUIRE(Registry.FindByFormat(MediaFormatId()) == nullptr);
}

TEST_CASE("MediaIO.Codec.Registry.FindByExtension", "[MediaIO][Codec][Registry]")
{
    CodecRegistry Registry;

    RegisterBoth(Registry);

    SECTION("JPEG extensions")
    {
        const TCHAR* Extensions[] = { TEXT("jpg"), TEXT("jpeg"), TEXT(".jpg"), TEXT(".jpeg"), TEXT("JPG"), TEXT(".JPG"), TEXT("Jpeg") };

        for (const TCHAR* Extension : Extensions)
        {
            const ImageCodec* Codec = Registry.FindByExtension(String(Extension));

            REQUIRE(Codec != nullptr);
            REQUIRE(Codec->GetCodecId() == JPEGCodecId());
        }
    }

    SECTION("PNG extensions")
    {
        const TCHAR* Extensions[] = { TEXT("png"), TEXT(".png"), TEXT("PNG"), TEXT(".PNG") };

        for (const TCHAR* Extension : Extensions)
        {
            const ImageCodec* Codec = Registry.FindByExtension(String(Extension));

            REQUIRE(Codec != nullptr);
            REQUIRE(Codec->GetCodecId() == PNGCodecId());
        }
    }

    SECTION("Unknown extensions")
    {
        REQUIRE(Registry.FindByExtension(String(TEXT("gif"))) == nullptr);
        REQUIRE(Registry.FindByExtension(String(TEXT(".gif"))) == nullptr);
        REQUIRE(Registry.FindByExtension(String(TEXT("jpgx"))) == nullptr);
        REQUIRE(Registry.FindByExtension(String(TEXT("jp"))) == nullptr);
    }

    SECTION("Empty extensions")
    {
        REQUIRE(Registry.FindByExtension(String()) == nullptr);
        REQUIRE(Registry.FindByExtension(String(TEXT("."))) == nullptr);
    }
}

TEST_CASE("MediaIO.Codec.Registry.FindDecoder", "[MediaIO][Codec][Registry]")
{
    CodecRegistry Registry;

    RegisterBoth(Registry);

    SECTION("Identifies a JPEG and a PNG by their content")
    {
        const ImageCodec* JpegCodec = Registry.FindDecoder(JPEGData::JPEGColorBaseline, sizeof(JPEGData::JPEGColorBaseline));
        const ImageCodec* PngCodec = Registry.FindDecoder(PNGData::PNGRGBA8, sizeof(PNGData::PNGRGBA8));

        REQUIRE(JpegCodec != nullptr);
        REQUIRE(PngCodec != nullptr);
        REQUIRE(JpegCodec->GetCodecId() == JPEGCodecId());
        REQUIRE(PngCodec->GetCodecId() == PNGCodecId());
    }

    SECTION("Unknown content")
    {
        const uint8 Text[] = { 'H', 'e', 'l', 'l', 'o', ' ', 'w', 'o', 'r', 'l', 'd', '!' };

        REQUIRE(Registry.FindDecoder(Text, sizeof(Text)) == nullptr);
    }

    SECTION("Empty and too short buffers")
    {
        const uint8 OneByte[] = { 0xFF };

        REQUIRE(Registry.FindDecoder(nullptr, 0) == nullptr);
        REQUIRE(Registry.FindDecoder(JPEGData::JPEGColorBaseline, 0) == nullptr);
        REQUIRE(Registry.FindDecoder(OneByte, sizeof(OneByte)) == nullptr);
        REQUIRE(Registry.FindDecoder(PNGData::PNGRGBA8, 7) == nullptr);
    }

    SECTION("A signature alone is enough")
    {
        const uint8 JpegSignature[] = { 0xFF, 0xD8 };

        REQUIRE(Registry.FindDecoder(JpegSignature, sizeof(JpegSignature)) != nullptr);
        REQUIRE(Registry.FindDecoder(PNGData::PNGRGBA8, 8) != nullptr);
    }
}

TEST_CASE("MediaIO.Codec.Registry.FindEncoder", "[MediaIO][Codec][Registry]")
{
    CodecRegistry Registry;

    RegisterBoth(Registry);

    SECTION("Finds a codec able to write the image")
    {
        const MediaImage Rgba8 = MakeImage(4, 4, EPixelFormat::RGBA8_UNORM);
        const MediaImage Gray8 = MakeImage(4, 4, EPixelFormat::R8_UNORM);
        const MediaImage Rgba16 = MakeImage(4, 4, EPixelFormat::RGBA16_UNORM);

        REQUIRE(Registry.FindEncoder(Rgba8) != nullptr);
        REQUIRE(Registry.FindEncoder(Gray8) != nullptr);

        // JPEG cannot write 16-bit images, PNG can.
        REQUIRE(Registry.FindEncoder(Rgba16) != nullptr);
        REQUIRE(Registry.FindEncoder(Rgba16)->GetCodecId() == PNGCodecId());
    }

    SECTION("The first registered codec able to write the image wins")
    {
        const MediaImage Rgba8 = MakeImage(4, 4, EPixelFormat::RGBA8_UNORM);

        REQUIRE(Registry.FindEncoder(Rgba8)->GetCodecId() == JPEGCodecId());

        CodecRegistry PngFirst;

        REQUIRE(RegisterCodec<PNGCodec>(PngFirst));
        REQUIRE(RegisterCodec<JPEGCodec>(PngFirst));

        REQUIRE(PngFirst.FindEncoder(Rgba8)->GetCodecId() == PNGCodecId());
    }

    SECTION("A forced format selects the codec")
    {
        const MediaImage Rgba8 = MakeImage(4, 4, EPixelFormat::RGBA8_UNORM);
        const MediaImage Rgba16 = MakeImage(4, 4, EPixelFormat::RGBA16_UNORM);

        REQUIRE(Registry.FindEncoder(Rgba8, PNGFormatId())->GetCodecId() == PNGCodecId());
        REQUIRE(Registry.FindEncoder(Rgba8, JPEGFormatId())->GetCodecId() == JPEGCodecId());

        // The forced codec cannot write this image, so no other codec is used.
        REQUIRE(Registry.FindEncoder(Rgba16, JPEGFormatId()) == nullptr);
        REQUIRE(Registry.FindEncoder(Rgba8, MediaFormatId(StringView(TEXT("MediaIOTestUnknownFormat")))) == nullptr);
    }

    SECTION("An image no codec can write")
    {
        // The pixels are not allocated.
        const MediaImage NoPixels(4, 4, EPixelFormat::RGBA8_UNORM);

        // No description at all.
        const MediaImage Empty;

        // Allocated, but neither codec writes signed normalized formats.
        MediaImage Snorm(4, 4, EPixelFormat::RGBA8_SNORM);

        REQUIRE(Snorm.Allocate());

        REQUIRE(Registry.FindEncoder(NoPixels) == nullptr);
        REQUIRE(Registry.FindEncoder(Empty) == nullptr);
        REQUIRE(Registry.FindEncoder(Snorm) == nullptr);
    }
}

TEST_CASE("MediaIO.Codec.Registry.CodecProperties", "[MediaIO][Codec][Registry]")
{
    SECTION("JPEG")
    {
        const JPEGCodec Codec;

        REQUIRE(Codec.GetCodecId() == JPEGCodecId());
        REQUIRE(Codec.GetFormatId() == JPEGFormatId());
        REQUIRE(Codec.GetMediaType() == MediaType::Image);
        REQUIRE(Codec.SupportsRead());
        REQUIRE(Codec.SupportsWrite());
        REQUIRE(Codec.GetProbeSize() == 2);
        REQUIRE(Codec.CanDecode(JPEGFormatId()));
        REQUIRE(!Codec.CanDecode(PNGFormatId()));

        const Array<String>& Extensions = Codec.GetFileExtensions();

        REQUIRE(Extensions.Num() == 2);
        REQUIRE(StringView(Extensions[0]) == StringView(TEXT("jpg")));
        REQUIRE(StringView(Extensions[1]) == StringView(TEXT("jpeg")));
    }

    SECTION("PNG")
    {
        const PNGCodec Codec;

        REQUIRE(Codec.GetCodecId() == PNGCodecId());
        REQUIRE(Codec.GetFormatId() == PNGFormatId());
        REQUIRE(Codec.GetMediaType() == MediaType::Image);
        REQUIRE(Codec.SupportsRead());
        REQUIRE(Codec.SupportsWrite());
        REQUIRE(Codec.GetProbeSize() == 8);
        REQUIRE(Codec.CanDecode(PNGFormatId()));
        REQUIRE(!Codec.CanDecode(JPEGFormatId()));

        const Array<String>& Extensions = Codec.GetFileExtensions();

        REQUIRE(Extensions.Num() == 1);
        REQUIRE(StringView(Extensions[0]) == StringView(TEXT("png")));
    }
}
