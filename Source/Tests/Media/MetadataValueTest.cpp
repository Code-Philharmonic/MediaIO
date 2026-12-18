// Copyright Timothée Troudart. All Rights Reserved.

#include "CoreTest.h"
#include "Media/MediaMetadata.hpp"

namespace
{
    /**
     * Checks that exactly the Is function of the expected type returns true.
     */
    bool IsOnlyType(const MediaMetadataValue& InValue, MediaMetadataValueType InType)
    {
        return (InValue.IsInteger() == (InType == MediaMetadataValueType::Integer))
            && (InValue.IsUnsignedInteger() == (InType == MediaMetadataValueType::UnsignedInteger))
            && (InValue.IsFloat() == (InType == MediaMetadataValueType::Float))
            && (InValue.IsBoolean() == (InType == MediaMetadataValueType::Boolean))
            && (InValue.IsString() == (InType == MediaMetadataValueType::String))
            && (InValue.IsRational() == (InType == MediaMetadataValueType::Rational))
            && (InValue.IsSignedRational() == (InType == MediaMetadataValueType::SignedRational))
            && (InValue.IsBinary() == (InType == MediaMetadataValueType::Binary));
    }

    /**
     * Creates a binary value of three bytes.
     */
    Array<uint8> MakeBytes()
    {
        Array<uint8> Bytes;

        Bytes.Add(1);
        Bytes.Add(2);
        Bytes.Add(3);

        return Bytes;
    }
}

TEST_CASE("MediaIO.Media.MetadataValue.Default", "[MediaIO][Media][Metadata]")
{
    const MediaMetadataValue Value;

    REQUIRE(!Value.IsValid());
    REQUIRE(Value.GetType() == MediaMetadataValueType::Unknown);
    REQUIRE(IsOnlyType(Value, MediaMetadataValueType::Unknown));
}

TEST_CASE("MediaIO.Media.MetadataValue.Type", "[MediaIO][Media][Metadata]")
{
    SECTION("Integer")
    {
        const MediaMetadataValue Value(static_cast<int64>(-5));

        REQUIRE(Value.IsValid());
        REQUIRE(Value.GetType() == MediaMetadataValueType::Integer);
        REQUIRE(IsOnlyType(Value, MediaMetadataValueType::Integer));
    }

    SECTION("Unsigned integer")
    {
        const MediaMetadataValue Value(static_cast<uint64>(5));

        REQUIRE(Value.GetType() == MediaMetadataValueType::UnsignedInteger);
        REQUIRE(IsOnlyType(Value, MediaMetadataValueType::UnsignedInteger));
    }

    SECTION("Float")
    {
        const MediaMetadataValue Value(1.5);

        REQUIRE(Value.GetType() == MediaMetadataValueType::Float);
        REQUIRE(IsOnlyType(Value, MediaMetadataValueType::Float));
    }

    SECTION("Boolean")
    {
        const MediaMetadataValue Value(true);

        REQUIRE(Value.GetType() == MediaMetadataValueType::Boolean);
        REQUIRE(IsOnlyType(Value, MediaMetadataValueType::Boolean));
    }

    SECTION("String")
    {
        const MediaMetadataValue Value(String(TEXT("Hello")));

        REQUIRE(Value.GetType() == MediaMetadataValueType::String);
        REQUIRE(IsOnlyType(Value, MediaMetadataValueType::String));
    }

    SECTION("Rational")
    {
        const MediaMetadataValue Value(MediaMetadataRational64(1, 2));

        REQUIRE(Value.GetType() == MediaMetadataValueType::Rational);
        REQUIRE(IsOnlyType(Value, MediaMetadataValueType::Rational));
    }

    SECTION("Signed rational")
    {
        const MediaMetadataValue Value(MediaMetadataSignedRational64(-1, 2));

        REQUIRE(Value.GetType() == MediaMetadataValueType::SignedRational);
        REQUIRE(IsOnlyType(Value, MediaMetadataValueType::SignedRational));
    }

    SECTION("Binary")
    {
        const MediaMetadataValue Value(MakeBytes());

        REQUIRE(Value.GetType() == MediaMetadataValueType::Binary);
        REQUIRE(IsOnlyType(Value, MediaMetadataValueType::Binary));
    }
}

TEST_CASE("MediaIO.Media.MetadataValue.Get", "[MediaIO][Media][Metadata]")
{
    SECTION("Returns the stored value")
    {
        REQUIRE(MediaMetadataValue(static_cast<int64>(-5)).GetInteger() == -5);
        REQUIRE(MediaMetadataValue(static_cast<uint64>(0xFFFFFFFFFFFFFFFFull)).GetUnsignedInteger() == 0xFFFFFFFFFFFFFFFFull);
        REQUIRE(MediaMetadataValue(2.25).GetFloat() == 2.25);
        REQUIRE(MediaMetadataValue(true).GetBoolean());
        REQUIRE(StringView(MediaMetadataValue(String(TEXT("Hello"))).GetString()) == StringView(TEXT("Hello")));

        const MediaMetadataValue Rational(MediaMetadataRational64(3, 4));

        REQUIRE(Rational.GetRational().Numerator == 3);
        REQUIRE(Rational.GetRational().Denominator == 4);

        const MediaMetadataValue SignedRational(MediaMetadataSignedRational64(-3, 4));

        REQUIRE(SignedRational.GetSignedRational().Numerator == -3);
        REQUIRE(SignedRational.GetSignedRational().Denominator == 4);

        const MediaMetadataValue Binary(MakeBytes());

        REQUIRE(Binary.GetBinary().Num() == 3);
        REQUIRE(Binary.GetBinary()[0] == 1);
        REQUIRE(Binary.GetBinary()[2] == 3);
    }

    SECTION("Wrong type returns the default")
    {
        const MediaMetadataValue Value(static_cast<int64>(5));

        REQUIRE(Value.GetUnsignedInteger() == 0);
        REQUIRE(Value.GetFloat() == 0.0);
        REQUIRE(!Value.GetBoolean());
        REQUIRE(Value.GetString().Len() == 0);
        REQUIRE(Value.GetRational().Numerator == 0);
        REQUIRE(Value.GetSignedRational().Numerator == 0);
        REQUIRE(Value.GetBinary().IsEmpty());
    }

    SECTION("Empty value returns the default")
    {
        const MediaMetadataValue Value;

        REQUIRE(Value.GetInteger() == 0);
        REQUIRE(Value.GetUnsignedInteger() == 0);
        REQUIRE(Value.GetFloat() == 0.0);
        REQUIRE(!Value.GetBoolean());
        REQUIRE(Value.GetString().Len() == 0);
        REQUIRE(Value.GetBinary().IsEmpty());
    }
}
