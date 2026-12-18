// Copyright Timothée Troudart. All Rights Reserved.

#include "CoreTest.h"
#include "Media/MediaTypes.hpp"

TEST_CASE("MediaIO.Media.Types.StrongInteger", "[MediaIO][Media]")
{
    SECTION("Default is invalid")
    {
        const MediaId Id;

        REQUIRE(Id.IsInvalid());
        REQUIRE(!Id.IsValid());
        REQUIRE(Id.GetValue() == 0);
        REQUIRE(Id == MediaId::Invalid());
    }

    SECTION("Non-zero value is valid")
    {
        const MediaId Id(42);

        REQUIRE(Id.IsValid());
        REQUIRE(!Id.IsInvalid());
        REQUIRE(Id.GetValue() == 42);
    }

    SECTION("Next increments the value")
    {
        const MediaVersion Version(7);

        REQUIRE(Version.Next().GetValue() == 8);
        REQUIRE(MediaVersion().Next().GetValue() == 1);
        REQUIRE(Version.GetValue() == 7);
    }

    SECTION("Equal values have equal hashes")
    {
        REQUIRE(GetTypeHash(MediaId(1234)) == GetTypeHash(MediaId(1234)));
        REQUIRE(GetTypeHash(MediaId(1)) != GetTypeHash(MediaId(2)));
    }
}

TEST_CASE("MediaIO.Media.Types.FormatId", "[MediaIO][Media]")
{
    SECTION("Default is invalid")
    {
        const MediaFormatId Id;

        REQUIRE(Id.IsInvalid());
        REQUIRE(!Id.IsValid());
        REQUIRE(Id.GetAtomId() == INVALID_ATOM_ID);
    }

    SECTION("Names are compared ignoring case")
    {
        const MediaFormatId A(StringView(TEXT("MediaIOTestCaseName")));
        const MediaFormatId B(StringView(TEXT("mediaiotestcasename")));

        REQUIRE(A == B);
    }

    SECTION("Different name is different")
    {
        const MediaFormatId A(StringView(TEXT("MediaIOTestNameA")));
        const MediaFormatId B(StringView(TEXT("MediaIOTestNameB")));

        REQUIRE(A != B);
        REQUIRE(A.GetAtomId() != B.GetAtomId());
    }

    SECTION("Can be built from an interned name")
    {
        const AtomName Name(StringView(TEXT("MediaIOTestFromAtom")));
        const MediaFormatId FromAtom(Name);
        const MediaFormatId FromView(StringView(TEXT("MediaIOTestFromAtom")));

        REQUIRE(FromAtom == FromView);
    }
}

