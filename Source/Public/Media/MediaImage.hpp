// Copyright Timothée Troudart. All Rights Reserved.

#pragma once

#include "MediaAsset.hpp"

/**
 * Represents an image stored in memory.
 */
class MediaImage final : public MediaAsset
{
public:
	// MARK: - Construction

	/**
	 * Constructs an empty image.
	 */
	MediaImage() noexcept
		: MediaAsset(MediaType::Image)
	{
	}

	/**
	 * Constructs an image with the specified dimensions and pixel format.
	 *
	 * Pixel storage is not allocated by this constructor.
	 *
	 * @param InWidth Image width in pixels.
	 * @param InHeight Image height in pixels.
	 * @param InFormat Pixel format of the image.
	 * @param InAlphaMode Alpha representation used by the image.
	 */
	MediaImage(uint32 InWidth, uint32 InHeight, EPixelFormat InFormat, MediaAlphaMode InAlphaMode = MediaAlphaMode::None) noexcept
		: MediaAsset(MediaType::Image)
		, Width(InWidth)
		, Height(InHeight)
		, PixelFormat(InFormat)
		, AlphaMode(InAlphaMode)
	{
	}

	/**
	 * Constructs an image with the specified dimensions, format and row pitch.
	 *
	 * Pixel storage is not allocated by this constructor.
	 *
	 * @param InWidth Image width in pixels.
	 * @param InHeight Image height in pixels.
	 * @param InFormat Pixel format of the image.
	 * @param InRowPitch Number of bytes between the beginning of two consecutive rows.
	 * @param InAlphaMode Alpha representation used by the image.
	 */
	MediaImage(uint32 InWidth, uint32 InHeight, EPixelFormat InFormat, uint32 InRowPitch, MediaAlphaMode InAlphaMode = MediaAlphaMode::None) noexcept
		: MediaAsset(MediaType::Image)
		, Width(InWidth)
		, Height(InHeight)
		, PixelFormat(InFormat)
		, RowPitch(InRowPitch)
		, AlphaMode(InAlphaMode)
	{
	}

	/**
	 * Destroys the image.
	 */
	~MediaImage() override = default;

	// Copyable and movable.
	MediaImage(const MediaImage&) = default;
	MediaImage& operator=(const MediaImage&) = default;
	MediaImage(MediaImage&&) noexcept = default;
	MediaImage& operator=(MediaImage&&) noexcept = default;

	// MARK: - Dimensions

	/**
	 * Returns the image width in pixels.
	 *
	 * @return The image width.
	 */
	NODISCARD FORCEINLINE uint32 GetWidth() const noexcept
	{
		return Width;
	}

	/**
	 * Returns the image height in pixels.
	 *
	 * @return The image height.
	 */
	NODISCARD FORCEINLINE uint32 GetHeight() const noexcept
	{
		return Height;
	}

	/**
	 * Determines whether the image has valid non-zero dimensions.
	 *
	 * @return true if both width and height are non-zero; otherwise, false.
	 */
	NODISCARD FORCEINLINE bool HasDimensions() const noexcept
	{
		return Width != 0 && Height != 0;
	}

	/**
	 * Returns the total number of pixels in the image.
	 *
	 * @return The number of pixels.
	 */
	NODISCARD FORCEINLINE SIZE_T GetPixelCount() const noexcept
	{
		return static_cast<SIZE_T>(Width) * static_cast<SIZE_T>(Height);
	}

	// MARK: - Pixel Format

	/**
	 * Returns the pixel format of the image.
	 *
	 * @return The image pixel format.
	 */
	NODISCARD FORCEINLINE EPixelFormat GetPixelFormat() const noexcept
	{
		return PixelFormat;
	}

	/**
	 * Determines whether the image has a valid pixel format.
	 *
	 * @return true if the pixel format is not Unknown; otherwise, false.
	 */
	NODISCARD FORCEINLINE bool HasPixelFormat() const noexcept
	{
		return PixelFormat != EPixelFormat::Unknown;
	}

	/**
	 * Returns the alpha representation used by the image.
	 *
	 * @return The alpha mode.
	 */
	NODISCARD FORCEINLINE MediaAlphaMode GetAlphaMode() const noexcept
	{
		return AlphaMode;
	}

	/**
	 * Determines whether the image contains meaningful alpha.
	 *
	 * @return true if the pixel format contains alpha and the alpha mode is not None; otherwise, false.
	 */
	NODISCARD FORCEINLINE bool HasAlpha() const noexcept
	{
		return HasPixelFormat() && AlphaMode != MediaAlphaMode::None && PixelFormat::HasAlphaChannel(PixelFormat);
	}

	// MARK: - Memory Layout

	/**
	 * Returns the number of bytes between the beginning of two consecutive rows.
	 *
	 * @return The image row pitch in bytes.
	 */
	NODISCARD FORCEINLINE uint32 GetRowPitch() const noexcept
	{
		return RowPitch;
	}

	/**
	 * Returns the total number of bytes occupied by the pixel storage.
	 *
	 * @return The size of the pixel buffer in bytes.
	 */
	NODISCARD FORCEINLINE SIZE_T GetDataSize() const noexcept
	{
		return PixelData.Num();
	}

	/**
	 * Determines whether the image currently owns pixel data.
	 *
	 * @return true if the pixel buffer contains data; otherwise, false.
	 */
	NODISCARD FORCEINLINE bool HasData() const noexcept
	{
		return !PixelData.IsEmpty();
	}

	/**
	 * Returns the image pixel data.
	 *
	 * @return A constant pointer to the first byte of pixel data, or nullptr when the image contains no data.
	 */
	NODISCARD FORCEINLINE const uint8* GetData() const noexcept
	{
		return PixelData.IsEmpty() ? nullptr : PixelData.Begin();
	}

	/**
	 * Returns the image pixel data.
	 *
	 * @return A mutable pointer to the first byte of pixel data, or nullptr when the image contains no data.
	 */
	NODISCARD FORCEINLINE uint8* GetData() noexcept
	{
		return PixelData.IsEmpty() ? nullptr : PixelData.Begin();
	}

	/**
	 * Returns the image pixel data as a byte array.
	 *
	 * @return A constant reference to the pixel storage.
	 */
	NODISCARD FORCEINLINE const Array<uint8>& GetPixelData() const noexcept
	{
		return PixelData;
	}

	/**
	 * Returns the image pixel data as a byte array.
	 *
	 * @return A mutable reference to the pixel storage.
	 */
	NODISCARD FORCEINLINE Array<uint8>& GetPixelData() noexcept
	{
		return PixelData;
	}

	// MARK: - State

	/**
	 * Determines whether the image is fully initialized.
	 *
	 * @return true if the image is fully initialized, otherwise, false.
	 */
	NODISCARD FORCEINLINE bool IsInitialized() const noexcept
	{
		return Width != 0 && Height != 0 && PixelFormat != EPixelFormat::Unknown && RowPitch != 0 && !PixelData.IsEmpty();
	}

	/**
	 * Resets the image to an empty state.
	 *
	 * The dimensions, pixel format, pixel storage, format and metadata are cleared.
	 */
	MEDIAIO_API void Reset() noexcept;

	// MARK: - Allocation

	/**
	 * Allocates tightly packed pixel storage for the current image description.
	 *
	 * @return true if the pixel storage was successfully allocated, otherwise, false.
	 */
	MEDIAIO_API bool Allocate();

	/**
	 * Allocates pixel storage using the specified row pitch.
	 *
	 * @param InRowPitch Number of bytes between consecutive rows.
	 *
	 * @return true if the pixel storage was successfully allocated, otherwise, false.
	 */
	MEDIAIO_API bool Allocate(uint32 InRowPitch);

	/**
	 * Releases the current pixel storage without changing the image dimensions or pixel format.
	 */
	MEDIAIO_API void ReleaseData() noexcept;

	// MARK: - Configuration

	/**
	 * Sets the image dimensions and pixel format.
	 *
	 * @param InWidth Image width in pixels.
	 * @param InHeight Image height in pixels.
	 * @param InFormat New pixel format.
	 * @param InAlphaMode New alpha representation.
	 */
	MEDIAIO_API void SetDescription(uint32 InWidth, uint32 InHeight, EPixelFormat InFormat, MediaAlphaMode InAlphaMode = MediaAlphaMode::None) noexcept;

	/**
	 * Sets the alpha representation used by the image.
	 *
	 * @param InAlphaMode New alpha representation.
	 */
	FORCEINLINE void SetAlphaMode(MediaAlphaMode InAlphaMode) noexcept
	{
		AlphaMode = InAlphaMode;
	}

	// MARK: - Validation

	/**
	 * Computes the minimum row pitch required by the current image description.
	 *
	 * @return The minimum row pitch in bytes, or zero when the image format is invalid.
	 */
	NODISCARD MEDIAIO_API uint32 ComputeMinimumRowPitch() const noexcept;

	/**
	 * Computes the minimum pixel storage size required by the current image description.
	 *
	 * @return The minimum required number of bytes.
	 */
	NODISCARD MEDIAIO_API SIZE_T ComputeRequiredDataSize() const noexcept;

	/**
	 * Determines whether the current pixel storage matches the image description.
	 *
	 * @return true if the buffer is large enough for the current dimensions, format and row pitch, otherwise, false.
	 */
	NODISCARD MEDIAIO_API bool IsDataLayoutValid() const noexcept;

private:
	/** Image width in pixels. */
	uint32 Width = 0;
	/** Image height in pixels. */
	uint32 Height = 0;

	/** Pixel format used by the image data. */
	EPixelFormat PixelFormat = EPixelFormat::Unknown;

	/** Number of bytes between consecutive rows. */
	uint32 RowPitch = 0;

	/** Alpha representation used by the image. */
	MediaAlphaMode AlphaMode = MediaAlphaMode::None;

	/** Owned pixel storage. */
	Array<uint8> PixelData;
};
