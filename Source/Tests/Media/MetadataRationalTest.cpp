// Copyright Timothée Troudart. All Rights Reserved.

#include "CoreTest.h"
#include "Media/MediaMetadata.hpp"

TEST_CASE("MediaIO.Media.MetadataRational.Validity", "[MediaIO][Media][Metadata]")
{
    SECTION("Non-zero denominator is valid")
    {
        const MediaMetadataRational64 Rational(1, 2);

        REQUIRE(Rational.IsValid());
        REQUIRE(Rational.Numerator == 1);
        REQUIRE(Rational.Denominator == 2);
    }

    SECTION("Zero denominator is invalid")
    {
        const MediaMetadataRational64 Rational(1, 0);

        REQUIRE(!Rational.IsValid());
    }

    SECTION("Default is zero over one")
    {
        const MediaMetadataRational64 Rational;

        REQUIRE(Rational.Numerator == 0);
        REQUIRE(Rational.Denominator == 1);
        REQUIRE(Rational.IsValid());
    }
}

TEST_CASE("MediaIO.Media.MetadataRational.Signed", "[MediaIO][Media][Metadata]")
{
    SECTION("Accepts a negative numerator")
    {
        const MediaMetadataSignedRational64 Rational(-1, 2);

        REQUIRE(Rational.IsValid());
        REQUIRE(Rational.Numerator == -1);
    }

    SECTION("Zero denominator is invalid")
    {
        const MediaMetadataSignedRational64 Rational(-1, 0);

        REQUIRE(!Rational.IsValid());
    }
}
