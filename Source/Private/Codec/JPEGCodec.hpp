// Copyright Timothée Troudart. All Rights Reserved.

#pragma once

#include "Codec/ImageCodec.hpp"

/**
 * JPEG image codec implementation.
 */
class MEDIAIO_API JPEGCodec final : public ImageCodec
{
public:
	/**
	 * Constructs a JPEG codec.
	 */
	JPEGCodec() noexcept = default;

	/**
	 * Destroys the JPEG codec.
	 */
	~JPEGCodec() override = default;

	// Non-copyable and non-movable.
	JPEGCodec(const JPEGCodec&) = delete;
	JPEGCodec& operator=(const JPEGCodec&) = delete;
	JPEGCodec(JPEGCodec&&) = delete;
	JPEGCodec& operator=(JPEGCodec&&) = delete;

	/**
	 * Returns the unique identifier of the JPEG codec.
	 */
	NODISCARD MediaCodecId GetCodecId() const noexcept override;

	/**
	 * Returns the JPEG media format identifier.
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
	 * Returns the operations supported by the JPEG codec.
	 *
	 * JPEGCodec supports both decoding and encoding.
	 *
	 * @return MediaAccessMode::ReadWrite.
	 */
	NODISCARD FORCEINLINE MediaAccessMode GetSupportedOperations() const noexcept override
	{
		return MediaAccessMode::ReadWrite;
	}

	/**
	 * Determines whether the specified image can be encoded as JPEG.
	 *
	 * @param InImage Image to test.
	 *
	 * @return true if the image can be encoded as JPEG; otherwise, false.
	 */
	NODISCARD bool CanEncode(const MediaImage& InImage) const noexcept override;

	/**
	 * Decodes a JPEG image from memory.
	 *
	 * @param InData Pointer to the JPEG data.
	 * @param InDataSize Size of the JPEG data in bytes.
	 * @param OutImage Image receiving the decoded pixels.
	 * @param OutMetadata Optional metadata receiving JPEG metadata.
	 *
	 * @return Result of the decoding operation.
	 */
	MediaCodecResult Decode(const uint8* InData, SIZE_T InDataSize, MediaImage& OutImage, MediaMetadata* OutMetadata = nullptr) const override;

	/**
	 * Encodes an image into JPEG format.
	 *
	 * @param InImage Image to encode.
	 * @param OutData Array receiving the JPEG bitstream.
	 * @param InMetadata Optional metadata to serialize.
	 *
	 * @return Result of the encoding operation.
	 */
	MediaCodecResult Encode(const MediaImage& InImage, Array<uint8>& OutData, const MediaMetadata* InMetadata = nullptr) const override;

	/**
	 * Determines whether the supplied memory buffer contains a JPEG stream.
	 *
	 * @param InData Pointer to encoded data.
	 * @param InDataSize Size of encoded data in bytes.
	 *
	 * @return true if the buffer is recognized as JPEG data, otherwise, false.
	 */
	NODISCARD bool Probe(const uint8* InData, SIZE_T InDataSize) const noexcept override;

	/**
	 * Returns the minimum amount of data required for JPEG probing.
	 */
	NODISCARD FORCEINLINE SIZE_T GetProbeSize() const noexcept override
	{
		return 2;
	}

	/**
	 * Returns the file extensions commonly associated with JPEG.
	 */
	NODISCARD const Array<String>& GetFileExtensions() const noexcept override;

private:
	/**
	 * Returns the JPEG codec identifier.
	 */
	NODISCARD static MediaCodecId GetStaticCodecId() noexcept;

	/**
	 * Returns the JPEG media format identifier.
	 */
	NODISCARD static MediaFormatId GetStaticFormatId() noexcept;
};
