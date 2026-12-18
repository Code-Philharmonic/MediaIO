// Copyright Timothée Troudart. All Rights Reserved.

#pragma once

#include "Media/MediaImage.hpp"
#include "Codec/CodecTypes.hpp"

/**
 * Base interface for image codecs.
 */
class MEDIAIO_API ImageCodec
{
public:
	/**
	 * Destroys the codec.
	 */
	virtual ~ImageCodec() = default;

	// Non-copyable and non-movable.
	ImageCodec(const ImageCodec&) = delete;
	ImageCodec& operator=(const ImageCodec&) = delete;
	ImageCodec(ImageCodec&&) = delete;
	ImageCodec& operator=(ImageCodec&&) = delete;

	/**
	 * Returns the unique identifier of the codec.
	 */
	NODISCARD virtual MediaCodecId GetCodecId() const noexcept = 0;

	/**
	 * Returns the media format handled by this codec.
	 */
	NODISCARD virtual MediaFormatId GetFormatId() const noexcept = 0;

	/**
	 * Returns the media type handled by this codec.
	 */
	NODISCARD virtual MediaType GetMediaType() const noexcept
	{
		return MediaType::Image;
	}

	/**
	 * Returns the operations supported by this codec.
	 */
	NODISCARD virtual MediaAccessMode GetSupportedOperations() const noexcept = 0;

	/**
	 * Determines whether the codec supports decoding.
	 */
	NODISCARD FORCEINLINE bool SupportsRead() const noexcept
	{
		return EnumHasAnyFlags(GetSupportedOperations(), MediaAccessMode::Read);
	}

	/**
	 * Determines whether the codec supports encoding.
	 */
	NODISCARD FORCEINLINE bool SupportsWrite() const noexcept
	{
		return EnumHasAnyFlags(GetSupportedOperations(), MediaAccessMode::Write);
	}

	/**
	 * Determines whether the codec can decode the specified image format.
	 *
	 * @param InFormat Media format to test.
	 *
	 * @return true if the codec handles the specified format and supports decoding, otherwise, false.
	 */
	NODISCARD virtual bool CanDecode(MediaFormatId InFormat) const noexcept
	{
		return InFormat == GetFormatId() && SupportsRead();
	}

	/**
	 * Determines whether the codec can encode the specified image.
	 *
	 * @param InImage Image to test for encoding compatibility.
	 *
	 * @return true if the image can be encoded by this codec, otherwise, false.
	 */
	NODISCARD virtual bool CanEncode(const MediaImage& InImage) const noexcept = 0;

	/**
	 * Decodes encoded image data from memory.
	 *
	 * @param InData Pointer to the encoded image data.
	 * @param InDataSize Size of the encoded image data in bytes.
	 * @param OutImage Image that receives the decoded pixel data.
	 * @param OutMetadata Optional metadata container that receives metadata extracted from the encoded image.
	 *
	 * @return The result of the decoding operation.
	 */
	virtual MediaCodecResult Decode(const uint8* InData, SIZE_T InDataSize, MediaImage& OutImage, MediaMetadata* OutMetadata = nullptr) const = 0;

	/**
	 * Encodes an image into the codec's native format.
	 *
	 * @param InImage Image to encode.
	 * @param OutData Array that receives the encoded image data.
	 * @param InMetadata Optional metadata to include in the encoded image.
	 *
	 * @return The result of the encoding operation.
	 */
	virtual MediaCodecResult Encode(const MediaImage& InImage, Array<uint8>& OutData, const MediaMetadata* InMetadata = nullptr) const = 0;

	/**
	 * Determines whether a memory buffer contains data that can be recognized by this codec.
	 *
	 * @param InData Pointer to the encoded data to inspect.
	 * @param InDataSize Size of the encoded data in bytes.
	 *
	 * @return true if the data is recognized as the codec's format, otherwise, false.
	 */
	NODISCARD virtual bool Probe(const uint8* InData, SIZE_T InDataSize) const noexcept = 0;

	/**
	 * Returns the minimum number of bytes required for Probe() to reliably identify the format.
	 */
	NODISCARD virtual SIZE_T GetProbeSize() const noexcept
	{
		return 0;
	}

	/**
	 * Returns the file extensions commonly associated with this codec.
	 */
	NODISCARD virtual const Array<String>& GetFileExtensions() const noexcept = 0;

protected:
	/**
	 * Constructs an image codec.
	 */
	ImageCodec() noexcept = default;
};
