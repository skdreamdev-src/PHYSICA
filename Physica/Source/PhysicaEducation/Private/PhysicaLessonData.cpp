#include "PhysicaLessonData.h"
#include "PhysicaIds.h"
#include "PhysicaJsonReader.h"
#include "PhysicaLog.h"
#include "PhysicaProjectSettings.h"
#include "Algo/AllOf.h"
#include "HAL/FileManager.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Serialization/JsonReader.h"
#include "Serialization/JsonSerializer.h"

const TCHAR* LexToString(EPhysicaLessonStepKind Kind)
{
	switch (Kind)
	{
	case EPhysicaLessonStepKind::Narration:  return TEXT("narration");
	case EPhysicaLessonStepKind::Explain:    return TEXT("explain");
	case EPhysicaLessonStepKind::Action:     return TEXT("action");
	case EPhysicaLessonStepKind::Prediction: return TEXT("prediction");
	case EPhysicaLessonStepKind::Challenge:  return TEXT("challenge");
	case EPhysicaLessonStepKind::Recap:      return TEXT("recap");
	default:                                 return TEXT("unknown");
	}
}

const FPhysicaQuestionOption* FPhysicaQuestion::FindOption(FName OptionId) const
{
	return Options.FindByPredicate([OptionId](const FPhysicaQuestionOption& Option) { return Option.Id == OptionId; });
}

const FPhysicaNarrationLine* FPhysicaLessonDefinition::FindNarration(FName LineId) const
{
	return Narration.FindByPredicate([LineId](const FPhysicaNarrationLine& Line) { return Line.Id == LineId; });
}

const FPhysicaQuestion* FPhysicaLessonDefinition::FindQuestion(FName QuestionId) const
{
	return Questions.FindByPredicate([QuestionId](const FPhysicaQuestion& Question) { return Question.Id == QuestionId; });
}

const FPhysicaGlossaryTerm* FPhysicaGlossary::Find(FStringView TermId) const
{
	return Terms.FindByPredicate([TermId](const FPhysicaGlossaryTerm& Term) { return TermId.Equals(Term.Id, ESearchCase::CaseSensitive); });
}

namespace Physica::Lessons
{
	namespace
	{
		using FReader = Physica::Data::FJsonFieldReader;
		using Physica::Data::ChildPath;
		using Physica::Data::ElementPath;

		TSharedPtr<FJsonObject> ParseRoot(FReader& Reader, const FString& Json)
		{
			TSharedPtr<FJsonObject> Root;
			const TSharedRef<TJsonReader<>> JsonReader = TJsonReaderFactory<>::Create(Json);
			if (!FJsonSerializer::Deserialize(JsonReader, Root) || !Root.IsValid())
			{
				Reader.Error(TEXT("$"), FString::Printf(TEXT("not valid JSON: %s"), *JsonReader->GetErrorMessage()));
				return nullptr;
			}
			return Root;
		}

		bool CheckSchema(FReader& Reader, const FJsonObject& Root, const TCHAR* Name, int32 Version)
		{
			FString Schema;
			int32 SchemaVersion = 0;
			if (!Reader.ReadString(Root, FString(), TEXT("schema"), Schema, true) || Schema != Name)
			{
				if (!Schema.IsEmpty())
				{
					Reader.Error(TEXT("schema"), FString::Printf(TEXT("must be \"%s\""), Name));
				}
				return false;
			}
			if (!Reader.ReadInteger(Root, FString(), TEXT("schema_version"), SchemaVersion, true))
			{
				return false;
			}
			if (SchemaVersion != Version)
			{
				Reader.Error(TEXT("schema_version"), FString::Printf(TEXT("%d is not supported; this build reads version %d"), SchemaVersion, Version));
				return false;
			}
			return true;
		}

		bool IsSemanticVersion(const FString& Version)
		{
			TArray<FString> Parts;
			Version.ParseIntoArray(Parts, TEXT("."), false);
			return Parts.Num() == 3 && Algo::AllOf(Parts, [](const FString& Part)
			{
				return !Part.IsEmpty() && Algo::AllOf(Part, [](TCHAR C) { return C >= TEXT('0') && C <= TEXT('9'); });
			});
		}

		/** Iterates an array of objects, reporting non-objects. */
		template <typename FunctionType>
		void ForEachObject(FReader& Reader, const FJsonObject& Root, const TCHAR* Key, int32 MinItems, FunctionType&& Function)
		{
			if (const TArray<TSharedPtr<FJsonValue>>* Items = Reader.ReadArray(Root, FString(), Key, true, MinItems))
			{
				for (int32 Index = 0; Index < Items->Num(); ++Index)
				{
					const FString Path = ElementPath(Key, Index);
					const TSharedPtr<FJsonValue>& Item = (*Items)[Index];
					if (!Item.IsValid() || Item->Type != EJson::Object)
					{
						Reader.Error(Path, TEXT("must be an object"));
						continue;
					}
					Function(*Item->AsObject(), Path);
				}
			}
		}
	}

	bool IsValidLessonId(FStringView Id)
	{
		return Id.StartsWith(TEXT("LES-")) && Ids::IsValidExperimentId(Id.RightChop(4));
	}

	bool ParseGlossary(const FString& Json, const FString& SourceName, FPhysicaGlossary& OutGlossary, FPhysicaValidationReport& Report)
	{
		FReader Reader(SourceName, Report);
		OutGlossary = FPhysicaGlossary();
		const TSharedPtr<FJsonObject> Root = ParseRoot(Reader, Json);
		if (!Root || !CheckSchema(Reader, *Root, GlossarySchemaName, GlossarySchemaVersion))
		{
			return false;
		}
		Reader.CheckKnownKeys(*Root, FString(), { TEXT("schema"), TEXT("schema_version"), TEXT("terms") });

		TSet<FString> Seen;
		ForEachObject(Reader, *Root, TEXT("terms"), 1, [&](const FJsonObject& Object, const FString& Path)
		{
			Reader.CheckKnownKeys(Object, Path, { TEXT("id"), TEXT("term"), TEXT("definition"), TEXT("symbol"), TEXT("unit"), TEXT("related") });
			FPhysicaGlossaryTerm Term;
			FName Id;
			if (Reader.ReadLocalId(Object, Path, TEXT("id"), Id))
			{
				Term.Id = Id.ToString();
				if (Seen.Contains(Term.Id))
				{
					Reader.Error(ChildPath(Path, TEXT("id")), FString::Printf(TEXT("duplicate term \"%s\""), *Term.Id));
				}
				Seen.Add(Term.Id);
			}
			Reader.ReadString(Object, Path, TEXT("term"), Term.Term, true);
			Reader.ReadString(Object, Path, TEXT("definition"), Term.Definition, true);
			if (Object.HasField(TEXT("symbol")))
			{
				Reader.ReadString(Object, Path, TEXT("symbol"), Term.Symbol, false);
			}
			EPhysicaUnit Unit;
			if (Object.HasField(TEXT("unit")) && Reader.ReadUnit(Object, Path, TEXT("unit"), Unit, false))
			{
				Term.UnitSymbol = Units::GetSymbol(Unit);
			}
			Reader.ReadStringArray(Object, Path, TEXT("related"), Term.Related, false, 0);
			OutGlossary.Terms.Add(MoveTemp(Term));
		});

		for (int32 Index = 0; Index < OutGlossary.Terms.Num(); ++Index)
		{
			for (const FString& Related : OutGlossary.Terms[Index].Related)
			{
				if (!OutGlossary.Find(Related))
				{
					Reader.Error(ChildPath(ElementPath(TEXT("terms"), Index), TEXT("related")), FString::Printf(TEXT("no term \"%s\""), *Related));
				}
			}
		}
		return Reader.GetErrorCount() == 0;
	}

	bool ParseLesson(const FString& Json, const FString& SourceName, const TMap<FString, const FPhysicaExperimentDefinition*>& Experiments,
		const FPhysicaGlossary* Glossary, FPhysicaLessonDefinition& OutLesson, FPhysicaValidationReport& Report)
	{
		FReader Reader(SourceName, Report);
		OutLesson = FPhysicaLessonDefinition();
		OutLesson.SourceFile = SourceName;
		const TSharedPtr<FJsonObject> Root = ParseRoot(Reader, Json);
		if (!Root || !CheckSchema(Reader, *Root, LessonSchemaName, LessonSchemaVersion))
		{
			return false;
		}
		const FJsonObject& Object = *Root;
		const FString Top;
		Reader.CheckKnownKeys(Object, Top, {
			TEXT("schema"), TEXT("schema_version"), TEXT("id"), TEXT("version"), TEXT("experiment_id"), TEXT("title"), TEXT("review_status"),
			TEXT("audience"), TEXT("hook"), TEXT("objectives"), TEXT("glossary_terms"), TEXT("narration"), TEXT("questions"), TEXT("steps"),
			TEXT("explanations"), TEXT("limitation_note"), TEXT("recap"), TEXT("references") });

		if (Reader.ReadString(Object, Top, TEXT("id"), OutLesson.Id, true) && !IsValidLessonId(OutLesson.Id))
		{
			Reader.Error(TEXT("id"), FString::Printf(TEXT("\"%s\" must look like \"LES-REL-001\""), *OutLesson.Id));
		}
		if (Reader.ReadString(Object, Top, TEXT("version"), OutLesson.Version, true) && !IsSemanticVersion(OutLesson.Version))
		{
			Reader.Error(TEXT("version"), TEXT("must be MAJOR.MINOR.PATCH"));
		}

		const FPhysicaExperimentDefinition* Experiment = nullptr;
		if (Reader.ReadString(Object, Top, TEXT("experiment_id"), OutLesson.ExperimentId, true) && !Experiments.IsEmpty())
		{
			const FPhysicaExperimentDefinition* const* Found = Experiments.Find(OutLesson.ExperimentId);
			Experiment = Found ? *Found : nullptr;
			if (!Experiment)
			{
				Reader.Error(TEXT("experiment_id"), FString::Printf(TEXT("no loaded experiment \"%s\""), *OutLesson.ExperimentId));
			}
		}

		Reader.ReadString(Object, Top, TEXT("title"), OutLesson.Title, true);
		FString ReviewStatus;
		if (Reader.ReadString(Object, Top, TEXT("review_status"), ReviewStatus, true))
		{
			if (ReviewStatus == TEXT("draft"))               { OutLesson.ReviewStatus = EPhysicaReviewStatus::Draft; }
			else if (ReviewStatus == TEXT("pending_review")) { OutLesson.ReviewStatus = EPhysicaReviewStatus::PendingReview; }
			else if (ReviewStatus == TEXT("approved"))       { OutLesson.ReviewStatus = EPhysicaReviewStatus::Approved; }
			else { Reader.Error(TEXT("review_status"), TEXT("must be one of: draft, pending_review, approved")); }
		}
		Reader.ReadString(Object, Top, TEXT("audience"), OutLesson.Audience, true);
		Reader.ReadString(Object, Top, TEXT("hook"), OutLesson.Hook, true);

		// docs/01 section 6: one to three learning objectives per lesson.
		Reader.ReadStringArray(Object, Top, TEXT("objectives"), OutLesson.Objectives, true, 1);
		if (OutLesson.Objectives.Num() > 3)
		{
			Reader.Error(TEXT("objectives"), TEXT("a lesson has 1 to 3 learning objectives (docs/01 section 6)"));
		}

		Reader.ReadStringArray(Object, Top, TEXT("glossary_terms"), OutLesson.GlossaryTermIds, false, 0);
		if (Glossary)
		{
			for (int32 Index = 0; Index < OutLesson.GlossaryTermIds.Num(); ++Index)
			{
				if (!Glossary->Find(OutLesson.GlossaryTermIds[Index]))
				{
					Reader.Error(ElementPath(TEXT("glossary_terms"), Index), FString::Printf(TEXT("no glossary term \"%s\""), *OutLesson.GlossaryTermIds[Index]));
				}
			}
		}

		ForEachObject(Reader, Object, TEXT("narration"), 1, [&](const FJsonObject& Item, const FString& Path)
		{
			Reader.CheckKnownKeys(Item, Path, { TEXT("id"), TEXT("text"), TEXT("audio_asset"), TEXT("caption_file"), TEXT("placeholder_audio") });
			FPhysicaNarrationLine Line;
			if (Reader.ReadLocalId(Item, Path, TEXT("id"), Line.Id) && OutLesson.FindNarration(Line.Id))
			{
				Reader.Error(ChildPath(Path, TEXT("id")), TEXT("duplicate narration id"));
			}
			Reader.ReadString(Item, Path, TEXT("text"), Line.Text, true);
			if (Item.HasField(TEXT("audio_asset")))
			{
				Reader.ReadString(Item, Path, TEXT("audio_asset"), Line.AudioAsset, false);
			}
			if (Item.HasField(TEXT("caption_file")))
			{
				Reader.ReadString(Item, Path, TEXT("caption_file"), Line.CaptionFile, false);
			}
			if (const TSharedPtr<FJsonValue> Placeholder = Reader.Field(Item, Path, TEXT("placeholder_audio"), EJson::Boolean, false))
			{
				Line.bPlaceholderAudio = Placeholder->AsBool();
			}
			OutLesson.Narration.Add(MoveTemp(Line));
		});

		ForEachObject(Reader, Object, TEXT("questions"), 2, [&](const FJsonObject& Item, const FString& Path)
		{
			Reader.CheckKnownKeys(Item, Path, { TEXT("id"), TEXT("prompt"), TEXT("options"), TEXT("correct"), TEXT("explanation") });
			FPhysicaQuestion Question;
			if (Reader.ReadLocalId(Item, Path, TEXT("id"), Question.Id) && OutLesson.FindQuestion(Question.Id))
			{
				Reader.Error(ChildPath(Path, TEXT("id")), TEXT("duplicate question id"));
			}
			Reader.ReadString(Item, Path, TEXT("prompt"), Question.Prompt, true);
			Reader.ReadString(Item, Path, TEXT("explanation"), Question.Explanation, true);

			if (const TArray<TSharedPtr<FJsonValue>>* Options = Reader.ReadArray(Item, Path, TEXT("options"), true, 2))
			{
				const FString OptionsPath = ChildPath(Path, TEXT("options"));
				for (int32 Index = 0; Index < Options->Num(); ++Index)
				{
					const FString OptionPath = ElementPath(OptionsPath, Index);
					const TSharedPtr<FJsonValue>& Value = (*Options)[Index];
					if (!Value.IsValid() || Value->Type != EJson::Object)
					{
						Reader.Error(OptionPath, TEXT("must be an object"));
						continue;
					}
					const FJsonObject& OptionObject = *Value->AsObject();
					Reader.CheckKnownKeys(OptionObject, OptionPath, { TEXT("id"), TEXT("text"), TEXT("feedback") });
					FPhysicaQuestionOption Option;
					if (Reader.ReadLocalId(OptionObject, OptionPath, TEXT("id"), Option.Id) && Question.FindOption(Option.Id))
					{
						Reader.Error(ChildPath(OptionPath, TEXT("id")), TEXT("duplicate option id"));
					}
					Reader.ReadString(OptionObject, OptionPath, TEXT("text"), Option.Text, true);
					// Every option needs its own explanation, not just "wrong" (docs/02 "Feedback").
					Reader.ReadString(OptionObject, OptionPath, TEXT("feedback"), Option.Feedback, true);
					Question.Options.Add(MoveTemp(Option));
				}
			}

			FString Correct;
			if (Reader.ReadString(Item, Path, TEXT("correct"), Correct, true))
			{
				Question.CorrectOptionId = FName(*Correct);
				if (!Question.FindOption(Question.CorrectOptionId))
				{
					Reader.Error(ChildPath(Path, TEXT("correct")), FString::Printf(TEXT("\"%s\" is not one of the options"), *Correct));
				}
			}
			OutLesson.Questions.Add(MoveTemp(Question));
		});

		TSet<FName> UsedNarration;
		TSet<FName> UsedQuestions;
		int32 Predictions = 0;
		int32 Challenges = 0;
		ForEachObject(Reader, Object, TEXT("steps"), 1, [&](const FJsonObject& Item, const FString& Path)
		{
			Reader.CheckKnownKeys(Item, Path, { TEXT("id"), TEXT("kind"), TEXT("narration"), TEXT("action"), TEXT("question"), TEXT("terms") });
			FPhysicaLessonStep Step;
			// Optional "words to know" for the step, each a glossary term.
			const TArray<TSharedPtr<FJsonValue>>* Terms = nullptr;
			if (Item.TryGetArrayField(TEXT("terms"), Terms))
			{
				for (const TSharedPtr<FJsonValue>& Term : *Terms)
				{
					// A JSON number would convert to a string, so require a real string.
					FString TermId;
					if (!Term.IsValid() || Term->Type != EJson::String || !Term->TryGetString(TermId) || TermId.IsEmpty())
					{
						Reader.Error(ChildPath(Path, TEXT("terms")), TEXT("must be an array of glossary term ids"));
					}
					else if (Glossary && !Glossary->Find(TermId))
					{
						Reader.Error(ChildPath(Path, TEXT("terms")), FString::Printf(TEXT("no glossary term \"%s\""), *TermId));
					}
					else
					{
						Step.TermIds.Add(TermId);
					}
				}
			}
			if (Reader.ReadLocalId(Item, Path, TEXT("id"), Step.Id)
				&& OutLesson.Steps.ContainsByPredicate([&Step](const FPhysicaLessonStep& Other) { return Other.Id == Step.Id; }))
			{
				Reader.Error(ChildPath(Path, TEXT("id")), TEXT("duplicate step id"));
			}

			FString Kind;
			if (Reader.ReadString(Item, Path, TEXT("kind"), Kind, true))
			{
				bool bKnown = false;
				for (const EPhysicaLessonStepKind Candidate : { EPhysicaLessonStepKind::Narration, EPhysicaLessonStepKind::Explain, EPhysicaLessonStepKind::Action,
					EPhysicaLessonStepKind::Prediction, EPhysicaLessonStepKind::Challenge, EPhysicaLessonStepKind::Recap })
				{
					if (Kind == LexToString(Candidate))
					{
						Step.Kind = Candidate;
						bKnown = true;
					}
				}
				if (!bKnown)
				{
					Reader.Error(ChildPath(Path, TEXT("kind")), TEXT("must be one of: narration, explain, action, prediction, challenge, recap"));
				}
			}

			const bool bNeedsNarration = Step.Kind == EPhysicaLessonStepKind::Narration || Step.Kind == EPhysicaLessonStepKind::Explain
				|| Step.Kind == EPhysicaLessonStepKind::Action || Step.Kind == EPhysicaLessonStepKind::Recap;
			FString NarrationId;
			if (Reader.ReadString(Item, Path, TEXT("narration"), NarrationId, bNeedsNarration))
			{
				Step.NarrationId = FName(*NarrationId);
				UsedNarration.Add(Step.NarrationId);
				if (!OutLesson.FindNarration(Step.NarrationId))
				{
					Reader.Error(ChildPath(Path, TEXT("narration")), FString::Printf(TEXT("no narration line \"%s\""), *NarrationId));
				}
			}

			if (Step.Kind == EPhysicaLessonStepKind::Action)
			{
				if (const TSharedPtr<FJsonObject> Action = Reader.ReadObject(Item, Path, TEXT("action"), true))
				{
					const FString ActionPath = ChildPath(Path, TEXT("action"));
					Reader.CheckKnownKeys(*Action, ActionPath, { TEXT("type"), TEXT("mode"), TEXT("inputs") });
					FString Type, Mode;
					if (Reader.ReadString(*Action, ActionPath, TEXT("type"), Type, true) && Type != TEXT("run_mode"))
					{
						Reader.Error(ChildPath(ActionPath, TEXT("type")), TEXT("must be \"run_mode\""));
					}
					if (Reader.ReadString(*Action, ActionPath, TEXT("mode"), Mode, true))
					{
						Step.ActionModeId = FName(*Mode);
						if (Experiment && !Experiment->FindMode(Step.ActionModeId))
						{
							Reader.Error(ChildPath(ActionPath, TEXT("mode")), FString::Printf(TEXT("experiment %s has no mode \"%s\""), *Experiment->Id, *Mode));
						}
					}
					// Optional: the values the step asks for, in SI units, each a real input of the mode and within its bounds.
					const TSharedPtr<FJsonObject>* Inputs = nullptr;
					if (Action->TryGetObjectField(TEXT("inputs"), Inputs))
					{
						const FPhysicaExperimentMode* ActionMode = Experiment ? Experiment->FindMode(Step.ActionModeId) : nullptr;
						for (const TPair<FString, TSharedPtr<FJsonValue>>& Entry : (*Inputs)->Values)
						{
							const FString InputPath = ChildPath(ChildPath(ActionPath, TEXT("inputs")), *Entry.Key);
							double Value = 0.0;
							if (!Entry.Value.IsValid() || !Entry.Value->TryGetNumber(Value) || !FMath::IsFinite(Value))
							{
								Reader.Error(InputPath, TEXT("must be a finite number (SI units)"));
								continue;
							}
							if (ActionMode)
							{
								const FPhysicaExperimentInput* Spec = ActionMode->Inputs.FindByPredicate(
									[&Entry](const FPhysicaExperimentInput& In) { return In.Id == FName(*Entry.Key); });
								if (!Spec)
								{
									Reader.Error(InputPath, FString::Printf(TEXT("mode \"%s\" has no input \"%s\""), *Mode, *Entry.Key));
									continue;
								}
								if ((Spec->bHasMin && Value < Spec->Min) || (Spec->bHasMax && Value > Spec->Max))
								{
									Reader.Error(InputPath, TEXT("is outside the input's allowed range"));
									continue;
								}
							}
							Step.ActionInputs.Add({ FName(*Entry.Key), Value });
						}
					}
				}
			}

			if (Step.Kind == EPhysicaLessonStepKind::Prediction || Step.Kind == EPhysicaLessonStepKind::Challenge)
			{
				Step.Kind == EPhysicaLessonStepKind::Prediction ? ++Predictions : ++Challenges;
				FString QuestionId;
				if (Reader.ReadString(Item, Path, TEXT("question"), QuestionId, true))
				{
					Step.QuestionId = FName(*QuestionId);
					if (!OutLesson.FindQuestion(Step.QuestionId))
					{
						Reader.Error(ChildPath(Path, TEXT("question")), FString::Printf(TEXT("no question \"%s\""), *QuestionId));
					}
					else if (UsedQuestions.Contains(Step.QuestionId))
					{
						Reader.Error(ChildPath(Path, TEXT("question")), TEXT("each question is asked by one step only"));
					}
					UsedQuestions.Add(Step.QuestionId);
				}
			}
			OutLesson.Steps.Add(MoveTemp(Step));
		});

		// docs/01 section 6: a prediction, a transfer challenge, and a closing recap.
		if (Predictions == 0)
		{
			Reader.Error(TEXT("steps"), TEXT("needs at least one prediction step"));
		}
		if (Challenges == 0)
		{
			Reader.Error(TEXT("steps"), TEXT("needs at least one challenge step (transfer challenge)"));
		}
		if (OutLesson.Steps.Num() > 0 && OutLesson.Steps.Last().Kind != EPhysicaLessonStepKind::Recap)
		{
			Reader.Error(TEXT("steps"), TEXT("the last step must be a recap"));
		}
		for (int32 Index = 0; Index < OutLesson.Narration.Num(); ++Index)
		{
			if (!UsedNarration.Contains(OutLesson.Narration[Index].Id))
			{
				Reader.Warning(ElementPath(TEXT("narration"), Index), TEXT("not used by any step"));
			}
		}
		for (int32 Index = 0; Index < OutLesson.Questions.Num(); ++Index)
		{
			if (!UsedQuestions.Contains(OutLesson.Questions[Index].Id))
			{
				Reader.Warning(ElementPath(TEXT("questions"), Index), TEXT("not asked by any step"));
			}
		}

		if (const TSharedPtr<FJsonObject> Explanations = Reader.ReadObject(Object, Top, TEXT("explanations"), true))
		{
			Reader.CheckKnownKeys(*Explanations, TEXT("explanations"), { TEXT("discover"), TEXT("explore"), TEXT("investigate") });
			Reader.ReadString(*Explanations, TEXT("explanations"), TEXT("discover"), OutLesson.Explanations.Discover, true);
			Reader.ReadString(*Explanations, TEXT("explanations"), TEXT("explore"), OutLesson.Explanations.Explore, true);
			Reader.ReadString(*Explanations, TEXT("explanations"), TEXT("investigate"), OutLesson.Explanations.Investigate, true);
		}
		Reader.ReadString(Object, Top, TEXT("limitation_note"), OutLesson.LimitationNote, true);
		Reader.ReadString(Object, Top, TEXT("recap"), OutLesson.Recap, true);

		Reader.ReadStringArray(Object, Top, TEXT("references"), OutLesson.References, false, 0);
		for (int32 Index = 0; Index < OutLesson.References.Num(); ++Index)
		{
			if (!OutLesson.References[Index].StartsWith(TEXT("https://")))
			{
				Reader.Error(ElementPath(TEXT("references"), Index), TEXT("must be an https URL"));
			}
		}
		return Reader.GetErrorCount() == 0;
	}

	bool LoadProjectLessons(const TArray<FPhysicaExperimentDefinition>& Experiments, FPhysicaGlossary& OutGlossary,
		TArray<FPhysicaLessonDefinition>& OutLessons, FPhysicaValidationReport& Report)
	{
		const UPhysicaProjectSettings* Settings = GetDefault<UPhysicaProjectSettings>();
		const int32 ErrorsBefore = Report.NumErrors();

		FString GlossaryJson;
		const bool bHaveGlossary = FFileHelper::LoadFileToString(GlossaryJson, *Settings->GetGlossaryFilePath());
		if (!bHaveGlossary)
		{
			Report.AddError(Settings->GlossaryFile, FString(), TEXT("glossary could not be read"));
		}
		else
		{
			ParseGlossary(GlossaryJson, Settings->GlossaryFile, OutGlossary, Report);
		}

		TMap<FString, const FPhysicaExperimentDefinition*> ById;
		for (const FPhysicaExperimentDefinition& Experiment : Experiments)
		{
			ById.Add(Experiment.Id, &Experiment);
		}

		const FString Directory = Settings->GetLessonDataDirectoryPath();
		TArray<FString> FileNames;
		IFileManager::Get().FindFiles(FileNames, *Directory, TEXT(".json"));
		FileNames.Sort();
		TSet<FString> SeenIds;
		for (const FString& FileName : FileNames)
		{
			FString Json;
			if (!FFileHelper::LoadFileToString(Json, *FPaths::Combine(Directory, FileName)))
			{
				Report.AddError(FileName, FString(), TEXT("could not be read"));
				continue;
			}
			FPhysicaLessonDefinition Lesson;
			if (ParseLesson(Json, FileName, ById, bHaveGlossary ? &OutGlossary : nullptr, Lesson, Report))
			{
				if (SeenIds.Contains(Lesson.Id))
				{
					Report.AddError(FileName, TEXT("id"), FString::Printf(TEXT("lesson \"%s\" is defined twice"), *Lesson.Id));
					continue;
				}
				SeenIds.Add(Lesson.Id);
				OutLessons.Add(MoveTemp(Lesson));
			}
		}

		UE_LOG(LogPhysica, Log, TEXT("Lesson data: %d glossary term(s), %d lesson(s), %d error(s)."),
			OutGlossary.Terms.Num(), OutLessons.Num(), Report.NumErrors() - ErrorsBefore);
		return Report.NumErrors() == ErrorsBefore;
	}
}
