// Copyright Timothée Troudart. All Rights Reserved.

#pragma once

#include "Codec/CodecRegistry.hpp"
#include "Modules/ModuleInterface.hpp"
#include "Threading/Mutex.hpp"

/**
 * MediaIO module. Loading the module creates a codec registry holding every codec shipped with MediaIO, ready to be used from any thread.
 */
class MediaIOModule final : public IModuleInterface
{
public:
	// MARK: - Construction

	/**
	 * Constructs the MediaIO module. Modules are created by the module manager.
	 */
	MediaIOModule() = default;

	/**
	 * Destroys the MediaIO module.
	 */
	~MediaIOModule() override = default;

	// Non-copyable and non-movable.
	MediaIOModule(const MediaIOModule&) = delete;
	MediaIOModule& operator=(const MediaIOModule&) = delete;
	MediaIOModule(MediaIOModule&&) = delete;
	MediaIOModule& operator=(MediaIOModule&&) = delete;

	// MARK: - Module Interface

	/**
	 * Registers the default codecs in the module registry.
	 */
	void StartupModule() override;

	/**
	 * Removes every codec from the module registry.
	 */
	void ShutdownModule() override;

	// MARK: - Access

	/**
	 * Returns the name under which the module is registered in the module manager.
	 *
	 * @return The MediaIO module name.
	 */
	NODISCARD MEDIAIO_API static AtomString GetModuleName();

	/**
	 * Loads the module if needed and returns it.
	 *
	 * @return The loaded MediaIO module.
	 */
	NODISCARD MEDIAIO_API static MediaIOModule& Get();

	/**
	 * Determines whether the module is currently loaded.
	 *
	 * @return true if the module is loaded; otherwise, false.
	 */
	NODISCARD MEDIAIO_API static bool IsLoaded();

	// MARK: - Default Codecs

	/**
	 * Registers every default MediaIO codec in the specified registry.
	 *
	 * Codecs that are already registered are left untouched, so the function can safely be called on a registry that already contains some of them.
	 *
	 * @param InRegistry Registry receiving the codecs.
	 *
	 * @return true if every default codec is registered in the registry when the function returns; otherwise, false.
	 */
	MEDIAIO_API static bool RegisterDefaultCodecs(CodecRegistry& InRegistry);

	// MARK: - Registration

	/**
	 * Registers a codec in the module registry.
	 *
	 * @param InCodec Codec instance to register.
	 *
	 * @return true if the codec was successfully registered; otherwise, false.
	 */
	MEDIAIO_API bool RegisterCodec(UniquePtr<ImageCodec>&& InCodec);

	/**
	 * Unregisters a codec of the module registry by its unique identifier.
	 *
	 * @param InCodecId Identifier of the codec to remove.
	 *
	 * @return true if a codec was removed; otherwise, false.
	 */
	MEDIAIO_API bool UnregisterCodec(MediaCodecId InCodecId);

	/**
	 * Returns the number of codecs registered in the module registry.
	 *
	 * @return Number of registered codecs.
	 */
	NODISCARD MEDIAIO_API SIZE_T GetCodecCount() const noexcept;

	// MARK: - Lookup

	/**
	 * Finds a codec by its unique identifier.
	 *
	 * @param InCodecId Codec identifier to search for.
	 *
	 * @return Pointer to the registered codec, or nullptr if not found.
	 */
	NODISCARD MEDIAIO_API const ImageCodec* FindCodec(MediaCodecId InCodecId) const noexcept;

	/**
	 * Finds a codec handling the specified media format.
	 *
	 * @param InFormatId Media format identifier to search for.
	 *
	 * @return Pointer to a matching codec, or nullptr if not found.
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
	NODISCARD MEDIAIO_API const ImageCodec* FindDecoder(const uint8* InData, SIZE_T InDataSize) const noexcept;

	/**
	 * Finds a codec capable of encoding the specified image.
	 *
	 * @param InImage Image to find an encoder for.
	 * @param InFormatId Optional target format. When valid, only codecs producing this format are considered.
	 *
	 * @return Pointer to a matching codec, or nullptr if no codec can encode the image.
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
	NODISCARD MEDIAIO_API const ImageCodec* FindByExtension(const String& InExtension) const noexcept;

private:
	/** Protects the registry. Lookups share it, registrations own it. */
	mutable SharedMutex Mutex;

	/** Registry holding the default codecs and the ones registered through the module. */
	CodecRegistry Registry;
};
