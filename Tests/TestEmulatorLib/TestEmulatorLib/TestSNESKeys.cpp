#include "BaseLib/Chars.h"
#include "BaseLib/FileUtil.h"
#include "EmulatorLib/SNESKeys.h"
#include "TestLib/Assert.h"


#define TEST_SNES_KEYS_FILE		"Output/SNESKeys.xml"


//A computer's controller ports that remember what they were given.
class CTestControllers : public CSNESControllers
{
public:
	uint16	mauiButtons[SNES_CONTROLLERS];
	CChars	maszKeys[SNES_CONTROLLERS];

	void Init(const char* szFirst, const char* szSecond)
	{
		mauiButtons[0] = 0;
		mauiButtons[1] = 0;
		maszKeys[0].Init(szFirst);
		maszKeys[1].Init(szSecond);
	}

	void Kill(void)
	{
		maszKeys[0].Kill();
		maszKeys[1].Kill();
	}

	void SetButtons(int iController, uint16 uiButtons) override { mauiButtons[iController] = uiButtons; }
	void SetKeys(int iController, const char* szKeys) override { maszKeys[iController].Set(szKeys); }
	const char* GetKeys(int iController) override { return maszKeys[iController].Text(); }
};


//////////////////////////////////////////////////////////////////////////
//
// A key presses its button on each controller whose mapping has it.
//
//////////////////////////////////////////////////////////////////////////
void TestSNESKeysButtons(void)
{
	CSNESKeys			cKeys;
	CTestControllers	cControllers;

	cKeys.Init();
	AssertSize(4, cKeys.NumMappings());
	AssertFalse(cKeys.HasControllers());
	AssertFalse(cKeys.Key("Z", true));

	cControllers.Init("Arrows", "Gone");
	cKeys.Attach(&cControllers);
	AssertTrue(cKeys.HasControllers());
	AssertString("Arrows", cKeys.GetName(cKeys.GetController(0)));
	AssertSize(SNES_KEYS_NONE, cKeys.GetController(1));

	AssertTrue(cKeys.Key("Z", true));
	AssertTrue(cKeys.Key("Cursor Left", true));
	AssertFalse(cKeys.Key("P", true));
	AssertIntHex(SNES_B | SNES_LEFT, cControllers.mauiButtons[0]);
	AssertIntHex(0, cControllers.mauiButtons[1]);
	AssertTrue(cKeys.Key("Z", false));
	AssertIntHex(SNES_LEFT, cControllers.mauiButtons[0]);

	//WASD's A key is Left; Arrows' is Y: both controllers have it.
	cKeys.SetController(1, cKeys.FindMapping("WASD"));
	AssertString("WASD", cControllers.GetKeys(1));
	AssertTrue(cKeys.Key("A", true));
	AssertIntHex(SNES_LEFT | SNES_Y, cControllers.mauiButtons[0]);
	AssertIntHex(SNES_LEFT, cControllers.mauiButtons[1]);

	//Another mapping starts with nothing pressed.
	cKeys.SetController(0, SNES_KEYS_NONE);
	AssertIntHex(0, cControllers.mauiButtons[0]);
	AssertString("", cControllers.GetKeys(0));
	cKeys.Kill();
	cControllers.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A mapping added and one changed are read back from the file, and the
// controllers keep theirs by name.
//
//////////////////////////////////////////////////////////////////////////
void TestSNESKeysFile(void)
{
	CSNESKeys			cKeys;
	CSNESKeys			cRead;
	CTestControllers	cControllers;
	const char*			aszKeys[SNES_KEYS_BUTTONS] = { "1", "2", NULL, "", "Cursor Up", "3", "4", "5", "6", "7", "8", "9" };
	size				uiMine;

	cKeys.Init();
	uiMine = cKeys.SetMapping("Mine", aszKeys);
	AssertSize(4, uiMine);
	AssertSize(SNES_KEYS_NONE, cKeys.SetMapping("", aszKeys));
	AssertSize(SNES_KEYS_NONE, cKeys.SetMapping(cKeys.GetName(SNES_KEYS_NONE), aszKeys));
	AssertSize(cKeys.FindMapping("Numpad"), cKeys.SetMapping("Numpad", aszKeys));
	AssertTrue(cKeys.Save(TEST_SNES_KEYS_FILE));

	cRead.Init();
	AssertFalse(cRead.Load("Output/NotThere.xml"));
	AssertSize(4, cRead.NumMappings());
	cControllers.Init("WASD", "");
	cRead.Attach(&cControllers);
	AssertTrue(cRead.Load(TEST_SNES_KEYS_FILE));
	AssertSize(5, cRead.NumMappings());
	AssertString("WASD", cRead.GetName(cRead.GetController(0)));
	AssertString("Mine", cRead.GetName(4));
	AssertString("1", cRead.GetKey(4, 0));
	AssertString("", cRead.GetKey(4, 2));
	AssertString("", cRead.GetKey(4, 3));
	AssertString("9", cRead.GetKey(4, 11));
	AssertString("Cursor Up", cRead.GetKey(cRead.FindMapping("Numpad"), 4));
	AssertInt(11, CSNESKeys::FindButton("R"));
	AssertInt(-1, CSNESKeys::FindButton("Z"));
	cRead.Kill();
	cKeys.Kill();
	cControllers.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestSNESKeys(void)
{
	BeginTests();

	TestSNESKeysButtons();
	TestSNESKeysFile();

	TestStatistics();
}
