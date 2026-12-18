// Copyright Timothée Troudart. All Rights Reserved.

#include "PNGCodec.hpp"

extern "C"
{
#include <png.h>
}

#include <setjmp.h>

namespace
{
	/** Memory category of the temporary allocations made by the PNG codec. */
	MemoryCategory PNGCodecMemory(TEXT("PNGCodecMemory"));

	/** Default zlib compression level used by the PNG encoder. */
	constexpr int PNGCompressionLevel = 6;

	/** Size of the buffer libpng compresses into before calling the write callback. */
	constexpr SIZE_T PNGCompressionBufferSize = 64u * 1024u;

	/** Upper bound of the capacity reserved up front for the encoded stream. */
	constexpr SIZE_T PNGMaxInitialReserve = 64u * 1024u * 1024u;

	/** Gamma value, in libpng fixed point, written for linear images. */
	constexpr png_fixed_point PNGLinearGamma = 100000;

	/** Range of gamma values, in libpng fixed point, that is read as linear. */
	constexpr png_fixed_point PNGLinearGammaMin = 95000;
	constexpr png_fixed_point PNGLinearGammaMax = 105000;

	/**
	 * Returns whether the host stores multi-byte integers least significant byte first.
	 */
	FORCEINLINE bool IsLittleEndian() noexcept
	{
		const uint16 Probe = 1u;

		return *reinterpret_cast<const uint8*>(&Probe) == 1u;
	}

	/**
	 * Reads an unaligned native-endian 16-bit value.
	 */
	FORCEINLINE uint32 LoadUInt16(const uint8* InSource) noexcept
	{
		uint16 Value = 0;

		Memory::Memcopy(&Value, InSource, sizeof(uint16));

		return Value;
	}

	/**
	 * Writes an unaligned native-endian 16-bit value.
	 */
	FORCEINLINE void StoreUInt16(uint8* OutDestination, const uint32 InValue) noexcept
	{
		const uint16 Value = static_cast<uint16>(InValue);

		Memory::Memcopy(OutDestination, &Value, sizeof(uint16));
	}
}

namespace
{
	/**
	 * libpng error manager used to convert libpng fatal errors into controlled MediaCodecResult failures.
	 */
	struct PNGErrorManager final
	{
		jmp_buf JumpBuffer;
	};

	/**
	 * libpng fatal error callback.
	 */
	FORCEINLINE void PNGErrorExit(png_struct* InPng, const char* InMessage) noexcept
	{
		(void) InMessage;

		PNGErrorManager* ErrorManager = static_cast<PNGErrorManager*>(png_get_error_ptr(InPng));

		longjmp(ErrorManager->JumpBuffer, 1);
	}

	/**
	 * libpng warning callback.
	 *
	 * Warnings concern recoverable problems (for example a damaged ancillary chunk) and are ignored instead of being printed.
	 */
	FORCEINLINE void PNGWarning(png_struct* InPng, const char* InMessage) noexcept
	{
		(void) InPng;
		(void) InMessage;
	}

	/**
	 * Installs the MediaIO/libpng error callbacks.
	 */
	FORCEINLINE void InitializePNGErrorManager(png_struct* InPng, PNGErrorManager& OutErrorManager) noexcept
	{
		png_set_error_fn(InPng, &OutErrorManager, PNGErrorExit, PNGWarning);
	}
}


// MARK: - PNG Pixel Formats

namespace
{
	/**
	 * Returns whether a pixel format is supported by the PNG encoder.
	 */
	FORCEINLINE bool IsPNGEncodableFormat(const EPixelFormat InFormat) noexcept
	{
		return InFormat == EPixelFormat::R8_UNORM || InFormat == EPixelFormat::R16_UNORM || InFormat == EPixelFormat::RGBA8_UNORM || InFormat == EPixelFormat::BGRA8_UNORM || InFormat == EPixelFormat::RGBA8_SRGB || InFormat == EPixelFormat::BGRA8_SRGB || InFormat == EPixelFormat::RGBA16_UNORM;
	}

	/**
	 * Returns the number of bytes occupied by one pixel of a PNG-compatible pixel format.
	 */
	FORCEINLINE uint32 GetPNGPixelSize(const EPixelFormat InFormat) noexcept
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
	 * Returns the pixel format a decoded PNG image is normalized to.
	 *
	 * @param bInGrayscale Whether the image is a grayscale image.
	 * @param bInTransparent Whether the image has an alpha channel or a transparency chunk.
	 * @param bInSixteenBit Whether the image has 16 bits per channel.
	 * @param bInLinear Whether the 8-bit color channels are linear instead of sRGB encoded.
	 */
	FORCEINLINE EPixelFormat SelectPNGDecodedFormat(const bool bInGrayscale, const bool bInTransparent, const bool bInSixteenBit, const bool bInLinear) noexcept
	{
		if (bInGrayscale && !bInTransparent)
		{
			return bInSixteenBit ? EPixelFormat::R16_UNORM : EPixelFormat::R8_UNORM;
		}

		if (bInSixteenBit)
		{
			return EPixelFormat::RGBA16_UNORM;
		}

		return bInLinear ? EPixelFormat::RGBA8_UNORM : EPixelFormat::RGBA8_SRGB;
	}

	/**
	 * Returns whether the file declares its color channels as linear.
	 *
	 * An sRGB chunk always wins. Otherwise only an explicit gamma of 1.0 is considered linear, files without gamma information are assumed to be sRGB.
	 */
	FORCEINLINE bool IsPNGLinear(const png_struct* InPng, const png_info* InInfo) noexcept
	{
		if (png_get_valid(InPng, InInfo, PNG_INFO_sRGB) != 0)
		{
			return false;
		}

		png_fixed_point FileGamma = 0;

		if (png_get_gAMA_fixed(InPng, InInfo, &FileGamma) == 0)
		{
			return false;
		}

		return FileGamma >= PNGLinearGammaMin && FileGamma <= PNGLinearGammaMax;
	}

	/**
	 * Releases the temporary row used to convert premultiplied pixels, if one was allocated.
	 */
	FORCEINLINE void FreeScratchRow(uint8* InScratchRow) noexcept
	{
		if (InScratchRow != nullptr)
		{
			Memory::Free(InScratchRow);
		}
	}

	/**
	 * Converts one row of premultiplied 8-bit RGBA or BGRA pixels to straight alpha.
	 */
	FORCEINLINE void UnpremultiplyRow8(const uint8* InSource, uint8* OutDestination, const uint32 InWidth) noexcept
	{
		for (uint32 X = 0; X < InWidth; ++X)
		{
			const uint8* SourcePixel = InSource + static_cast<SIZE_T>(X) * 4u;
			uint8* DestinationPixel = OutDestination + static_cast<SIZE_T>(X) * 4u;

			const uint32 Alpha = SourcePixel[3];

			if (Alpha == 0u)
			{
				DestinationPixel[0] = 0u;
				DestinationPixel[1] = 0u;
				DestinationPixel[2] = 0u;
			}
			else if (Alpha == 255u)
			{
				DestinationPixel[0] = SourcePixel[0];
				DestinationPixel[1] = SourcePixel[1];
				DestinationPixel[2] = SourcePixel[2];
			}
			else
			{
				const uint32 Half = Alpha / 2u;

				for (uint32 Channel = 0; Channel < 3u; ++Channel)
				{
					const uint32 Value = (static_cast<uint32>(SourcePixel[Channel]) * 255u + Half) / Alpha;

					DestinationPixel[Channel] = static_cast<uint8>(Value > 255u ? 255u : Value);
				}
			}

			DestinationPixel[3] = static_cast<uint8>(Alpha);
		}
	}

	/**
	 * Converts one row of premultiplied 16-bit RGBA pixels to straight alpha.
	 */
	FORCEINLINE void UnpremultiplyRow16(const uint8* InSource, uint8* OutDestination, const uint32 InWidth) noexcept
	{
		for (uint32 X = 0; X < InWidth; ++X)
		{
			const uint8* SourcePixel = InSource + static_cast<SIZE_T>(X) * 8u;
			uint8* DestinationPixel = OutDestination + static_cast<SIZE_T>(X) * 8u;

			const uint32 Alpha = LoadUInt16(SourcePixel + 6u);

			for (uint32 Channel = 0; Channel < 3u; ++Channel)
			{
				uint32 Value = 0u;

				if (Alpha != 0u)
				{
					const uint32 Premultiplied = LoadUInt16(SourcePixel + Channel * 2u);

					// Premultiplied * 65535 + Alpha / 2 stays below 2^32, so 32-bit arithmetic is enough.
					Value = (Premultiplied * 65535u + Alpha / 2u) / Alpha;

					if (Value > 65535u)
					{
						Value = 65535u;
					}
				}

				StoreUInt16(DestinationPixel + Channel * 2u, Value);
			}

			StoreUInt16(DestinationPixel + 6u, Alpha);
		}
	}
}

namespace
{
	/**
	 * Read cursor over an encoded PNG stream held in memory.
	 */
	struct PNGMemorySource final
	{
		const uint8* Data = nullptr;

		SIZE_T Size = 0;

		SIZE_T Offset = 0;
	};

	/**
	 * libpng read callback copying the next bytes of the in-memory stream.
	 */
	FORCEINLINE void PNGReadFromMemory(png_struct* InPng, png_byte* OutBuffer, size_t InLength)
	{
		PNGMemorySource* Source = static_cast<PNGMemorySource*>(png_get_io_ptr(InPng));

		// png_error() does not return: it jumps back to the error handling of Decode().
		if (InLength > Source->Size - Source->Offset)
		{
			png_error(InPng, "Unexpected end of PNG data");
		}

		Memory::Memcopy(OutBuffer, Source->Data + Source->Offset, InLength);

		Source->Offset += InLength;
	}
}

namespace
{
	/**
	 * Destination used by PNG encoding, appending the encoded stream to an array.
	 */
	struct PNGArrayDestination final
	{
		Array<uint8, Heap>* Output = nullptr;
	};

	/**
	 * libpng write callback appending the encoded bytes to the output array.
	 */
	FORCEINLINE void PNGWriteToArray(png_struct* InPng, png_byte* InData, size_t InLength)
	{
		PNGArrayDestination* Destination = static_cast<PNGArrayDestination*>(png_get_io_ptr(InPng));

		Destination->Output->Append(InData, InLength);
	}

	/**
	 * libpng flush callback. The output array has nothing to flush.
	 */
	FORCEINLINE void PNGFlushArray(png_struct* InPng)
	{
		(void) InPng;
	}
}

MediaCodecId PNGCodec::GetCodecId() const noexcept
{
	return GetStaticCodecId();
}

MediaFormatId PNGCodec::GetFormatId() const noexcept
{
	return GetStaticFormatId();
}

MediaCodecId PNGCodec::GetStaticCodecId() noexcept
{
	static const MediaCodecId CodecId(StringView(TEXT("png")));
	return CodecId;
}

MediaFormatId PNGCodec::GetStaticFormatId() noexcept
{
	static const MediaFormatId FormatId(StringView(TEXT("png")));
	return FormatId;
}

bool PNGCodec::CanEncode(const MediaImage& InImage) const noexcept
{
	if (!SupportsWrite())
	{
		return false;
	}

	if (!InImage.HasDimensions())
	{
		return false;
	}

	if (!InImage.HasPixelFormat())
	{
		return false;
	}

	// The pixel storage must match the image description, otherwise Encode() would read outside of it.
	if (!InImage.IsDataLayoutValid())
	{
		return false;
	}

	if (!IsPNGEncodableFormat(InImage.GetPixelFormat()))
	{
		return false;
	}

	// PNG stores the dimensions as 31-bit values.
	if (InImage.GetWidth() > PNG_UINT_31_MAX || InImage.GetHeight() > PNG_UINT_31_MAX)
	{
		return false;
	}

	return true;
}

MediaCodecResult PNGCodec::Decode(const uint8* InData, SIZE_T InDataSize, MediaImage& OutImage, MediaMetadata* OutMetadata) const
{
	if (!SupportsRead())
	{
		return MediaCodecResult::Unsupported;
	}

	if (InData == nullptr || InDataSize == 0)
	{
		return MediaCodecResult::InvalidInput;
	}

	if (!Probe(InData, InDataSize))
	{
		return MediaCodecResult::InvalidData;
	}

	PNGErrorManager ErrorManager{};
	PNGMemorySource Source{};

	Source.Data = InData;
	Source.Size = InDataSize;

	// The error callbacks are installed after the structures exist, because the jump buffer is only armed by the setjmp() below.
	png_struct* Png = png_create_read_struct(PNG_LIBPNG_VER_STRING, nullptr, nullptr, nullptr);

	if (Png == nullptr)
	{
		return MediaCodecResult::OutOfMemory;
	}

	png_info* Info = png_create_info_struct(Png);

	if (Info == nullptr)
	{
		png_destroy_read_struct(&Png, nullptr, nullptr);

		return MediaCodecResult::OutOfMemory;
	}

	InitializePNGErrorManager(Png, ErrorManager);

	png_set_read_fn(Png, &Source, PNGReadFromMemory);

	// PNG allows dimensions up to 2^31 - 1. The memory needed by the image is validated by MediaImage::Allocate() before any pixel is decoded.
	png_set_user_limits(Png, PNG_UINT_31_MAX, PNG_UINT_31_MAX);

	// No object with a destructor is created after this point: libpng errors jump back here without unwinding the stack.
	if (setjmp(ErrorManager.JumpBuffer) != 0)
	{
		png_destroy_read_struct(&Png, &Info, nullptr);

		OutImage.ReleaseData();

		return MediaCodecResult::DecodeError;
	}

	// Read the PNG header chunks without decoding the image data.
	png_read_info(Png, Info);

	png_uint_32 Width = 0;
	png_uint_32 Height = 0;

	int BitDepth = 0;
	int ColorType = 0;
	int InterlaceMethod = 0;

	png_get_IHDR(Png, Info, &Width, &Height, &BitDepth, &ColorType, &InterlaceMethod, nullptr, nullptr);

	if (Width == 0 || Height == 0)
	{
		png_destroy_read_struct(&Png, &Info, nullptr);

		return MediaCodecResult::InvalidData;
	}

	const bool bPalette = ColorType == PNG_COLOR_TYPE_PALETTE;
	const bool bGrayscale = (ColorType & PNG_COLOR_MASK_COLOR) == 0;
	const bool bAlphaChannel = (ColorType & PNG_COLOR_MASK_ALPHA) != 0;
	const bool bTransparencyChunk = png_get_valid(Png, Info, PNG_INFO_tRNS) != 0;
	const bool bTransparent = bAlphaChannel || bTransparencyChunk;
	const bool bSixteenBit = BitDepth == 16;

	// MediaIO normalizes PNG images to the pixel formats of the Core pixel format set, which has no palette, packed or three-channel representation.
	const EPixelFormat OutputFormat = SelectPNGDecodedFormat(bGrayscale, bTransparent, bSixteenBit, IsPNGLinear(Png, Info));

	// Palette images, grayscale images below 8 bits and transparency chunks are expanded to full 8-bit channels (with alpha for transparency chunks).
	if (bPalette || BitDepth < 8 || bTransparencyChunk)
	{
		png_set_expand(Png);
	}

	// Grayscale images with transparency are decoded as RGBA.
	if (bGrayscale && bTransparent)
	{
		png_set_gray_to_rgb(Png);
	}

	// RGB and palette images without transparency receive an opaque alpha channel.
	if (!bGrayscale && !bTransparent)
	{
		png_set_add_alpha(Png, bSixteenBit ? 0xFFFFu : 0xFFu, PNG_FILLER_AFTER);
	}

	// PNG stores 16-bit values most significant byte first.
	if (bSixteenBit && IsLittleEndian())
	{
		png_set_swap(Png);
	}

	// Adam7 interlaced images are read pass by pass, directly into their final location.
	const int PassCount = png_set_interlace_handling(Png);

	png_read_update_info(Png, Info);

	const uint32 PixelSize = GetPNGPixelSize(OutputFormat);

	if (png_get_rowbytes(Png, Info) != static_cast<SIZE_T>(Width) * static_cast<SIZE_T>(PixelSize))
	{
		png_destroy_read_struct(&Png, &Info, nullptr);

		return MediaCodecResult::DecodeError;
	}

	OutImage.SetDescription(Width, Height, OutputFormat, bTransparent ? MediaAlphaMode::Straight : MediaAlphaMode::None);

	if (!OutImage.Allocate())
	{
		png_destroy_read_struct(&Png, &Info, nullptr);

		OutImage.ReleaseData();

		return MediaCodecResult::OutOfMemory;
	}

	const uint32 OutputRowPitch = OutImage.GetRowPitch();

	uint8* OutputData = OutImage.GetData();

	if (OutputData == nullptr || OutputRowPitch < Width * PixelSize)
	{
		png_destroy_read_struct(&Png, &Info, nullptr);

		OutImage.ReleaseData();

		return MediaCodecResult::DecodeError;
	}

	// Decode one PNG row at a time directly into the final MediaImage buffer.
	for (int Pass = 0; Pass < PassCount; ++Pass)
	{
		for (uint32 RowIndex = 0; RowIndex < Height; ++RowIndex)
		{
			png_read_row(Png, OutputData + static_cast<SIZE_T>(RowIndex) * OutputRowPitch, nullptr);
		}
	}

	// The chunks following the image data (IEND and trailing ancillary chunks) are not needed to rebuild the image, so a stream that is complete up to its last pixel is accepted.
	png_destroy_read_struct(&Png, &Info, nullptr);

	OutImage.SetFormat(GetStaticFormatId());
	OutImage.AdvanceVersion();

	// PNG metadata extraction is intentionally kept separate from the pixel decode path. The generic MediaMetadata container can receive supported metadata in a later dedicated metadata implementation without coupling PNG-specific keys to MediaMetadata itself. Until then the container is left untouched, since it may belong to the asset being decoded.
	(void) OutMetadata;

	return MediaCodecResult::Success;
}

MediaCodecResult PNGCodec::Encode(const MediaImage& InImage, Array<uint8, Heap>& OutData, const MediaMetadata* InMetadata) const
{
	if (!SupportsWrite())
	{
		return MediaCodecResult::Unsupported;
	}

	OutData.Clear();

	if (!CanEncode(InImage))
	{
		return MediaCodecResult::Unsupported;
	}

	const uint32 Width = InImage.GetWidth();
	const uint32 Height = InImage.GetHeight();
	const EPixelFormat PixelFormat = InImage.GetPixelFormat();

	const uint32 SourcePixelSize = GetPNGPixelSize(PixelFormat);

	if (Width == 0 || Height == 0 || SourcePixelSize == 0)
	{
		return MediaCodecResult::InvalidInput;
	}

	const uint8* SourceData = InImage.GetData();

	if (SourceData == nullptr)
	{
		return MediaCodecResult::InvalidInput;
	}

	const uint32 SourceRowPitch = InImage.GetRowPitch();

	const SIZE_T MinimumRowPitch = static_cast<SIZE_T>(Width) * static_cast<SIZE_T>(SourcePixelSize);

	if (static_cast<SIZE_T>(SourceRowPitch) < MinimumRowPitch)
	{
		return MediaCodecResult::InvalidInput;
	}

	const bool bGrayscale = PixelFormat == EPixelFormat::R8_UNORM || PixelFormat == EPixelFormat::R16_UNORM;
	const bool bSixteenBit = PixelFormat == EPixelFormat::R16_UNORM || PixelFormat == EPixelFormat::RGBA16_UNORM;
	const bool bBGR = PixelFormat == EPixelFormat::BGRA8_UNORM || PixelFormat == EPixelFormat::BGRA8_SRGB;

	// An alpha mode of None means the alpha byte of RGBA and BGRA images is padding, so it is not written.
	const bool bWriteAlpha = !bGrayscale && InImage.GetAlphaMode() != MediaAlphaMode::None;
	const bool bPremultiplied = bWriteAlpha && InImage.GetAlphaMode() == MediaAlphaMode::Premultiplied;

	// The color channels of 8-bit RGBA and BGRA images carry their transfer function, which is stored in the file so that the pixel format survives a round trip.
	const bool bTagSRGB = PixelFormat == EPixelFormat::RGBA8_SRGB || PixelFormat == EPixelFormat::BGRA8_SRGB;
	const bool bTagLinear = PixelFormat == EPixelFormat::RGBA8_UNORM || PixelFormat == EPixelFormat::BGRA8_UNORM;

	// Row used to convert premultiplied pixels to straight alpha. It is allocated before the error handling is armed, so that the error path can release it.
	uint8* ScratchRow = nullptr;

	if (bPremultiplied)
	{
		ScratchRow = static_cast<uint8*>(Memory::TryAlloc(MinimumRowPitch, MemoryTagBuilder::CreateTemporary(PNGCodecMemory)));

		if (ScratchRow == nullptr)
		{
			return MediaCodecResult::OutOfMemory;
		}
	}

	// The encoded stream is usually a fraction of the raw size. Reserving it up front avoids most reallocations.
	const SIZE_T InitialReserve = MinimumRowPitch * static_cast<SIZE_T>(Height) / 4u + 1024u;

	OutData.Reserve(InitialReserve < PNGMaxInitialReserve ? InitialReserve : PNGMaxInitialReserve);

	PNGErrorManager ErrorManager{};
	PNGArrayDestination Destination{};

	Destination.Output = &OutData;

	// The error callbacks are installed after the structures exist, because the jump buffer is only armed by the setjmp() below.
	png_struct* Png = png_create_write_struct(PNG_LIBPNG_VER_STRING, nullptr, nullptr, nullptr);

	if (Png == nullptr)
	{
		FreeScratchRow(ScratchRow);

		OutData.Clear();

		return MediaCodecResult::OutOfMemory;
	}

	png_info* Info = png_create_info_struct(Png);

	if (Info == nullptr)
	{
		png_destroy_write_struct(&Png, nullptr);

		FreeScratchRow(ScratchRow);

		OutData.Clear();

		return MediaCodecResult::OutOfMemory;
	}

	InitializePNGErrorManager(Png, ErrorManager);

	png_set_write_fn(Png, &Destination, PNGWriteToArray, PNGFlushArray);

	png_set_user_limits(Png, PNG_UINT_31_MAX, PNG_UINT_31_MAX);

	// No object with a destructor is created after this point: libpng errors jump back here without unwinding the stack.
	if (setjmp(ErrorManager.JumpBuffer) != 0)
	{
		png_destroy_write_struct(&Png, &Info);

		FreeScratchRow(ScratchRow);

		OutData.Clear();

		return MediaCodecResult::EncodeError;
	}

	png_set_compression_buffer_size(Png, PNGCompressionBufferSize);

	png_set_compression_level(Png, PNGCompressionLevel);

	// Try every row filter and keep the best one. This is what makes PNG files small, at a modest cost in speed.
	png_set_filter(Png, PNG_FILTER_TYPE_BASE, PNG_ALL_FILTERS);

	int ColorType = PNG_COLOR_TYPE_RGB;

	if (bGrayscale)
	{
		ColorType = PNG_COLOR_TYPE_GRAY;
	}
	else if (bWriteAlpha)
	{
		ColorType = PNG_COLOR_TYPE_RGB_ALPHA;
	}

	png_set_IHDR(Png, Info, Width, Height, bSixteenBit ? 16 : 8, ColorType, PNG_INTERLACE_NONE, PNG_COMPRESSION_TYPE_BASE, PNG_FILTER_TYPE_BASE);

	if (bTagSRGB)
	{
		png_set_sRGB_gAMA_and_cHRM(Png, Info, PNG_sRGB_INTENT_PERCEPTUAL);
	}
	else if (bTagLinear)
	{
		png_set_gAMA_fixed(Png, Info, PNGLinearGamma);
	}

	png_write_info(Png, Info);

	// BGRA sources are swapped to RGB order by libpng.
	if (bBGR)
	{
		png_set_bgr(Png);
	}

	// RGBA and BGRA sources without meaningful alpha are written as RGB, the alpha byte being dropped.
	if (!bGrayscale && !bWriteAlpha)
	{
		png_set_filler(Png, 0, PNG_FILLER_AFTER);
	}

	// PNG stores 16-bit values most significant byte first.
	if (bSixteenBit && IsLittleEndian())
	{
		png_set_swap(Png);
	}

	for (uint32 RowIndex = 0; RowIndex < Height; ++RowIndex)
	{
		const uint8* SourceRow = SourceData + static_cast<SIZE_T>(RowIndex) * static_cast<SIZE_T>(SourceRowPitch);

		if (bPremultiplied)
		{
			if (bSixteenBit)
			{
				UnpremultiplyRow16(SourceRow, ScratchRow, Width);
			}
			else
			{
				UnpremultiplyRow8(SourceRow, ScratchRow, Width);
			}

			SourceRow = ScratchRow;
		}

		png_write_row(Png, SourceRow);
	}

	png_write_end(Png, nullptr);

	png_destroy_write_struct(&Png, &Info);

	FreeScratchRow(ScratchRow);

	// The final PNG is now completely contained in OutData.
	if (OutData.IsEmpty())
	{
		return MediaCodecResult::EncodeError;
	}

	(void) InMetadata;

	return MediaCodecResult::Success;
}


bool PNGCodec::Probe(const uint8* InData, SIZE_T InDataSize) const noexcept
{
	if (InData == nullptr || InDataSize < 8)
	{
		return false;
	}

	// This intentionally performs only a lightweight signature check. Full structural validation belongs to Decode().
	static constexpr uint8 Signature[8] = { 0x89u, 0x50u, 0x4Eu, 0x47u, 0x0Du, 0x0Au, 0x1Au, 0x0Au };

	return Memory::Memcompare(InData, Signature, sizeof(Signature)) == 0;
}

const Array<String>& PNGCodec::GetFileExtensions() const noexcept
{
	static const Array<String> Extensions = []()
	{
		Array<String> Result;

		Result.Reserve(1);
		Result.Add(String("png"));

		return Result;
	}();

	return Extensions;
}
