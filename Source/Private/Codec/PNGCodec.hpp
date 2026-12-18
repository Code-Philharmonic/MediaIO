// Copyright Timothée Troudart. All Rights Reserved.

#pragma once

#include "Codec/ImageCodec.hpp"

/**
 * PNG image codec implementation.
 */
class MEDIAIO_API PNGCodec final : public ImageCodec
{
public:
	/**
	 * Constructs a PNG codec.
	 */
	PNGCodec() noexcept = default;

	/**
	 * Destroys the PNG codec.
	 */
	~PNGCodec() override = default;

	// Non-copyable and non-movable.
	PNGCodec(const PNGCodec&) = delete;
	PNGCodec& operator=(const PNGCodec&) = delete;
	PNGCodec(PNGCodec&&) = delete;
	PNGCodec& operator=(PNGCodec&&) = delete;

	/**
	 * Returns the unique identifier of the PNG codec.
	 */
	NODISCARD MediaCodecId GetCodecId() const noexcept override;

	/**
	 * Returns the PNG media format identifier.
	 */
	NODISCARD MediaFormatId GetFormatId() const noexcept override;

	/**
	 * Returns the media type handled by this codec.
	 */
	NODISCARD FORCEINLINE MediaType GetMediaType() const noexcept override
	{
		return MediaType::Image;
	}

	/**
	 * Returns the operations supported by the PNG codec.
	 *
	 * PNGCodec supports both decoding and encoding.
	 *
	 * @return MediaAccessMode::ReadWrite.
	 */
	NODISCARD FORCEINLINE MediaAccessMode GetSupportedOperations() const noexcept override
	{
		return MediaAccessMode::ReadWrite;
	}

	/**
	 * Determines whether the specified image can be encoded as PNG.
	 *
	 * @param InImage Image to test.
	 *
	 * @return true if the image can be encoded as PNG; otherwise, false.
	 */
	NODISCARD bool CanEncode(const MediaImage& InImage) const noexcept override;

	/**
	 * Decodes a PNG image from memory.
	 *
	 * @param InData Pointer to the PNG data.
	 * @param InDataSize Size of the PNG data in bytes.
	 * @param OutImage Image receiving the decoded pixels.
	 * @param OutMetadata Optional metadata receiving PNG metadata.
	 *
	 * @return Result of the decoding operation.
	 */
	MediaCodecResult Decode(const uint8* InData, SIZE_T InDataSize, MediaImage& OutImage, MediaMetadata* OutMetadata = nullptr) const override;

	/**
	 * Encodes an image into PNG format.
	 *
	 * @param InImage Image to encode.
	 * @param OutData Array receiving the PNG bitstream.
	 * @param InMetadata Optional metadata to serialize.
	 *
	 * @return Result of the encoding operation.
	 */
	MediaCodecResult Encode(const MediaImage& InImage, Array<uint8>& OutData, const MediaMetadata* InMetadata = nullptr) const override;

	/**
	 * Determines whether the supplied memory buffer contains a PNG stream.
	 *
	 * @param InData Pointer to encoded data.
	 * @param InDataSize Size of encoded data in bytes.
	 *
	 * @return true if the buffer is recognized as PNG data, otherwise, false.
	 */
	NODISCARD bool Probe(const uint8* InData, SIZE_T InDataSize) const noexcept override;

	/**
	 * Returns the minimum amount of data required for PNG probing.
	 */
	NODISCARD FORCEINLINE SIZE_T GetProbeSize() const noexcept override
	{
		return 8;
	}

	/**
	 * Returns the file extensions commonly associated with PNG.
	 */
	NODISCARD const Array<String>& GetFileExtensions() const noexcept override;

private:
	/**
	 * Returns the PNG codec identifier.
	 */
	NODISCARD static MediaCodecId GetStaticCodecId() noexcept;

	/**
	 * Returns the PNG media format identifier.
	 */
	NODISCARD static MediaFormatId GetStaticFormatId() noexcept;
};
