// Copyright Timothée Troudart. All Rights Reserved.

#include "TestImages.hpp"
#include "Codec/JPEGCodec.hpp"
#include "Codec/PNGCodec.hpp"
#include "JPEG/JPEGTestData.hpp"
#include "PNG/PNGTestData.hpp"

using namespace MediaIOTest;

namespace
{
    /**
     * Decodes a buffer and checks the contract of the decoders: whatever the data, the call returns, and a successful decode leaves a valid image.
     *
     * @return true when the decode succeeded.
     */
    bool DecodeKeepsTheContract(const ImageCodec& InCodec, const uint8* InData, SIZE_T InSize)
    {
        MediaImage Image;

        const MediaCodecResult Result = InCodec.Decode(InData, InSize, Image);

        if (Result == MediaCodecResult::Success)
        {
            return Image.IsInitialized() && Image.IsDataLayoutValid();
        }

        // A failed decode never leaves an image that claims to be initialized with a wrong layout.
        return !Image.IsInitialized() || Image.IsDataLayoutValid();
    }

    /**
     * Fills a buffer with random bytes.
     */
    void FillRandom(Array<uint8>& OutData, RandomStream& InRandom, uint32 InSize)
    {
        OutData.Clear();

        for (uint32 Index = 0; Index < InSize; ++Index)
        {
            OutData.Add(static_cast<uint8>(InRandom.Next() >> 11));
        }
    }
}

TEST_CASE("MediaIO.Codec.Robustness.RandomBuffers", "[MediaIO][Codec][Robustness]")
{
    const JPEGCodec Jpeg;
    const PNGCodec Png;

    RandomStream Random(0xC0DEC0DEu);

    SECTION("Probe never reads outside the buffer")
    {
        Array<uint8> Data;

        for (uint32 Iteration = 0; Iteration < 500; ++Iteration)
        {
            FillRandom(Data, Random, Random.Next() % 40u);

            // The results do not matter, the calls must simply return.
            (void) Jpeg.Probe(Data.Data(), Data.Num());
            (void) Png.Probe(Data.Data(), Data.Num());
        }

        SUCCEED();
    }

    SECTION("Decode of random bytes")
    {
        Array<uint8> Data;

        for (uint32 Iteration = 0; Iteration < 300; ++Iteration)
        {
            FillRandom(Data, Random, Random.Next() % 300u);

            REQUIRE(DecodeKeepsTheContract(Jpeg, Data.Data(), Data.Num()));
            REQUIRE(DecodeKeepsTheContract(Png, Data.Data(), Data.Num()));
        }
    }

    SECTION("Decode of random bytes behind a valid signature")
    {
        const uint8 JpegSignature[] = { 0xFF, 0xD8 };
        const uint8 PngSignature[] = { 0x89, 0x50, 0x4E, 0x47, 0x0D, 0x0A, 0x1A, 0x0A };

        Array<uint8> JpegData;
        Array<uint8> PngData;

        for (uint32 Iteration = 0; Iteration < 300; ++Iteration)
        {
            FillRandom(JpegData, Random, Random.Next() % 300u);
            FillRandom(PngData, Random, Random.Next() % 300u);

            JpegData.Insert(0, JpegSignature, sizeof(JpegSignature));
            PngData.Insert(0, PngSignature, sizeof(PngSignature));

            REQUIRE(DecodeKeepsTheContract(Jpeg, JpegData.Data(), JpegData.Num()));
            REQUIRE(DecodeKeepsTheContract(Png, PngData.Data(), PngData.Num()));
        }
    }

    SECTION("Each codec rejects the data of the other")
    {
        MediaImage Image;

        REQUIRE(Jpeg.Decode(PNGData::PNGRGBA8, sizeof(PNGData::PNGRGBA8), Image) != MediaCodecResult::Success);
        REQUIRE(Png.Decode(JPEGData::JPEGColorBaseline, sizeof(JPEGData::JPEGColorBaseline), Image) != MediaCodecResult::Success);
        REQUIRE(!Image.HasData());
    }
}

TEST_CASE("MediaIO.Codec.Robustness.Truncated", "[MediaIO][Codec][Robustness]")
{
    const JPEGCodec Jpeg;
    const PNGCodec Png;

    SECTION("A PNG cut at every length")
    {
        for (SIZE_T Size = 0; Size < sizeof(PNGData::PNGRGBA8); ++Size)
        {
            CAPTURE(Size);

            REQUIRE(DecodeKeepsTheContract(Png, PNGData::PNGRGBA8, Size));
        }
    }

    SECTION("An interlaced PNG cut at every length")
    {
        for (SIZE_T Size = 0; Size < sizeof(PNGData::PNGRGBA16Interlaced); ++Size)
        {
            CAPTURE(Size);

            REQUIRE(DecodeKeepsTheContract(Png, PNGData::PNGRGBA16Interlaced, Size));
        }
    }

    SECTION("A palette PNG cut at every length")
    {
        for (SIZE_T Size = 0; Size < sizeof(PNGData::PNGPalette8Trns); ++Size)
        {
            CAPTURE(Size);

            REQUIRE(DecodeKeepsTheContract(Png, PNGData::PNGPalette8Trns, Size));
        }
    }

    SECTION("A JPEG cut at every length")
    {
        for (SIZE_T Size = 0; Size < sizeof(JPEGData::JPEGColorBaseline); ++Size)
        {
            CAPTURE(Size);

            REQUIRE(DecodeKeepsTheContract(Jpeg, JPEGData::JPEGColorBaseline, Size));
        }
    }

    SECTION("A progressive JPEG cut at every length")
    {
        for (SIZE_T Size = 0; Size < sizeof(JPEGData::JPEGColorProgressive); ++Size)
        {
            CAPTURE(Size);

            REQUIRE(DecodeKeepsTheContract(Jpeg, JPEGData::JPEGColorProgressive, Size));
        }
    }

    SECTION("A cut PNG or JPEG never decodes successfully when most of it is missing")
    {
        MediaImage Image;

        REQUIRE(Png.Decode(PNGData::PNGRGBA8, sizeof(PNGData::PNGRGBA8) / 2, Image) != MediaCodecResult::Success);
        REQUIRE(Jpeg.Decode(JPEGData::JPEGGradient, JPEGData::GradientScanOffset + 4, Image) != MediaCodecResult::Success);
    }
}

TEST_CASE("MediaIO.Codec.Robustness.Mutated", "[MediaIO][Codec][Robustness]")
{
    const JPEGCodec Jpeg;
    const PNGCodec Png;

    // The mutated bytes follow the headers: the header of a file holds its dimensions, and an image of a billion pixels is not a robustness test.
    constexpr SIZE_T PNGFirstMutatedByte = 33;
    constexpr uint8 Masks[] = { 0x01, 0x80, 0xFF };

    SECTION("PNG")
    {
        Array<uint8> Data;

        Data.Append(PNGData::PNGRGBA8, sizeof(PNGData::PNGRGBA8));

        for (SIZE_T Index = PNGFirstMutatedByte; Index < Data.Num(); ++Index)
        {
            const uint8 Original = Data[Index];

            for (const uint8 Mask : Masks)
            {
                CAPTURE(Index, Mask);

                Data[Index] = static_cast<uint8>(Original ^ Mask);

                REQUIRE(DecodeKeepsTheContract(Png, Data.Data(), Data.Num()));
            }

            Data[Index] = Original;
        }
    }

    SECTION("Interlaced PNG")
    {
        Array<uint8> Data;

        Data.Append(PNGData::PNGRGBA8Interlaced, sizeof(PNGData::PNGRGBA8Interlaced));

        for (SIZE_T Index = PNGFirstMutatedByte; Index < Data.Num(); ++Index)
        {
            const uint8 Original = Data[Index];

            for (const uint8 Mask : Masks)
            {
                CAPTURE(Index, Mask);

                Data[Index] = static_cast<uint8>(Original ^ Mask);

                REQUIRE(DecodeKeepsTheContract(Png, Data.Data(), Data.Num()));
            }

            Data[Index] = Original;
        }
    }

    SECTION("JPEG")
    {
        Array<uint8> Data;

        Data.Append(JPEGData::JPEGGradient, sizeof(JPEGData::JPEGGradient));

        for (SIZE_T Index = JPEGData::GradientScanOffset; Index < Data.Num(); ++Index)
        {
            const uint8 Original = Data[Index];

            for (const uint8 Mask : Masks)
            {
                CAPTURE(Index, Mask);

                Data[Index] = static_cast<uint8>(Original ^ Mask);

                REQUIRE(DecodeKeepsTheContract(Jpeg, Data.Data(), Data.Num()));
            }

            Data[Index] = Original;
        }
    }
}
