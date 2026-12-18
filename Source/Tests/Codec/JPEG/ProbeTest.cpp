// Copyright Timothée Troudart. All Rights Reserved.

#include "JPEGTestData.hpp"
#include "Codec/JPEGCodec.hpp"
#include "../PNG/PNGTestData.hpp"

TEST_CASE("MediaIO.Codec.JPEG.Probe", "[MediaIO][Codec][JPEG]")
{
    const JPEGCodec Codec;

    SECTION("Accepts a JPEG")
    {
        REQUIRE(Codec.Probe(MediaIOTest::JPEGData::JPEGColorBaseline, sizeof(MediaIOTest::JPEGData::JPEGColorBaseline)));
        REQUIRE(Codec.Probe(MediaIOTest::JPEGData::JPEGColorProgressive, sizeof(MediaIOTest::JPEGData::JPEGColorProgressive)));
        REQUIRE(Codec.Probe(MediaIOTest::JPEGData::JPEGGrayscale, sizeof(MediaIOTest::JPEGData::JPEGGrayscale)));
        REQUIRE(Codec.Probe(MediaIOTest::JPEGData::JPEGCMYKWhite, sizeof(MediaIOTest::JPEGData::JPEGCMYKWhite)));
    }

    SECTION("Only the signature is needed")
    {
        REQUIRE(Codec.Probe(MediaIOTest::JPEGData::JPEGColorBaseline, 2));
    }

    SECTION("Rejects a PNG")
    {
        REQUIRE(!Codec.Probe(MediaIOTest::PNGData::PNGRGBA8, sizeof(MediaIOTest::PNGData::PNGRGBA8)));
    }

    SECTION("Rejects empty and short buffers")
    {
        const uint8 OneByte[] = { 0xFF };

        REQUIRE(!Codec.Probe(nullptr, 0));
        REQUIRE(!Codec.Probe(nullptr, 100));
        REQUIRE(!Codec.Probe(MediaIOTest::JPEGData::JPEGColorBaseline, 0));
        REQUIRE(!Codec.Probe(OneByte, sizeof(OneByte)));
    }

    SECTION("Rejects a damaged signature")
    {
        const uint8 WrongFirstByte[] = { 0xFE, 0xD8, 0xFF };
        const uint8 WrongSecondByte[] = { 0xFF, 0xD9, 0xFF };

        REQUIRE(!Codec.Probe(WrongFirstByte, sizeof(WrongFirstByte)));
        REQUIRE(!Codec.Probe(WrongSecondByte, sizeof(WrongSecondByte)));
    }
}
