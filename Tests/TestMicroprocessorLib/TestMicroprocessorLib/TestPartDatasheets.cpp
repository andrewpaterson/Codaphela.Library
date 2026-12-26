#include "BaseLib/Chars.h"
#include "MicroprocessorLib/PartDatasheets.h"
#include "TestLib/Assert.h"


//////////////////////////////////////////////////////////////////////////
//
// The row the part is found by, "" if there's none.
//
//////////////////////////////////////////////////////////////////////////
static void AssertDatasheetOf(const char* szPart, const char* szPartNumber)
{
	const SPartDatasheet*	psDatasheet;

	psDatasheet = FindPartDatasheet(szPartNumber);
	AssertString(szPart, (psDatasheet != NULL) ? psDatasheet->szPart : "");
}


//////////////////////////////////////////////////////////////////////////
//
// A part is found by its number's start: with its package where the packages
// differ, and not as one whose number is the start of its.
//
//////////////////////////////////////////////////////////////////////////
static void TestPartDatasheetsFind(void)
{
	AssertDatasheetOf("74LVC02A", "74LVC02APW,118");
	AssertDatasheetOf("74LVC163", "74LVC163PW,118");
	AssertDatasheetOf("74LVC16373A", "74LVC16373ADL,118");
	AssertDatasheetOf("", "74LVC16399ADL");
	AssertDatasheetOf("74LVC1G17", "74LVC1G17GV,125");
	AssertDatasheetOf("74LVC1G157", "74LVC1G157GV,125");
	AssertDatasheetOf("SST39VF010-70-4I-NH", "SST39VF010-70-4I-NHE");
	AssertDatasheetOf("SST39VF010-70-4I-WH", "SST39VF010-70-4I-WHE");
	AssertDatasheetOf("74LVC1G11", "74LVC1G11GW-Q100H");
	AssertDatasheetOf("AP63301", "AP63301WU-7");
	AssertDatasheetOf("", "74LVC1G386GW");
	AssertDatasheetOf("", "");
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void TestPartDatasheetsPins(void)
{
	const SPartDatasheet*	psDatasheet;
	CChars				szPin;

	psDatasheet = FindPartDatasheet("74LVC02APW,118");
	AssertString("74LVC02", psDatasheet->szDatasheet);
	AssertSize(14, psDatasheet->NumPins());
	AssertTrue(psDatasheet->GetPin("1", &szPin));
	AssertString("1Y", szPin.Text());
	szPin.Kill();
	AssertTrue(psDatasheet->GetPin("14", &szPin));
	AssertString("VCC", szPin.Text());
	szPin.Kill();
	AssertFalse(psDatasheet->GetPin("15", &szPin));
	AssertFalse(psDatasheet->GetPin("0", &szPin));
	AssertFalse(psDatasheet->GetPin("CD1", &szPin));

	psDatasheet = FindPartDatasheet("74LVC74APW,118");
	AssertTrue(psDatasheet->HasPin("1Q"));
	AssertTrue(psDatasheet->HasPin("~1Q"));
	AssertFalse(psDatasheet->HasPin("~1D"));
	AssertFalse(psDatasheet->HasPin("1"));
	psDatasheet = FindPartDatasheet("SN74LVC2T45DCTR");
	AssertTrue(psDatasheet->GetPin("2", &szPin));
	AssertString("A1|A0", szPin.Text());
	szPin.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A flash's high at its input is 0.7 of its supply, and an SRAM's is 2V at any.
//
//////////////////////////////////////////////////////////////////////////
static void TestPartDatasheetsVoltages(void)
{
	const SPartVoltages*	psVoltages;

	psVoltages = &FindPartDatasheet("SST39VF010-70-4I-NHE")->sVoltages;
	AssertFloat(2.7f, psVoltages->fSupplyLeast, 3);
	AssertFloat(3.6f, psVoltages->fSupplyMost, 3);
	AssertFloat(2.31f, psVoltages->GetInputHigh(3.3f), 3);
	AssertFloat(3.102f, psVoltages->GetOutputHigh(3.3f), 3);
	psVoltages = &FindPartDatasheet("IS61WV5128FBLL-10TLI")->sVoltages;
	AssertFloat(2.0f, psVoltages->GetInputHigh(3.3f), 3);
	psVoltages = &FindPartDatasheet("74LVC4245APW,118")->sVoltages;
	AssertFloat(5.5f, psVoltages->fSupplyMost, 3);
	AssertFloat(3.6f, psVoltages->fOtherSupplyMost, 3);
	AssertFloat(0.0f, psVoltages->GetInputHigh(3.3f), 3);
}


//////////////////////////////////////////////////////////////////////////
//
// No row has a pin too many or too few: each has the pins its package has.
//
//////////////////////////////////////////////////////////////////////////
static void TestPartDatasheetsCounts(void)
{
	static const size	auiPackages[] = { 3, 4, 5, 6, 8, 9, 14, 15, 16, 20, 24, 28, 32, 44, 48, 54 };
	size				uiPins;
	size				i;
	size				j;

	for (i = 0; i < NumPartDatasheets(); i++)
	{
		AssertDatasheetOf(GetPartDatasheet(i)->szPart, GetPartDatasheet(i)->szPart);
		uiPins = GetPartDatasheet(i)->NumPins();
		for (j = 0; (j < sizeof(auiPackages) / sizeof(size)) && (auiPackages[j] != uiPins); j++)
		{
		}
		AssertTrue(j < sizeof(auiPackages) / sizeof(size));
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestPartDatasheets(void)
{
	BeginTests();

	TestPartDatasheetsFind();
	TestPartDatasheetsPins();
	TestPartDatasheetsVoltages();
	TestPartDatasheetsCounts();

	TestStatistics();
}

