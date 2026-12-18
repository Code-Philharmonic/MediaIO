// Copyright Timothée Troudart. All Rights Reserved.

#include "JPEGCodec.hpp"

extern "C"
{
#include <jpeglib.h>
#include <jerror.h>
}

#include <setjmp.h>

namespace
{
	/**
	 * libjpeg error manager used to convert libjpeg fatal errors into controlled MediaCodecResult failures.
	 */
	struct JPEGErrorManager final
	{
		jpeg_error_mgr Base;
		jmp_buf JumpBuffer;

		/** Set when libjpeg reports truncated or corrupt entropy-coded data. */
		bool bCorruptData;
	};

	/**
	 * libjpeg fatal error callback.
	 */
	FORCEINLINE void JPEGErrorExit(j_common_ptr InCommon) noexcept
	{
		JPEGErrorManager* ErrorManager = reinterpret_cast<JPEGErrorManager*>(InCommon->err);

		longjmp(ErrorManager->JumpBuffer, 1);
	}

	/**
	 * libjpeg message callback.
	 *
	 * Warnings are counted but never printed, and the ones that report truncated or corrupt data are remembered so that the decoder can fail instead of returning a partially decoded image.
	 */
	FORCEINLINE void JPEGEmitMessage(j_common_ptr InCommon, int InMessageLevel) noexcept
	{
		// Trace messages are ignored.
		if (InMessageLevel >= 0)
		{
			return;
		}

		JPEGErrorManager* ErrorManager = reinterpret_cast<JPEGErrorManager*>(InCommon->err);

		++ErrorManager->Base.num_warnings;

		switch (ErrorManager->Base.msg_code)
		{
			case JWRN_JPEG_EOF:
			case JWRN_HIT_MARKER:
			case JWRN_HUFF_BAD_CODE:
			ErrorManager->bCorruptData = true;
			break;

			default:
			break;
		}
	}

	/**
	 * Installs the MediaIO/libjpeg error manager.
	 */
	FORCEINLINE void InitializeJPEGErrorManager(j_common_ptr InCommon, JPEGErrorManager& OutErrorManager) noexcept
	{
		jpeg_std_error(&OutErrorManager.Base);

		OutErrorManager.Base.error_exit = JPEGErrorExit;
		OutErrorManager.Base.emit_message = JPEGEmitMessage;

		InCommon->err = &OutErrorManager.Base;
	}

	/**
	 * Returns whether a pixel format is supported by the JPEG encoder.
	 */
	FORCEINLINE bool IsJPEGEncodableFormat(const EPixelFormat InFormat) noexcept
	{
		return InFormat == EPixelFormat::R8_UNORM || InFormat == EPixelFormat::RGBA8_UNORM || InFormat == EPixelFormat::BGRA8_UNORM || InFormat == EPixelFormat::RGBA8_SRGB || InFormat == EPixelFormat::BGRA8_SRGB;
	}

	/**
	 * Returns whether a pixel format is supported by the JPEG decoder.
	 */
	FORCEINLINE bool IsJPEGDecodedFormat(const EPixelFormat InFormat) noexcept
	{
		return InFormat == EPixelFormat::RGBA8_SRGB;
	}

	/**
	 * Returns the number of bytes occupied by one source pixel.
	 */
	FORCEINLINE uint32 GetSourcePixelSize(const EPixelFormat InFormat) noexcept
	{
		switch (InFormat)
		{
			case EPixelFormat::R8_UNORM:
			return 1;

			case EPixelFormat::RGBA8_UNORM:
			case EPixelFormat::RGBA8_SRGB:
			case EPixelFormat::BGRA8_UNORM:
			case EPixelFormat::BGRA8_SRGB:
			return 4;

			default:
			return 0;
		}
	}

	/**
	 * Converts a row of CMYK pixels to RGBA in place.
	 *
	 * @param InRow Row of four-byte CMYK pixels, converted to four-byte RGBA pixels.
	 * @param InWidth Number of pixels in the row.
	 * @param bInInverted Whether the CMYK values are stored inverted, as they are in Adobe JPEG files.
	 */
	FORCEINLINE void ConvertCMYKRowToRGBA(uint8* InRow, const uint32 InWidth, const bool bInInverted) noexcept
	{
		for (uint32 X = 0; X < InWidth; ++X)
		{
			uint8* Pixel = InRow + static_cast<SIZE_T>(X) * 4u;

			uint32 C = Pixel[0];
			uint32 M = Pixel[1];
			uint32 Y = Pixel[2];
			uint32 K = Pixel[3];

			if (!bInInverted)
			{
				C = 255u - C;
				M = 255u - M;
				Y = 255u - Y;
				K = 255u - K;
			}

			Pixel[0] = static_cast<uint8>((C * K + 127u) / 255u);
			Pixel[1] = static_cast<uint8>((M * K + 127u) / 255u);
			Pixel[2] = static_cast<uint8>((Y * K + 127u) / 255u);
			Pixel[3] = 255u;
		}
	}

	/**
	 * Destination manager used by JPEG encoding.
	 *
	 * libjpeg writes directly into the tail of the output array, which grows each time it is full.
	 */
	struct JPEGArrayDestination final
	{
		jpeg_destination_mgr Base{};

		Array<uint8, Heap>* Output = nullptr;
	};

	/**
	 * Initializes the MediaIO JPEG destination buffer.
	 */
	FORCEINLINE void JPEGCodecInitArrayDestination(j_compress_ptr InCompressInfo)
	{
		JPEGArrayDestination* Destination = reinterpret_cast<JPEGArrayDestination*>(InCompressInfo->dest);

		if (Destination == nullptr || Destination->Output == nullptr)
		{
			InCompressInfo->err->error_exit(reinterpret_cast<j_common_ptr>(InCompressInfo));

			return;
		}

		const SIZE_T InitialSize = 64u * 1024u;

		Destination->Output->Clear();
		Destination->Output->ResizeUninitialized(InitialSize);

		InCompressInfo->dest->next_output_byte = reinterpret_cast<JOCTET*>(Destination->Output->Begin());

		InCompressInfo->dest->free_in_buffer = InitialSize;
	}

	/**
	 * Grows a full MediaIO JPEG destination buffer.
	 */
	FORCEINLINE boolean JPEGCodecEmptyArrayOutputBuffer(j_compress_ptr InCompressInfo)
	{
		JPEGArrayDestination* Destination = reinterpret_cast<JPEGArrayDestination*>(InCompressInfo->dest);

		if (Destination == nullptr || Destination->Output == nullptr || Destination->Output->IsEmpty())
		{
			return FALSE;
		}

		// libjpeg considers the whole buffer filled. Double it and continue right after the existing bytes.
		const SIZE_T FilledSize = Destination->Output->Num();

		Destination->Output->ResizeUninitialized(FilledSize * 2u);

		InCompressInfo->dest->next_output_byte = reinterpret_cast<JOCTET*>(Destination->Output->Begin() + FilledSize);

		InCompressInfo->dest->free_in_buffer = Destination->Output->Num() - FilledSize;

		return TRUE;
	}

	/**
	 * Terminates the MediaIO JPEG destination.
	 */
	FORCEINLINE void JPEGCodecTermArrayDestination(j_compress_ptr InCompressInfo)
	{
		if (InCompressInfo == nullptr || InCompressInfo->dest == nullptr)
		{
			return;
		}

		JPEGArrayDestination* Destination = reinterpret_cast<JPEGArrayDestination*>(InCompressInfo->dest);

		if (Destination->Output == nullptr)
		{
			return;
		}

		// Trim the unused end of the buffer so that the array holds exactly the JPEG stream.
		const SIZE_T UnusedBytes = static_cast<SIZE_T>(InCompressInfo->dest->free_in_buffer);

		if (UnusedBytes <= Destination->Output->Num())
		{
			Destination->Output->ResizeUninitialized(Destination->Output->Num() - UnusedBytes);
		}
	}

	/**
	 * Installs the MediaIO Array destination manager.
	 */
	FORCEINLINE void JPEGCodecInstallArrayDestination(j_compress_ptr InCompressInfo, Array<uint8, Heap>& OutData, JPEGArrayDestination& OutDestination)
	{
		OutDestination.Output = &OutData;

		OutDestination.Base.init_destination = JPEGCodecInitArrayDestination;
		OutDestination.Base.empty_output_buffer = JPEGCodecEmptyArrayOutputBuffer;
		OutDestination.Base.term_destination = JPEGCodecTermArrayDestination;
		OutDestination.Base.next_output_byte = nullptr;
		OutDestination.Base.free_in_buffer = 0;

		InCompressInfo->dest = reinterpret_cast<jpeg_destination_mgr*>(&OutDestination);
	}
}

MediaCodecId JPEGCodec::GetCodecId() const noexcept
{
	return GetStaticCodecId();
}

MediaFormatId JPEGCodec::GetFormatId() const noexcept
{
	return GetStaticFormatId();
}

MediaCodecId JPEGCodec::GetStaticCodecId() noexcept
{
	static const MediaCodecId CodecId(StringView(TEXT("jpeg")));
	return CodecId;
}

MediaFormatId JPEGCodec::GetStaticFormatId() noexcept
{
	static const MediaFormatId FormatId(StringView(TEXT("jpeg")));
	return FormatId;
}

bool JPEGCodec::CanEncode(const MediaImage& InImage) const noexcept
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

	if (!IsJPEGEncodableFormat(InImage.GetPixelFormat()))
	{
		return false;
	}

	// JPEG has no alpha channel. An image containing alpha can still be encoded because JPEG simply cannot preserve it. The codec therefore accepts RGBA/BGRA input and discards alpha during encoding.

	if (InImage.GetWidth() == 0 || InImage.GetHeight() == 0)
	{
		return false;
	}

	return true;
}

MediaCodecResult JPEGCodec::Decode(const uint8* InData, SIZE_T InDataSize, MediaImage& OutImage, MediaMetadata* OutMetadata) const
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

	// libjpeg uses unsigned long for buffer sizes on some platforms. Reject buffers that cannot be represented safely.
	if (InDataSize > static_cast<SIZE_T>(~static_cast<unsigned long>(0)))
	{
		return MediaCodecResult::InvalidInput;
	}

	jpeg_decompress_struct DecompressInfo{};
	JPEGErrorManager ErrorManager{};

	InitializeJPEGErrorManager(reinterpret_cast<j_common_ptr>(&DecompressInfo), ErrorManager);

	// No object with a destructor is created after this point: libjpeg errors jump back here without unwinding the stack.
	if (setjmp(ErrorManager.JumpBuffer) != 0)
	{
		jpeg_destroy_decompress(&DecompressInfo);

		OutImage.ReleaseData();

		return MediaCodecResult::DecodeError;
	}

	jpeg_create_decompress(&DecompressInfo);

	// jpeg_mem_src is supplied by libjpeg-turbo and avoids creating a temporary FILE or copying the encoded JPEG into another buffer.
	jpeg_mem_src(&DecompressInfo, const_cast<unsigned char*>(InData), static_cast<unsigned long>(InDataSize));

	// Read the JPEG header without decoding the complete image.
	const int HeaderResult = jpeg_read_header(&DecompressInfo, TRUE);

	if (HeaderResult != JPEG_HEADER_OK)
	{
		jpeg_destroy_decompress(&DecompressInfo);

		return MediaCodecResult::InvalidData;
	}

	// libjpeg cannot convert CMYK and YCCK images to RGB, so they are decoded as CMYK and converted row by row below. Every other image (RGB, YCbCr, grayscale) is expanded by libjpeg-turbo directly into four-byte RGBA pixels with an opaque alpha channel.
	const bool bCMYK = DecompressInfo.jpeg_color_space == JCS_CMYK || DecompressInfo.jpeg_color_space == JCS_YCCK;

	DecompressInfo.out_color_space = bCMYK ? JCS_CMYK : JCS_EXT_RGBA;

	// Compute the output dimensions before decompressing, so that the image storage is allocated (or rejected) before libjpeg starts to decode.
	jpeg_calc_output_dimensions(&DecompressInfo);

	const uint32 Width = static_cast<uint32>(DecompressInfo.output_width);
	const uint32 Height = static_cast<uint32>(DecompressInfo.output_height);

	if (Width == 0 || Height == 0)
	{
		jpeg_destroy_decompress(&DecompressInfo);

		return MediaCodecResult::InvalidData;
	}

	// MediaIO currently normalizes JPEG images to RGBA8_SRGB because the Core pixel format set does not contain an RGB8 representation. JPEG has no alpha channel, so the alpha byte is padding.
	const EPixelFormat OutputFormat = EPixelFormat::RGBA8_SRGB;

	OutImage.SetDescription(Width, Height, OutputFormat, MediaAlphaMode::None);

	if (!OutImage.Allocate())
	{
		jpeg_destroy_decompress(&DecompressInfo);

		OutImage.ReleaseData();

		return MediaCodecResult::OutOfMemory;
	}

	const uint32 OutputRowPitch = OutImage.GetRowPitch();

	if (OutputRowPitch < Width * 4u)
	{
		jpeg_destroy_decompress(&DecompressInfo);

		OutImage.ReleaseData();

		return MediaCodecResult::DecodeError;
	}

	uint8* OutputData = OutImage.GetData();

	if (OutputData == nullptr)
	{
		jpeg_destroy_decompress(&DecompressInfo);

		OutImage.ReleaseData();

		return MediaCodecResult::OutOfMemory;
	}

	if (!jpeg_start_decompress(&DecompressInfo))
	{
		jpeg_destroy_decompress(&DecompressInfo);

		OutImage.ReleaseData();

		return MediaCodecResult::DecodeError;
	}

	// Decode one JPEG scanline at a time directly into the final MediaImage buffer.
	while (DecompressInfo.output_scanline < DecompressInfo.output_height)
	{
		const uint32 RowIndex = static_cast<uint32>(DecompressInfo.output_scanline);

		uint8* DestinationRow = OutputData + static_cast<SIZE_T>(RowIndex) * OutputRowPitch;

		JSAMPROW Scanline = DestinationRow;

		if (jpeg_read_scanlines(&DecompressInfo, &Scanline, 1) != 1)
		{
			jpeg_destroy_decompress(&DecompressInfo);

			OutImage.ReleaseData();

			return MediaCodecResult::DecodeError;
		}

		if (bCMYK)
		{
			// CMYK and RGBA pixels have the same size, so the row is converted in place. Adobe JPEG files store inverted CMYK values.
			ConvertCMYKRowToRGBA(DestinationRow, Width, DecompressInfo.saw_Adobe_marker != FALSE);
		}
	}

	if (!jpeg_finish_decompress(&DecompressInfo))
	{
		jpeg_destroy_decompress(&DecompressInfo);

		OutImage.ReleaseData();

		return MediaCodecResult::DecodeError;
	}

	jpeg_destroy_decompress(&DecompressInfo);

	// libjpeg recovers from truncated or corrupt data with a warning and fills the missing area. Report it instead of returning a partially decoded image.
	if (ErrorManager.bCorruptData)
	{
		OutImage.ReleaseData();

		return MediaCodecResult::InvalidData;
	}

	OutImage.SetFormat(GetStaticFormatId());
	OutImage.AdvanceVersion();

	// JPEG metadata extraction is intentionally kept separate from the pixel decode path. The generic MediaMetadata container can receive supported metadata in a later dedicated metadata implementation without coupling JPEG-specific keys to MediaMetadata itself. Until then the container is left untouched, since it may belong to the asset being decoded.
	(void) OutMetadata;

	return MediaCodecResult::Success;
}

MediaCodecResult JPEGCodec::Encode(const MediaImage& InImage, Array<uint8, Heap>& OutData, const MediaMetadata* InMetadata) const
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

	const uint32 SourcePixelSize = GetSourcePixelSize(PixelFormat);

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

	// JPEG compression object.
	jpeg_compress_struct CompressInfo{};

	//  MediaIO/libjpeg error manager.
	JPEGErrorManager ErrorManager{};

	// Destination manager writing into OutData. It is declared before setjmp() because libjpeg errors jump back without unwinding the stack.
	JPEGArrayDestination Destination{};

	InitializeJPEGErrorManager(reinterpret_cast<j_common_ptr>(&CompressInfo), ErrorManager);

	// setjmp() must be installed before jpeg_create_compress(), because libjpeg may call error_exit from inside its initialization. No object with a destructor is created after this point.
	if (setjmp(ErrorManager.JumpBuffer) != 0)
	{
		jpeg_destroy_compress(&CompressInfo);

		OutData.Clear();

		return MediaCodecResult::EncodeError;
	}

	jpeg_create_compress(&CompressInfo);

	JPEGCodecInstallArrayDestination(&CompressInfo, OutData, Destination);

	CompressInfo.image_width = Width;

	CompressInfo.image_height = Height;

	// JPEG has no alpha channel. R8 is encoded as grayscale. RGBA/BGRA rows are handed to libjpeg-turbo as four-byte pixels and the alpha byte is ignored, so no conversion is needed.
	if (PixelFormat == EPixelFormat::R8_UNORM)
	{
		CompressInfo.input_components = 1;
		CompressInfo.in_color_space = JCS_GRAYSCALE;
	}
	else
	{
		const bool bBGRA = PixelFormat == EPixelFormat::BGRA8_UNORM || PixelFormat == EPixelFormat::BGRA8_SRGB;

		CompressInfo.input_components = 4;
		CompressInfo.in_color_space = bBGRA ? JCS_EXT_BGRA : JCS_EXT_RGBA;
	}

	jpeg_set_defaults(&CompressInfo);

	// Default JPEG quality.
	jpeg_set_quality(&CompressInfo, 90, TRUE);

	jpeg_start_compress(&CompressInfo, TRUE);

	while (CompressInfo.next_scanline < CompressInfo.image_height)
	{
		const uint32 RowIndex = static_cast<uint32>(CompressInfo.next_scanline);

		const uint8* SourceRow = SourceData + static_cast<SIZE_T>(RowIndex) * static_cast<SIZE_T>(SourceRowPitch);

		JSAMPROW JPEGRow = const_cast<JSAMPROW>(SourceRow);

		if (jpeg_write_scanlines(&CompressInfo, &JPEGRow, 1) != 1)
		{
			jpeg_destroy_compress(&CompressInfo);

			OutData.Clear();

			return MediaCodecResult::EncodeError;
		}
	}

	// jpeg_finish_compress() calls term_destination(), which trims the unused end of the output buffer.
	jpeg_finish_compress(&CompressInfo);

	// The final JPEG is now completely contained in OutData.
	const SIZE_T EncodedSize = OutData.Num();

	if (EncodedSize == 0)
	{
		jpeg_destroy_compress(&CompressInfo);

		OutData.Clear();

		return MediaCodecResult::EncodeError;
	}

	jpeg_destroy_compress(&CompressInfo);

	(void) InMetadata;

	return MediaCodecResult::Success;
}

bool JPEGCodec::Probe(const uint8* InData, SIZE_T InDataSize) const noexcept
{
	if (InData == nullptr || InDataSize < 2)
	{
		return false;
	}

	// This intentionally performs only a lightweight signature check. Full structural validation belongs to Decode().
	return InData[0] == 0xFFu && InData[1] == 0xD8u;
}

const Array<String>& JPEGCodec::GetFileExtensions() const noexcept
{
	static const Array<String> Extensions = []()
	{
		Array<String> Result;

		Result.Reserve(2);
		Result.Add(String("jpg"));
		Result.Add(String("jpeg"));

		return Result;
	}();

	return Extensions;
}
