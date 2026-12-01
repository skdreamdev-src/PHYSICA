#include "PhysicaConsoleControl.h"
#include "PhysicaMassEnergyExhibit.h"
#include "PhysicaMaterialState.h"

namespace Physica::Console
{
	namespace
	{
		/** 10^N for N >= 0, exact for N <= 22 (repeated multiplication, no pow rounding). */
		double PowerOfTen(int32 N)
		{
			double Result = 1.0;
			for (int32 Index = 0; Index < N; ++Index)
			{
				Result *= 10.0;
			}
			return Result;
		}

		/** Decimal exponent of a positive finite value: 10^E <= Value < 10^(E+1). */
		int32 DecimalExponent(double Value)
		{
			int32 Exponent = FMath::FloorToInt(FMath::LogX(10.0, Value));
			// Guard log10 rounding at exact powers of ten.
			while (Exponent > -300 && (Exponent >= 0 ? PowerOfTen(Exponent) : 1.0 / PowerOfTen(-Exponent)) > Value)
			{
				--Exponent;
			}
			while (Exponent < 300 && (Exponent + 1 >= 0 ? PowerOfTen(Exponent + 1) : 1.0 / PowerOfTen(-(Exponent + 1))) <= Value)
			{
				++Exponent;
			}
			return Exponent;
		}

		/** Value on the grid 10^StepExponent, moved by Direction steps. */
		double MoveOnGrid(double Value, int32 StepExponent, int32 Direction)
		{
			// Negative exponents divide by an exact integer power of ten, so 0.9 is the double nearest 0.9.
			if (StepExponent < 0)
			{
				const double Inverse = PowerOfTen(-StepExponent);
				return (FMath::RoundToDouble(Value * Inverse) + Direction) / Inverse;
			}
			const double Step = PowerOfTen(StepExponent);
			return (FMath::RoundToDouble(Value / Step) + Direction) * Step;
		}

		double StepOnce(double Value, int32 Direction)
		{
			if (Value < 0.0)
			{
				return -StepOnce(-Value, -Direction);
			}
			if (Value == 0.0)
			{
				return 0.1 * Direction;
			}
			int32 Exponent = DecimalExponent(Value);
			const double Lower = Exponent >= 0 ? PowerOfTen(Exponent) : 1.0 / PowerOfTen(-Exponent);
			// At 1.0 going down the next value is 0.99, not 0.9: use the finer grid below a power of ten.
			if (Direction < 0 && FMath::IsNearlyEqual(Value, Lower, Lower * 1e-12))
			{
				--Exponent;
			}
			return MoveOnGrid(Value, Exponent - 1, Direction);
		}
	}

	double StepDialValue(double Value, int32 Detents, TOptional<double> Min, TOptional<double> Max)
	{
		if (!FMath::IsFinite(Value))
		{
			return Value;
		}
		const int32 Direction = Detents > 0 ? 1 : -1;
		for (int32 Count = FMath::Abs(Detents); Count > 0; --Count)
		{
			Value = StepOnce(Value, Direction);
			if (Max.IsSet() && Value >= Max.GetValue())
			{
				return Max.GetValue();
			}
			if (Min.IsSet() && Value <= Min.GetValue())
			{
				return Min.GetValue();
			}
		}
		return Value;
	}
}

UPhysicaConsoleControlComponent::UPhysicaConsoleControlComponent()
{
	SetMobility(EComponentMobility::Movable);
	SetCanEverAffectNavigation(false);
}

APhysicaMassEnergyExhibit* UPhysicaConsoleControlComponent::GetExhibit() const
{
	return Cast<APhysicaMassEnergyExhibit>(GetOwner());
}

bool UPhysicaConsoleControlComponent::IsAvailable() const
{
	const APhysicaMassEnergyExhibit* Exhibit = GetExhibit();
	return Exhibit && Exhibit->CanUseControl(Control);
}

void UPhysicaConsoleControlComponent::Turn(int32 Detents)
{
	APhysicaMassEnergyExhibit* Exhibit = GetExhibit();
	if (!Physica::Console::IsDial(Control) || Detents == 0 || !Exhibit || !IsAvailable())
	{
		return;
	}
	TurnDetents += Detents;
	Exhibit->TurnControl(Control, Detents);
}

bool UPhysicaConsoleControlComponent::CanInteract_Implementation(const FPhysicaInteractionContext& Context) const
{
	return IsAvailable();
}

void UPhysicaConsoleControlComponent::BeginFocus_Implementation(const FPhysicaInteractionContext& Context)
{
	bFocused = true;
	RefreshLook();
}

void UPhysicaConsoleControlComponent::EndFocus_Implementation(const FPhysicaInteractionContext& Context)
{
	bFocused = false;
	RefreshLook();
}

void UPhysicaConsoleControlComponent::BeginInteraction_Implementation(const FPhysicaInteractionContext& Context)
{
	bPressed = true;
	DragStartAxis = Context.AxisValue;
	DragDetents = 0;
	RefreshLook();
}

void UPhysicaConsoleControlComponent::UpdateInteraction_Implementation(const FPhysicaInteractionContext& Context)
{
	if (!Physica::Console::IsDial(Control))
	{
		return;
	}
	// Whole detents dragged so far, rounding towards zero so a small wobble does not turn the dial.
	const int32 Dragged = static_cast<int32>((Context.AxisValue - DragStartAxis) / Physica::Console::AxisPerDetent);
	if (Dragged != DragDetents)
	{
		const int32 Delta = Dragged - DragDetents;
		DragDetents = Dragged;
		Turn(Delta);
	}
}

void UPhysicaConsoleControlComponent::EndInteraction_Implementation(const FPhysicaInteractionContext& Context, bool bCancelled)
{
	const bool bClick = !bCancelled && DragDetents == 0;
	bPressed = false;
	DragDetents = 0;
	APhysicaMassEnergyExhibit* Exhibit = GetExhibit();
	if (bClick && Exhibit && IsAvailable())
	{
		Exhibit->PressControl(Control);
	}
	RefreshLook();
}

FText UPhysicaConsoleControlComponent::GetContextText_Implementation() const
{
	const APhysicaMassEnergyExhibit* Exhibit = GetExhibit();
	return Exhibit ? Exhibit->GetControlHint(Control) : FText::GetEmpty();
}

EPhysicaInteractionFeedback UPhysicaConsoleControlComponent::GetFeedbackState_Implementation() const
{
	if (!IsAvailable())
	{
		return EPhysicaInteractionFeedback::Unavailable;
	}
	return bPressed ? EPhysicaInteractionFeedback::Interacting
		: bFocused ? EPhysicaInteractionFeedback::Focused : EPhysicaInteractionFeedback::Idle;
}

void UPhysicaConsoleControlComponent::RefreshLook()
{
	const float Accent = (bFocused || bPressed) && IsAvailable() ? 1.f : 0.f;
	const TArray<float>& Data = GetCustomPrimitiveData().Data;
	const int32 Index = Physica::Materials::StateDataIndex;
	if (!Data.IsValidIndex(Index) || Data[Index] != Accent)
	{
		SetCustomPrimitiveDataFloat(Index, Accent);
	}
	if (APhysicaMassEnergyExhibit* Exhibit = GetExhibit())
	{
		Exhibit->PlaceConsoleControl(this);
	}
}
