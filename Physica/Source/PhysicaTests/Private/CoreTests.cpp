#include "PhysicaTestUtils.h"
#include "PhysicaConstants.h"
#include "PhysicaFormat.h"
#include "PhysicaIds.h"
#include "PhysicaUnits.h"
#include "Internationalization/Internationalization.h"

#if WITH_DEV_AUTOMATION_TESTS

using namespace Physica;

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPhysicaConstantsTest, "Physica.Core.Constants.SpeedOfLight", PHYSICA_TEST_FLAGS)
bool FPhysicaConstantsTest::RunTest(const FString& Parameters)
{
	PhysicaTest::TestExact(*this, TEXT("c"), Constants::SpeedOfLightMps, 299792458.0);
	// The literal below is the exact integer c^2; the compiler rounds it to the same nearest double.
	PhysicaTest::TestExact(*this, TEXT("c^2"), Constants::SpeedOfLightSquaredM2PerS2, 89875517873681764.0);

	const FPhysicaConstant* C = Constants::FindById(TEXT("speed_of_light_vacuum"));
	if (TestNotNull(TEXT("speed_of_light_vacuum is registered"), C))
	{
		PhysicaTest::TestExact(*this, TEXT("registered c"), C->Value, Constants::SpeedOfLightMps);
		TestTrue(TEXT("c is marked exact"), C->bExact);
		TestEqual(TEXT("c unit"), FString(C->UnitSymbol), FString(TEXT("m/s")));
	}
	TestNull(TEXT("unknown constant"), Constants::FindById(TEXT("planck_constant_made_up")));

	for (const FPhysicaConstant& Constant : Constants::GetAll())
	{
		const FString Id = Constant.Id;
		TestTrue(Id + TEXT(" has a symbol"), FCString::Strlen(Constant.Symbol) > 0);
		TestTrue(Id + TEXT(" has a parseable unit"), FString(Constant.UnitSymbol).Len() > 0);
		TestTrue(Id + TEXT(" cites an https source"), FString(Constant.SourceUrl).StartsWith(TEXT("https://")));
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPhysicaUnitSymbolsTest, "Physica.Core.Units.Symbols", PHYSICA_TEST_FLAGS)
bool FPhysicaUnitSymbolsTest::RunTest(const FString& Parameters)
{
	TSet<FString> Seen;
	for (int32 Index = 0; Index < static_cast<int32>(EPhysicaUnit::Count); ++Index)
	{
		const EPhysicaUnit Unit = static_cast<EPhysicaUnit>(Index);
		const FString Symbol = Units::GetSymbol(Unit);
		TestFalse(FString::Printf(TEXT("symbol \"%s\" is unique"), *Symbol), Seen.Contains(Symbol));
		Seen.Add(Symbol);

		EPhysicaUnit Parsed = EPhysicaUnit::Count;
		TestTrue(FString::Printf(TEXT("\"%s\" parses"), *Symbol), Units::TryParseSymbol(Symbol, Parsed));
		TestEqual(FString::Printf(TEXT("\"%s\" round-trips"), *Symbol), static_cast<int32>(Parsed), Index);
		TestTrue(FString::Printf(TEXT("SI unit of \"%s\" is SI"), *Symbol), Units::IsSIUnit(Units::GetSIUnit(Units::GetQuantity(Unit))));
	}

	EPhysicaUnit Unused;
	TestFalse(TEXT("symbols are case-sensitive (KG)"), Units::TryParseSymbol(TEXT("KG"), Unused));
	TestFalse(TEXT("symbols are case-sensitive (mJ is not MJ)"), Units::TryParseSymbol(TEXT("mJ"), Unused));
	TestFalse(TEXT("empty symbol"), Units::TryParseSymbol(TEXT(""), Unused));
	TestTrue(TEXT("degree Celsius symbol"), Units::TryParseSymbol(TEXT("\u00B0C"), Unused) && Unused == EPhysicaUnit::DegreeCelsius);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPhysicaUnitConversionTest, "Physica.Core.Units.Conversions", PHYSICA_TEST_FLAGS)
bool FPhysicaUnitConversionTest::RunTest(const FString& Parameters)
{
	PhysicaTest::TestExact(*this, TEXT("1 g in kg"), Units::ToSI(1.0, EPhysicaUnit::Gram).Get(-1.0), 0.001);
	PhysicaTest::TestExact(*this, TEXT("500 mg in kg"), Units::ToSI(500.0, EPhysicaUnit::Milligram).Get(-1.0), 5e-4);
	PhysicaTest::TestExact(*this, TEXT("2 t in kg"), Units::ToSI(2.0, EPhysicaUnit::Tonne).Get(-1.0), 2000.0);
	PhysicaTest::TestExact(*this, TEXT("1 TJ in J"), Units::ToSI(1.0, EPhysicaUnit::Terajoule).Get(-1.0), 1e12);
	PhysicaTest::TestExact(*this, TEXT("1 kg in g"), Units::FromSI(1.0, EPhysicaUnit::Gram).Get(-1.0), 1000.0);
	PhysicaTest::TestRelative(*this, TEXT("36 km/h in m/s"), Units::ToSI(36.0, EPhysicaUnit::KilometrePerHour).Get(-1.0), 10.0, 1e-15);
	PhysicaTest::TestExact(*this, TEXT("90 min in s"), Units::ToSI(90.0, EPhysicaUnit::Minute).Get(-1.0), 5400.0);
	PhysicaTest::TestExact(*this, TEXT("0 degC in K"), Units::ToSI(0.0, EPhysicaUnit::DegreeCelsius).Get(-1.0), 273.15);
	PhysicaTest::TestRelative(*this, TEXT("300 K in degC"), Units::FromSI(300.0, EPhysicaUnit::DegreeCelsius).Get(-1.0), 26.85, 1e-12);
	PhysicaTest::TestExact(*this, TEXT("1500 g in kg"), Units::Convert(1500.0, EPhysicaUnit::Gram, EPhysicaUnit::Kilogram).Get(-1.0), 1.5);
	PhysicaTest::TestRelative(*this, TEXT("2.5 g in mg"), Units::Convert(2.5, EPhysicaUnit::Gram, EPhysicaUnit::Milligram).Get(-1.0), 2500.0, 1e-15);

	TestFalse(TEXT("kg -> J is not a conversion"), Units::Convert(1.0, EPhysicaUnit::Kilogram, EPhysicaUnit::Joule).IsSet());
	TestFalse(TEXT("NaN is rejected"), Units::ToSI(PhysicaTest::NaN, EPhysicaUnit::Gram).IsSet());
	TestFalse(TEXT("infinity is rejected"), Units::ToSI(PhysicaTest::Infinity, EPhysicaUnit::Gram).IsSet());
	TestFalse(TEXT("overflow is rejected"), Units::ToSI(1e308, EPhysicaUnit::Tonne).IsSet());
	TestFalse(TEXT("NaN through Convert"), Units::Convert(PhysicaTest::NaN, EPhysicaUnit::Gram, EPhysicaUnit::Gram).IsSet());

	const double Samples[] = { 0.0, 1e-12, 0.001, 0.5, 1.0, 7.25, 999.0, 1e6, 1e15 };
	for (int32 Index = 0; Index < static_cast<int32>(EPhysicaUnit::Count); ++Index)
	{
		const EPhysicaUnit Unit = static_cast<EPhysicaUnit>(Index);
		for (const double Sample : Samples)
		{
			const TOptional<double> SI = Units::ToSI(Sample, Unit);
			const TOptional<double> Back = SI.IsSet() ? Units::FromSI(SI.GetValue(), Unit) : TOptional<double>();
			const FString What = FString::Printf(TEXT("round trip %.17g %s"), Sample, Units::GetSymbol(Unit));
			if (TestTrue(What + TEXT(" is defined"), Back.IsSet()))
			{
				// Celsius adds 273.15, so tiny values lose absolute precision; compare on the larger scale.
				const double Scale = FMath::Max(FMath::Abs(Sample), Unit == EPhysicaUnit::DegreeCelsius ? 273.15 : 0.0);
				TestTrue(What, FMath::Abs(Back.GetValue() - Sample) <= 1e-14 * Scale);
			}
		}
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPhysicaIdsTest, "Physica.Core.Ids", PHYSICA_TEST_FLAGS)
bool FPhysicaIdsTest::RunTest(const FString& Parameters)
{
	for (const TCHAR* Id : { TEXT("W06_RELATIVITY"), TEXT("W01_MECHANICS"), TEXT("W08_NUCLEAR_PARTICLE") })
	{
		TestTrue(FString::Printf(TEXT("world %s"), Id), Ids::IsValidWorldId(Id));
	}
	for (const TCHAR* Id : { TEXT(""), TEXT("W6_RELATIVITY"), TEXT("w06_RELATIVITY"), TEXT("W06-RELATIVITY"), TEXT("W06_relativity"), TEXT("W06_") })
	{
		TestFalse(FString::Printf(TEXT("world \"%s\""), Id), Ids::IsValidWorldId(Id));
	}
	for (const TCHAR* Id : { TEXT("REL-001"), TEXT("QM-042"), TEXT("ABCDE-999") })
	{
		TestTrue(FString::Printf(TEXT("experiment %s"), Id), Ids::IsValidExperimentId(Id));
	}
	for (const TCHAR* Id : { TEXT(""), TEXT("EXP-REL-001"), TEXT("R-001"), TEXT("ABCDEF-001"), TEXT("rel-001"), TEXT("REL-01"), TEXT("REL-0001"), TEXT("REL001") })
	{
		TestFalse(FString::Printf(TEXT("experiment \"%s\""), Id), Ids::IsValidExperimentId(Id));
	}
	for (const TCHAR* Id : { TEXT("m_kg"), TEXT("E0_J"), TEXT("rest_energy") })
	{
		TestTrue(FString::Printf(TEXT("local %s"), Id), Ids::IsValidLocalId(Id));
	}
	for (const TCHAR* Id : { TEXT(""), TEXT("0m"), TEXT("_m"), TEXT("m-kg"), TEXT("m kg") })
	{
		TestFalse(FString::Printf(TEXT("local \"%s\""), Id), Ids::IsValidLocalId(Id));
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPhysicaSignificantFiguresTest, "Physica.Core.Format.SignificantFigures", PHYSICA_TEST_FLAGS)
bool FPhysicaSignificantFiguresTest::RunTest(const FString& Parameters)
{
	struct FCase { double Value; int32 SigFigs; const TCHAR* Expected; };
	const FCase Cases[] =
	{
		{ 89875517873681.764,    4, TEXT("8.988e13") },
		{ 89875517873681.764,   10, TEXT("8.987551787e13") },
		{ 9.9996,                4, TEXT("1.000e1") },   // carry into an extra digit
		{ 1000.0,                4, TEXT("1.000e3") },   // exact power of ten
		{ 0.001,                 3, TEXT("1.00e-3") },
		{ -0.0015,               2, TEXT("-1.5e-3") },
		{ 2.5,                   1, TEXT("3e0") },       // half rounds away from zero
		{ 0.125,                 2, TEXT("1.3e-1") },
		{ 123456.0,              2, TEXT("1.2e5") },
		{ 0.0,                   4, TEXT("0") },
		{ -0.0,                  4, TEXT("0") },
		{ 89875517873681.764,    0, TEXT("9e13") },      // clamped to 1 figure
		{ 4.9406564584124654e-324, 3, TEXT("4.94e-324") }, // smallest subnormal
		{ 1.7976931348623157e308, 4, TEXT("1.798e308") },  // largest double
	};
	for (const FCase& Case : Cases)
	{
		TestEqual(FString::Printf(TEXT("%.17g at %d figures"), Case.Value, Case.SigFigs),
			Format::ToInvariantScientificString(Case.Value, Case.SigFigs), FString(Case.Expected));
	}

	TestEqual(TEXT("NaN"), Format::ToInvariantScientificString(PhysicaTest::NaN, 4), FString(TEXT("NaN")));
	TestEqual(TEXT("-infinity"), Format::ToInvariantScientificString(-PhysicaTest::Infinity, 4), FString(TEXT("-Infinity")));
	PhysicaTest::TestExact(*this, TEXT("RoundToSignificantFigures(123456, 2)"), Format::RoundToSignificantFigures(123456.0, 2), 120000.0);

	Format::FScientificParts Parts;
	TestTrue(TEXT("parts for 8.988e13"), Format::ToScientificParts(89875517873681.764, 4, Parts));
	TestEqual(TEXT("digits"), Parts.Digits, int64(8988));
	TestEqual(TEXT("exponent"), Parts.Exponent, 13);
	PhysicaTest::TestRelative(*this, TEXT("mantissa"), Parts.Mantissa(), 8.988, 1e-15);
	TestFalse(TEXT("NaN has no parts"), Format::ToScientificParts(PhysicaTest::NaN, 4, Parts));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPhysicaFormatQuantityTest, "Physica.Core.Format.Quantity", PHYSICA_TEST_FLAGS)
bool FPhysicaFormatQuantityTest::RunTest(const FString& Parameters)
{
	const FCulturePtr Invariant = FInternationalization::Get().GetInvariantCulture();
	auto Check = [this, &Invariant](double Value, EPhysicaUnit Unit, int32 SigFigs, const FString& Expected)
	{
		const FString Actual = Format::FormatQuantity(Value, Unit, SigFigs, Invariant).ToString();
		TestEqual(FString::Printf(TEXT("%.17g %s at %d figures"), Value, Units::GetSymbol(Unit), SigFigs), Actual, Expected);
	};

	Check(89875517873681.764, EPhysicaUnit::Joule, 4, TEXT("8.988 \u00D7 10^13 J"));
	Check(2.5e-7, EPhysicaUnit::Kilogram, 3, TEXT("2.50 \u00D7 10^-7 kg"));
	Check(0.5, EPhysicaUnit::Kilogram, 4, TEXT("0.5000 kg"));
	Check(1234.5678, EPhysicaUnit::Joule, 4, TEXT("1235 J")); // the invariant culture has no digit grouping
	Check(0.001, EPhysicaUnit::Kilogram, 2, TEXT("0.0010 kg"));
	Check(999999.0, EPhysicaUnit::Joule, 4, TEXT("1.000 \u00D7 10^6 J")); // rounding moves it out of plain range
	Check(0.0, EPhysicaUnit::Joule, 4, TEXT("0 J"));
	Check(-0.0, EPhysicaUnit::Joule, 4, TEXT("0 J"));
	Check(12.0, EPhysicaUnit::Dimensionless, 2, TEXT("12"));

	// Learner-facing text follows the player's culture for grouping and the decimal separator.
	const FCulturePtr English = FInternationalization::Get().GetCulture(TEXT("en"));
	const FCulturePtr German = FInternationalization::Get().GetCulture(TEXT("de"));
	if (TestNotNull(TEXT("en culture available"), English.Get()) && TestNotNull(TEXT("de culture available"), German.Get()))
	{
		TestEqual(TEXT("en groups thousands"), Format::FormatQuantity(1234.5678, EPhysicaUnit::Joule, 4, English).ToString(), FString(TEXT("1,235 J")));
		TestEqual(TEXT("de uses a decimal comma"), Format::FormatQuantity(0.5, EPhysicaUnit::Kilogram, 4, German).ToString(), FString(TEXT("0,5000 kg")));
		TestTrue(TEXT("de scientific mantissa uses a decimal comma"), Format::FormatQuantity(89875517873681.764, EPhysicaUnit::Joule, 4, German).ToString().StartsWith(TEXT("8,988 ")));
	}
	Check(-273.15, EPhysicaUnit::DegreeCelsius, 5, TEXT("-273.15 \u00B0C"));
	return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS
