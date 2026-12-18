// Copyright Timothée Troudart. All Rights Reserved.

#include "Codec/CodecRegistry.hpp"

bool CodecRegistry::Register(UniquePtr<ImageCodec>&& InCodec)
{
	if (!InCodec)
	{
		return false;
	}

	ImageCodec* Codec = InCodec.Get();

	const MediaCodecId CodecId = Codec->GetCodecId();

	// A codec without a valid identifier cannot be registered.
	if (CodecId.IsInvalid())
	{
		return false;
	}

	// Codec identifiers must be unique within the registry.
	if (Contains(CodecId))
	{
		return false;
	}

	Codecs.Add(Move(InCodec));

	return true;
}

bool CodecRegistry::Unregister(MediaCodecId InCodecId)
{
	if (InCodecId.IsInvalid())
	{
		return false;
	}

	for (SIZE_T Index = 0, Count = Codecs.Num(); Index < Count; ++Index)
	{
		const UniquePtr<ImageCodec>& Codec = Codecs[Index];

		if (Codec && Codec->GetCodecId() == InCodecId)
		{
			// Registration order is the lookup priority, so it must be preserved.
			Codecs.RemoveAt(Index);
			return true;
		}
	}

	return false;
}

bool CodecRegistry::Contains(MediaCodecId InCodecId) const noexcept
{
	return Find(InCodecId) != nullptr;
}

ImageCodec* CodecRegistry::Find(MediaCodecId InCodecId) noexcept
{
	return const_cast<ImageCodec*>(static_cast<const CodecRegistry*>(this)->Find(InCodecId));
}

const ImageCodec* CodecRegistry::Find(MediaCodecId InCodecId) const noexcept
{
	if (InCodecId.IsInvalid())
	{
		return nullptr;
	}

	for (SIZE_T Index = 0, Count = Codecs.Num(); Index < Count; ++Index)
	{
		const ImageCodec* Codec = Codecs[Index].Get();

		if (Codec != nullptr && Codec->GetCodecId() == InCodecId)
		{
			return Codec;
		}
	}

	return nullptr;
}

ImageCodec* CodecRegistry::FindByFormat(MediaFormatId InFormatId) noexcept
{
	return const_cast<ImageCodec*>(static_cast<const CodecRegistry*>(this)->FindByFormat(InFormatId));
}

const ImageCodec* CodecRegistry::FindByFormat(MediaFormatId InFormatId) const noexcept
{
	if (InFormatId.IsInvalid())
	{
		return nullptr;
	}

	for (SIZE_T Index = 0, Count = Codecs.Num(); Index < Count; ++Index)
	{
		const ImageCodec* Codec = Codecs[Index].Get();

		if (Codec != nullptr && Codec->GetFormatId() == InFormatId)
		{
			return Codec;
		}
	}

	return nullptr;
}

ImageCodec* CodecRegistry::FindDecoder(const uint8* InData, SIZE_T InDataSize) noexcept
{
	return const_cast<ImageCodec*>(static_cast<const CodecRegistry*>(this)->FindDecoder(InData, InDataSize));
}

const ImageCodec* CodecRegistry::FindDecoder(const uint8* InData, SIZE_T InDataSize) const noexcept
{
	if (InData == nullptr || InDataSize == 0)
	{
		return nullptr;
	}

	for (SIZE_T Index = 0, Count = Codecs.Num(); Index < Count; ++Index)
	{
		const ImageCodec* Codec = Codecs[Index].Get();

		if (Codec == nullptr || !Codec->SupportsRead())
		{
			continue;
		}

		// Avoid calling Probe when the input buffer is known to be too small for this codec to reliably identify its format.
		const SIZE_T ProbeSize = Codec->GetProbeSize();

		if (ProbeSize > InDataSize)
		{
			continue;
		}

		if (Codec->Probe(InData, InDataSize))
		{
			return Codec;
		}
	}

	return nullptr;
}

ImageCodec* CodecRegistry::FindEncoder(const MediaImage& InImage, MediaFormatId InFormatId) noexcept
{
	return const_cast<ImageCodec*>(static_cast<const CodecRegistry*>(this)->FindEncoder(InImage, InFormatId));
}

const ImageCodec* CodecRegistry::FindEncoder(const MediaImage& InImage, MediaFormatId InFormatId) const noexcept
{
	for (SIZE_T Index = 0, Count = Codecs.Num(); Index < Count; ++Index)
	{
		const ImageCodec* Codec = Codecs[Index].Get();

		if (Codec == nullptr || !Codec->SupportsWrite())
		{
			continue;
		}

		// When a target format is requested, only the codecs producing that format are candidates.
		if (InFormatId.IsValid() && Codec->GetFormatId() != InFormatId)
		{
			continue;
		}

		if (Codec->CanEncode(InImage))
		{
			return Codec;
		}
	}

	return nullptr;
}

ImageCodec* CodecRegistry::FindByExtension(const String& InExtension) noexcept
{
	return const_cast<ImageCodec*>(static_cast<const CodecRegistry*>(this)->FindByExtension(InExtension));
}

const ImageCodec* CodecRegistry::FindByExtension(const String& InExtension) const noexcept
{
	// Accept both "jpg" and ".jpg".
	StringView Extension(InExtension);

	if (Extension.StartsWith(TEXT('.')))
	{
		Extension.RemovePrefix(1);
	}

	if (Extension.IsEmpty())
	{
		return nullptr;
	}

	for (SIZE_T Index = 0, Count = Codecs.Num(); Index < Count; ++Index)
	{
		const ImageCodec* Codec = Codecs[Index].Get();

		if (Codec == nullptr)
		{
			continue;
		}

		const Array<String>& Extensions = Codec->GetFileExtensions();

		for (SIZE_T ExtensionIndex = 0, ExtensionCount = Extensions.Num(); ExtensionIndex < ExtensionCount; ++ExtensionIndex)
		{
			if (StringView(Extensions[ExtensionIndex]).EqualsIgnoreCase(Extension))
			{
				return Codec;
			}
		}
	}

	return nullptr;
}
