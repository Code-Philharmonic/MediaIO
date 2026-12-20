// Copyright Timothée Troudart. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Misc/PixelFormat.hpp"

/**
 * Strongly-typed 64-bit integer handle.
 */
template<typename Tag>
class TMediaStrongInteger final
{
public:
	// MARK: - Construction

	/**
	 * Constructs an invalid handle.
	 */
	constexpr TMediaStrongInteger() noexcept = default;

	/**
	 * Constructs a handle from a raw value.
	 *
	 * @param InValue Raw handle value. Zero represents an invalid handle.
	 */
	explicit constexpr TMediaStrongInteger(uint64 InValue) noexcept
		: Value(InValue)
	{
	}

	// MARK: - Factory

	/**
	 * Returns the invalid handle.
	 */
	NODISCARD FORCEINLINE static constexpr TMediaStrongInteger Invalid() noexcept
	{
		return TMediaStrongInteger();
	}

	// MARK: - State

	/**
	 * Checks whether this handle represents a valid value.
	 *
	 * @return true if the handle contains a non-zero value, false otherwise.
	 */
	NODISCARD FORCEINLINE constexpr bool IsValid() const noexcept
	{
		return Value != 0;
	}

	/**
	 * Checks whether this handle represents an invalid value.
	 *
	 * @return true if the handle contains a zero value, false otherwise.
	 */
	NODISCARD FORCEINLINE constexpr bool IsInvalid() const noexcept
	{
		return !IsValid();
	}

	// MARK: - Access

	/**
	 * Returns the raw 64-bit value stored by this handle.
	 *
	 * @return The raw handle value.
	 */
	NODISCARD FORCEINLINE constexpr uint64 GetValue() const noexcept
	{
		return Value;
	}

	/**
	 * Returns a handle with the next raw value.
	 *
	 * @return A handle whose raw value is one greater than this handle's value.
	 */
	NODISCARD FORCEINLINE constexpr TMediaStrongInteger Next() const noexcept
	{
		return TMediaStrongInteger(Value + 1);
	}

	// MARK: - Comparison

	NODISCARD constexpr bool operator==(const TMediaStrongInteger&) const noexcept = default;
	NODISCARD constexpr bool operator<(const TMediaStrongInteger& Other) const noexcept
	{
		return Value < Other.Value;
	}

	// MARK: - Hashing

	/**
	 * Returns a 32-bit hash of this handle.
	 *
	 * @param InHandle Handle to hash.
	 *
	 * @return A 32-bit hash derived from the handle's raw value.
	 */
	FORCEINLINE friend constexpr uint32 GetTypeHash(const TMediaStrongInteger& InHandle) noexcept
	{
		uint64 H = InHandle.Value;

		H ^= H >> 33;
		H *= 0xff51afd7ed558ccdULL;
		H ^= H >> 33;
		H *= 0xc4ceb9fe1a85ec53ULL;
		H ^= H >> 33;

		return static_cast<uint32>(H);
	}

private:
	uint64 Value = 0;
};

/** Identifies a media asset for the lifetime of the process. */
using MediaId = TMediaStrongInteger<struct MediaIdTag>;
/** Runtime handle to a loaded media resource. */
using MediaHandle = TMediaStrongInteger<struct MediaHandleTag>;
/** Monotonic revision counter for a mutable media asset. */
using MediaVersion = TMediaStrongInteger<struct MediaVersionTag>;

/**
 * Interned identifier backed by an interned string atom.
 */
template<typename Tag>
class TMediaInternedId final
{
public:
	// MARK: - Construction

	/**
	 * Constructs an invalid identifier.
	 */
	constexpr TMediaInternedId() noexcept = default;

	/**
	 * Constructs an identifier from a unique name, interning it.
	 *
	 * Names are compared ignoring case ("JPEG" and "jpeg" are the same identifier).
	 *
	 * @param InName Unique, human-readable name (e.g. "MP4").
	 */
	explicit TMediaInternedId(StringView InName)
		: Name(AtomName(InName).GetId())
	{
	}

	/**
	 * Constructs an identifier from an already-interned name.
	 *
	 * @param InName Interned unique name.
	 */
	explicit constexpr TMediaInternedId(AtomName InName) noexcept
		: Name(InName.GetId())
	{
	}

	// MARK: - State

	/**
	 * Checks whether this identifier represents a valid interned name.
	 *
	 * @return true if the identifier contains a valid atom ID, false otherwise.
	 */
	NODISCARD FORCEINLINE constexpr bool IsValid() const noexcept
	{
		return Name != INVALID_ATOM_ID;
	}

	/**
	 * Checks whether this identifier represents an invalid interned name.
	 *
	 * @return true if the identifier contains the invalid atom ID, false otherwise.
	 */
	NODISCARD FORCEINLINE constexpr bool IsInvalid() const noexcept
	{
		return !IsValid();
	}

	// MARK: - Access

	/**
	 * Returns the underlying Core atom identifier.
	 *
	 * @return The atom ID backing this identifier.
	 */
	NODISCARD FORCEINLINE constexpr AtomId GetAtomId() const noexcept
	{
		return Name;
	}

	/**
	 * Returns the interned name backing this identifier.
	 *
	 * @return The interned string atom associated with this identifier.
	 */
	NODISCARD FORCEINLINE AtomName GetName() const noexcept
	{
		return AtomName::FromId(Name);
	}

	// MARK: - Comparison

	NODISCARD constexpr bool operator==(const TMediaInternedId&) const noexcept = default;
	NODISCARD constexpr bool operator<(const TMediaInternedId& Other) const noexcept
	{
		return Name < Other.Name;
	}

	// MARK: - Hashing

	/**
	 * Returns a 32-bit hash of this identifier.
	 *
	 * @param InId Identifier to hash.
	 *
	 * @return A 32-bit hash derived from the identifier's atom ID.
	 */
	FORCEINLINE friend constexpr uint32 GetTypeHash(const TMediaInternedId& InId) noexcept
	{
		return Core::Private::Avalanche32(InId.Name);
	}

private:
	AtomId Name = INVALID_ATOM_ID;
};

/** Identifies a registered media format). */
using MediaFormatId = TMediaInternedId<struct MediaFormatIdTag>;
/** Identifies a registered codec. */
using MediaCodecId = TMediaInternedId<struct MediaCodecIdTag>;
/** Identifies a registered backend. */
using MediaBackendId = TMediaInternedId<struct MediaBackendIdTag>;

/**
 * Describes how a media memory region may be accessed.
 */
enum class MediaAccessMode : uint8
{
	/** The media memory region may be read. */
	Read = 1 << 0,

	/** The media memory region may be written. */
	Write = 1 << 1,

	/** The media memory region may be read and written. */
	ReadWrite = Read | Write
};

ENUM_CLASS_FLAGS(MediaAccessMode)

/**
 * Describes how alpha is represented by a pixel format.
 */
enum class MediaAlphaMode : uint8
{
	/** The pixel format contains no alpha channel. */
	None = 0,

	/** RGB color channels are independent of alpha. */
	Straight,

	/** RGB color channels are premultiplied by alpha. */
	Premultiplied
};

/**
 * Describes the type of media.
 */
enum class MediaType : uint8
{
	/** The media type is unknown. */
	Unknown = 0,

	/** The media contains an image. */
	Image,

	/** The media contains video. */
	Video,

	/** The media contains audio. */
	Audio
};
