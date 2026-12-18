// Copyright Timothée Troudart. All Rights Reserved.

#pragma once

#include "MediaMetadata.hpp"

/**
 * Base class for all media assets.
 */
class MediaAsset
{
public:
	// MARK: - Construction

	/**
	 * Constructs an empty media asset.
	 */
	explicit MediaAsset(MediaType InType = MediaType::Unknown) noexcept
		: Type(InType)
	{
	}

	/**
	 * Constructs a media asset with the specified identity and type.
	 *
	 * @param InId Unique identifier of the media asset.
	 * @param InType High-level type of the media asset.
	 */
	explicit MediaAsset(MediaId InId, MediaType InType = MediaType::Unknown) noexcept
		: Id(InId)
		, Type(InType)
	{
	}

	/**
	 * Destroys the media asset.
	 */
	virtual ~MediaAsset() = default;

	// MARK: - Identity

	/**
	 * Returns the unique identifier of this media asset.
	 *
	 * @return The media asset identifier.
	 */
	NODISCARD FORCEINLINE MediaId GetId() const noexcept
	{
		return Id;
	}

	/**
	 * Determines whether this media asset has a valid identifier.
	 *
	 * @return true if the asset has a valid identifier; otherwise, false.
	 */
	NODISCARD FORCEINLINE bool IsValid() const noexcept
	{
		return Id.IsValid();
	}

	// MARK: - Type

	/**
	 * Returns the high-level type of this media asset.
	 *
	 * @return The media type.
	 */
	NODISCARD FORCEINLINE MediaType GetType() const noexcept
	{
		return Type;
	}

	/**
	 * Determines whether this asset is an image.
	 *
	 * @return true if the asset is an image; otherwise, false.
	 */
	NODISCARD FORCEINLINE bool IsImage() const noexcept
	{
		return Type == MediaType::Image;
	}

	/**
	 * Determines whether this asset is a video.
	 *
	 * @return true if the asset is a video; otherwise, false.
	 */
	NODISCARD FORCEINLINE bool IsVideo() const noexcept
	{
		return Type == MediaType::Video;
	}

	/**
	 * Determines whether this asset is audio.
	 *
	 * @return true if the asset is audio; otherwise, false.
	 */
	NODISCARD FORCEINLINE bool IsAudio() const noexcept
	{
		return Type == MediaType::Audio;
	}

	// MARK: - Format

	/**
	 * Returns the format of this media asset.
	 *
	 * @return The registered media format identifier.
	 */
	NODISCARD FORCEINLINE MediaFormatId GetFormat() const noexcept
	{
		return Format;
	}

	/**
	 * Determines whether a media format has been assigned to this asset.
	 *
	 * @return true if the asset has a valid format identifier, otherwise, false.
	 */
	NODISCARD FORCEINLINE bool HasFormat() const noexcept
	{
		return Format.IsValid();
	}

	/**
	 * Sets the media format identifier.
	 *
	 * @param InFormat The registered media format identifier.
	 */
	FORCEINLINE void SetFormat(MediaFormatId InFormat) noexcept
	{
		Format = InFormat;
	}

	// MARK: - Version

	/**
	 * Returns the current revision of this media asset.
	 *
	 * @return The current media asset revision.
	 */
	NODISCARD FORCEINLINE MediaVersion GetVersion() const noexcept
	{
		return Version;
	}

	/**
	 * Advances the asset to the next revision.
	 *
	 * @return The new media asset revision.
	 */
	FORCEINLINE MediaVersion AdvanceVersion() noexcept
	{
		Version = Version.Next();
		return Version;
	}

	// MARK: - Metadata

	/**
	 * Returns the metadata associated with this media asset.
	 *
	 * @return A constant reference to the metadata container.
	 */
	NODISCARD FORCEINLINE const MediaMetadata& GetMetadata() const noexcept
	{
		return Metadata;
	}

	/**
	 * Returns the metadata associated with this media asset.
	 *
	 * @return A mutable reference to the metadata container.
	 */
	NODISCARD FORCEINLINE MediaMetadata& GetMetadata() noexcept
	{
		return Metadata;
	}

protected:
	// Copyable and movable by derived classes only, which prevents slicing through a MediaAsset reference.
	MediaAsset(const MediaAsset&) = default;
	MediaAsset& operator=(const MediaAsset&) = default;
	MediaAsset(MediaAsset&&) noexcept = default;
	MediaAsset& operator=(MediaAsset&&) noexcept = default;

private:
	/** Unique identifier of the media asset. */
	MediaId Id;

	/** High-level type of the media asset. */
	MediaType Type = MediaType::Unknown;

	/** Registered format of the media asset. */
	MediaFormatId Format;

	/** Current revision of the media asset. */
	MediaVersion Version;

	/** Metadata associated with the media asset. */
	MediaMetadata Metadata;
};
