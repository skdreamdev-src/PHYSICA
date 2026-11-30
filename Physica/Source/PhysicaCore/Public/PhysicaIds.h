#pragma once

#include "CoreMinimal.h"

/** Validation for the ID conventions used across data files and saves. */
namespace Physica::Ids
{
	/** World IDs: 'W', two digits, '_', then upper-case letters, digits or '_'. Example: "W06_RELATIVITY". */
	PHYSICACORE_API bool IsValidWorldId(FStringView Id);

	/**
	 * Experiment IDs: 2-5 upper-case letters, '-', three digits. Example: "REL-001".
	 * (The handoff documents prefix the file name with "EXP-"; the data ID does not.)
	 */
	PHYSICACORE_API bool IsValidExperimentId(FStringView Id);

	/** IDs inside one definition (modes, inputs, outputs, tests): a letter, then letters, digits or '_'. Example: "m_kg". */
	PHYSICACORE_API bool IsValidLocalId(FStringView Id);
}
