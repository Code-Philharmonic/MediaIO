// Copyright Timothée Troudart. All Rights Reserved.

#include "MediaIOModule.hpp"
#include "Codec/JPEGCodec.hpp"
#include "Codec/PNGCodec.hpp"

#include "Modules/ModuleManager.hpp"
#include "Threading/ScopedLock.hpp"

namespace
{
	/**
	 * Registers a codec of the specified type in a registry, unless a codec with the same identifier is already registered.
	 *
	 * @param InRegistry Registry receiving the codec.
	 *
	 * @return true if the codec is registered in the registry when the function returns; otherwise, false.
	 */
	template<typename CodecType>
	bool RegisterCodecIfMissing(CodecRegistry& InRegistry)
	{
		UniquePtr<ImageCodec> Codec = MakeUnique<CodecType>();

		if (!Codec)
		{
			return false;
		}

		if (InRegistry.Contains(Codec->GetCodecId()))
		{
			return true;
		}

		return InRegistry.Register(Move(Codec));
	}
}

bool MediaIOModule::RegisterDefaultCodecs(CodecRegistry& InRegistry)
{
	// The registration order is the lookup priority.
	bool bSuccess = true;

	bSuccess = RegisterCodecIfMissing<JPEGCodec>(InRegistry) && bSuccess;
	bSuccess = RegisterCodecIfMissing<PNGCodec>(InRegistry) && bSuccess;

	return bSuccess;
}

void MediaIOModule::StartupModule()
{
	ScopeLock WriteLock(Mutex);

	const bool bRegistered = RegisterDefaultCodecs(Registry);

	checkf(bRegistered, "MediaIO failed to register its default codecs.");

	(void) bRegistered;
}

void MediaIOModule::ShutdownModule()
{
	ScopeLock WriteLock(Mutex);

	Registry.Clear();
}

AtomString MediaIOModule::GetModuleName()
{
	static const AtomString ModuleName(StringView(TEXT("MediaIO")));
	return ModuleName;
}

MediaIOModule& MediaIOModule::Get()
{
	return ModuleManager::LoadModuleChecked<MediaIOModule>(GetModuleName());
}

bool MediaIOModule::IsLoaded()
{
	return ModuleManager::Get().IsModuleLoaded(GetModuleName());
}

bool MediaIOModule::RegisterCodec(UniquePtr<ImageCodec>&& InCodec)
{
	ScopeLock WriteLock(Mutex);

	return Registry.Register(Move(InCodec));
}

bool MediaIOModule::UnregisterCodec(MediaCodecId InCodecId)
{
	ScopeLock WriteLock(Mutex);

	return Registry.Unregister(InCodecId);
}

SIZE_T MediaIOModule::GetCodecCount() const noexcept
{
	ScopeSharedLock ReadLock(Mutex);

	return Registry.Num();
}

const ImageCodec* MediaIOModule::FindCodec(MediaCodecId InCodecId) const noexcept
{
	ScopeSharedLock ReadLock(Mutex);

	return Registry.Find(InCodecId);
}

const ImageCodec* MediaIOModule::FindByFormat(MediaFormatId InFormatId) const noexcept
{
	ScopeSharedLock ReadLock(Mutex);

	return Registry.FindByFormat(InFormatId);
}

const ImageCodec* MediaIOModule::FindDecoder(const uint8* InData, SIZE_T InDataSize) const noexcept
{
	ScopeSharedLock ReadLock(Mutex);

	return Registry.FindDecoder(InData, InDataSize);
}

const ImageCodec* MediaIOModule::FindEncoder(const MediaImage& InImage, MediaFormatId InFormatId) const noexcept
{
	ScopeSharedLock ReadLock(Mutex);

	return Registry.FindEncoder(InImage, InFormatId);
}

const ImageCodec* MediaIOModule::FindByExtension(const String& InExtension) const noexcept
{
	ScopeSharedLock ReadLock(Mutex);

	return Registry.FindByExtension(InExtension);
}

IMPLEMENT_MODULE(MediaIOModule, MediaIOModule::GetModuleName())
