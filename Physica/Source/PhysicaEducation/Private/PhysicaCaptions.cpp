#include "PhysicaCaptions.h"

TArray<const FPhysicaCaptionCue*> FPhysicaCaptionTrack::GetActiveCues(double Seconds) const
{
	TArray<const FPhysicaCaptionCue*> Active;
	for (const FPhysicaCaptionCue& Cue : Cues)
	{
		if (Cue.StartSeconds <= Seconds && Seconds < Cue.EndSeconds)
		{
			Active.Add(&Cue);
		}
	}
	return Active;
}

double FPhysicaCaptionTrack::GetDurationSeconds() const
{
	double Duration = 0.0;
	for (const FPhysicaCaptionCue& Cue : Cues)
	{
		Duration = FMath::Max(Duration, Cue.EndSeconds);
	}
	return Duration;
}

FString FPhysicaCaptionTrack::GetTranscript() const
{
	TArray<FString> Lines;
	for (const FPhysicaCaptionCue& Cue : Cues)
	{
		const FString Flat = Cue.Text.Replace(TEXT("\n"), TEXT(" "));
		Lines.Add(Cue.Speaker.IsEmpty() ? Flat : FString::Printf(TEXT("%s: %s"), *Cue.Speaker, *Flat));
	}
	return FString::Join(Lines, TEXT("\n"));
}

namespace Physica::Captions
{
	namespace
	{
		bool ParseDigits(FStringView Text, int32 Count, int32& Out)
		{
			if (Text.Len() != Count)
			{
				return false;
			}
			Out = 0;
			for (const TCHAR C : Text)
			{
				if (C < TEXT('0') || C > TEXT('9'))
				{
					return false;
				}
				Out = Out * 10 + (C - TEXT('0'));
			}
			return true;
		}

		/** Removes <...> tags; returns the speaker of the first <v Name> tag in OutSpeaker. */
		FString StripTags(const FString& Payload, FString& OutSpeaker)
		{
			FString Result;
			Result.Reserve(Payload.Len());
			int32 Index = 0;
			while (Index < Payload.Len())
			{
				const TCHAR C = Payload[Index];
				if (C == TEXT('<'))
				{
					const int32 Close = Payload.Find(TEXT(">"), ESearchCase::CaseSensitive, ESearchDir::FromStart, Index);
					if (Close != INDEX_NONE)
					{
						const FString Tag = Payload.Mid(Index + 1, Close - Index - 1);
						if (OutSpeaker.IsEmpty() && (Tag.StartsWith(TEXT("v ")) || Tag.StartsWith(TEXT("v."))))
						{
							int32 Space = INDEX_NONE;
							Tag.FindChar(TEXT(' '), Space);
							OutSpeaker = Space != INDEX_NONE ? Tag.Mid(Space + 1).TrimStartAndEnd() : FString();
						}
						Index = Close + 1;
						continue;
					}
				}
				Result.AppendChar(C);
				++Index;
			}
			// Decode the character references WebVTT requires.
			Result.ReplaceInline(TEXT("&lt;"), TEXT("<"));
			Result.ReplaceInline(TEXT("&gt;"), TEXT(">"));
			Result.ReplaceInline(TEXT("&nbsp;"), TEXT(" "));
			Result.ReplaceInline(TEXT("&amp;"), TEXT("&"));
			return Result;
		}
	}

	bool ParseTimestamp(FStringView Text, double& OutSeconds)
	{
		// [hh:]mm:ss.ttt
		int32 Dot = INDEX_NONE;
		if (!Text.FindLastChar(TEXT('.'), Dot))
		{
			return false;
		}
		int32 Millis = 0;
		if (!ParseDigits(Text.Mid(Dot + 1), 3, Millis))
		{
			return false;
		}
		const FStringView Clock = Text.Left(Dot);
		TArray<FString> Parts;
		FString(Clock).ParseIntoArray(Parts, TEXT(":"), /*CullEmpty*/ false);
		int32 Hours = 0, Minutes = 0, Seconds = 0;
		if (Parts.Num() == 3)
		{
			if (Parts[0].Len() < 2 || !ParseDigits(Parts[0], Parts[0].Len(), Hours))
			{
				return false;
			}
		}
		else if (Parts.Num() != 2)
		{
			return false;
		}
		const int32 First = Parts.Num() - 2;
		if (!ParseDigits(Parts[First], 2, Minutes) || !ParseDigits(Parts[First + 1], 2, Seconds) || Minutes > 59 || Seconds > 59)
		{
			return false;
		}
		OutSeconds = Hours * 3600.0 + Minutes * 60.0 + Seconds + Millis / 1000.0;
		return true;
	}

	bool ParseWebVTT(const FString& Text, const FString& SourceName, FPhysicaCaptionTrack& OutTrack, FPhysicaValidationReport& Report)
	{
		const int32 ErrorsBefore = Report.NumErrors();
		OutTrack = FPhysicaCaptionTrack();

		FString Normalised = Text.Replace(TEXT("\r\n"), TEXT("\n")).Replace(TEXT("\r"), TEXT("\n"));
		if (Normalised.StartsWith(TEXT("\uFEFF")))
		{
			Normalised.RightChopInline(1);
		}
		TArray<FString> Lines;
		Normalised.ParseIntoArray(Lines, TEXT("\n"), /*CullEmpty*/ false);

		if (Lines.IsEmpty() || !(Lines[0] == TEXT("WEBVTT") || Lines[0].StartsWith(TEXT("WEBVTT ")) || Lines[0].StartsWith(TEXT("WEBVTT\t"))))
		{
			Report.AddError(SourceName, TEXT("line 1"), TEXT("a WebVTT file must start with \"WEBVTT\""));
			return false;
		}

		int32 LineIndex = 1;
		// Skip the rest of the header block.
		while (LineIndex < Lines.Num() && !Lines[LineIndex].IsEmpty())
		{
			++LineIndex;
		}

		double PreviousStart = 0.0;
		while (LineIndex < Lines.Num())
		{
			if (Lines[LineIndex].TrimStartAndEnd().IsEmpty())
			{
				++LineIndex;
				continue;
			}

			const int32 BlockStart = LineIndex;
			TArray<FString> Block;
			while (LineIndex < Lines.Num() && !Lines[LineIndex].TrimStartAndEnd().IsEmpty())
			{
				Block.Add(Lines[LineIndex]);
				++LineIndex;
			}

			if (Block[0].StartsWith(TEXT("NOTE")) || Block[0] == TEXT("STYLE") || Block[0] == TEXT("REGION"))
			{
				continue;
			}

			const FString Where = FString::Printf(TEXT("line %d"), BlockStart + 1);
			int32 TimingIndex = Block[0].Contains(TEXT("-->")) ? 0 : 1;
			if (TimingIndex >= Block.Num() || !Block[TimingIndex].Contains(TEXT("-->")))
			{
				Report.AddError(SourceName, Where, TEXT("cue has no timing line (\"start --> end\")"));
				continue;
			}

			FPhysicaCaptionCue Cue;
			Cue.Id = TimingIndex == 1 ? Block[0].TrimStartAndEnd() : FString();

			FString Left, Right;
			Block[TimingIndex].Split(TEXT("-->"), &Left, &Right);
			Left.TrimStartAndEndInline();
			Right.TrimStartAndEndInline();
			int32 SettingsStart = INDEX_NONE;
			if (Right.FindChar(TEXT(' '), SettingsStart))
			{
				Right.LeftInline(SettingsStart); // cue settings (position etc.) are ignored
			}
			if (!ParseTimestamp(Left, Cue.StartSeconds) || !ParseTimestamp(Right, Cue.EndSeconds))
			{
				Report.AddError(SourceName, Where, FString::Printf(TEXT("bad timestamp in \"%s\" (use hh:mm:ss.ttt or mm:ss.ttt)"), *Block[TimingIndex]));
				continue;
			}
			if (Cue.EndSeconds <= Cue.StartSeconds)
			{
				Report.AddError(SourceName, Where, TEXT("cue ends before it starts"));
				continue;
			}
			if (Cue.StartSeconds < PreviousStart)
			{
				Report.AddError(SourceName, Where, TEXT("cues must be in start-time order"));
				continue;
			}

			TArray<FString> PayloadLines;
			for (int32 Index = TimingIndex + 1; Index < Block.Num(); ++Index)
			{
				PayloadLines.Add(StripTags(Block[Index], Cue.Speaker).TrimStartAndEnd());
			}
			Cue.Text = FString::Join(PayloadLines, TEXT("\n"));
			if (Cue.Text.IsEmpty())
			{
				Report.AddError(SourceName, Where, TEXT("cue has no text"));
				continue;
			}
			PreviousStart = Cue.StartSeconds;
			OutTrack.Cues.Add(MoveTemp(Cue));
		}

		if (OutTrack.Cues.IsEmpty())
		{
			Report.AddError(SourceName, FString(), TEXT("no cues"));
		}
		return Report.NumErrors() == ErrorsBefore;
	}

	void CheckReadability(const FPhysicaCaptionTrack& Track, const FString& SourceName, FPhysicaValidationReport& Report, const FPhysicaCaptionReadability& Limits)
	{
		for (int32 Index = 0; Index < Track.Cues.Num(); ++Index)
		{
			const FPhysicaCaptionCue& Cue = Track.Cues[Index];
			const FString Where = Cue.Id.IsEmpty() ? FString::Printf(TEXT("cue %d"), Index + 1) : Cue.Id;

			TArray<FString> Lines;
			Cue.Text.ParseIntoArray(Lines, TEXT("\n"));
			if (Lines.Num() > Limits.MaxLines)
			{
				Report.AddWarning(SourceName, Where, FString::Printf(TEXT("%d lines; keep to %d"), Lines.Num(), Limits.MaxLines));
			}
			int32 Characters = 0;
			for (const FString& Line : Lines)
			{
				Characters += Line.Len();
				if (Line.Len() > Limits.MaxCharsPerLine)
				{
					Report.AddWarning(SourceName, Where, FString::Printf(TEXT("line of %d characters; keep to %d"), Line.Len(), Limits.MaxCharsPerLine));
				}
			}

			const double Duration = Cue.EndSeconds - Cue.StartSeconds;
			if (Duration < Limits.MinDurationSeconds)
			{
				Report.AddWarning(SourceName, Where, FString::Printf(TEXT("shown for %.2f s; at least %.1f s is easier to read"), Duration, Limits.MinDurationSeconds));
			}
			const double CharsPerSecond = Characters / Duration;
			if (CharsPerSecond > Limits.MaxCharsPerSecond)
			{
				Report.AddWarning(SourceName, Where, FString::Printf(TEXT("%.1f characters per second; keep to %.0f"), CharsPerSecond, Limits.MaxCharsPerSecond));
			}
			if (Index > 0 && Cue.StartSeconds < Track.Cues[Index - 1].EndSeconds)
			{
				Report.AddWarning(SourceName, Where, TEXT("overlaps the previous cue"));
			}
		}
	}
}
