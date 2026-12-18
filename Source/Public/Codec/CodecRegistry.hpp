// Copyright Timothée Troudart. All Rights Reserved.

#pragma once

#include "Codec/ImageCodec.hpp"

/**
 * Registry responsible for storing and discovering media codecs.
 */
class CodecRegistry final
{
public:
	/**
	 * Constructs an empty codec registry.
	 */
	CodecRegistry() noexcept = default;

	/**
	 * Constructs a codec registry with reserved capacity.
	 *
	 * @param InCapacity Number of codec entries to reserve.
	 */
	explicit CodecRegistry(SIZE_T InCapacity)
	{
		Codecs.Reserve(InCapacity);
	}

	/**
	 * Destroys the codec registry and all registered codecs.
	 */
	~CodecRegistry() = default;

	// Non-copyable and movable.
	CodecRegistry(const CodecRegistry&) = delete;
	CodecRegistry& operator=(const CodecRegistry&) = delete;
	CodecRegistry(CodecRegistry&&) noexcept = default;
	CodecRegistry& operator=(CodecRegistry&&) noexcept = default;

	/**
	 * Registers a codec.
	 *
	 * @param InCodec Codec instance to register.
	 *
	 * @return true if the codec was successfully registered; otherwise, false.
	 */
	MEDIAIO_API bool Register(UniquePtr<ImageCodec>&& InCodec);

	/**
	 * Unregisters a codec by its unique identifier.
	 *
	 * @param InCodecId Identifier of the codec to remove.
	 *
	 * @return true if a codec was removed; otherwise, false.
	 */
	MEDIAIO_API bool Unregister(MediaCodecId InCodecId);

	/**
	 * Removes all registered codecs.
	 */
	FORCEINLINE void Clear() noexcept
	{
		Codecs.Clear();
	}

	/**
	 * Returns the number of registered codecs.
	 *
	 * @return Number of registered codecs.
	 */
	NODISCARD FORCEINLINE SIZE_T Num() const noexcept
	{
		return Codecs.Num();
	}

	/**
	 * Determines whether the registry contains no codecs.
	 *
	 * @return true if the registry is empty; otherwise, false.
	 */
	NODISCARD FORCEINLINE bool IsEmpty() const noexcept
	{
		return Codecs.IsEmpty();
	}

	/**
	 * Determines whether a codec with the specified identifier is registered.
	 *
	 * @param InCodecId Codec identifier to search for.
	 *
	 * @return true if the codec is registered; otherwise, false.
	 */
	NODISCARD MEDIAIO_API bool Contains(MediaCodecId InCodecId) const noexcept;

	/**
	 * Finds a codec by its unique identifier.
	 *
	 * @param InCodecId Codec identifier to search for.
	 *
	 * @return Pointer to the registered codec, or nullptr if not found.
	 */
	NODISCARD MEDIAIO_API ImageCodec* Find(MediaCodecId InCodecId) noexcept;

	/**
	 * Finds a codec by its unique identifier.
	 *
	 * @param InCodecId Codec identifier to search for.
	 *
	 * @return Constant pointer to the registered codec, or nullptr if not found.
	 */
	NODISCARD MEDIAIO_API const ImageCodec* Find(MediaCodecId InCodecId) const noexcept;

	/**
	 * Finds a codec handling the specified media format.
	 *
	 * @param InFormatId Media format identifier to search for.
	 *
	 * @return Pointer to a matching codec, or nullptr if not found.
	 */
	NODISCARD MEDIAIO_API ImageCodec* FindByFormat(MediaFormatId InFormatId) noexcept;

	/**
	 * Finds a codec handling the specified media format.
	 *
	 * @param InFormatId Media format identifier to search for.
	 *
	 * @return Constant pointer to a matching codec, or nullptr if not found.
	 */
	NODISCARD MEDIAIO_API const ImageCodec* FindByFormat(MediaFormatId InFormatId) const noexcept;

	/**
	 * Finds a codec capable of decoding the specified encoded data.
	 *
	 * @param InData Pointer to encoded media data.
	 * @param InDataSize Size of the encoded data in bytes.
	 *
	 * @return Pointer to a matching codec, or nullptr if no codec recognizes the data.
	 */
	NODISCARD MEDIAIO_API ImageCodec* FindDecoder(const uint8* InData, SIZE_T InDataSize) noexcept;

	/**
	 * Finds a codec capable of decoding the specified encoded data.
	 *
	 * @param InData Pointer to encoded media data.
	 * @param InDataSize Size of the encoded data in bytes.
	 *
	 * @return Constant pointer to a matching codec, or nullptr if no codec recognizes the data.
	 */
	NODISCARD MEDIAIO_API const ImageCodec* FindDecoder(const uint8* InData, SIZE_T InDataSize) const noexcept;

	/**
	 * Finds a codec capable of encoding the specified image.
	 *
	 * @param InImage Image to find an encoder for.
	 * @param InFormatId Optional target format. When valid, only codecs producing this format are considered.
	 *
	 * @return Pointer to a matching codec, or nullptr if no codec can encode the image.
	 */
	NODISCARD MEDIAIO_API ImageCodec* FindEncoder(const MediaImage& InImage, MediaFormatId InFormatId = MediaFormatId()) noexcept;

	/**
	 * Finds a codec capable of encoding the specified image.
	 *
	 * @param InImage Image to find an encoder for.
	 * @param InFormatId Optional target format. When valid, only codecs producing this format are considered.
	 *
	 * @return Constant pointer to a matching codec, or nullptr if no codec can encode the image.
	 */
	NODISCARD MEDIAIO_API const ImageCodec* FindEncoder(const MediaImage& InImage, MediaFormatId InFormatId = MediaFormatId()) const noexcept;

	/**
	 * Finds a codec associated with a file extension.
	 *
	 * The comparison ignores case and an optional leading dot.
	 *
	 * @param InExtension File extension to search for.
	 *
	 * @return Pointer to a matching codec, or nullptr if not found.
	 */
	NODISCARD MEDIAIO_API ImageCodec* FindByExtension(const String& InExtension) noexcept;

	/**
	 * Finds a codec associated with a file extension.
	 *
	 * @param InExtension File extension to search for.
	 *
	 * @return Constant pointer to a matching codec, or nullptr if not found.
	 */
	NODISCARD MEDIAIO_API const ImageCodec* FindByExtension(const String& InExtension) const noexcept;

	/**
	 * Returns the registered codecs.
	 *
	 * @return Constant reference to the registered codec array.
	 */
	NODISCARD FORCEINLINE const Array<UniquePtr<ImageCodec>>& GetCodecs() const noexcept
	{
		return Codecs;
	}

private:
	/** Registered codec instances. */
	Array<UniquePtr<ImageCodec>> Codecs;
};
