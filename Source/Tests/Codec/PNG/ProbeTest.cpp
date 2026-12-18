// Copyright Timothée Troudart. All Rights Reserved.

#include "PNGTestData.hpp"
#include "Codec/PNGCodec.hpp"
#include "../JPEG/JPEGTestData.hpp"

TEST_CASE("MediaIO.Codec.PNG.Probe", "[MediaIO][Codec][PNG]")
{
    const PNGCodec Codec;

    SECTION("Accepts a PNG")
    {
        REQUIRE(Codec.Probe(MediaIOTest::PNGData::PNGRGBA8, sizeof(MediaIOTest::PNGData::PNGRGBA8)));
        REQUIRE(Codec.Probe(MediaIOTest::PNGData::PNGGray1, sizeof(MediaIOTest::PNGData::PNGGray1)));
    }

    SECTION("Only the signature is needed")
    {
        REQUIRE(Codec.Probe(MediaIOTest::PNGData::PNGRGBA8, 8));
    }

    SECTION("Rejects a JPEG")
    {
        REQUIRE(!Codec.Probe(MediaIOTest::JPEGData::JPEGColorBaseline, sizeof(MediaIOTest::JPEGData::JPEGColorBaseline)));
    }

    SECTION("Rejects empty and short buffers")
    {
        REQUIRE(!Codec.Probe(nullptr, 0));
        REQUIRE(!Codec.Probe(nullptr, 100));
        REQUIRE(!Codec.Probe(MediaIOTest::PNGData::PNGRGBA8, 0));
        REQUIRE(!Codec.Probe(MediaIOTest::PNGData::PNGRGBA8, 1));
        REQUIRE(!Codec.Probe(MediaIOTest::PNGData::PNGRGBA8, 7));
    }

    SECTION("Rejects a damaged signature")
    {
        for (uint32 Index = 0; Index < 8; ++Index)
        {
            uint8 Signature[8];

            for (uint32 Byte = 0; Byte < 8; ++Byte)
            {
                Signature[Byte] = MediaIOTest::PNGData::PNGRGBA8[Byte];
            }

            Signature[Index] = static_cast<uint8>(Signature[Index] ^ 0x01u);

            CAPTURE(Index);

            REQUIRE(!Codec.Probe(Signature, sizeof(Signature)));
        }
    }
}
