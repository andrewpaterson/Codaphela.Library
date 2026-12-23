#include "BaseLib/Chars.h"
#include "MicroprocessorLib/PartPinouts.h"
#include "TestLib/Assert.h"


//////////////////////////////////////////////////////////////////////////
//
// The datasheet the part's pinout is from, "" if there's none.
//
//////////////////////////////////////////////////////////////////////////
static void AssertPinoutOf(const char* szPart, const char* szPartNumber)
{
	const SPartPinout*	psPinout;

	psPinout = FindPartPinout(szPartNumber);
	AssertString(szPart, (psPinout != NULL) ? psPinout->szPart : "");
}


//////////////////////////////////////////////////////////////////////////
//
// A part is found by its number's start: with its package where the packages
// differ, and not as one whose number is the start of its.
//
//////////////////////////////////////////////////////////////////////////
static void TestPartPinoutsFind(void)
{
	AssertPinoutOf("74LVC02A", "74LVC02APW,118");
	AssertPinoutOf("74LVC163", "74LVC163PW,118");
	AssertPinoutOf("74LVC16373A", "74LVC16373ADL,118");
	AssertPinoutOf("", "74LVC16399ADL");
	AssertPinoutOf("74LVC1G17", "74LVC1G17GV,125");
	AssertPinoutOf("74LVC1G157", "74LVC1G157GV,125");
	AssertPinoutOf("SST39VF010-70-4I-NH", "SST39VF010-70-4I-NHE");
	AssertPinoutOf("SST39VF010-70-4I-WH", "SST39VF010-70-4I-WHE");
	AssertPinoutOf("", "74LVC1G11GW-Q100H");
	AssertPinoutOf("", "");
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
static void TestPartPinoutsPins(void)
{
	const SPartPinout*	psPinout;
	CChars				szPin;

	psPinout = FindPartPinout("74LVC02APW,118");
	AssertString("74LVC02", psPinout->szDatasheet);
	AssertSize(14, psPinout->NumPins());
	AssertTrue(psPinout->GetPin("1", &szPin));
	AssertString("1Y", szPin.Text());
	szPin.Kill();
	AssertTrue(psPinout->GetPin("14", &szPin));
	AssertString("VCC", szPin.Text());
	szPin.Kill();
	AssertFalse(psPinout->GetPin("15", &szPin));
	AssertFalse(psPinout->GetPin("0", &szPin));
	AssertFalse(psPinout->GetPin("CD1", &szPin));

	psPinout = FindPartPinout("74LVC74APW,118");
	AssertTrue(psPinout->HasPin("1Q"));
	AssertTrue(psPinout->HasPin("~1Q"));
	AssertFalse(psPinout->HasPin("~1D"));
	AssertFalse(psPinout->HasPin("1"));
	psPinout = FindPartPinout("SN74LVC2T45DCTR");
	AssertTrue(psPinout->GetPin("2", &szPin));
	AssertString("A1|A0", szPin.Text());
	szPin.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// No row has a pin too many or too few: each has the pins its package has.
//
//////////////////////////////////////////////////////////////////////////
static void TestPartPinoutsCounts(void)
{
	static const size	auiPackages[] = { 3, 4, 5, 6, 8, 9, 14, 16, 20, 24, 28, 32, 44, 48, 54 };
	size				uiPins;
	size				i;
	size				j;

	for (i = 0; i < NumPartPinouts(); i++)
	{
		AssertPinoutOf(GetPartPinout(i)->szPart, GetPartPinout(i)->szPart);
		uiPins = GetPartPinout(i)->NumPins();
		for (j = 0; (j < sizeof(auiPackages) / sizeof(size)) && (auiPackages[j] != uiPins); j++)
		{
		}
		AssertTrue(j < sizeof(auiPackages) / sizeof(size));
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void TestPartPinouts(void)
{
	BeginTests();

	TestPartPinoutsFind();
	TestPartPinoutsPins();
	TestPartPinoutsCounts();

	TestStatistics();
}

