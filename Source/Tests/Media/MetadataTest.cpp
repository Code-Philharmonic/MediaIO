// Copyright Timothée Troudart. All Rights Reserved.

#include "CoreTest.h"
#include "Media/MediaMetadata.hpp"

namespace
{
    /**
     * Creates a metadata key from a name. Keys are compared by content, case-sensitive.
     */
    MediaMetadata::KeyType MakeKey(const TCHAR* InName)
    {
        return MediaMetadata::KeyType(StringView(InName));
    }
}

TEST_CASE("MediaIO.Media.Metadata.Add", "[MediaIO][Media][Metadata]")
{
    MediaMetadata Metadata;

    SECTION("Integral overloads")
    {
        Metadata.Add(MakeKey(TEXT("Int32")), static_cast<int32>(-7));
        Metadata.Add(MakeKey(TEXT("Int64")), static_cast<int64>(-9));
        Metadata.Add(MakeKey(TEXT("UInt8")), static_cast<uint8>(200));
        Metadata.Add(MakeKey(TEXT("UInt64")), static_cast<uint64>(1) << 40);

        const MediaMetadata::EntryType* Int32Entry = Metadata.Find(MakeKey(TEXT("Int32")));
        const MediaMetadata::EntryType* Int64Entry = Metadata.Find(MakeKey(TEXT("Int64")));
        const MediaMetadata::EntryType* UInt8Entry = Metadata.Find(MakeKey(TEXT("UInt8")));
        const MediaMetadata::EntryType* UInt64Entry = Metadata.Find(MakeKey(TEXT("UInt64")));

        REQUIRE(Int32Entry != nullptr);
        REQUIRE(Int64Entry != nullptr);
        REQUIRE(UInt8Entry != nullptr);
        REQUIRE(UInt64Entry != nullptr);

        REQUIRE(Int32Entry->GetType() == MediaMetadataValueType::Integer);
        REQUIRE(Int32Entry->GetValue().GetInteger() == -7);
        REQUIRE(Int64Entry->GetType() == MediaMetadataValueType::Integer);
        REQUIRE(Int64Entry->GetValue().GetInteger() == -9);

        REQUIRE(UInt8Entry->GetType() == MediaMetadataValueType::UnsignedInteger);
        REQUIRE(UInt8Entry->GetValue().GetUnsignedInteger() == 200);
        REQUIRE(UInt64Entry->GetType() == MediaMetadataValueType::UnsignedInteger);
        REQUIRE(UInt64Entry->GetValue().GetUnsignedInteger() == (static_cast<uint64>(1) << 40));
    }

    SECTION("Floating point and boolean")
    {
        Metadata.Add(MakeKey(TEXT("Float")), 2.5);
        Metadata.Add(MakeKey(TEXT("Bool")), true);

        REQUIRE(Metadata.Find(MakeKey(TEXT("Float")))->GetValue().GetFloat() == 2.5);
        REQUIRE(Metadata.Find(MakeKey(TEXT("Bool")))->GetType() == MediaMetadataValueType::Boolean);
        REQUIRE(Metadata.Find(MakeKey(TEXT("Bool")))->GetValue().GetBoolean());
    }

    SECTION("Strings")
    {
        Metadata.Add(MakeKey(TEXT("Wide")), TEXT("wide text"));
        Metadata.Add(MakeKey(TEXT("Ansi")), "ansi text");
        Metadata.Add(MakeKey(TEXT("String")), String(TEXT("string text")));

        REQUIRE(StringView(Metadata.Find(MakeKey(TEXT("Wide")))->GetValue().GetString()) == StringView(TEXT("wide text")));
        REQUIRE(StringView(Metadata.Find(MakeKey(TEXT("Ansi")))->GetValue().GetString()) == StringView(TEXT("ansi text")));
        REQUIRE(StringView(Metadata.Find(MakeKey(TEXT("String")))->GetValue().GetString()) == StringView(TEXT("string text")));
        REQUIRE(Metadata.Find(MakeKey(TEXT("Wide")))->GetType() == MediaMetadataValueType::String);
    }

    SECTION("Rationals and binary")
    {
        Array<uint8> Bytes;
        Bytes.Add(9);
        Bytes.Add(8);

        Metadata.Add(MakeKey(TEXT("Rational")), MediaMetadataRational64(1, 3));
        Metadata.Add(MakeKey(TEXT("SignedRational")), MediaMetadataSignedRational64(-1, 3));
        Metadata.Add(MakeKey(TEXT("Binary")), Bytes);

        REQUIRE(Metadata.Find(MakeKey(TEXT("Rational")))->GetValue().GetRational().Denominator == 3);
        REQUIRE(Metadata.Find(MakeKey(TEXT("SignedRational")))->GetValue().GetSignedRational().Numerator == -1);
        REQUIRE(Metadata.Find(MakeKey(TEXT("Binary")))->GetValue().GetBinary().Num() == 2);
    }

    SECTION("Existing value")
    {
        Metadata.Add(MakeKey(TEXT("Value")), MediaMetadataValue(static_cast<int64>(3)));

        REQUIRE(Metadata.Find(MakeKey(TEXT("Value")))->GetValue().GetInteger() == 3);
    }

    SECTION("The same key replaces the value")
    {
        Metadata.Add(MakeKey(TEXT("Key")), static_cast<int32>(1));
        Metadata.Add(MakeKey(TEXT("Key")), TEXT("replaced"));

        REQUIRE(Metadata.Num() == 1);
        REQUIRE(Metadata.Find(MakeKey(TEXT("Key")))->GetType() == MediaMetadataValueType::String);
    }

    SECTION("Keys are case-sensitive")
    {
        Metadata.Add(MakeKey(TEXT("Key")), static_cast<int32>(1));
        Metadata.Add(MakeKey(TEXT("key")), static_cast<int32>(2));

        REQUIRE(Metadata.Num() == 2);
        REQUIRE(Metadata.Find(MakeKey(TEXT("Key")))->GetValue().GetInteger() == 1);
        REQUIRE(Metadata.Find(MakeKey(TEXT("key")))->GetValue().GetInteger() == 2);
    }
}

TEST_CASE("MediaIO.Media.Metadata.Find", "[MediaIO][Media][Metadata]")
{
    MediaMetadata Metadata;

    Metadata.Add(MakeKey(TEXT("A")), static_cast<int32>(1));

    SECTION("Existing key")
    {
        REQUIRE(Metadata.Find(MakeKey(TEXT("A"))) != nullptr);
        REQUIRE(Metadata.Find(MakeKey(TEXT("A")))->GetKey() == MakeKey(TEXT("A")));
    }

    SECTION("Missing key")
    {
        REQUIRE(Metadata.Find(MakeKey(TEXT("Missing"))) == nullptr);
    }

    SECTION("Invalid key")
    {
        REQUIRE(Metadata.Find(MediaMetadata::KeyType()) == nullptr);
    }
}

TEST_CASE("MediaIO.Media.Metadata.Remove", "[MediaIO][Media][Metadata]")
{
    MediaMetadata Metadata;

    Metadata.Add(MakeKey(TEXT("A")), static_cast<int32>(1));
    Metadata.Add(MakeKey(TEXT("B")), static_cast<int32>(2));
    Metadata.Add(MakeKey(TEXT("C")), static_cast<int32>(3));

    SECTION("Existing key")
    {
        REQUIRE(Metadata.Remove(MakeKey(TEXT("B"))));
        REQUIRE(Metadata.Num() == 2);
        REQUIRE(Metadata.Find(MakeKey(TEXT("B"))) == nullptr);
        REQUIRE(Metadata.Find(MakeKey(TEXT("A"))) != nullptr);
        REQUIRE(Metadata.Find(MakeKey(TEXT("C"))) != nullptr);
    }

    SECTION("Missing key")
    {
        REQUIRE(!Metadata.Remove(MakeKey(TEXT("Missing"))));
        REQUIRE(Metadata.Num() == 3);
    }

    SECTION("The same key twice")
    {
        REQUIRE(Metadata.Remove(MakeKey(TEXT("A"))));
        REQUIRE(!Metadata.Remove(MakeKey(TEXT("A"))));
    }
}
