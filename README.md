# MediaIO

A modern C++ library for fast, reliable image decoding and encoding. JPEG and PNG are supported out of the box, on top of an extensible codec architecture.

MediaIO decodes images from memory into a `MediaImage`, encodes them back, and picks the right codec for you from the file content, the file extension or the image itself.

## Features

- **JPEG** (libjpeg-turbo)
  - Decodes baseline, progressive, grayscale and CMYK/Adobe files. Color images are decoded to `RGBA8_SRGB`.
  - Encodes `R8`, `RGBA8` and `BGRA8` images (quality 90).
- **PNG** (libpng)
  - Decodes every color type and bit depth, palettes, transparency, Adam7 interlacing and the `gAMA` / `sRGB` color information.
  - Encodes `R8`, `R16`, `RGBA8`, `BGRA8` and `RGBA16` images, with straight or premultiplied alpha.
- **Codec registry** to find a codec from the file content, the file extension, the format name or the image to write. You can register your own codecs.
- **`MediaIOModule`** that loads the default codecs and gives thread-safe access to them.
- **Robust decoding**: truncated, corrupt or oversized files return an error code instead of crashing.
- No C++ Standard Library: everything is built on its own types.

## Example

```cpp
#include "MediaIO.h"

// Load the module once. It registers the JPEG and PNG codecs.
MediaIOModule& Module = MediaIOModule::Get();

// Decode: the codec is chosen from the content of the file.
Array<uint8> FileData = /* the bytes of a .jpg or .png file */;

MediaImage Image;
const ImageCodec* Decoder = Module.FindDecoder(FileData.Data(), FileData.Num());

if (Decoder != nullptr && Decoder->Decode(FileData.Data(), FileData.Num(), Image) == MediaCodecResult::Success)
{
    // Image.GetWidth(), Image.GetHeight(), Image.GetPixelFormat(), Image.GetData()...
}

// Encode the same image as PNG.
const ImageCodec* Encoder = Module.FindEncoder(Image, MediaFormatId(StringView(TEXT("png"))));

Array<uint8> PngData;

if (Encoder != nullptr && Encoder->Encode(Image, PngData) == MediaCodecResult::Success)
{
    // PngData now holds a complete PNG file.
}
```

## Building

MediaIO depends on **Core** to build, a foundation library that is not public yet. If you are interested in MediaIO and would like to get Core, feel free to contact me through my GitHub profile.

MediaIO is built with **Maestro**, my own tooling, project management and build system, written in C#. Maestro will be publicly available on GitHub soon. MediaIO currently targets Windows and C++23.

The JPEG and PNG codecs need libjpeg-turbo and libpng, built in Release:

1. Put both libraries in one folder, for example `ThirdParty`:
   - `ThirdParty\libjpeg-turbo-main` with its `build\Release\jpeg.lib` and `jpeg62.dll`
   - `ThirdParty\libpng` with its `build\Release\libpng18.lib` and `libpng18.dll`
2. Set the `MAESTRO_THIRDPARTY` environment variable to that folder, then restart your IDE or terminal:

   ```
   setx MAESTRO_THIRDPARTY "C:\path\to\ThirdParty"
   ```

## Tests

The tests are in `Source/Tests`. They cover the media types and metadata, `MediaImage`, the codec registry, every PNG and JPEG case above, round trips between the codecs, and corrupt or truncated files.

## Limitations

- Embedded metadata (EXIF, text chunks, ICC profiles) is not read or written yet. The `MediaMetadata` container exists, but the codecs leave it untouched.
- JPEG encoding uses a fixed quality of 90.
- Images are decoded and encoded from memory buffers. Reading and writing files is up to the caller.

## License

MediaIO is released under the [MIT License](LICENSE.md).

It uses [libjpeg-turbo](https://libjpeg-turbo.org) and [libpng](http://www.libpng.org/pub/png/libpng.html), which have their own licenses.
