// Copyright Timothée Troudart. All Rights Reserved.

#pragma once

#include "CoreTest.h"

#include "Media/MediaImage.hpp"
#include "Codec/CodecRegistry.hpp"

/**
 * Helpers shared by the MediaIO tests: deterministic images, image comparison and codec registration.
 */
namespace MediaIOTest
{
    // MARK: - Pixel Formats

    /**
     * Returns the number of bytes of one pixel of the formats handled by the codecs, or zero for any other format.
     */
    inline uint32 GetPixelSize(EPixelFormat InFormat)
    {
        switch (InFormat)
        {
            case EPixelFormat::R8_UNORM:
            return 1;

            case EPixelFormat::R16_UNORM:
            return 2;

            case EPixelFormat::RGBA8_UNORM:
            case EPixelFormat::RGBA8_SRGB:
            case EPixelFormat::BGRA8_UNORM:
            case EPixelFormat::BGRA8_SRGB:
            return 4;

            case EPixelFormat::RGBA16_UNORM:
            return 8;

            default:
            return 0;
        }
    }

    /**
     * Checks whether a format has a fourth, alpha, channel.
     */
    inline bool HasAlphaChannel(EPixelFormat InFormat)
    {
        return GetPixelSize(InFormat) >= 4;
    }

    /** The pixel formats the PNG encoder accepts. */
    inline constexpr EPixelFormat PNGFormats[] =
    {
        EPixelFormat::R8_UNORM,
        EPixelFormat::R16_UNORM,
        EPixelFormat::RGBA8_UNORM,
        EPixelFormat::RGBA8_SRGB,
        EPixelFormat::BGRA8_UNORM,
        EPixelFormat::BGRA8_SRGB,
        EPixelFormat::RGBA16_UNORM,
    };

    /** The pixel formats the JPEG encoder accepts. */
    inline constexpr EPixelFormat JPEGFormats[] =
    {
        EPixelFormat::R8_UNORM,
        EPixelFormat::RGBA8_UNORM,
        EPixelFormat::RGBA8_SRGB,
        EPixelFormat::BGRA8_UNORM,
        EPixelFormat::BGRA8_SRGB,
    };

    // MARK: - Image Construction

    /**
     * Returns a byte that depends on the pixel position, the byte index inside the pixel and a seed.
     */
    inline uint8 PatternByte(uint32 InX, uint32 InY, uint32 InByte, uint32 InSeed)
    {
        return static_cast<uint8>((InX * 37u + InY * 91u + InByte * 53u + InSeed * 17u + (InX ^ InY) * 5u + 11u) & 0xFFu);
    }

    /**
     * Fills the pixels of an allocated image with a deterministic pattern.
     *
     * The alpha channel is opaque when the alpha mode of the image is None, because the codecs do not store it and return it opaque.
     */
    inline void FillPattern(MediaImage& InImage, uint32 InSeed = 0)
    {
        const uint32 PixelSize = GetPixelSize(InImage.GetPixelFormat());
        const bool bOpaqueAlpha = HasAlphaChannel(InImage.GetPixelFormat()) && InImage.GetAlphaMode() == MediaAlphaMode::None;

        for (uint32 Y = 0; Y < InImage.GetHeight(); ++Y)
        {
            uint8* Row = InImage.GetData() + static_cast<SIZE_T>(Y) * InImage.GetRowPitch();

            for (uint32 X = 0; X < InImage.GetWidth(); ++X)
            {
                uint8* Pixel = Row + static_cast<SIZE_T>(X) * PixelSize;

                for (uint32 Byte = 0; Byte < PixelSize; ++Byte)
                {
                    Pixel[Byte] = PatternByte(X, Y, Byte, InSeed);
                }

                if (bOpaqueAlpha)
                {
                    for (uint32 Byte = (PixelSize == 8 ? 6u : 3u); Byte < PixelSize; ++Byte)
                    {
                        Pixel[Byte] = 0xFF;
                    }
                }
            }
        }
    }

    /**
     * Creates an allocated image filled with a deterministic pattern.
     *
     * @param InExtraRowPitch Bytes added to the end of every row.
     */
    inline MediaImage MakeImage(uint32 InWidth, uint32 InHeight, EPixelFormat InFormat, MediaAlphaMode InAlphaMode = MediaAlphaMode::None, uint32 InSeed = 0, uint32 InExtraRowPitch = 0)
    {
        MediaImage Image(InWidth, InHeight, InFormat, InAlphaMode);

        const bool bAllocated = Image.Allocate(Image.ComputeMinimumRowPitch() + InExtraRowPitch);

        if (bAllocated)
        {
            FillPattern(Image, InSeed);
        }

        return Image;
    }

    /**
     * Creates an allocated RGBA8_SRGB or R8_UNORM image holding a smooth gradient, which JPEG compression keeps close to the original.
     */
    inline MediaImage MakeGradientImage(uint32 InWidth, uint32 InHeight, EPixelFormat InFormat)
    {
        MediaImage Image(InWidth, InHeight, InFormat, MediaAlphaMode::None);

        const bool bAllocated = Image.Allocate();

        if (!bAllocated)
        {
            return Image;
        }

        const uint32 PixelSize = GetPixelSize(InFormat);
        const bool bBGR = InFormat == EPixelFormat::BGRA8_UNORM || InFormat == EPixelFormat::BGRA8_SRGB;

        for (uint32 Y = 0; Y < InHeight; ++Y)
        {
            uint8* Row = Image.GetData() + static_cast<SIZE_T>(Y) * Image.GetRowPitch();

            for (uint32 X = 0; X < InWidth; ++X)
            {
                uint8* Pixel = Row + static_cast<SIZE_T>(X) * PixelSize;

                const uint8 Red = static_cast<uint8>((X * 255u) / (InWidth > 1 ? InWidth - 1u : 1u));
                const uint8 Green = static_cast<uint8>((Y * 255u) / (InHeight > 1 ? InHeight - 1u : 1u));
                const uint8 Blue = 128;

                if (PixelSize == 1)
                {
                    Pixel[0] = static_cast<uint8>((Red + Green) / 2u);
                }
                else
                {
                    Pixel[bBGR ? 2 : 0] = Red;
                    Pixel[1] = Green;
                    Pixel[bBGR ? 0 : 2] = Blue;
                    Pixel[3] = 0xFF;
                }
            }
        }

        return Image;
    }

    // MARK: - Pixel Access

    /**
     * Returns a pointer to the first byte of a pixel.
     */
    inline const uint8* GetPixel(const MediaImage& InImage, uint32 InX, uint32 InY)
    {
        return InImage.GetData() + static_cast<SIZE_T>(InY) * InImage.GetRowPitch() + static_cast<SIZE_T>(InX) * GetPixelSize(InImage.GetPixelFormat());
    }

    /**
     * Reads a 16-bit channel of a pixel.
     */
    inline uint32 GetChannel16(const MediaImage& InImage, uint32 InX, uint32 InY, uint32 InChannel)
    {
        const uint8* Pixel = GetPixel(InImage, InX, InY) + InChannel * 2u;

        return static_cast<uint32>(Pixel[0]) | (static_cast<uint32>(Pixel[1]) << 8);
    }

    // MARK: - Comparison

    /**
     * Checks that two images have the same description (size, pixel format and alpha mode).
     */
    inline bool HaveSameDescription(const MediaImage& InA, const MediaImage& InB)
    {
        return InA.GetWidth() == InB.GetWidth() && InA.GetHeight() == InB.GetHeight() && InA.GetPixelFormat() == InB.GetPixelFormat() && InA.GetAlphaMode() == InB.GetAlphaMode();
    }

    /**
     * Checks that two images hold exactly the same pixels. The padding at the end of the rows is ignored.
     */
    inline bool PixelsEqual(const MediaImage& InA, const MediaImage& InB)
    {
        if (!HaveSameDescription(InA, InB) || !InA.HasData() || !InB.HasData())
        {
            return false;
        }

        const SIZE_T RowBytes = static_cast<SIZE_T>(InA.GetWidth()) * GetPixelSize(InA.GetPixelFormat());

        for (uint32 Y = 0; Y < InA.GetHeight(); ++Y)
        {
            if (Memory::Memcompare(GetPixel(InA, 0, Y), GetPixel(InB, 0, Y), RowBytes) != 0)
            {
                return false;
            }
        }

        return true;
    }

    /**
     * Returns the largest difference between two 8-bit channels of two images of the same description, or 0xFFFF when they cannot be compared.
     */
    inline uint32 MaxChannelDifference(const MediaImage& InA, const MediaImage& InB)
    {
        if (!HaveSameDescription(InA, InB) || !InA.HasData() || !InB.HasData() || GetPixelSize(InA.GetPixelFormat()) > 4)
        {
            return 0xFFFF;
        }

        const SIZE_T RowBytes = static_cast<SIZE_T>(InA.GetWidth()) * GetPixelSize(InA.GetPixelFormat());

        uint32 MaxDifference = 0;

        for (uint32 Y = 0; Y < InA.GetHeight(); ++Y)
        {
            const uint8* RowA = GetPixel(InA, 0, Y);
            const uint8* RowB = GetPixel(InB, 0, Y);

            for (SIZE_T Byte = 0; Byte < RowBytes; ++Byte)
            {
                const uint32 A = RowA[Byte];
                const uint32 B = RowB[Byte];
                const uint32 Difference = A > B ? A - B : B - A;

                if (Difference > MaxDifference)
                {
                    MaxDifference = Difference;
                }
            }
        }

        return MaxDifference;
    }

    /**
     * Checks that every 8-bit channel of a pixel is within a tolerance of the expected values.
     */
    inline bool PixelNear(const MediaImage& InImage, uint32 InX, uint32 InY, const uint8 (&InExpected)[4], uint32 InTolerance)
    {
        const uint8* Pixel = GetPixel(InImage, InX, InY);

        for (uint32 Channel = 0; Channel < 4; ++Channel)
        {
            const uint32 A = Pixel[Channel];
            const uint32 B = InExpected[Channel];
            const uint32 Difference = A > B ? A - B : B - A;

            if (Difference > InTolerance)
            {
                return false;
            }
        }

        return true;
    }

    // MARK: - Reference Images

    /**
     * Returns the format a PNG encoded with a pixel format is decoded to. BGRA images come back as RGBA, with the same transfer function.
     */
    inline EPixelFormat GetPNGDecodedFormat(EPixelFormat InFormat)
    {
        switch (InFormat)
        {
            case EPixelFormat::BGRA8_UNORM:
            return EPixelFormat::RGBA8_UNORM;

            case EPixelFormat::BGRA8_SRGB:
            return EPixelFormat::RGBA8_SRGB;

            default:
            return InFormat;
        }
    }

    /**
     * Builds the image a lossless codec must return for a source image: the same pixels in the decoded format, with the red and blue channels swapped for BGRA sources.
     */
    inline MediaImage MakePNGReference(const MediaImage& InSource)
    {
        MediaImage Reference(InSource.GetWidth(), InSource.GetHeight(), GetPNGDecodedFormat(InSource.GetPixelFormat()), InSource.GetAlphaMode());

        if (!Reference.Allocate())
        {
            return Reference;
        }

        const uint32 PixelSize = GetPixelSize(InSource.GetPixelFormat());
        const bool bBGR = InSource.GetPixelFormat() == EPixelFormat::BGRA8_UNORM || InSource.GetPixelFormat() == EPixelFormat::BGRA8_SRGB;

        for (uint32 Y = 0; Y < InSource.GetHeight(); ++Y)
        {
            const uint8* SourceRow = GetPixel(InSource, 0, Y);
            uint8* ReferenceRow = Reference.GetData() + static_cast<SIZE_T>(Y) * Reference.GetRowPitch();

            for (SIZE_T Byte = 0; Byte < static_cast<SIZE_T>(InSource.GetWidth()) * PixelSize; ++Byte)
            {
                ReferenceRow[Byte] = SourceRow[Byte];
            }

            if (bBGR)
            {
                for (uint32 X = 0; X < InSource.GetWidth(); ++X)
                {
                    uint8* Pixel = ReferenceRow + static_cast<SIZE_T>(X) * 4u;
                    const uint8 Blue = Pixel[0];

                    Pixel[0] = Pixel[2];
                    Pixel[2] = Blue;
                }
            }
        }

        return Reference;
    }

    // MARK: - Random Data

    /**
     * Small deterministic random number generator, so that failing tests can be reproduced.
     */
    class RandomStream final
    {
    public:
        explicit RandomStream(uint32 InSeed)
            : State(InSeed != 0 ? InSeed : 0x9E3779B9u)
        {
        }

        /** Returns the next 32-bit value. */
        uint32 Next()
        {
            State ^= State << 13;
            State ^= State >> 17;
            State ^= State << 5;

            return State;
        }

    private:
        uint32 State;
    };

    // MARK: - Registry

    /**
     * Registers a new codec of type CodecType in a registry.
     */
    template<typename CodecType>
    bool RegisterCodec(CodecRegistry& InRegistry)
    {
        UniquePtr<ImageCodec> Codec = MakeUnique<CodecType>();

        return InRegistry.Register(Move(Codec));
    }
}
