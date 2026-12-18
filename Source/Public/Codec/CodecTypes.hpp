// Copyright Timothée Troudart. All Rights Reserved.

#pragma once

#include "Media/MediaTypes.hpp"

/**
 * Describes the result of a codec operation.
 */
enum class MediaCodecResult : uint8
{
	/** The codec operation completed successfully. */
	Success = 0,

	/** The requested codec operation or format is not supported. */
	Unsupported,
	/** The supplied input is invalid or incomplete. */
	InvalidInput,
	/** The supplied media data is malformed or otherwise invalid. */
	InvalidData,
	/** The codec operation failed because the required memory could not be allocated. */
	OutOfMemory,

	/** An input/output operation failed. */
	IOError,
	/** Decoding the media data failed. */
	DecodeError,
	/** Encoding the media data failed. */
	EncodeError
};