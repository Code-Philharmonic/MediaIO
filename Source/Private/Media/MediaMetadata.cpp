// Copyright Timothée Troudart. All Rights Reserved.

#include "Media/MediaMetadata.hpp"

MediaMetadata::EntryType* MediaMetadata::Find(KeyType InKey) noexcept
{
	for (EntryType* Entry = Begin(); Entry != End(); ++Entry)
	{
		if (Entry->GetKey() == InKey)
		{
			return Entry;
		}
	}

	return nullptr;
}

const MediaMetadata::EntryType* MediaMetadata::Find(KeyType InKey) const noexcept
{
	for (const EntryType* Entry = Begin(); Entry != End(); ++Entry)
	{
		if (Entry->GetKey() == InKey)
		{
			return Entry;
		}
	}

	return nullptr;
}

bool MediaMetadata::Remove(KeyType InKey) noexcept
{
	for (SizeType Index = 0; Index < Num(); ++Index)
	{
		if (Entries[Index].GetKey() == InKey)
		{
			Entries.RemoveAt(Index);
			return true;
		}
	}

	return false;
}

void MediaMetadata::SetEntry(EntryType&& InEntry)
{
	if (EntryType* ExistingEntry = Find(InEntry.GetKey()))
	{
		*ExistingEntry = Move(InEntry);
		return;
	}

	Entries.Add(Move(InEntry));
}
