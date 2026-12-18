// Copyright Timothée Troudart. All Rights Reserved.

#include "Media/MediaImage.hpp"

namespace
{
	/** Maximum representable SIZE_T value. */
	constexpr SIZE_T MaxSizeT = static_cast<SIZE_T>(~static_cast<SIZE_T>(0));

	/**
	 * Safely multiplies two SIZE_T values.
	 *
	 * @param A First operand.
	 * @param B Second operand.
	 * @param OutResult Result of the multiplication.
	 *
	 * @return true if the multiplication succeeded without overflow.
	 */
	FORCEINLINE bool TryMultiplySize(SIZE_T A, SIZE_T B, SIZE_T& OutResult) noexcept
	{
		if (A == 0 || B == 0)
		{
			OutResult = 0;
			return true;
		}

		if (A > MaxSizeT / B)
		{
			OutResult = 0;
			return false;
		}

		OutResult = A * B;
		return true;
	}

	/**
	 * Computes the number of blocks required for a dimension.
	 *
	 * @param Dimension Dimension in texels.
	 * @param BlockDimension Block dimension in texels.
	 *
	 * @return Number of blocks required.
	 */
	FORCEINLINE SIZE_T ComputeBlockCount(uint32 Dimension, uint8 BlockDimension) noexcept
	{
		if (Dimension == 0 || BlockDimension == 0)
		{
			return 0;
		}

		return (static_cast<SIZE_T>(Dimension) + static_cast<SIZE_T>(BlockDimension) - 1u) / static_cast<SIZE_T>(BlockDimension);
	}

	/**
	 * Checks whether the memory system can currently provide a block of the specified size.
	 *
	 * Array reports a failed allocation with a fatal check, so sizes that may be absurd (for example those derived from a forged image header) are probed first to let the caller fail gracefully.
	 *
	 * @param Size Number of bytes to probe.
	 *
	 * @return true if a block of the specified size could be allocated.
	 */
	bool CanAllocate(SIZE_T Size) noexcept
	{
		void* Block = Memory::TryAlloc(Size, MemoryTagBuilder::Create(INVALID_MEMORY_CATEGORY));

		if (Block == nullptr)
		{
			return false;
		}

		Memory::Free(Block);

		return true;
	}
}

void MediaImage::Reset() noexcept
{
	Width = 0;
	Height = 0;
	PixelFormat = EPixelFormat::Unknown;
	RowPitch = 0;
	AlphaMode = MediaAlphaMode::None;

	SetFormat(MediaFormatId());
	GetMetadata().Clear();

	PixelData.Reset();
}

void MediaImage::ReleaseData() noexcept
{
	PixelData.Reset();
}

bool MediaImage::Allocate()
{
	const uint32 MinimumRowPitch = ComputeMinimumRowPitch();

	if (MinimumRowPitch == 0)
	{
		return false;
	}

	return Allocate(MinimumRowPitch);
}

bool MediaImage::Allocate(uint32 InRowPitch)
{
	if (Width == 0 || Height == 0 || PixelFormat == EPixelFormat::Unknown)
	{
		return false;
	}

	const PixelFormatInfo& FormatInfo = PixelFormat::GetInfo(PixelFormat);

	if (FormatInfo.BlockSizeX == 0 || FormatInfo.BlockSizeY == 0 || FormatInfo.BlockBytes == 0)
	{
		return false;
	}

	const SIZE_T MinimumRowPitch = static_cast<SIZE_T>(ComputeBlockCount(Width, FormatInfo.BlockSizeX)) * static_cast<SIZE_T>(FormatInfo.BlockBytes);

	if (MinimumRowPitch == 0 || MinimumRowPitch > static_cast<SIZE_T>(InRowPitch))
	{
		return false;
	}

	const SIZE_T BlockRows = ComputeBlockCount(Height, FormatInfo.BlockSizeY);

	SIZE_T RequiredSize = 0;

	if (!TryMultiplySize(static_cast<SIZE_T>(InRowPitch), BlockRows, RequiredSize))
	{
		return false;
	}

	if (RequiredSize == 0)
	{
		return false;
	}

	// Fail before touching the current storage when the memory cannot be provided.
	if (RequiredSize > PixelData.Capacity() && !CanAllocate(RequiredSize))
	{
		return false;
	}

	// The previous layout is no longer valid once the storage is reused or released.
	RowPitch = 0;

	if (PixelData.Capacity() >= RequiredSize)
	{
		PixelData.Clear();
	}
	else
	{
		PixelData.Reset();
	}

	uint8* Data = PixelData.AddUninitialized(RequiredSize);

	if (Data == nullptr)
	{
		PixelData.Clear();
		return false;
	}

	RowPitch = InRowPitch;

	return true;
}

void MediaImage::SetDescription(uint32 InWidth, uint32 InHeight, EPixelFormat InFormat, MediaAlphaMode InAlphaMode) noexcept
{
	// Avoid invalidating an already valid allocation when the pixel layout has not actually changed. The alpha representation does not affect the layout.
	if (Width == InWidth && Height == InHeight && PixelFormat == InFormat)
	{
		AlphaMode = InAlphaMode;
		return;
	}

	Width = InWidth;
	Height = InHeight;
	PixelFormat = InFormat;
	AlphaMode = InAlphaMode;

	// RowPitch belongs to the current data layout. Once the description changes, the existing pixel storage can no longer be considered valid and must be released.
	RowPitch = 0;
	PixelData.Reset();
}

uint32 MediaImage::ComputeMinimumRowPitch() const noexcept
{
	if (Width == 0 || PixelFormat == EPixelFormat::Unknown)
	{
		return 0;
	}

	const PixelFormatInfo& FormatInfo = PixelFormat::GetInfo(PixelFormat);

	if (FormatInfo.BlockSizeX == 0 || FormatInfo.BlockBytes == 0)
	{
		return 0;
	}

	const SIZE_T BlockCountX = ComputeBlockCount(Width, FormatInfo.BlockSizeX);

	SIZE_T RowPitch = 0;

	if (!TryMultiplySize(BlockCountX, static_cast<SIZE_T>(FormatInfo.BlockBytes), RowPitch))
	{
		return 0;
	}

	// RowPitch is stored as uint32. Reject formats/dimensions whose minimum pitch cannot be represented by the image layout.
	if (RowPitch == 0 || RowPitch > static_cast<SIZE_T>(~static_cast<uint32>(0)))
	{
		return 0;
	}

	return static_cast<uint32>(RowPitch);
}

SIZE_T MediaImage::ComputeRequiredDataSize() const noexcept
{
	if (Width == 0 || Height == 0 || PixelFormat == EPixelFormat::Unknown || RowPitch == 0)
	{
		return 0;
	}

	const PixelFormatInfo& FormatInfo = PixelFormat::GetInfo(PixelFormat);

	if (FormatInfo.BlockSizeY == 0 || FormatInfo.BlockBytes == 0)
	{
		return 0;
	}

	const uint32 MinimumRowPitch = ComputeMinimumRowPitch();

	if (MinimumRowPitch == 0 || RowPitch < MinimumRowPitch)
	{
		return 0;
	}

	const SIZE_T BlockRows = ComputeBlockCount(Height, FormatInfo.BlockSizeY);

	SIZE_T RequiredSize = 0;

	if (!TryMultiplySize(static_cast<SIZE_T>(RowPitch), BlockRows, RequiredSize))
	{
		return 0;
	}

	return RequiredSize;
}

bool MediaImage::IsDataLayoutValid() const noexcept
{
	if (Width == 0 || Height == 0)
	{
		return false;
	}

	if (PixelFormat == EPixelFormat::Unknown)
	{
		return false;
	}

	if (RowPitch == 0)
	{
		return false;
	}

	// ComputeRequiredDataSize() also validates the row pitch against the minimum row pitch.
	const SIZE_T RequiredDataSize = ComputeRequiredDataSize();

	if (RequiredDataSize == 0)
	{
		return false;
	}

	return PixelData.Num() >= RequiredDataSize;
}
