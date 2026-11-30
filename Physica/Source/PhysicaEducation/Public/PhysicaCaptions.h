#pragma once

#include "CoreMinimal.h"
#include "PhysicaValidation.h"

/** One timed caption. Text is the cue payload with WebVTT tags removed. */
struct FPhysicaCaptionCue
{
	FString Id;
	double StartSeconds = 0.0;
	double EndSeconds = 0.0;
	FString Text;
	/** Speaker from a WebVTT voice tag (<v Narrator>), if any. */
	FString Speaker;
};

/** Captions for one narration clip or one lesson, in start-time order (backlog P1-010). */
struct PHYSICAEDUCATION_API FPhysicaCaptionTrack
{
	TArray<FPhysicaCaptionCue> Cues;

	/** Cues visible at Seconds (start inclusive, end exclusive), in track order. */
	TArray<const FPhysicaCaptionCue*> GetActiveCues(double Seconds) const;

	/** End time of the last cue. */
	double GetDurationSeconds() const;

	/** All cue text in order, one cue per line: the transcript view required by docs/11. */
	FString GetTranscript() const;
};

/** Thresholds for readability warnings. Defaults follow common subtitling guidance; tune after user testing. */
struct FPhysicaCaptionReadability
{
	int32 MaxCharsPerLine = 42;
	int32 MaxLines = 2;
	double MaxCharsPerSecond = 17.0;
	double MinDurationSeconds = 1.0;
};

namespace Physica::Captions
{
	/** Parses "hh:mm:ss.ttt" or "mm:ss.ttt" (WebVTT timestamps). */
	PHYSICAEDUCATION_API bool ParseTimestamp(FStringView Text, double& OutSeconds);

	/**
	 * Parses a WebVTT file (the subset used for narration: header, NOTE/STYLE/REGION blocks
	 * skipped, optional cue IDs, cue settings ignored, simple tags stripped).
	 * Structural problems are errors; returns true when the report gained no errors.
	 */
	PHYSICAEDUCATION_API bool ParseWebVTT(const FString& Text, const FString& SourceName, FPhysicaCaptionTrack& OutTrack, FPhysicaValidationReport& Report);

	/** Adds warnings for lines that are too long, too many lines, reading speed too high, too-short cues and overlaps. */
	PHYSICAEDUCATION_API void CheckReadability(const FPhysicaCaptionTrack& Track, const FString& SourceName, FPhysicaValidationReport& Report,
		const FPhysicaCaptionReadability& Limits = FPhysicaCaptionReadability());
}
