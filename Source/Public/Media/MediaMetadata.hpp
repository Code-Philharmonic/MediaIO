// Copyright Timothée Troudart. All Rights Reserved.

#pragma once

#include "MediaTypes.hpp"

// MARK: - Metadata Value Type

/**
 * Identifies the type of value stored by a metadata property.
 */
enum class MediaMetadataValueType : uint8
{
	/** The value type is unknown. */
	Unknown = 0,

	/** The value is a signed integer. */
	Integer,

	/** The value is an unsigned integer. */
	UnsignedInteger,

	/** The value is a floating-point number. */
	Float,

	/** The value is a boolean. */
	Boolean,

	/** The value is a string. */
	String,

	/** The value is a rational number. */
	Rational,

	/** The value is a signed rational number. */
	SignedRational,

	/** The value is binary data. */
	Binary
};

// MARK: - Rational Numbers

/**
 * Represents a rational number as a numerator and denominator.
 */
template<typename T>
struct MediaMetadataRational final
{
	static_assert(IsSame<T, uint32> || IsSame<T, int32> || IsSame<T, uint64> || IsSame<T, int64>, "MediaMetadataRational only supports uint32, int32, uint64 and int64.");

	/** The numerator of the rational number. */
	T Numerator = 0;
	/** The denominator of the rational number. */
	T Denominator = 1;

	/**
	 * Creates a rational number with a numerator of zero and a denominator of one.
	 */
	constexpr MediaMetadataRational() noexcept = default;

	/**
	 * Creates a rational number with the specified numerator and denominator.
	 *
	 * @param InNumerator The numerator of the rational number.
	 * @param InDenominator The denominator of the rational number.
	 */
	constexpr MediaMetadataRational(T InNumerator, T InDenominator) noexcept
		: Numerator(InNumerator)
		, Denominator(InDenominator)
	{
	}

	/**
	 * Determines whether the rational number has a non-zero denominator.
	 *
	 * @return true if the denominator is non-zero; otherwise, false.
	 */
	NODISCARD FORCEINLINE constexpr bool IsValid() const noexcept
	{
		return Denominator != 0;
	}
};

/** Represents an unsigned 32-bit rational number. */
using MediaMetadataRational32 = MediaMetadataRational<uint32>;
/** Represents a signed 32-bit rational number. */
using MediaMetadataSignedRational32 = MediaMetadataRational<int32>;
/** Represents an unsigned 64-bit rational number. */
using MediaMetadataRational64 = MediaMetadataRational<uint64>;
/** Represents a signed 64-bit rational number. */
using MediaMetadataSignedRational64 = MediaMetadataRational<int64>;

// MARK: - Metadata Value

/**
 * Represents a generic metadata value.
 */
class MediaMetadataValue final
{
public:
	// MARK: - Construction

	/**
	 * Constructs an empty value.
	 */
	MediaMetadataValue() noexcept = default;

	/**
	 * Constructs an integer metadata value.
	 */
	explicit MediaMetadataValue(int64 InValue) noexcept
		: Storage(VariantInPlaceType<int64>, InValue)
	{
	}

	/**
	 * Constructs an unsigned integer metadata value.
	 */
	explicit MediaMetadataValue(uint64 InValue) noexcept
		: Storage(VariantInPlaceType<uint64>, InValue)
	{
	}

	/**
	 * Constructs a floating-point metadata value.
	 */
	explicit MediaMetadataValue(double InValue) noexcept
		: Storage(VariantInPlaceType<double>, InValue)
	{
	}

	/**
	 * Constructs a boolean metadata value.
	 */
	explicit MediaMetadataValue(bool InValue) noexcept
		: Storage(VariantInPlaceType<bool>, InValue)
	{
	}

	/**
	 * Constructs a string metadata value.
	 */
	explicit MediaMetadataValue(const String& InValue)
		: Storage(VariantInPlaceType<String>, InValue)
	{
	}

	/**
	 * Constructs a string metadata value by moving the specified string.
	 */
	explicit MediaMetadataValue(String&& InValue)
		: Storage(VariantInPlaceType<String>, Move(InValue))
	{
	}


	/**
	 * Constructs an unsigned 64-bit rational metadata value.
	 */
	explicit MediaMetadataValue(MediaMetadataRational64 InValue) noexcept
		: Storage(VariantInPlaceType<MediaMetadataRational64>, InValue)
	{
	}



	/**
	 * Constructs a signed 64-bit rational metadata value.
	 */
	explicit MediaMetadataValue(MediaMetadataSignedRational64 InValue) noexcept
		: Storage(VariantInPlaceType<MediaMetadataSignedRational64>, InValue)
	{
	}

	/**
	 * Constructs a binary metadata value.
	 */
	explicit MediaMetadataValue(const Array<uint8>& InValue)
		: Storage(VariantInPlaceType<Array<uint8>>, InValue)
	{
	}

	/**
	 * Constructs a binary metadata value by moving the specified data.
	 */
	explicit MediaMetadataValue(Array<uint8>&& InValue)
		: Storage(VariantInPlaceType<Array<uint8>>, Move(InValue))
	{
	}


	// MARK: - Type

	/**
	 * Returns the type of the metadata value.
	 */
	NODISCARD FORCEINLINE MediaMetadataValueType GetType() const noexcept
	{
		// The alternatives of Storage are declared in the same order as MediaMetadataValueType.
		return static_cast<MediaMetadataValueType>(Storage.GetIndex());
	}

	/**
	 * Determines whether the metadata value contains a valid value.
	 */
	NODISCARD FORCEINLINE bool IsValid() const noexcept
	{
		return GetType() != MediaMetadataValueType::Unknown;
	}

	/**
	 * Determines whether the metadata value contains a signed integer.
	 */
	NODISCARD FORCEINLINE bool IsInteger() const noexcept
	{
		return GetType() == MediaMetadataValueType::Integer;
	}

	/**
	 * Determines whether the metadata value contains an unsigned integer.
	 */
	NODISCARD FORCEINLINE bool IsUnsignedInteger() const noexcept
	{
		return GetType() == MediaMetadataValueType::UnsignedInteger;
	}

	/**
	 * Determines whether the metadata value contains a floating-point value.
	 */
	NODISCARD FORCEINLINE bool IsFloat() const noexcept
	{
		return GetType() == MediaMetadataValueType::Float;
	}

	/**
	 * Determines whether the metadata value contains a boolean.
	 */
	NODISCARD FORCEINLINE bool IsBoolean() const noexcept
	{
		return GetType() == MediaMetadataValueType::Boolean;
	}

	/**
	 * Determines whether the metadata value contains a string.
	 */
	NODISCARD FORCEINLINE bool IsString() const noexcept
	{
		return GetType() == MediaMetadataValueType::String;
	}

	/**
	 * Determines whether the metadata value contains an unsigned rational value.
	 */
	NODISCARD FORCEINLINE bool IsRational() const noexcept
	{
		return GetType() == MediaMetadataValueType::Rational;
	}

	/**
	 * Determines whether the metadata value contains a signed rational value.
	 */
	NODISCARD FORCEINLINE bool IsSignedRational() const noexcept
	{
		return GetType() == MediaMetadataValueType::SignedRational;
	}

	/**
	 * Determines whether the metadata value contains binary data.
	 */
	NODISCARD FORCEINLINE bool IsBinary() const noexcept
	{
		return GetType() == MediaMetadataValueType::Binary;
	}

	// MARK: - Access

	/**
	 * Returns the signed integer value, or zero when the value is not a signed integer.
	 */
	NODISCARD FORCEINLINE int64 GetInteger() const noexcept
	{
		const int64* Value = Storage.TryGet<int64>();

		return Value != nullptr ? *Value : 0;
	}

	/**
	 * Returns the unsigned integer value, or zero when the value is not an unsigned integer.
	 */
	NODISCARD FORCEINLINE uint64 GetUnsignedInteger() const noexcept
	{
		const uint64* Value = Storage.TryGet<uint64>();

		return Value != nullptr ? *Value : 0;
	}

	/**
	 * Returns the floating-point value, or zero when the value is not a floating-point number.
	 */
	NODISCARD FORCEINLINE double GetFloat() const noexcept
	{
		const double* Value = Storage.TryGet<double>();

		return Value != nullptr ? *Value : 0.0;
	}

	/**
	 * Returns the boolean value, or false when the value is not a boolean.
	 */
	NODISCARD FORCEINLINE bool GetBoolean() const noexcept
	{
		const bool* Value = Storage.TryGet<bool>();

		return Value != nullptr && *Value;
	}

	/**
	 * Returns the string value, or an empty string when the value is not a string.
	 */
	NODISCARD FORCEINLINE const String& GetString() const noexcept
	{
		static const String EmptyString;

		const String* Value = Storage.TryGet<String>();

		return Value != nullptr ? *Value : EmptyString;
	}

	/**
	 * Returns the unsigned rational value, or 0/1 when the value is not an unsigned rational.
	 */
	NODISCARD FORCEINLINE MediaMetadataRational64 GetRational() const noexcept
	{
		const MediaMetadataRational64* Value = Storage.TryGet<MediaMetadataRational64>();

		return Value != nullptr ? *Value : MediaMetadataRational64();
	}

	/**
	 * Returns the signed rational value, or 0/1 when the value is not a signed rational.
	 */
	NODISCARD FORCEINLINE MediaMetadataSignedRational64 GetSignedRational() const noexcept
	{
		const MediaMetadataSignedRational64* Value = Storage.TryGet<MediaMetadataSignedRational64>();

		return Value != nullptr ? *Value : MediaMetadataSignedRational64();
	}

	/**
	 * Returns the binary value, or an empty array when the value is not binary data.
	 */
	NODISCARD FORCEINLINE const Array<uint8>& GetBinary() const noexcept
	{
		static const Array<uint8> EmptyBinary;

		const Array<uint8>* Value = Storage.TryGet<Array<uint8>>();

		return Value != nullptr ? *Value : EmptyBinary;
	}

private:
	/** Alternative of an empty value. */
	struct EmptyValue final
	{
	};

	/** The stored value. The alternatives follow the order of MediaMetadataValueType. */
	Variant<EmptyValue, int64, uint64, double, bool, String, MediaMetadataRational64, MediaMetadataSignedRational64, Array<uint8>> Storage;
};

// MARK: - Media Metadata Entry

/**
 * Represents a single metadata property consisting of a key and its associated value.
 */
struct MediaMetadataEntry final
{
public:
	/** The type used to identify a metadata property. */
	using KeyType = Atom<String>;

	// MARK: - Construction

	/**
	 * Constructs an empty metadata entry.
	 */
	MediaMetadataEntry() = default;

	/**
	 * Constructs a metadata entry with the specified key and value.
	 *
	 * @param InKey The key identifying the metadata property.
	 * @param InValue The value associated with the metadata property.
	 */
	MediaMetadataEntry(KeyType InKey, const MediaMetadataValue& InValue)
		: Key(InKey)
		, Value(InValue)
	{
	}

	/**
	 * Constructs a metadata entry by moving the specified value.
	 *
	 * @param InKey The key identifying the metadata property.
	 * @param InValue The value to associate with the metadata property.
	 */
	MediaMetadataEntry(KeyType InKey, MediaMetadataValue&& InValue)
		: Key(InKey)
		, Value(Move(InValue))
	{
	}

	// MARK: - Access

	/**
	 * Returns the key identifying the metadata property.
	 *
	 * @return The metadata property key.
	 */
	NODISCARD FORCEINLINE const KeyType& GetKey() const noexcept
	{
		return Key;
	}

	/**
	 * Returns the metadata value.
	 *
	 * @return A constant reference to the metadata value.
	 */
	NODISCARD FORCEINLINE const MediaMetadataValue& GetValue() const noexcept
	{
		return Value;
	}

	/**
	 * Returns the metadata value.
	 *
	 * @return A mutable reference to the metadata value.
	 */
	NODISCARD FORCEINLINE MediaMetadataValue& GetValue() noexcept
	{
		return Value;
	}

	/**
	 * Returns the type of the stored metadata value.
	 *
	 * @return The type of the metadata value.
	 */
	NODISCARD FORCEINLINE MediaMetadataValueType GetType() const noexcept
	{
		return Value.GetType();
	}

private:
	/** The key identifying the metadata property. */
	KeyType Key;

	/** The value associated with the metadata property. */
	MediaMetadataValue Value;
};

// MARK: - Media Metadata

/**
 * Generic container for media metadata properties.
 */
class MediaMetadata final
{
public:
	/** The type of metadata entry stored by the container. */
	using EntryType = MediaMetadataEntry;
	/** The type used to identify a metadata property. */
	using KeyType = EntryType::KeyType;
	/** The type used to represent the number of metadata entries. */
	using SizeType = SIZE_T;

	// MARK: - Construction

	/**
	 * Constructs an empty media metadata container.
	 */
	MediaMetadata() = default;

	/**
	 * Constructs an empty media metadata container with the specified initial capacity.
	 *
	 * @param InitialCapacity The number of entries for which storage should initially be reserved.
	 */
	explicit MediaMetadata(SizeType InitialCapacity)
	{
		Entries.Reserve(InitialCapacity);
	}

	// Copyable and movable.
	MediaMetadata(const MediaMetadata&) = default;
	MediaMetadata(MediaMetadata&&) noexcept = default;
	MediaMetadata& operator=(const MediaMetadata&) = default;
	MediaMetadata& operator=(MediaMetadata&&) noexcept = default;

	/**
	 * Destroys the media metadata container.
	 */
	~MediaMetadata() = default;

	// MARK: - Add

	/**
	 * Adds or replaces a signed integer metadata property.
	 *
	 * @param InKey The key identifying the metadata property.
	 * @param InValue The signed integer value to store.
	 */
	FORCEINLINE void Add(KeyType InKey, int64 InValue)
	{
		SetEntry(EntryType(InKey, MediaMetadataValue(InValue)));
	}

	/**
	 * Adds or replaces an integer metadata property.
	 *
	 * Accepts any integral type other than bool, int64 and uint64 (for example int32 or uint32), which would otherwise be ambiguous.
	 *
	 * @param InKey The key identifying the metadata property.
	 * @param InValue The integer value to store.
	 */
	template<typename IntegerType> requires (IsIntegral<IntegerType> && !IsSame<IntegerType, bool> && !IsSame<IntegerType, int64> && !IsSame<IntegerType, uint64>)
	FORCEINLINE void Add(KeyType InKey, IntegerType InValue)
	{
		if constexpr (IsSigned<IntegerType>)
		{
			SetEntry(EntryType(InKey, MediaMetadataValue(static_cast<int64>(InValue))));
		}
		else
		{
			SetEntry(EntryType(InKey, MediaMetadataValue(static_cast<uint64>(InValue))));
		}
	}

	/**
	 * Adds or replaces an unsigned integer metadata property.
	 *
	 * @param InKey The key identifying the metadata property.
	 * @param InValue The unsigned integer value to store.
	 */
	FORCEINLINE void Add(KeyType InKey, uint64 InValue)
	{
		SetEntry(EntryType(InKey, MediaMetadataValue(InValue)));
	}

	/**
	 * Adds or replaces a floating-point metadata property.
	 *
	 * @param InKey The key identifying the metadata property.
	 * @param InValue The floating-point value to store.
	 */
	FORCEINLINE void Add(KeyType InKey, double InValue)
	{
		SetEntry(EntryType(InKey, MediaMetadataValue(InValue)));
	}

	/**
	 * Adds or replaces a boolean metadata property.
	 *
	 * @param InKey The key identifying the metadata property.
	 * @param InValue The boolean value to store.
	 */
	FORCEINLINE void Add(KeyType InKey, bool InValue)
	{
		SetEntry(EntryType(InKey, MediaMetadataValue(InValue)));
	}

	/**
	 * Adds or replaces a string metadata property.
	 *
	 * @param InKey The key identifying the metadata property.
	 * @param InValue The string value to store.
	 */
	FORCEINLINE void Add(KeyType InKey, const String& InValue)
	{
		SetEntry(EntryType(InKey, MediaMetadataValue(InValue)));
	}

	/**
	 * Adds or replaces a string metadata property by moving the specified string.
	 *
	 * @param InKey The key identifying the metadata property.
	 * @param InValue The string to store.
	 */
	FORCEINLINE void Add(KeyType InKey, String&& InValue)
	{
		SetEntry(EntryType(InKey, MediaMetadataValue(Move(InValue))));
	}

	/**
	 * Adds or replaces a string metadata property from a character literal.
	 *
	 * Without this overload a string literal would silently convert to bool.
	 *
	 * @param InKey The key identifying the metadata property.
	 * @param InValue The null-terminated string to store.
	 */
	template<typename CharType> requires (IsSame<CharType, TCHAR> || IsSame<CharType, ANSICHAR>)
	FORCEINLINE void Add(KeyType InKey, const CharType* InValue)
	{
		SetEntry(EntryType(InKey, MediaMetadataValue(String(InValue))));
	}


	/**
	 * Adds or replaces an unsigned 64-bit rational metadata property.
	 *
	 * @param InKey The key identifying the metadata property.
	 * @param InValue The rational value to store.
	 */
	FORCEINLINE void Add(KeyType InKey, MediaMetadataRational64 InValue)
	{
		SetEntry(EntryType(InKey, MediaMetadataValue(InValue)));
	}

	/**
	 * Adds or replaces a signed 64-bit rational metadata property.
	 *
	 * @param InKey The key identifying the metadata property.
	 * @param InValue The signed rational value to store.
	 */
	FORCEINLINE void Add(KeyType InKey, MediaMetadataSignedRational64 InValue)
	{
		SetEntry(EntryType(InKey, MediaMetadataValue(InValue)));
	}

	/**
	 * Adds or replaces a binary metadata property.
	 *
	 * @param InKey The key identifying the metadata property.
	 * @param InValue The binary data to store.
	 */
	FORCEINLINE void Add(KeyType InKey, const Array<uint8>& InValue)
	{
		SetEntry(EntryType(InKey, MediaMetadataValue(InValue)));
	}

	/**
	 * Adds or replaces a binary metadata property by moving the specified data.
	 *
	 * @param InKey The key identifying the metadata property.
	 * @param InValue The binary data to store.
	 */
	FORCEINLINE void Add(KeyType InKey, Array<uint8>&& InValue)
	{
		SetEntry(EntryType(InKey, MediaMetadataValue(Move(InValue))));
	}


	/**
	 * Adds or replaces a metadata property with the specified value.
	 *
	 * @param InKey The key identifying the metadata property.
	 * @param InValue The value to store.
	 */
	FORCEINLINE void Add(KeyType InKey, const MediaMetadataValue& InValue)
	{
		SetEntry(EntryType(InKey, InValue));
	}

	/**
	 * Adds or replaces a metadata property by moving the specified value.
	 *
	 * @param InKey The key identifying the metadata property.
	 * @param InValue The value to store.
	 */
	FORCEINLINE void Add(KeyType InKey, MediaMetadataValue&& InValue)
	{
		SetEntry(EntryType(InKey, Move(InValue)));
	}

	// MARK: - Find

	/**
	 * Finds a metadata entry by key.
	 *
	 * @param InKey The key of the metadata property to find.
	 *
	 * @return A pointer to the matching entry, or nullptr if no entry exists with the specified key.
	 */
	NODISCARD MEDIAIO_API EntryType* Find(KeyType InKey) noexcept;

	/**
	 * Finds a metadata entry by key.
	 *
	 * @param InKey The key of the metadata property to find.
	 *
	 * @return A constant pointer to the matching entry, or nullptr if no entry exists with the specified key.
	 */
	NODISCARD MEDIAIO_API const EntryType* Find(KeyType InKey) const noexcept;

	// MARK: - Remove

	/**
	 * Removes the metadata entry associated with the specified key.
	 *
	 * @param InKey The key of the metadata property to remove.
	 *
	 * @return true if an entry was removed; otherwise, false.
	 */
	MEDIAIO_API bool Remove(KeyType InKey) noexcept;

	// MARK: - State

	/**
	 * Removes all metadata entries from the container.
	 */
	FORCEINLINE void Clear() noexcept
	{
		Entries.Clear();
	}

	/**
	 * Returns the number of metadata entries stored in the container.
	 *
	 * @return The number of metadata entries.
	 */
	NODISCARD FORCEINLINE SizeType Num() const noexcept
	{
		return Entries.Num();
	}

	/**
	 * Determines whether the metadata container is empty.
	 *
	 * @return true if the container contains no entries; otherwise, false.
	 */
	NODISCARD FORCEINLINE bool IsEmpty() const noexcept
	{
		return Entries.IsEmpty();
	}

	// MARK: - Iteration

	/**
	 * Returns a pointer to the first metadata entry.
	 *
	 * @return A pointer to the first entry, or End() if the container is empty.
	 */
	NODISCARD FORCEINLINE EntryType* Begin() noexcept
	{
		return Entries.Begin();
	}

	/**
	 * Returns a pointer to the first metadata entry.
	 *
	 * @return A constant pointer to the first entry, or End() if the container
	 *         is empty.
	 */
	NODISCARD FORCEINLINE const EntryType* Begin() const noexcept
	{
		return Entries.Begin();
	}

	/**
	 * Returns a pointer past the last metadata entry.
	 *
	 * @return A pointer past the last entry.
	 */
	NODISCARD FORCEINLINE EntryType* End() noexcept
	{
		return Entries.End();
	}

	/**
	 * Returns a constant pointer past the last metadata entry.
	 *
	 * @return A constant pointer past the last entry.
	 */
	NODISCARD FORCEINLINE const EntryType* End() const noexcept
	{
		return Entries.End();
	}

	/** Range-based for loop support. */
	NODISCARD FORCEINLINE EntryType* begin() noexcept { return Begin(); }
	NODISCARD FORCEINLINE const EntryType* begin() const noexcept { return Begin(); }
	NODISCARD FORCEINLINE EntryType* end() noexcept { return End(); }
	NODISCARD FORCEINLINE const EntryType* end() const noexcept { return End(); }

private:
	/**
	 * Adds a new metadata entry or replaces the value of an existing entry with the same key.
	 *
	 * @param InEntry The metadata entry to add or assign.
	 */
	MEDIAIO_API void SetEntry(EntryType&& InEntry);

	/** The collection of metadata entries. */
	Array<EntryType> Entries;
};
