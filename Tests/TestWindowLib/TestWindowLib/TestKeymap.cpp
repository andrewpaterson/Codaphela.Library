#include "BaseLib/GlobalMemory.h"
#include "BaseLib/FileUtil.h"
#include "BaseLib/TextFile.h"
#include "BaseLib/GlobalMemoryAllocator.h"
#include "StandardLib/Objects.h"
#include "StandardLib/ClassDefines.h"
#include "InputLib/Input.h"
#include "WindowLib/Window.h"
#include "WindowLib/Component.h"
#include "WindowLib/GridContainer.h"
#include "WindowLib/ClearCanvasDraw.h"
#include "WindowLib/ComponentInput.h"
#include "WindowLib/CommandSet.h"
#include "WindowLib/EditCommands.h"
#include "WindowLib/KeyCaptureField.h"
#include "WindowLib/KeyGiver.h"
#include "WindowLib/KeymapPage.h"
#include "WindowLib/JewelTheme.h"
#include "WindowLib/JewelColours.h"
#include "WinRefLib/WinRefWindowFactory.h"
#include "TestLib/Assert.h"
#include "TickTestRefWindow.h"
#include "TestWindow.h"
#include "DataTestRefWindow.h"
#include "ScriptFramesTick.h"
#include "TestMenu.h"


#define AssertLog(e)	AssertString(e, szLog.Text()); szLog.Clear()
#define TEST_KEYMAP_DIRECTORY	"Output" _FS_ "Keymap"
#define TEST_KEYMAP_FILE		"Output" _FS_ "Keymap" _FS_ "Keymap.xml"


struct SKeymapTestCommand
{
	EComponentInputCommand	eCommand;
	const char*				szName;
};


static SKeymapTestCommand	gasKeymapTestCommands[] =
{
	{ CIC_Up, "Up" }, { CIC_Enter, "Enter" }, { CIC_Space, "Space" }, { CIC_Tab, "Tab" }, { CIC_Copy, "Copy" }, { CIC_Cut, "Cut" }, { CIC_Paste, "Paste" },
	{ CIC_Undo, "Undo" }, { CIC_Redo, "Redo" }, { CIC_SelectAll, "SelectAll" }, { CIC_ExtendSelection, "ExtendSelection" }, { CIC_Duplicate, "Duplicate" },
	{ CIC_ClearSelection, "Escape" }, { CIC_NextDifference, "NextDifference" }, { CIC_CloseDocument, "CloseDocument" }, { CIC_JumpToSource, "JumpToSource" },
	{ CIC_ContextMenu, "ContextMenu" },
	{ CIC_Include, "Include" },
	{ CIC_AcceptLeftChange, "AcceptLeftChange" }, { CIC_AcceptRightChange, "AcceptRightChange" },
	{ CIC_IgnoreLeftChange, "IgnoreLeftChange" }, { CIC_IgnoreRightChange, "IgnoreRightChange" },
};


//Logs the commands and characters it is given, and the context the last command's keys were bound in.  Its keys are
//read in the Editor context, or the context it's given, and it takes typing or doesn't.
class CKeymapTestComponent : public CComponent
{
CONSTRUCTABLE(CKeymapTestComponent);
DESTRUCTABLE(CKeymapTestComponent);
public:
	CChars*		mpszLog;
	bool		mbEditor;
	char*		mszContext;
	bool		mbTakesTyping;
	char*		mszLastContext;

public:
	void Init(Ptr<CWindow> pWindow, CChars* pszLog, bool bEditor)
	{
		size	i;

		PreInit();
		CComponent::Init(pWindow);
		mpszLog = pszLog;
		mbEditor = bEditor;
		mszContext = NULL;
		mbTakesTyping = false;
		mszLastContext = NULL;
		SetCanGetFocus(true);
		for (i = 0; i < sizeof(gasKeymapTestCommands) / sizeof(gasKeymapTestCommands[0]); i++)
		{
			AddInputAction(gasKeymapTestCommands[i].eCommand, this, &CKeymapTestComponent::CommandAction);
		}
		AddInputAction(IAF_Printable, NULL, this, &CKeymapTestComponent::PrintableAction);
		PostInit();
	}

	void Class(void) override
	{
		CComponent::Class();
		U_Pointer(mpszLog);
		U_Bool(mbEditor);
		U_Pointer(mszContext);
		U_Bool(mbTakesTyping);
		U_Pointer(mszLastContext);
	}

	const char* GetKeyContext(void) override { return mbEditor ? COMPONENT_INPUT_EDITOR_CONTEXT : mszContext; }
	bool TakesTyping(void) override { return mbTakesTyping; }

	void CommandAction(SComponentInputEvent* psEvent)
	{
		size	i;

		mszLastContext = (char*)psEvent->szContext;
		for (i = 0; i < sizeof(gasKeymapTestCommands) / sizeof(gasKeymapTestCommands[0]); i++)
		{
			if (gasKeymapTestCommands[i].eCommand == psEvent->eCommand)
			{
				mpszLog->Append(gasKeymapTestCommands[i].szName);
				mpszLog->Append(';');
			}
		}
	}

	void PrintableAction(SComponentInputEvent* psEvent)
	{
		mpszLog->Append(psEvent->cPrintable);
		mpszLog->Append(';');
	}
};


//A keyboard with the keys these tests use, and a mouse with three buttons (added to a component input by a test that
//wants it).
class CKeymapTestDevices
{
public:
	CInput*					mpcInput;  //Held by the root from Init to Kill.
	CProgramDeviceDetail*	mpcKeyboard;
	CProgramDeviceDetail*	mpcMouse;
	CProgramDeviceDetail*	mpcGamepad;
	CComponentInput*		mpcComponentInput;

	void Init(void)
	{
		CProgramInput*	pcProgram;
		Ptr<CInput>		pInput;

		mpcComponentInput = NULL;
		pInput = OTMallocHeldByRoot<CInput>((CNativeInput*)NULL);
		mpcInput = &pInput;
		pcProgram = mpcInput->GetProgramInput();
		pcProgram->AddDetail("Programmatic: Keyboard", "Test Keyboard");
		pcProgram->AddDetail("Programmatic: Mouse", "Test Mouse");
		pcProgram->AddDetail("Programmatic: Gamepad", "Test Gamepad");
		mpcKeyboard = pcProgram->macPDeviceDetails.Get(0);
		mpcMouse = pcProgram->macPDeviceDetails.Get(1);
		mpcGamepad = pcProgram->macPDeviceDetails.Get(2);
		mpcKeyboard->AddSource("Left Shift");
		mpcKeyboard->AddSource("Right Shift");
		mpcKeyboard->AddSource("Left Control");
		mpcKeyboard->AddSource("Right Control");
		mpcKeyboard->AddSource("Left Alt");
		mpcKeyboard->AddSource("Right Alt");
		mpcKeyboard->AddSource("A");
		mpcKeyboard->AddSource("C");
		mpcKeyboard->AddSource("D");
		mpcKeyboard->AddSource("Q");
		mpcKeyboard->AddSource("R");
		mpcKeyboard->AddSource("W");
		mpcKeyboard->AddSource("X");
		mpcKeyboard->AddSource("Z");
		mpcKeyboard->AddSource("Cursor Up");
		mpcKeyboard->AddSource("Enter");
		mpcKeyboard->AddSource("Space");
		mpcKeyboard->AddSource("Tab");
		mpcKeyboard->AddSource("Escape");
		mpcKeyboard->AddSource("Insert");
		mpcKeyboard->AddSource("Delete");
		mpcKeyboard->AddSource("Num Lock");
		mpcKeyboard->AddSource("Numpad 8");
		mpcKeyboard->AddSource("Numpad 0");
		mpcKeyboard->AddSource("F1");
		mpcKeyboard->AddSource("F4");
		mpcKeyboard->AddSource("F5");
		mpcKeyboard->AddSource("F6");
		mpcKeyboard->AddSource("F7");
		mpcMouse->AddSource("Button 1");
		mpcMouse->AddSource("Button 2");
		mpcMouse->AddSource("Button 3");
		mpcGamepad->AddSource("Gamepad A");
		mpcGamepad->AddSource("Gamepad B");
		mpcGamepad->AddSource("Gamepad Left Stick Up");
		mpcInput->AddProgramInput();
	}

	void Kill(void)
	{
		ORoot()->Remove(mpcInput);
		mpcInput = NULL;
	}

	CInputDevice* GetKeyboard(void) { return mpcInput->GetDevices()->GetDevice(mpcKeyboard->miUniqueID); }
	CInputDevice* GetMouse(void) { return mpcInput->GetDevices()->GetDevice(mpcMouse->miUniqueID); }
	CInputDevice* GetGamepad(void) { return mpcInput->GetDevices()->GetDevice(mpcGamepad->miUniqueID); }
	void Gamepad(char* szSource, float fValue) { mpcGamepad->AddEvent(szSource, fValue); mpcComponentInput->Update(); }
	void MousePress(char* szButton) { mpcMouse->AddEvent(szButton, 1.0f); mpcComponentInput->Update(); }
	void MouseRelease(char* szButton) { mpcMouse->AddEvent(szButton, 0.0f); mpcComponentInput->Update(); }
	void MouseTap(char* szButton) { MousePress(szButton); MouseRelease(szButton); }
	void Press(char* szKey) { mpcKeyboard->AddEvent(szKey, 1.0f); mpcComponentInput->Update(); }
	void Release(char* szKey) { mpcKeyboard->AddEvent(szKey, 0.0f); mpcComponentInput->Update(); }
	void Tap(char* szKey) { Press(szKey); Release(szKey); }
	void Control(char* szKey) { Press("Left Control"); Tap(szKey); Release("Left Control"); }
	void Shift(char* szKey) { Press("Left Shift"); Tap(szKey); Release("Left Shift"); }
	void ControlShift(char* szKey) { Press("Left Control"); Press("Left Shift"); Tap(szKey); Release("Left Shift"); Release("Left Control"); }
};


//A window with an editor on the left and a component that isn't one on the right, and a keyboard.
class CKeymapTestWindow
{
public:
	Ptr<CWinRefWindowFactory>	pNativeFactory;
	Ptr<CWindow>				pWindow;
	Ptr<CTickTestRefWindow>		pTick;
	SDataTestRefWindow			cData;
	Ptr<CGridContainer>			pGrid;
	Ptr<CKeymapTestComponent>	pEditor;
	Ptr<CKeymapTestComponent>	pField;
	CKeymapTestDevices			cDevices;
	Ptr<CWindowInputSource>		pInputSource;
	CComponentInput				cInput;

	void Init(CChars* pszLog)
	{
		pNativeFactory = OTMalloc<CWinRefWindowFactory>(&gcMemoryAllocator, 64, 32, (char*)NULL);
		pTick = OTMalloc<CTickTestRefWindow>(&cData, 1);
		Init(pszLog, pTick);
	}

	//The factory is initialised already, and the window ticks with pWindowTick.
	void Init(CChars* pszLog, Ptr<CWindowTick> pWindowTick)
	{
		CPointer	pNull;

		pWindow = OTMallocHeldByRoot<CWindow>("Keymap Window", &pNativeFactory, pWindowTick, pNull, CFT_RGB, CCO_RGB, CRGB_24bit, ARGB_None);
		pGrid = OTMalloc<CGridContainer>(pWindow);
		pWindow->SetContainer(pGrid);
		pEditor = OTMalloc<CKeymapTestComponent>(pWindow, pszLog, true);
		pField = OTMalloc<CKeymapTestComponent>(pWindow, pszLog, false);
		AssertTrue(pGrid->AddComponent(pEditor, 0, 0, 1, 1, 1, 1));
		AssertTrue(pGrid->AddComponent(pField, 1, 0, 1, 1, 1, 1));
		pWindow->Layout();

		cDevices.Init();
		pInputSource = OTMalloc<CWindowInputSource>(Ptr<CInput>(cDevices.mpcInput));
		cInput.Init(&pInputSource, &pWindow);
		cDevices.mpcComponentInput = &cInput;
		AssertTrue(cInput.AddKeyboard(cDevices.GetKeyboard()));
		pWindow->SetComponentInput(&cInput);
	}

	void Kill(void)
	{
		pWindow->SetComponentInput(NULL);
		cInput.Kill();
		pInputSource = NULL;
		cDevices.Kill();
		ORoot()->Remove(pWindow);
		pWindow = NULL;
		pTick = NULL;
		pGrid = NULL;
		pEditor = NULL;
		pField = NULL;
		pNativeFactory = NULL;
		AssertSize(0, gcObjects.NumFreeObjects());
		AssertTrue(ORoot()->RemoveAll());
		AssertSize(2, gcObjects.NumMemoryIndexes());
	}

	void FocusEditor(void) { pWindow->GetFocus()->SetFocus(pEditor); }
	void FocusField(void) { pWindow->GetFocus()->SetFocus(pField); }
};


//Counts the commands run, by the command's name, and held commands' keys going down and up.
class CKeymapTestCommands
{
public:
	CChars*		mpszLog;
	bool		mbEnabled;

	void Run(CCommand* pcCommand)
	{
		mpszLog->Append(pcCommand->GetName());
		mpszLog->Append(';');
	}

	void Held(CCommand* pcCommand, bool bDown)
	{
		mpszLog->Append(pcCommand->GetName());
		mpszLog->Append(bDown ? "(down);" : "(up);");
	}

	//With how far its keys are pushed, in hundredths.
	//noinspection DuplicatedCode: four lines of a test's commands, which log what they are told; the gamepad test's are its own class.
	void HeldValue(CCommand* pcCommand, bool bDown)
	{
		mpszLog->Append(pcCommand->GetName());
		mpszLog->Append(bDown ? "(down " : "(up ");
		mpszLog->Append((int)(pcCommand->GetValue() * 100.0f + 0.5f));
		mpszLog->Append(");");
	}

	bool IsEnabled(void) { return mbEnabled; }
};


//////////////////////////////////////////////////////////////////////////
//
// Contexts: one is added inside the global keys or another, not inside
// one that isn't there; keys are bound in one that is, and in one that
// isn't a typing context a key that types isn't.  A command's event says
// the context its keys were bound in, and a standard key's none.
//
//////////////////////////////////////////////////////////////////////////
void TestKeymapContexts(void)
{
	CChars				szLog;
	CKeymapTestWindow	cTest;
	SLogConfig			sLogConfig;

	szLog.Init();
	cTest.Init(&szLog);

	AssertTrue(cTest.cInput.HasContext(COMPONENT_INPUT_GLOBAL_CONTEXT));
	AssertTrue(cTest.cInput.HasContext(NULL));
	AssertTrue(cTest.cInput.HasContext(COMPONENT_INPUT_EDITOR_CONTEXT));
	AssertTrue(cTest.cInput.AddContext("Outer", NULL, false));
	AssertTrue(cTest.cInput.AddContext("Inner", "Outer", true));
	AssertTrue(cTest.cInput.HasContext("Inner"));

	sLogConfig = gcLogger.SetSilent();
	AssertFalse(cTest.cInput.AddContext("Lost", "Nowhere", false));
	AssertFalse(cTest.cInput.BindKeys("F5", CIC_Copy, "Nowhere"));
	AssertFalse(cTest.cInput.BindKeys("A", CIC_Copy, "Outer"));
	AssertFalse(cTest.cInput.BindKeys("Shift+A", CIC_Copy, "Outer"));
	AssertFalse(cTest.cInput.BindKeys("A", CIC_Copy, COMPONENT_INPUT_EDITOR_CONTEXT));
	gcLogger.SetConfig(&sLogConfig);
	AssertFalse(cTest.cInput.HasContext("Lost"));
	AssertFalse(cTest.cInput.IsBound("A", "Outer"));

	AssertTrue(cTest.cInput.BindKeys("A", CIC_Copy, "Inner"));
	AssertTrue(cTest.cInput.BindKeys("Shift+A", CIC_Paste, "Inner"));
	AssertTrue(cTest.cInput.BindKeys("F5", CIC_Copy, "Outer"));
	AssertTrue(cTest.cInput.IsBound("A", "Inner"));
	AssertTrue(cTest.cInput.IsBound("Shift+A", "Inner"));
	AssertTrue(cTest.cInput.IsBound("F5", "Outer"));
	AssertFalse(cTest.cInput.IsBound("F5", "Inner"));
	AssertFalse(cTest.cInput.IsBound("F5"));

	//Keys bound in a context mean nothing elsewhere: the field still types A and a, and F5 does nothing.
	cTest.FocusField();
	cTest.cDevices.Tap("A");
	cTest.cDevices.Shift("A");
	cTest.cDevices.Tap("F5");
	AssertLog("a;A;");

	//The editor's keys say which context they're from; a standard key's say none.
	AssertTrue(cTest.cInput.BindKeys("F6", CIC_Up, COMPONENT_INPUT_EDITOR_CONTEXT));
	cTest.FocusEditor();
	cTest.cDevices.Tap("F6");
	AssertLog("Up;");
	AssertString(COMPONENT_INPUT_EDITOR_CONTEXT, cTest.pEditor->mszLastContext);
	cTest.FocusField();
	cTest.cDevices.Control("C");
	AssertLog("Copy;");
	AssertNull(cTest.pField->mszLastContext);

	AssertTrue(cTest.cInput.UnbindKeys("A", "Inner"));
	AssertFalse(cTest.cInput.UnbindKeys("A", "Inner"));
	AssertFalse(cTest.cInput.IsBound("A", "Inner"));

	cTest.Kill();
	szLog.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A component's keys are read in its context, falling back to the
// contexts around it, the innermost binding winning.  In a typing context
// a bound key that types (with shift too) gives its command and an
// unbound one types.  Over a component in a typing context its keys are
// read, for it, wherever the focus is, unless the focussed component
// takes typing.
//
//////////////////////////////////////////////////////////////////////////
void TestKeymapContextFocus(void)
{
	CChars				szLog;
	CKeymapTestWindow	cTest;

	szLog.Init();
	cTest.Init(&szLog);
	AssertTrue(cTest.cInput.AddContext("Outer", NULL, false));
	AssertTrue(cTest.cInput.AddContext("Inner", "Outer", true));
	cTest.pField->mszContext = "Inner";
	cTest.FocusField();

	//Outer's key, from Inner, then Inner's own on the same key.
	AssertTrue(cTest.cInput.BindKeys("F5", CIC_Copy, "Outer"));
	cTest.cDevices.Tap("F5");
	AssertLog("Copy;");
	AssertString("Outer", cTest.pField->mszLastContext);
	AssertTrue(cTest.cInput.BindKeys("F5", CIC_Paste, "Inner"));
	cTest.cDevices.Tap("F5");
	AssertLog("Paste;");
	AssertString("Inner", cTest.pField->mszLastContext);

	//Bare keys in a typing context; one that isn't bound types.
	AssertTrue(cTest.cInput.BindKeys("A", CIC_Cut, "Inner"));
	AssertTrue(cTest.cInput.BindKeys("Shift+A", CIC_Duplicate, "Inner"));
	cTest.cDevices.Tap("A");
	cTest.cDevices.Shift("A");
	cTest.cDevices.Tap("C");
	AssertLog("Cut;Duplicate;c;");

	//Over the field, with the editor focussed: the field's keys, for the field.
	cTest.FocusEditor();
	cTest.pField->mszLastContext = NULL;
	cTest.pWindow->PointerMoved(48, 16);
	cTest.cDevices.Tap("A");
	AssertLog("Cut;");
	AssertString("Inner", cTest.pField->mszLastContext);
	AssertNull(cTest.pEditor->mszLastContext);
	cTest.cDevices.Tap("C");
	AssertLog("c;");

	//Unless the editor takes typing; or the pointer is over the editor itself.
	cTest.pEditor->mbTakesTyping = true;
	cTest.cDevices.Tap("A");
	AssertLog("a;");
	cTest.pEditor->mbTakesTyping = false;
	cTest.pWindow->PointerMoved(16, 16);
	cTest.cDevices.Tap("A");
	AssertLog("a;");

	cTest.Kill();
	szLog.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A command with keys in contexts: a menu shows its Global keys, else its
// first; it's found by its keys in their context; a bare key in a typing
// context runs it there and still types elsewhere.  The keymap file says
// a key's context where it isn't the command's first, reads keys without
// one into its first, and leaves out a command whose keys aren't the
// user's.
//
//////////////////////////////////////////////////////////////////////////
void TestKeymapCommandContexts(void)
{
	CChars				szLog;
	CKeymapTestWindow	cTest;
	CKeymapTestCommands	cRun;
	Ptr<CCommandSet>	pCommands;
	Ptr<CCommand>		pRotate;
	Ptr<CCommand>		pPlace;
	Ptr<CCommand>		pBoard;
	CFileUtil			cFileUtil;
	CTextFile			cFile;

	szLog.Init();
	cTest.Init(&szLog);
	cRun.mpszLog = &szLog;
	cFileUtil.RemoveDir(TEST_KEYMAP_DIRECTORY);
	AssertTrue(cTest.cInput.AddContext("Circuit", NULL, true));
	cTest.pField->mszContext = "Circuit";

	pCommands = OTMalloc<CCommandSet>();
	cTest.pWindow->SetCommands(pCommands);
	pRotate = pCommands->Add("Edit.Rotate", "Rotate", NULL, Ptr<CImageCel>(), &cRun, &CKeymapTestCommands::Run);
	pRotate->AllowContext("Circuit");
	pRotate->AddDefaultKeys("A", "Circuit");
	pRotate->AddDefaultKeys("Control+Q");
	pPlace = pCommands->Add("Place.Clock", "Clock", NULL, Ptr<CImageCel>(), &cRun, &CKeymapTestCommands::Run);
	pPlace->SetContext("Circuit");
	pPlace->AddDefaultKeys("Shift+C");
	pBoard = pCommands->Add("Place.Board", "Board", NULL, Ptr<CImageCel>(), &cRun, &CKeymapTestCommands::Run);
	pBoard->SetContext("Circuit");
	pBoard->SetKeptByKeymap(false);
	AssertTrue(pCommands->BindKeys(&cTest.cInput));

	//Shown keys, and where they are.
	AssertString("Control+Q", pRotate->GetKeys());
	AssertString("Shift+C", pPlace->GetKeys());
	AssertString("Circuit", pPlace->GetKeysContext(0));
	AssertTrue(pRotate->HasKeys("A", "Circuit"));
	AssertFalse(pRotate->HasKeys("A", COMPONENT_INPUT_GLOBAL_CONTEXT));
	AssertTrue(pRotate->HasKeys("A"));
	AssertTrue(pCommands->FindKeys("A", "Circuit") == pRotate);
	AssertTrue(pCommands->FindKeys("A").IsNull());
	AssertTrue(pCommands->FindKeys("Control+Q") == pRotate);
	AssertTrue(pCommands->FindKeys("Shift+C", "Circuit") == pPlace);

	//In the circuit the bare keys run them; the global key runs Rotate anywhere; elsewhere A and C type.
	cTest.FocusField();
	cTest.cDevices.Tap("A");
	cTest.cDevices.Shift("C");
	cTest.cDevices.Control("Q");
	AssertLog("Edit.Rotate;Place.Clock;Edit.Rotate;");
	cTest.FocusEditor();
	cTest.pWindow->PointerMoved(16, 16);
	cTest.cDevices.Tap("A");
	cTest.cDevices.Shift("C");
	cTest.cDevices.Control("Q");
	AssertLog("a;C;Edit.Rotate;");

	//Written: the key in a context that isn't the command's first says so; a key in its first doesn't.
	pRotate->RemoveKeys("A", "Circuit");
	AssertTrue(pRotate->AddKeys("W", "Circuit"));
	AssertTrue(pPlace->AddKeys("X"));
	AssertTrue(pBoard->AddKeys("D"));
	AssertTrue(pCommands->WriteKeys(TEST_KEYMAP_FILE));
	cFile.Init();
	AssertTrue(cFile.Read(TEST_KEYMAP_FILE));
	AssertTrue(strstr(cFile.Text(), "<Keys Context=\"Circuit\">") != NULL);
	AssertTrue(strstr(strstr(cFile.Text(), "<Keys Context=\"Circuit\">") + strlen("<Keys Context"), "Context=") == NULL);
	AssertTrue(strstr(cFile.Text(), "Place.Board") == NULL);
	cFile.Kill();

	//Read back, each key in its context; a project's command keeps what it has.
	pCommands->ResetKeys();
	AssertTrue(pCommands->ReadKeys(TEST_KEYMAP_FILE));
	AssertTrue(pRotate->HasKeys("W", "Circuit"));
	AssertTrue(pRotate->HasKeys("Control+Q", COMPONENT_INPUT_GLOBAL_CONTEXT));
	AssertFalse(pRotate->HasKeys("A"));
	AssertTrue(pPlace->HasKeys("X", "Circuit"));
	AssertSize(0, pBoard->NumKeys());
	AssertTrue(pBoard->AddKeys("D"));

	//A file written before contexts: keys without one are in the command's first context; a project's command's are ignored.
	cFile.Init("<Keymap><Command Name=\"Place.Clock\"><Keys>F5</Keys></Command><Command Name=\"Place.Board\"><Keys>F6</Keys></Command></Keymap>\n");
	AssertTrue(cFile.Write(TEST_KEYMAP_FILE));
	cFile.Kill();
	AssertTrue(pCommands->ReadKeys(TEST_KEYMAP_FILE));
	AssertTrue(pPlace->HasKeys("F5", "Circuit"));
	AssertTrue(pBoard->HasKeys("D", "Circuit"));
	AssertFalse(pBoard->HasKeys("F6"));

	cTest.pWindow->SetCommands(NULL);
	pCommands = NULL;
	pRotate = NULL;
	pPlace = NULL;
	pBoard = NULL;
	cFileUtil.RemoveDir(TEST_KEYMAP_DIRECTORY);
	cTest.Kill();
	szLog.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Keys given to a command through a key giver: refused for a context it
// can't have, keys it has, keys that type outside a typing context, and
// keys dialogs need; moved from another command in the same context
// unless the answer is cancel; shadowing a Global command's keys in
// another context, or shadowed by another context's, which are said but
// allowed.
//
//////////////////////////////////////////////////////////////////////////
void TestKeymapGiver(void)
{
	CChars				szLog;
	CChars				szMessage;
	CKeymapTestWindow	cTest;
	CKeymapTestCommands	cRun;
	Ptr<CCommandSet>	pCommands;
	Ptr<CCommand>		pOpen;
	Ptr<CCommand>		pAnd;
	Ptr<CCommand>		pOr;
	CCommandSetKeys		cKeys;
	CKeyGiver			cGiver;
	size				uiOpen;
	size				uiAnd;
	size				uiOr;

	szLog.Init();
	szMessage.Init();
	cTest.Init(&szLog);
	AssertTrue(cTest.cInput.AddContext("Circuit", NULL, true));

	pCommands = OTMalloc<CCommandSet>();
	pOpen = pCommands->Add("File.Open", "Open Project", NULL, Ptr<CImageCel>(), &cRun, &CKeymapTestCommands::Run);
	pOpen->AddDefaultKeys("Control+Alt+A");
	pAnd = pCommands->Add("Place.AndGate", "AND Gate", NULL, Ptr<CImageCel>(), &cRun, &CKeymapTestCommands::Run);
	pAnd->SetContext("Circuit");
	pAnd->AllowContext(COMPONENT_INPUT_GLOBAL_CONTEXT);
	pAnd->AddDefaultKeys("Shift+A");
	pOr = pCommands->Add("Place.OrGate", "OR Gate", NULL, Ptr<CImageCel>(), &cRun, &CKeymapTestCommands::Run);
	pOr->SetContext("Circuit");
	pOr->AddDefaultKeys("Shift+O");
	cKeys.Init(&pCommands);
	cGiver.Init(&cKeys, &cTest.cInput);
	uiOpen = cKeys.Find(&pOpen);
	uiAnd = cKeys.Find(&pAnd);
	uiOr = cKeys.Find(&pOr);
	AssertSize(0, uiOpen);
	AssertSize(2, uiOr);
	AssertSize(ARRAY_ELEMENT_NOT_FOUND, cKeys.Find(NULL));

	//Refused.
	AssertFalse(cGiver.Give(uiOr, "Circuit", "", &szMessage));
	AssertString("Press the keys.", szMessage.Text());
	AssertFalse(cGiver.Give(uiOr, COMPONENT_INPUT_GLOBAL_CONTEXT, "Control+Alt+O", &szMessage));
	AssertString("Ctrl+Alt+O can't be its shortcut.", szMessage.Text());
	AssertFalse(cGiver.Give(uiOpen, "Circuit", "F7", &szMessage));
	AssertString("F7 can't be its shortcut over the Circuit.", szMessage.Text());
	AssertFalse(cGiver.Give(uiOr, "Circuit", "Shift+O", &szMessage));
	AssertString("Shift+O is already its shortcut.", szMessage.Text());
	AssertFalse(cGiver.Give(uiAnd, COMPONENT_INPUT_GLOBAL_CONTEXT, "Q", &szMessage));
	AssertString("Q types a character: add Ctrl or Alt.", szMessage.Text());
	AssertFalse(cGiver.Give(uiOpen, COMPONENT_INPUT_GLOBAL_CONTEXT, "Control+C", &szMessage));
	AssertString("Ctrl+C is needed by dialogs and text fields.", szMessage.Text());

	//Free, and bare keys over a typing context.
	AssertTrue(cGiver.Describe(uiOr, "Circuit", "Q", &szMessage));
	AssertString("Q is free.", szMessage.Text());
	AssertTrue(cGiver.Give(uiOr, "Circuit", "Q", &szMessage));
	AssertTrue(pOr->HasKeys("Q", "Circuit"));

	//Moved, unless cancelled; with no dialog it gives.
	AssertTrue(cGiver.Describe(uiAnd, "Circuit", "Shift+O", &szMessage));
	AssertString("Shift+O moves here from OR Gate.", szMessage.Text());
	cGiver.SetAnswer(KGA_Cancel);
	AssertFalse(cGiver.Give(uiAnd, "Circuit", "Shift+O", &szMessage));
	AssertString("Kept Shift+O on OR Gate.", szMessage.Text());
	AssertTrue(pOr->HasKeys("Shift+O", "Circuit"));
	AssertFalse(pAnd->HasKeys("Shift+O"));
	cGiver.SetAnswer(KGA_Ask);
	AssertTrue(cGiver.Give(uiAnd, "Circuit", "Shift+O", &szMessage));
	AssertTrue(pAnd->HasKeys("Shift+O", "Circuit"));
	AssertFalse(pOr->HasKeys("Shift+O"));

	//Shadowing: the Global key stays where it is.
	AssertTrue(cGiver.Give(uiOr, "Circuit", "Control+Alt+A", &szMessage));
	AssertString("Ctrl+Alt+A is free.  It shadows Open Project there.", szMessage.Text());
	AssertTrue(pOr->HasKeys("Control+Alt+A", "Circuit"));
	AssertTrue(pOpen->HasKeys("Control+Alt+A", COMPONENT_INPUT_GLOBAL_CONTEXT));

	//The same keys in another context don't clash.
	AssertTrue(cGiver.Give(uiAnd, COMPONENT_INPUT_GLOBAL_CONTEXT, "Control+Alt+N", &szMessage));
	AssertString("Ctrl+Alt+N is free.", szMessage.Text());
	AssertTrue(cGiver.Give(uiOr, "Circuit", "Control+Alt+N", &szMessage));
	AssertString("Ctrl+Alt+N is free.  It shadows AND Gate there.", szMessage.Text());

	//Global keys a command has over the circuit are shadowed there, moved or not.
	AssertTrue(cGiver.Describe(uiOpen, COMPONENT_INPUT_GLOBAL_CONTEXT, "Control+Alt+N", &szMessage));
	AssertString("Ctrl+Alt+N moves here from AND Gate.  OR Gate keeps it over the Circuit.", szMessage.Text());
	AssertTrue(cGiver.Describe(uiAnd, COMPONENT_INPUT_GLOBAL_CONTEXT, "Control+Alt+A", &szMessage));
	AssertString("Ctrl+Alt+A moves here from Open Project.  OR Gate keeps it over the Circuit.", szMessage.Text());
	AssertTrue(cGiver.Describe(uiOpen, COMPONENT_INPUT_GLOBAL_CONTEXT, "F8", &szMessage));
	AssertString("F8 is free.", szMessage.Text());

	cGiver.Kill();
	pCommands = NULL;
	pOpen = NULL;
	pAnd = NULL;
	pOr = NULL;
	cTest.Kill();
	szMessage.Kill();
	szLog.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Keys bound then unbound give what they gave before: a standard chord, a
// key with a command, a key that types, and nothing for a function key or
// a chord only the binding made.
//
//////////////////////////////////////////////////////////////////////////
void TestKeymapUnbindKeys(void)
{
	CChars				szLog;
	CChars				szShortcut;
	CKeymapTestWindow	cTest;

	szLog.Init();
	cTest.Init(&szLog);
	cTest.FocusField();

	cTest.cDevices.ControlShift("Z");
	AssertLog("Redo;");
	AssertTrue(cTest.cInput.BindKeys("Control+Shift+Z", CIC_Copy));
	cTest.cDevices.ControlShift("Z");
	AssertLog("Copy;");

	//Bound again it still remembers the first.  The modifiers can be named in any order.
	AssertTrue(cTest.cInput.BindKeys("Shift+Control+Z", CIC_Paste));
	cTest.cDevices.ControlShift("Z");
	AssertLog("Paste;");
	AssertTrue(cTest.cInput.UnbindKeys("Shift+Control+Z"));
	AssertFalse(cTest.cInput.IsBound("Control+Shift+Z"));
	cTest.cDevices.ControlShift("Z");
	AssertLog("Redo;");
	AssertFalse(cTest.cInput.UnbindKeys("Control+Shift+Z"));

	//The menus go back to the standard keys.
	szShortcut.Init();
	AssertTrue(cTest.cInput.GetShortcutText(CIC_Redo, &szShortcut));
	AssertString("Ctrl+Shift+Z", szShortcut.Text());
	szShortcut.Kill();

	//A function key does nothing again.
	AssertTrue(cTest.cInput.BindKeys("F5", CIC_Copy));
	cTest.cDevices.Tap("F5");
	AssertLog("Copy;");
	AssertTrue(cTest.cInput.UnbindKeys("F5"));
	cTest.cDevices.Tap("F5");
	AssertLog("");

	//A key with a command has it again.
	AssertTrue(cTest.cInput.BindKeys("Enter", CIC_Copy));
	cTest.cDevices.Tap("Enter");
	AssertLog("Copy;");
	AssertTrue(cTest.cInput.UnbindKeys("Enter"));
	cTest.cDevices.Tap("Enter");
	AssertLog("Enter;");

	//A key that types types again.
	AssertTrue(cTest.cInput.BindKeys("A", CIC_Copy));
	cTest.cDevices.Tap("A");
	AssertLog("Copy;");
	AssertTrue(cTest.cInput.UnbindKeys("A"));
	cTest.cDevices.Tap("A");
	AssertLog("a;");

	//A chord that wasn't there before, made while the keyboard is in use, and gone again.
	cTest.cDevices.Control("Q");
	AssertLog("");
	AssertTrue(cTest.cInput.BindKeys("Control+Q", CIC_Copy));
	cTest.cDevices.Control("Q");
	AssertLog("Copy;");
	cTest.cDevices.Press("Right Control");
	cTest.cDevices.Tap("Q");
	cTest.cDevices.Release("Right Control");
	AssertLog("Copy;");
	AssertTrue(cTest.cInput.UnbindKeys("Control+Q"));
	cTest.cDevices.Control("Q");
	AssertLog("");

	cTest.Kill();
	szLog.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A component that uses editor keys has them; one that doesn't, the
// standard ones.  Until any are bound an editor has the standard ones too.
//
//////////////////////////////////////////////////////////////////////////
void TestKeymapEditorKeys(void)
{
	CChars				szLog;
	CKeymapTestWindow	cTest;

	szLog.Init();
	cTest.Init(&szLog);

	//Standard keys until there are editor keys.
	cTest.FocusEditor();
	cTest.cDevices.Control("C");
	cTest.cDevices.Tap("Cursor Up");
	AssertLog("Copy;Up;");

	AssertTrue(cTest.cInput.BindKeys("Control+Q", CIC_Copy, COMPONENT_INPUT_EDITOR_CONTEXT));
	AssertTrue(cTest.cInput.BindKeys("F6", CIC_Up, COMPONENT_INPUT_EDITOR_CONTEXT));
	AssertTrue(cTest.cInput.BindKeys("Enter", CIC_Enter, COMPONENT_INPUT_EDITOR_CONTEXT));
	AssertTrue(cTest.cInput.BindKeys("Insert", CIC_ToggleInsert, COMPONENT_INPUT_EDITOR_CONTEXT));
	AssertTrue(cTest.cInput.IsBound("Control+Q", COMPONENT_INPUT_EDITOR_CONTEXT));
	AssertTrue(cTest.cInput.IsBound("F6", COMPONENT_INPUT_EDITOR_CONTEXT));
	AssertFalse(cTest.cInput.IsBound("Control+C", COMPONENT_INPUT_EDITOR_CONTEXT));
	AssertFalse(cTest.cInput.IsBound("F13", COMPONENT_INPUT_EDITOR_CONTEXT));

	//In the editor the bound keys work and those moved off do nothing.
	cTest.cDevices.Control("Q");
	cTest.cDevices.Tap("F6");
	cTest.cDevices.Tap("Enter");
	AssertLog("Copy;Up;Enter;");
	cTest.cDevices.Control("C");
	cTest.cDevices.Tap("Cursor Up");
	AssertLog("");

	//The other component has the standard keys, and the editor's mean nothing to it.
	cTest.FocusField();
	cTest.cDevices.Control("C");
	cTest.cDevices.Tap("Cursor Up");
	cTest.cDevices.Tap("Enter");
	AssertLog("Copy;Up;Enter;");
	cTest.cDevices.Control("Q");
	cTest.cDevices.Tap("F6");
	AssertLog("");

	//Keys that aren't an editor's are the same everywhere.
	cTest.FocusEditor();
	cTest.cDevices.Tap("F7");
	AssertLog("NextDifference;");
	AssertTrue(cTest.cInput.BindKeys("Control+D", CIC_NextDifference));
	cTest.cDevices.Control("D");
	AssertLog("NextDifference;");
	AssertTrue(cTest.cInput.UnbindKeys("Control+D"));

	//Typing and space aren't an editor's keys to move.
	cTest.cDevices.Tap("A");
	cTest.cDevices.Tap("Space");
	cTest.cDevices.Shift("Space");
	AssertLog("a;Space;Space;");

	//With num lock off a numpad key is the key it stands for.
	cTest.cDevices.Tap("Numpad 8");
	AssertLog("");
	AssertTrue(cTest.cInput.BindKeys("Cursor Up", CIC_Up, COMPONENT_INPUT_EDITOR_CONTEXT));
	cTest.cDevices.Tap("Numpad 8");
	AssertLog("Up;");
	AssertTrue(cTest.cInput.UnbindKeys("Cursor Up", COMPONENT_INPUT_EDITOR_CONTEXT));
	AssertFalse(cTest.cInput.UnbindKeys("Cursor Up", COMPONENT_INPUT_EDITOR_CONTEXT));

	cTest.Kill();
	szLog.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Insert is one of an editor's keys, and what does it can be moved (the
// insert key then does nothing there); the insert key still does it
// elsewhere, where it is Include too, and copying and pasting with it are
// chords that don't.
//
//////////////////////////////////////////////////////////////////////////
void TestKeymapInsert(void)
{
	CChars				szLog;
	CKeymapTestWindow	cTest;

	szLog.Init();
	cTest.Init(&szLog);
	cTest.FocusEditor();
	AssertTrue(cTest.cInput.BindKeys("Insert", CIC_ToggleInsert, COMPONENT_INPUT_EDITOR_CONTEXT));
	AssertTrue(cTest.cInput.BindKeys("Control+Insert", CIC_Copy, COMPONENT_INPUT_EDITOR_CONTEXT));

	AssertTrue(cTest.cInput.IsInsert());
	cTest.cDevices.Tap("Insert");
	AssertFalse(cTest.cInput.IsInsert());
	cTest.cDevices.Control("Insert");
	AssertFalse(cTest.cInput.IsInsert());
	AssertLog("Copy;");
	cTest.cDevices.Tap("Numpad 0");
	AssertTrue(cTest.cInput.IsInsert());

	//Moved to a key and to a chord.
	AssertTrue(cTest.cInput.UnbindKeys("Insert", COMPONENT_INPUT_EDITOR_CONTEXT));
	AssertTrue(cTest.cInput.BindKeys("F1", CIC_ToggleInsert, COMPONENT_INPUT_EDITOR_CONTEXT));
	AssertTrue(cTest.cInput.BindKeys("Control+Q", CIC_ToggleInsert, COMPONENT_INPUT_EDITOR_CONTEXT));
	cTest.cDevices.Tap("Insert");
	AssertTrue(cTest.cInput.IsInsert());
	cTest.cDevices.Tap("F1");
	AssertFalse(cTest.cInput.IsInsert());
	cTest.cDevices.Control("Q");
	AssertTrue(cTest.cInput.IsInsert());
	AssertLog("");

	//The insert key given something else.
	AssertTrue(cTest.cInput.BindKeys("Insert", CIC_Copy, COMPONENT_INPUT_EDITOR_CONTEXT));
	cTest.cDevices.Tap("Insert");
	AssertTrue(cTest.cInput.IsInsert());
	AssertLog("Copy;");

	//Elsewhere it does what it always did, and is Include too (a results list's).
	cTest.FocusField();
	cTest.cDevices.Tap("Insert");
	AssertFalse(cTest.cInput.IsInsert());
	cTest.cDevices.Tap("Insert");
	AssertTrue(cTest.cInput.IsInsert());
	AssertLog("Include;Include;");

	cTest.Kill();
	szLog.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A dialog has the standard keys whatever is focussed in it.
//
//////////////////////////////////////////////////////////////////////////
class CKeymapTestDialog
{
public:
	Ptr<CWindow>				pDialog;
	Ptr<CKeymapTestComponent>	pEditor;
	CKeymapTestDevices*			pcDevices;
	CChars*						pszLog;
	CChars						szKeptLog;
	bool						bModal;
};


bool KeymapDialogFrames(Ptr<CWindow> pWindow, int32 iFrame, void* pvContext)
{
	CKeymapTestDialog*	pcDialog;

	pcDialog = (CKeymapTestDialog*)pvContext;
	pcDialog->bModal = pWindow->IsModal();
	pWindow->GetFocus()->SetFocus(pcDialog->pEditor);
	pcDialog->pcDevices->Control("C");
	pcDialog->pcDevices->Tap("Cursor Up");
	pcDialog->pcDevices->Control("Q");
	return false;
}


bool KeymapDialogOwnerFrames(Ptr<CWindow> pWindow, int32 iFrame, void* pvContext)
{
	CKeymapTestDialog*	pcDialog;

	pcDialog = (CKeymapTestDialog*)pvContext;
	if (iFrame == 0)
	{
		pcDialog->pDialog->ShowModal(pWindow);
		return true;
	}
	return false;
}


void TestKeymapDialog(void)
{
	CChars						szLog;
	CKeymapTestWindow			cTest;
	CKeymapTestDialog			cDialog;
	Ptr<CScriptFramesTick>		pOwnerTick;
	Ptr<CScriptFramesTick>		pDialogTick;
	Ptr<CGridContainer>			pGrid;

	szLog.Init();
	cTest.pNativeFactory = OTMalloc<CWinRefWindowFactory>(&gcMemoryAllocator, 64, 32, (char*)NULL);
	pOwnerTick = OTMalloc<CScriptFramesTick>(&KeymapDialogOwnerFrames, &cDialog);
	cTest.Init(&szLog, pOwnerTick);
	AssertTrue(cTest.cInput.BindKeys("Control+Q", CIC_Copy, COMPONENT_INPUT_EDITOR_CONTEXT));
	AssertTrue(cTest.cInput.BindKeys("Enter", CIC_Enter, COMPONENT_INPUT_EDITOR_CONTEXT));
	AssertFalse(cTest.pWindow->IsModal());

	cDialog.pcDevices = &cTest.cDevices;
	cDialog.bModal = false;
	pDialogTick = OTMalloc<CScriptFramesTick>(&KeymapDialogFrames, &cDialog);
	cDialog.pDialog = OTMallocHeldByRoot<CWindow>("Keymap Dialog", &cTest.pNativeFactory, pDialogTick, OTMalloc<CClearCanvasDraw>(Set32BitColour((uint8)0x2B, 0x2D, 0x30)), CFT_RGB, CCO_RGB, CRGB_24bit, ARGB_None);
	pGrid = OTMalloc<CGridContainer>(cDialog.pDialog);
	cDialog.pDialog->SetContainer(pGrid);
	cDialog.pEditor = OTMalloc<CKeymapTestComponent>(cDialog.pDialog, &szLog, true);
	AssertTrue(pGrid->AddComponent(cDialog.pEditor, 0, 0, 1, 1, 1, 1));
	cDialog.pDialog->Layout();

	AssertTrue(cTest.pWindow->Show());

	//Control+C and up as ever; the editor's Control+Q means nothing in a dialog.
	AssertTrue(cDialog.bModal);
	AssertFalse(cDialog.pDialog->IsModal());
	AssertLog("Copy;Up;");

	ORoot()->Remove(cDialog.pDialog);
	cDialog.pDialog = NULL;
	cDialog.pEditor = NULL;
	pDialogTick = NULL;
	pOwnerTick = NULL;
	pGrid = NULL;
	cTest.Kill();
	szLog.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A command with several keys, changed and bound again: both of a pair
// swapped, one moved off a standard chord that then has its own back, and
// the first being those a menu shows.
//
//////////////////////////////////////////////////////////////////////////
void TestKeymapCommands(void)
{
	CChars					szLog;
	CChars					szKeys;
	CKeymapTestWindow		cTest;
	CKeymapTestCommands		cRun;
	Ptr<CCommandSet>		pCommands;
	Ptr<CCommand>			pFirst;
	Ptr<CCommand>			pSecond;
	CArrayChars				aszKeys;

	szLog.Init();
	cTest.Init(&szLog);
	cRun.mpszLog = &szLog;
	pCommands = OTMalloc<CCommandSet>();
	cTest.pWindow->SetCommands(pCommands);
	pFirst = pCommands->Add("First", "First", "Control+Q", Ptr<CImageCel>(), &cRun, &CKeymapTestCommands::Run);
	pSecond = pCommands->Add("Second", "Second", "F5", Ptr<CImageCel>(), &cRun, &CKeymapTestCommands::Run);
	pFirst->AddDefaultKeys("Alt+Z");
	AssertTrue(pCommands->BindKeys(&cTest.cInput));
	cTest.FocusField();

	AssertSize(2, pFirst->NumKeys());
	AssertSize(2, pFirst->NumDefaultKeys());
	AssertString("Control+Q", pFirst->GetKeys());
	AssertString("Alt+Z", pFirst->GetKeys(1));
	AssertTrue(pFirst->HasKeys("Control+Q"));
	AssertFalse(pFirst->HasKeys("Control+W"));
	AssertFalse(pFirst->HasKeys(""));
	AssertTrue(pFirst->HasDefaultKeys());
	AssertString("First", pCommands->FindKeys("Alt+Z")->GetName());

	//Any of its keys run it.
	cTest.cDevices.Control("Q");
	cTest.cDevices.Press("Left Alt");
	cTest.cDevices.Tap("Z");
	cTest.cDevices.Release("Left Alt");
	cTest.cDevices.Tap("F5");
	AssertLog("First;First;Second;");

	//Changed and bound again.
	pFirst->ClearKeys();
	AssertTrue(pFirst->AddKeys("Control+W"));
	AssertFalse(pFirst->AddKeys("Control+W"));
	AssertFalse(pFirst->AddKeys(""));
	AssertFalse(pFirst->HasDefaultKeys());
	AssertTrue(pCommands->BindKeys(&cTest.cInput));
	cTest.cDevices.Control("Q");
	AssertLog("");
	cTest.cDevices.Control("W");
	AssertLog("First;");

	//The first of them is what's shown.
	szKeys.Init();
	AssertTrue(pFirst->AppendKeysText(&szKeys, &cTest.cInput));
	AssertString("Ctrl+W", szKeys.Text());
	szKeys.Kill();

	//All of them, each said once, for a line of help; none, nothing.
	AssertTrue(pFirst->AddKeys("Cursor Up"));
	AssertTrue(pFirst->AddKeys("Control+W", "Elsewhere"));
	szKeys.Init();
	AssertTrue(pFirst->AppendAllKeysText(&szKeys, " or "));
	AssertString("Ctrl+W or Up", szKeys.Text());
	pFirst->ClearKeys();
	szKeys.Clear();
	AssertFalse(pFirst->AppendAllKeysText(&szKeys, " or "));
	AssertString("", szKeys.Text());
	szKeys.Kill();
	AssertTrue(pFirst->AddKeys("Control+W"));

	//Swapped in one go, and off the standard chord, which has its own back.
	aszKeys.Init();
	aszKeys.Add("F5");
	pFirst->SetKeys(&aszKeys);
	aszKeys.ReInit();
	aszKeys.Add("Control+Q");
	pSecond->SetKeys(&aszKeys);
	aszKeys.Kill();
	AssertTrue(pCommands->BindKeys(&cTest.cInput));
	cTest.cDevices.Tap("F5");
	cTest.cDevices.Control("Q");
	cTest.cDevices.Control("W");
	AssertLog("First;Second;ExtendSelection;");

	//No keys at all.
	pSecond->ClearKeys();
	AssertTrue(pCommands->BindKeys(&cTest.cInput));
	AssertFalse(cTest.cInput.IsBound("Control+Q"));
	cTest.cDevices.Control("Q");
	AssertLog("");
	AssertString("", pSecond->GetKeys());

	//Back to what they were made with.
	pCommands->ResetKeys();
	AssertTrue(pCommands->BindKeys(&cTest.cInput));
	AssertTrue(pFirst->HasDefaultKeys());
	cTest.cDevices.Control("Q");
	cTest.cDevices.Tap("F5");
	AssertLog("First;Second;");

	cTest.pWindow->SetCommands(NULL);
	pCommands = NULL;
	pFirst = NULL;
	pSecond = NULL;
	cTest.Kill();
	szLog.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A held command is told when its keys go down and when they come up: a
// key, a chord let go in either order, a key in a context.  Other keys
// meanwhile don't end it.  Not enabled, its press is refused and its
// release isn't told.  Let go when the window loses the keys, when its
// keys are bound again, and when the window's commands change.  Run by
// name it's pressed and let go.
//
//////////////////////////////////////////////////////////////////////////
void TestKeymapHeldCommands(void)
{
	CChars				szLog;
	CKeymapTestWindow	cTest;
	CKeymapTestCommands	cRun;
	Ptr<CCommandSet>	pCommands;
	Ptr<CCommand>		pWalk;
	Ptr<CCommand>		pRise;
	Ptr<CCommand>		pForward;
	Ptr<CCommand>		pOther;

	szLog.Init();
	cTest.Init(&szLog);
	cRun.mpszLog = &szLog;
	cRun.mbEnabled = true;
	AssertTrue(cTest.cInput.AddContext("Walking", NULL, true));

	pCommands = OTMalloc<CCommandSet>();
	cTest.pWindow->SetCommands(pCommands);
	pWalk = pCommands->AddHeld("Walk", "Walk", "F5", Ptr<CImageCel>(), &cRun, &CKeymapTestCommands::Held);
	pRise = pCommands->AddHeld("Rise", "Rise", "Shift+Cursor Up", Ptr<CImageCel>(), &cRun, &CKeymapTestCommands::Held);
	pForward = pCommands->AddHeld("Forward", "Forward", NULL, Ptr<CImageCel>(), &cRun, &CKeymapTestCommands::Held);
	pForward->SetContext("Walking");
	pForward->AddDefaultKeys("W");
	pOther = pCommands->Add("Other", "Other", "F6", Ptr<CImageCel>(), &cRun, &CKeymapTestCommands::Run);
	AssertTrue(pCommands->BindKeys(&cTest.cInput));
	AssertTrue(pWalk->IsHeld());
	AssertFalse(pOther->IsHeld());
	cTest.FocusField();

	//A key: down, then up.  A command that isn't held runs once, and nothing more as it's let go.
	cTest.cDevices.Tap("F5");
	AssertLog("Walk(down);Walk(up);");
	cTest.cDevices.Tap("F6");
	AssertLog("Other;");

	//Held while other keys go down and up.
	cTest.cDevices.Press("F5");
	AssertTrue(pWalk->IsDown());
	cTest.cDevices.Tap("F6");
	cTest.cDevices.Tap("A");
	AssertLog("Walk(down);Other;a;");
	cTest.cDevices.Release("F5");
	AssertFalse(pWalk->IsDown());
	AssertLog("Walk(up);");

	//A chord ends when its key is let go, shift let go first or after.
	cTest.cDevices.Press("Left Shift");
	cTest.cDevices.Press("Cursor Up");
	AssertLog("Rise(down);");
	cTest.cDevices.Release("Left Shift");
	AssertLog("");
	cTest.cDevices.Release("Cursor Up");
	AssertLog("Rise(up);");
	cTest.cDevices.Press("Left Shift");
	cTest.cDevices.Press("Cursor Up");
	cTest.cDevices.Release("Cursor Up");
	cTest.cDevices.Release("Left Shift");
	AssertLog("Rise(down);Rise(up);");

	//A key in a context, only there: elsewhere it types.
	cTest.pField->mszContext = "Walking";
	cTest.cDevices.Press("W");
	AssertLog("Forward(down);");
	cTest.cDevices.Release("W");
	AssertLog("Forward(up);");
	cTest.pField->mszContext = NULL;
	cTest.cDevices.Tap("W");
	AssertLog("w;");

	//Not enabled: nothing, down or up.
	cRun.mbEnabled = false;
	pWalk->SetEnabledCheck(&cRun, &CKeymapTestCommands::IsEnabled);
	cTest.cDevices.Tap("F5");
	AssertLog("");

	//Enabled as it goes down, not as it comes up: it's always told it's let go.
	cRun.mbEnabled = true;
	cTest.cDevices.Press("F5");
	cRun.mbEnabled = false;
	cTest.cDevices.Release("F5");
	AssertLog("Walk(down);Walk(up);");
	cRun.mbEnabled = true;

	//The window lost the keys: let go now, and not again when the key comes up.
	cTest.cDevices.Press("F5");
	cTest.cInput.ReleaseAll();
	AssertLog("Walk(down);Walk(up);");
	cTest.cDevices.Release("F5");
	AssertLog("");

	//Bound again while down.
	cTest.cDevices.Press("F5");
	AssertTrue(pCommands->BindKeys(&cTest.cInput));
	AssertLog("Walk(down);Walk(up);");
	cTest.cDevices.Release("F5");
	AssertLog("");

	//Run by name, as a menu or script runs it.
	AssertTrue(pCommands->Run("Walk"));
	AssertLog("Walk(down);Walk(up);");

	//The window's commands changed while down.
	cTest.cDevices.Press("F5");
	cTest.pWindow->SetCommands(NULL);
	AssertLog("Walk(down);Walk(up);");
	cTest.cDevices.Release("F5");
	AssertLog("");

	pCommands = NULL;
	pWalk = NULL;
	pRise = NULL;
	pForward = NULL;
	pOther = NULL;
	cTest.Kill();
	szLog.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The keys of a window's standard action can be changed for good: the
// keys it had stop giving it, a default put back gives it again.
//
//////////////////////////////////////////////////////////////////////////
void TestKeymapWindowCommands(void)
{
	CChars				szLog;
	CKeymapTestWindow	cTest;
	CKeymapTestCommands	cRun;
	Ptr<CCommandSet>	pCommands;
	Ptr<CCommand>		pClose;
	Ptr<CCommand>		pDifference;

	szLog.Init();
	cTest.Init(&szLog);
	cRun.mpszLog = &szLog;
	pCommands = OTMalloc<CCommandSet>();
	cTest.pWindow->SetCommands(pCommands);
	pClose = pCommands->Add("Close", "Close", "Control+F4", Ptr<CImageCel>(), &cRun, &CKeymapTestCommands::Run);
	pClose->SetStandardCommand(CIC_CloseDocument);
	pClose->SetGivesStandard(true);
	pDifference = pCommands->Add("Difference", "Difference", "F7", Ptr<CImageCel>(), &cRun, &CKeymapTestCommands::Run);
	pDifference->SetStandardCommand(CIC_NextDifference);
	pDifference->SetGivesStandard(true);
	AssertTrue(pCommands->BindKeys(&cTest.cInput));

	//They give the standard command, they don't run the command.
	cTest.FocusField();
	cTest.cDevices.Control("F4");
	cTest.cDevices.Tap("F7");
	AssertLog("CloseDocument;NextDifference;");

	//Moved, to everywhere.
	pClose->ClearKeys();
	AssertTrue(pClose->AddKeys("Alt+Q"));
	pDifference->ClearKeys();
	AssertTrue(pDifference->AddKeys("F6"));
	AssertTrue(pCommands->BindKeys(&cTest.cInput));
	cTest.cDevices.Control("F4");
	cTest.cDevices.Tap("F7");
	AssertLog("");
	cTest.cDevices.Press("Left Alt");
	cTest.cDevices.Tap("Q");
	cTest.cDevices.Release("Left Alt");
	cTest.cDevices.Tap("F6");
	AssertLog("CloseDocument;NextDifference;");
	cTest.FocusEditor();
	cTest.cDevices.Tap("F6");
	AssertLog("NextDifference;");

	//Back.
	pCommands->ResetKeys();
	AssertTrue(pCommands->BindKeys(&cTest.cInput));
	cTest.cDevices.Control("F4");
	cTest.cDevices.Tap("F7");
	AssertLog("CloseDocument;NextDifference;");
	cTest.cDevices.Tap("F6");
	AssertLog("");

	cTest.pWindow->SetCommands(NULL);
	pCommands = NULL;
	pClose = NULL;
	pDifference = NULL;
	cTest.Kill();
	szLog.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Keys bound to CIC_ToggleFullscreen (a game's Alt+Enter) that nothing
// focussed takes toggle the window's fullscreen.
//
//////////////////////////////////////////////////////////////////////////
void TestKeymapFullscreen(void)
{
	CChars				szLog;
	CKeymapTestWindow	cTest;

	szLog.Init();
	cTest.Init(&szLog);
	AssertTrue(cTest.cInput.BindKeys("Alt+Enter", CIC_ToggleFullscreen));
	cTest.FocusField();
	AssertFalse(cTest.pWindow->IsFullscreen());
	cTest.cDevices.Press("Left Alt");
	cTest.cDevices.Tap("Enter");
	cTest.cDevices.Release("Left Alt");
	AssertTrue(cTest.pWindow->IsFullscreen());
	AssertLog("");
	cTest.cDevices.Press("Left Alt");
	cTest.cDevices.Tap("Enter");
	cTest.cDevices.Release("Left Alt");
	AssertFalse(cTest.pWindow->IsFullscreen());
	cTest.cDevices.Tap("Enter");
	AssertFalse(cTest.pWindow->IsFullscreen());
	AssertLog("Enter;");

	cTest.Kill();
	szLog.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The standard actions as commands: every key does as it did until it is
// changed, the Edit commands show theirs, and changing one changes it in
// the editor alone.
//
//////////////////////////////////////////////////////////////////////////
void TestKeymapEditCommands(void)
{
	CChars				szLog;
	CChars				szKeys;
	CKeymapTestWindow	cTest;
	Ptr<CCommandSet>	pCommands;
	Ptr<CEditCommands>	pEdit;
	Ptr<CCommand>		pCopy;

	szLog.Init();
	cTest.Init(&szLog);
	pCommands = OTMalloc<CCommandSet>();
	cTest.pWindow->SetCommands(pCommands);
	pEdit = OTMalloc<CEditCommands>(cTest.pWindow, pCommands);
	pEdit->AddKeymapCommands(pCommands);
	AssertTrue(pCommands->BindKeys(&cTest.cInput));

	pCopy = pCommands->Find("Edit.Copy");
	AssertSize(2, pCopy->NumKeys());
	AssertString(COMPONENT_INPUT_EDITOR_CONTEXT, pCopy->GetFirstContext());
	AssertTrue(pCopy->IsGivingStandard());
	AssertInt(CIC_Copy, pCopy->GetStandardCommand());
	AssertInt(CIC_Up, pCommands->Find("Editor.Up")->GetStandardCommand());
	AssertString(COMPONENT_INPUT_GLOBAL_CONTEXT, pCommands->Find("Window.CloseDocument")->GetFirstContext());
	AssertTrue(pCommands->Find("Window.JumpToSource")->IsGivingStandard());
	AssertInt(CIC_JumpToSource, pCommands->Find("Window.JumpToSource")->GetStandardCommand());
	AssertTrue(pCommands->Find("Window.Include")->IsGivingStandard());
	AssertInt(CIC_Include, pCommands->Find("Window.Include")->GetStandardCommand());
	AssertSize(2, pCommands->Find("Editor.Enter")->NumKeys());
	AssertTrue(cTest.cInput.IsBound("Control+C", COMPONENT_INPUT_EDITOR_CONTEXT));
	AssertTrue(cTest.cInput.IsBound("Control+Insert", COMPONENT_INPUT_EDITOR_CONTEXT));
	AssertTrue(cTest.cInput.IsBound("Cursor Up", COMPONENT_INPUT_EDITOR_CONTEXT));
	AssertFalse(cTest.cInput.IsBound("Control+C"));

	szKeys.Init();
	AssertTrue(pCopy->AppendKeysText(&szKeys, &cTest.cInput));
	AssertString("Ctrl+C", szKeys.Text());
	szKeys.Kill();

	//Everything as it was, in and out of an editor.
	cTest.FocusEditor();
	cTest.cDevices.Control("C");
	cTest.cDevices.Control("Insert");
	cTest.cDevices.Control("X");
	cTest.cDevices.Shift("Delete");
	cTest.cDevices.Control("Z");
	cTest.cDevices.ControlShift("Z");
	cTest.cDevices.Control("A");
	cTest.cDevices.Control("W");
	cTest.cDevices.Control("D");
	cTest.cDevices.Tap("Cursor Up");
	cTest.cDevices.Tap("Enter");
	cTest.cDevices.Tap("Tab");
	cTest.cDevices.Tap("Escape");
	cTest.cDevices.Tap("Space");
	cTest.cDevices.Tap("F7");
	cTest.cDevices.Control("F4");
	cTest.cDevices.Tap("F4");
	cTest.cDevices.Tap("A");
	AssertLog("Copy;Copy;Cut;Cut;Undo;Redo;SelectAll;ExtendSelection;Duplicate;Up;Enter;Tab;Escape;Space;NextDifference;CloseDocument;JumpToSource;a;");
	AssertTrue(cTest.cInput.IsInsert());
	cTest.cDevices.Tap("Insert");
	AssertFalse(cTest.cInput.IsInsert());
	cTest.cDevices.Tap("Insert");

	cTest.FocusField();
	cTest.cDevices.Control("C");
	cTest.cDevices.Tap("Cursor Up");
	cTest.cDevices.Tap("Enter");
	cTest.cDevices.Tap("F7");
	cTest.cDevices.Tap("Insert");
	AssertLog("Copy;Up;Enter;NextDifference;Include;");
	AssertFalse(cTest.cInput.IsInsert());
	cTest.cDevices.Tap("Insert");
	AssertLog("Include;");

	//The keys that take and ignore a merge's change at the caret are the window's, and give their standard commands.
	AssertTrue(pCommands->Find("Window.AcceptLeftChange")->IsGivingStandard());
	AssertInt(CIC_AcceptLeftChange, pCommands->Find("Window.AcceptLeftChange")->GetStandardCommand());
	AssertString(COMPONENT_INPUT_GLOBAL_CONTEXT, pCommands->Find("Window.IgnoreRightChange")->GetFirstContext());
	AssertTrue(cTest.cInput.IsBound("Control+Alt+R"));
	AssertTrue(cTest.cInput.IsBound("Control+Alt+Shift+A"));
	cTest.cDevices.Press("Left Control");
	cTest.cDevices.Press("Left Alt");
	cTest.cDevices.Tap("R");
	cTest.cDevices.Tap("A");
	cTest.cDevices.Press("Left Shift");
	cTest.cDevices.Tap("R");
	cTest.cDevices.Tap("A");
	cTest.cDevices.Release("Left Shift");
	cTest.cDevices.Release("Left Alt");
	cTest.cDevices.Release("Left Control");
	AssertLog("AcceptLeftChange;AcceptRightChange;IgnoreLeftChange;IgnoreRightChange;");

	//Copy moves in the editor and nowhere else; a menu shows the new keys.
	pCopy->ClearKeys();
	AssertTrue(pCopy->AddKeys("Control+Q"));
	AssertTrue(pCommands->BindKeys(&cTest.cInput));
	szKeys.Init();
	AssertTrue(pCopy->AppendKeysText(&szKeys, &cTest.cInput));
	AssertString("Ctrl+Q", szKeys.Text());
	szKeys.Kill();
	cTest.cDevices.Control("C");
	AssertLog("Copy;");
	cTest.cDevices.Control("Q");
	AssertLog("");
	cTest.FocusEditor();
	cTest.cDevices.Control("C");
	AssertLog("");
	cTest.cDevices.Control("Q");
	AssertLog("Copy;");

	//With no keys a menu shows none, rather than the standard ones.
	pCopy->ClearKeys();
	AssertTrue(pCommands->BindKeys(&cTest.cInput));
	szKeys.Init();
	AssertFalse(pCopy->AppendKeysText(&szKeys, &cTest.cInput));
	AssertString("", szKeys.Text());
	szKeys.Kill();

	//Run from a menu or a script, a made command gives the target its standard command.
	AssertTrue(pCommands->Run("Editor.Duplicate"));
	AssertLog("Duplicate;");

	cTest.pWindow->SetCommands(NULL);
	pCommands = NULL;
	pEdit = NULL;
	pCopy = NULL;
	cTest.Kill();
	szLog.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Without AddKeymapCommands the Edit commands are as they always were:
// the standard keys, shown but not bound.
//
//////////////////////////////////////////////////////////////////////////
void TestKeymapEditCommandsStandard(void)
{
	CChars				szLog;
	CChars				szKeys;
	CKeymapTestWindow	cTest;
	Ptr<CCommandSet>	pCommands;
	Ptr<CEditCommands>	pEdit;

	szLog.Init();
	cTest.Init(&szLog);
	pCommands = OTMalloc<CCommandSet>();
	cTest.pWindow->SetCommands(pCommands);
	pEdit = OTMalloc<CEditCommands>(cTest.pWindow, pCommands);
	AssertTrue(pCommands->BindKeys(&cTest.cInput));

	AssertSize(0, pCommands->Find("Edit.Copy")->NumKeys());
	AssertFalse(cTest.cInput.IsBound("Control+C"));
	szKeys.Init();
	AssertTrue(pCommands->Find("Edit.Copy")->AppendKeysText(&szKeys, &cTest.cInput));
	AssertString("Ctrl+C", szKeys.Text());
	szKeys.Kill();

	cTest.FocusEditor();
	cTest.cDevices.Control("C");
	AssertLog("Copy;");

	cTest.pWindow->SetCommands(NULL);
	pCommands = NULL;
	pEdit = NULL;
	cTest.Kill();
	szLog.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A user's keys go to a file and come back: only those that differ, and
// a command with none is kept as having none.
//
//////////////////////////////////////////////////////////////////////////
void TestKeymapFile(void)
{
	CChars				szLog;
	CKeymapTestCommands	cRun;
	Ptr<CCommandSet>	pCommands;
	Ptr<CCommand>		pFirst;
	Ptr<CCommand>		pSecond;
	Ptr<CCommand>		pThird;
	CFileUtil			cFileUtil;
	CTextFile			cFile;
	CChars				szText;

	szLog.Init();
	cRun.mpszLog = &szLog;
	cFileUtil.RemoveDir(TEST_KEYMAP_DIRECTORY);

	pCommands = OTMallocHeldByRoot<CCommandSet>();
	pFirst = pCommands->Add("Debug.First", "First", "F5", Ptr<CImageCel>(), &cRun, &CKeymapTestCommands::Run);
	pSecond = pCommands->Add("Debug.Second", "Second", "Control+Pause/Break", Ptr<CImageCel>(), &cRun, &CKeymapTestCommands::Run);
	pThird = pCommands->Add("Debug.Third", "Third", "Control+Q", Ptr<CImageCel>(), &cRun, &CKeymapTestCommands::Run);

	//It isn't there yet, and everything keeps what it was made with.
	AssertFalse(pCommands->ReadKeys(TEST_KEYMAP_FILE));
	AssertTrue(pFirst->HasDefaultKeys());

	//Nothing changed.
	AssertTrue(pCommands->WriteKeys(TEST_KEYMAP_FILE));
	cFile.Init();
	AssertTrue(cFile.Read(TEST_KEYMAP_FILE));
	AssertTrue(strstr(cFile.Text(), "<Keymap") != NULL);
	AssertTrue(strstr(cFile.Text(), "Command") == NULL);
	cFile.Kill();
	AssertTrue(pCommands->ReadKeys(TEST_KEYMAP_FILE));
	AssertTrue(pFirst->HasDefaultKeys());

	//Several keys, a name with a slash, and none.
	pFirst->ClearKeys();
	AssertTrue(pFirst->AddKeys("Control+Shift+Pause/Break"));
	AssertTrue(pFirst->AddKeys("F6"));
	pSecond->ClearKeys();
	AssertTrue(pCommands->WriteKeys(TEST_KEYMAP_FILE));

	cFile.Init();
	AssertTrue(cFile.Read(TEST_KEYMAP_FILE));
	AssertTrue(strstr(cFile.Text(), "Debug.First") != NULL);
	AssertTrue(strstr(cFile.Text(), "Debug.Second") != NULL);
	AssertTrue(strstr(cFile.Text(), "Debug.Third") == NULL);
	cFile.Kill();

	pCommands->ResetKeys();
	AssertTrue(pFirst->HasDefaultKeys());
	AssertTrue(pCommands->ReadKeys(TEST_KEYMAP_FILE));
	AssertSize(2, pFirst->NumKeys());
	AssertString("Control+Shift+Pause/Break", pFirst->GetKeys(0));
	AssertString("F6", pFirst->GetKeys(1));
	AssertSize(0, pSecond->NumKeys());
	AssertTrue(pThird->HasDefaultKeys());

	//Reading replaces what's there.
	pThird->ClearKeys();
	AssertTrue(pCommands->ReadKeys(TEST_KEYMAP_FILE));
	AssertTrue(pThird->HasDefaultKeys());

	//Going back to the defaults leaves nothing to keep.
	pCommands->ResetKeys();
	AssertTrue(pCommands->WriteKeys(TEST_KEYMAP_FILE));
	cFile.Init();
	AssertTrue(cFile.Read(TEST_KEYMAP_FILE));
	AssertTrue(strstr(cFile.Text(), "Debug.") == NULL);
	cFile.Kill();

	//What a user gave a command is taken from one that kept it; the first of two given it has it.  Commands that aren't
	//there and keys that can't be read are ignored.
	szText.Init("<Keymap>\n");
	szText.Append("  <Command Name=\"Nothing.Here\"><Keys>F1</Keys></Command>\n");
	szText.Append("  <Command Name=\"Debug.First\"><Keys>Control+Q</Keys><Keys>Control+Alt+F, H</Keys><Keys>F8</Keys></Command>\n");
	szText.Append("  <Command Name=\"Debug.Second\"><Keys>F8</Keys><Keys>F9</Keys></Command>\n");
	szText.Append("</Keymap>\n");
	cFile.Init(szText.Text());
	AssertTrue(cFile.Write(TEST_KEYMAP_FILE));
	cFile.Kill();
	szText.Kill();
	AssertTrue(pCommands->ReadKeys(TEST_KEYMAP_FILE));
	AssertSize(2, pFirst->NumKeys());
	AssertString("Control+Q", pFirst->GetKeys(0));
	AssertString("F8", pFirst->GetKeys(1));
	AssertSize(1, pSecond->NumKeys());
	AssertString("F9", pSecond->GetKeys(0));
	AssertSize(0, pThird->NumKeys());

	//A file that isn't a keymap: everything keeps what it was made with.
	cFile.Init("<NotAKeymap><Command Name=\"Debug.First\"><Keys>F1</Keys></Command></NotAKeymap>");
	AssertTrue(cFile.Write(TEST_KEYMAP_FILE));
	cFile.Kill();
	AssertFalse(pCommands->ReadKeys(TEST_KEYMAP_FILE));
	AssertTrue(pFirst->HasDefaultKeys());
	AssertTrue(pThird->HasDefaultKeys());

	ORoot()->Remove(pCommands);
	pCommands = NULL;
	pFirst = NULL;
	pSecond = NULL;
	pThird = NULL;
	szLog.Kill();
	cFileUtil.RemoveDir(TEST_KEYMAP_DIRECTORY);
}


//Allows any keys Add Shortcut captures.
class CKeymapTestDescriber : public CKeyCaptureDescriber
{
public:
	bool DescribeCapturedKeys(const char* szContext, const char* szKeys, CChars* pszMessage) override { return true; }
};


//////////////////////////////////////////////////////////////////////////
//
// Add Shortcut for a command with keys in more than one context has a
// Where combo box, left aligned in its row at its own width, as the
// Shortcut field above it starts; one context has none.
//
//////////////////////////////////////////////////////////////////////////
void TestKeymapCaptureWhere(void)
{
	STestWindow		cWindow;

	{
		CChars						szLog;
		CKeymapTestCommands			cRun;
		CKeymapTestDescriber		cDescriber;
		Ptr<CCommandSet>			pCommands;
		Ptr<CCommand>				pRotate;
		Ptr<CCommand>				pClock;
		Ptr<CWindowTheme>			pTheme;
		SDialogLook					sLook;
		Ptr<CKeyCaptureDialog>		pCapture;
		Ptr<CWindow>				pDialogWindow;
		Ptr<CComboBox>				pWhere;
		CInt32Rect					cField;
		CInt32Rect					cWhere;

		szLog.Init();
		cRun.mpszLog = &szLog;
		cWindow.Init("Add Shortcut Owner", 300, 200, OTMalloc<CClearCanvasDraw>(JEWEL_EDITOR));
		pCommands = OTMalloc<CCommandSet>();
		pRotate = pCommands->Add("Edit.Rotate", "Rotate", NULL, Ptr<CImageCel>(), &cRun, &CKeymapTestCommands::Run);
		pRotate->AllowContext("Circuit");
		pClock = pCommands->Add("Place.Clock", "Clock", NULL, Ptr<CImageCel>(), &cRun, &CKeymapTestCommands::Run);
		pClock->SetContext("Circuit");
		pTheme = CJewelTheme::CreateDarkTheme(cWindow.pWindow, GenerateMenuFont(cWindow.pWindow));
		sLook.Init(&pTheme, &pTheme->GetFont());

		pCapture = OTMallocHeldByRoot<CKeyCaptureDialog>(cWindow.pWindow, &sLook, &cDescriber, &pRotate, "Circuit");
		pDialogWindow = pCapture->GetDialog()->GetWindow();
		pDialogWindow->SetWindowSize(600, 200);
		pDialogWindow->Layout();
		pWhere = pCapture->GetWhere();
		AssertTrue(pWhere.IsNotNull());
		AssertString("Circuit", pCapture->GetContext());
		pCapture->GetField()->GetActualBounds(&cField);
		pWhere->GetActualBounds(&cWhere);
		AssertInt(cField.GetLeft(), cWhere.GetLeft());
		AssertTrue(cWhere.GetWidth() > 0);
		AssertTrue(cWhere.GetWidth() < cField.GetWidth());
		ORoot()->Remove(pCapture);

		pCapture = OTMallocHeldByRoot<CKeyCaptureDialog>(cWindow.pWindow, &sLook, &cDescriber, &pClock, "Circuit");
		AssertTrue(pCapture->GetWhere().IsNull());
		ORoot()->Remove(pCapture);

		pCapture = NULL;
		pDialogWindow = NULL;
		pWhere = NULL;
		sLook.Kill();
		pTheme = NULL;
		pRotate = NULL;
		pClock = NULL;
		pCommands = NULL;
		szLog.Kill();
	}

	cWindow.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The field has every key and chord before it can do anything else, and
// waits through modifiers; escape and enter go on.
//
//////////////////////////////////////////////////////////////////////////
void TestKeymapCapture(void)
{
	CChars						szLog;
	CKeymapTestWindow			cTest;
	Ptr<CKeyCaptureField>		pField;
	Ptr<CCommandSet>			pCommands;
	CKeymapTestCommands			cRun;

	szLog.Init();
	cTest.Init(&szLog);
	cRun.mpszLog = &szLog;
	pCommands = OTMalloc<CCommandSet>();
	cTest.pWindow->SetCommands(pCommands);
	pCommands->Add("Bound", "Bound", "F5", Ptr<CImageCel>(), &cRun, &CKeymapTestCommands::Run);
	pCommands->Add("BoundChord", "Bound Chord", "Control+D", Ptr<CImageCel>(), &cRun, &CKeymapTestCommands::Run);
	AssertTrue(pCommands->BindKeys(&cTest.cInput));
	pField = OTMalloc<CKeyCaptureField>(cTest.pWindow, CJewelTheme::CreateDarkTheme(cTest.pWindow, GenerateMenuFont(cTest.pWindow)));
	AssertTrue(cTest.pGrid->AddComponent(pField, 0, 1, 2, 1, 1, 1));
	cTest.pWindow->Layout();
	cTest.pWindow->GetFocus()->SetFocus(pField);
	AssertString("", pField->GetKeys());

	//One key, not run, and shown as a menu shows it.
	cTest.cDevices.Tap("F5");
	AssertString("F5", pField->GetKeys());
	AssertString("F5", pField->GetText());
	AssertLog("");

	//A chord the keyboard knows, and one it doesn't.
	cTest.cDevices.Control("C");
	AssertString("Control+C", pField->GetKeys());
	AssertString("Ctrl+C", pField->GetText());
	cTest.cDevices.Control("D");
	AssertString("Control+D", pField->GetKeys());
	AssertLog("");
	cTest.cDevices.Control("Q");
	AssertString("Control+Q", pField->GetKeys());
	cTest.cDevices.Press("Right Control");
	cTest.cDevices.Press("Left Alt");
	cTest.cDevices.Press("Left Shift");
	cTest.cDevices.Tap("Q");
	cTest.cDevices.Release("Left Shift");
	cTest.cDevices.Release("Left Alt");
	cTest.cDevices.Release("Right Control");
	AssertString("Control+Alt+Shift+Q", pField->GetKeys());
	cTest.cDevices.Shift("Q");
	AssertString("Shift+Q", pField->GetKeys());

	//What would type or move in a field is only keys.
	cTest.cDevices.Tap("Q");
	AssertString("Q", pField->GetKeys());
	cTest.cDevices.Tap("Tab");
	AssertString("Tab", pField->GetKeys());
	cTest.cDevices.Tap("Cursor Up");
	AssertString("Cursor Up", pField->GetKeys());
	AssertString("Up", pField->GetText());

	//Modifiers alone change nothing.
	cTest.cDevices.Tap("Left Control");
	cTest.cDevices.Tap("Left Shift");
	cTest.cDevices.Tap("Right Alt");
	AssertString("Cursor Up", pField->GetKeys());

	//Plain escape and enter aren't captured; with a modifier they are.
	cTest.cDevices.Tap("Escape");
	cTest.cDevices.Tap("Enter");
	AssertString("Cursor Up", pField->GetKeys());
	cTest.cDevices.Control("Enter");
	AssertString("Control+Enter", pField->GetKeys());

	//Cleared.
	pField->SetKeys("");
	AssertString("", pField->GetKeys());
	AssertString("", pField->GetText());

	cTest.pWindow->SetCommands(NULL);
	pCommands = NULL;
	pField = NULL;
	cTest.Kill();
	szLog.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// What the dialog asks about keys before it lets them be bound.
//
//////////////////////////////////////////////////////////////////////////
void TestKeymapKeyQueries(void)
{
	CChars				szLog;
	CKeymapTestWindow	cTest;

	szLog.Init();
	cTest.Init(&szLog);

	//Keys that type, with shift too; with control or alt they don't, and space does though it's a command.
	AssertTrue(cTest.cInput.IsTypingKeys("A"));
	AssertTrue(cTest.cInput.IsTypingKeys("Shift+A"));
	AssertTrue(cTest.cInput.IsTypingKeys("Space"));
	AssertTrue(cTest.cInput.IsTypingKeys("Shift+Space"));
	AssertFalse(cTest.cInput.IsTypingKeys("Control+A"));
	AssertFalse(cTest.cInput.IsTypingKeys("Alt+A"));
	AssertFalse(cTest.cInput.IsTypingKeys("F5"));
	AssertFalse(cTest.cInput.IsTypingKeys("Enter"));
	AssertFalse(cTest.cInput.IsTypingKeys(""));

	//What keys give when nothing has bound them, even once something has.
	AssertInt(CIC_Copy, cTest.cInput.GetStandardCommand("Control+C"));
	AssertInt(CIC_Enter, cTest.cInput.GetStandardCommand("Enter"));
	AssertInt(CIC_Ignored, cTest.cInput.GetStandardCommand("F5"));
	AssertInt(CIC_Ignored, cTest.cInput.GetStandardCommand("Control+Q"));
	AssertInt(CIC_Ignored, cTest.cInput.GetStandardCommand(""));
	AssertTrue(cTest.cInput.BindKeys("Control+C", CIC_Command));
	AssertInt(CIC_Copy, cTest.cInput.GetStandardCommand("Control+C"));
	AssertTrue(cTest.cInput.UnbindKeys("Control+C"));

	//Dialogs and text fields need these; only an editor needs these.
	AssertTrue(CComponentInput::IsWidgetCommand(CIC_Enter));
	AssertTrue(CComponentInput::IsWidgetCommand(CIC_Copy));
	AssertTrue(CComponentInput::IsWidgetCommand(CIC_Up));
	AssertFalse(CComponentInput::IsWidgetCommand(CIC_Duplicate));
	AssertFalse(CComponentInput::IsWidgetCommand(CIC_DeleteLine));
	AssertFalse(CComponentInput::IsWidgetCommand(CIC_LineUp));
	AssertFalse(CComponentInput::IsWidgetCommand(CIC_CloseDocument));
	AssertFalse(CComponentInput::IsWidgetCommand(CIC_Ignored));

	//An editor has its own keys for these and not for typing or the window's.
	AssertTrue(CComponentInput::IsEditorCommand(CIC_Up));
	AssertTrue(CComponentInput::IsEditorCommand(CIC_Redo));
	AssertTrue(CComponentInput::IsEditorCommand(CIC_ToggleInsert));
	AssertFalse(CComponentInput::IsEditorCommand(CIC_Space));
	AssertFalse(CComponentInput::IsEditorCommand(CIC_NextDifference));
	AssertFalse(CComponentInput::IsEditorCommand(CIC_Command));
	AssertFalse(CComponentInput::IsEditorCommand(CIC_Ignored));

	cTest.Kill();
	szLog.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A mouse's button as a command's key: bound in a context it gives the
// command there, held while it's down, and with Control as a chord; out of
// the context it's the button's own (the right one's context menu).  Not
// bound globally, nor the left button or the wheel anywhere.  Shown as
// "Right Button"; refused for a command that works everywhere; captured
// by Add Shortcut's field, but the left button.
//
//////////////////////////////////////////////////////////////////////////
void TestKeymapMouseButtons(void)
{
	CChars					szLog;
	CKeymapTestWindow		cTest;
	CKeymapTestCommands		cRun;
	Ptr<CCommandSet>		pCommands;
	Ptr<CCommand>			pFall;
	Ptr<CCommand>			pDrop;
	Ptr<CCommand>			pEverywhere;
	Ptr<CKeyCaptureField>	pField;
	CChars					szText;
	SLogConfig				sLogConfig;
	SInt32Vec2				sAt;

	szLog.Init();
	cTest.Init(&szLog);
	cRun.mpszLog = &szLog;
	cRun.mbEnabled = true;
	AssertTrue(cTest.cInput.AddContext("Walking", NULL, true));

	//Bound before the mouse is added: its chord is made when it is.
	pCommands = OTMalloc<CCommandSet>();
	cTest.pWindow->SetCommands(pCommands);
	pFall = pCommands->AddHeld("Fall", "Fall", NULL, Ptr<CImageCel>(), &cRun, &CKeymapTestCommands::Held);
	pFall->SetContext("Walking");
	pFall->AddDefaultKeys("Button 2");
	pDrop = pCommands->Add("Drop", "Drop", NULL, Ptr<CImageCel>(), &cRun, &CKeymapTestCommands::Run);
	pDrop->SetContext("Walking");
	pDrop->AddDefaultKeys("Control+Button 3");
	pEverywhere = pCommands->Add("Everywhere", "Everywhere", "F7", Ptr<CImageCel>(), &cRun, &CKeymapTestCommands::Run);
	AssertTrue(pCommands->BindKeys(&cTest.cInput));
	AssertTrue(cTest.cInput.AddMouse(cTest.cDevices.GetMouse()));
	cTest.pWindow->PointerMoved(48, 16);
	cTest.FocusField();

	//Out of the context the right button is the context menu.
	cTest.cDevices.MouseTap("Button 2");
	AssertLog("ContextMenu;");

	//In it, the command, held while the button is down; Control with the middle button is a chord.
	cTest.pField->mszContext = "Walking";
	cTest.cDevices.MousePress("Button 2");
	AssertLog("Fall(down);");
	AssertTrue(pFall->IsDown());
	cTest.cDevices.MouseRelease("Button 2");
	AssertLog("Fall(up);");
	AssertFalse(pFall->IsDown());
	cTest.cDevices.Press("Left Control");
	cTest.cDevices.MouseTap("Button 3");
	cTest.cDevices.Release("Left Control");
	AssertLog("Drop;");
	cTest.pField->mszContext = NULL;
	cTest.cDevices.MouseTap("Button 2");
	AssertLog("ContextMenu;");

	//A mouse's keys, by name; not bound globally, and not the left button or the wheel anywhere.
	AssertTrue(CComponentInput::IsMouseKeys("Control+Button 2"));
	AssertTrue(CComponentInput::IsMouseKeys("Wheel Forward"));
	AssertFalse(CComponentInput::IsMouseKeys("B"));
	AssertTrue(CComponentInput::IsBindableMouseKeys("Shift+Button 3"));
	AssertFalse(CComponentInput::IsBindableMouseKeys("Button 1"));
	AssertFalse(CComponentInput::IsBindableMouseKeys("Wheel Backward"));
	sLogConfig = gcLogger.SetSilent();
	AssertFalse(cTest.cInput.BindKeys("Button 2", CIC_Command, NULL));
	AssertFalse(cTest.cInput.BindKeys("Button 1", CIC_Command, "Walking"));
	AssertFalse(cTest.cInput.BindKeys("Wheel Forward", CIC_Command, "Walking"));
	gcLogger.SetConfig(&sLogConfig);
	cTest.cDevices.MouseTap("Button 2");
	AssertLog("ContextMenu;");

	//Shown by where the button is, at the start of a key's name only.
	szText.Init();
	CComponentInput::AppendShortcutText(&szText, "Control+Button 2");
	AssertString("Ctrl+Right Button", szText.Text());
	szText.Clear();
	CComponentInput::AppendShortcutText(&szText, "Button 3");
	AssertString("Middle Button", szText.Text());
	szText.Clear();
	CComponentInput::AppendShortcutText(&szText, "Joystick Button 1");
	AssertString("Joystick Button 1", szText.Text());
	szText.Clear();
	AssertTrue(pFall->AppendAllKeysText(&szText, " or "));
	AssertString("Right Button", szText.Text());

	//The keymap's checks: not for a command that works everywhere, and never the left button.
	szText.Clear();
	AssertFalse(CheckCommandKeys(&pEverywhere, COMPONENT_INPUT_GLOBAL_CONTEXT, pEverywhere->GetKeyList(), "Button 2", &cTest.cInput, &szText));
	AssertString("Right Button is a mouse button: it can only be a shortcut over a part of the window, as a view's.", szText.Text());
	AssertFalse(CheckCommandKeys(&pFall, "Walking", pFall->GetKeyList(), "Button 1", &cTest.cInput, &szText));
	AssertString("Left Button is the pointer's: use another button.", szText.Text());
	AssertTrue(CheckCommandKeys(&pFall, "Walking", pFall->GetKeyList(), "Shift+Button 3", &cTest.cInput, &szText));
	AssertString("Shift+Middle Button is free.", szText.Text());
	szText.Kill();

	//Add Shortcut's field: a button pressed over it, the right or middle, is captured; the left one isn't.
	pField = OTMalloc<CKeyCaptureField>(cTest.pWindow, CJewelTheme::CreateDarkTheme(cTest.pWindow, GenerateMenuFont(cTest.pWindow)));
	AssertTrue(cTest.pGrid->AddComponent(pField, 0, 1, 2, 1, 1, 1));
	cTest.pWindow->Layout();
	sAt = pField->GetPosition();
	cTest.pWindow->PointerMoved(sAt.x + pField->GetActualSize().x / 2, sAt.y + pField->GetActualSize().y / 2);
	cTest.pWindow->GetFocus()->SetFocus(pField);
	cTest.cDevices.MouseTap("Button 1");
	AssertString("", pField->GetKeys());
	cTest.cDevices.MouseTap("Button 2");
	AssertString("Button 2", pField->GetKeys());
	AssertString("Right Button", pField->GetText());
	cTest.cDevices.Press("Left Shift");
	cTest.cDevices.MouseTap("Button 3");
	cTest.cDevices.Release("Left Shift");
	AssertString("Shift+Button 3", pField->GetKeys());
	AssertLog("");

	pField = NULL;
	pEverywhere = NULL;
	pDrop = NULL;
	pFall = NULL;
	cTest.pWindow->SetCommands(NULL);
	pCommands = NULL;
	cTest.Kill();
	szLog.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A game controller's buttons and sticks: bound alone, globally or in a
// context, and nothing else; a stick is pressed a quarter of the way and
// its held command is told how far it's pushed as it moves.
//
//////////////////////////////////////////////////////////////////////////
void TestKeymapGamepad(void)
{
	CChars					szLog;
	CKeymapTestWindow		cTest;
	CKeymapTestCommands		cRun;
	Ptr<CCommandSet>		pCommands;
	Ptr<CCommand>			pJump;
	Ptr<CCommand>			pWalk;
	Ptr<CKeyCaptureField>	pField;
	CChars					szText;
	SLogConfig				sLogConfig;

	szLog.Init();
	cTest.Init(&szLog);
	cRun.mpszLog = &szLog;
	cRun.mbEnabled = true;
	AssertTrue(cTest.cInput.AddContext("Walking", NULL, true));

	//Bound before the controller is added: it's given them when it is.
	pCommands = OTMalloc<CCommandSet>();
	cTest.pWindow->SetCommands(pCommands);
	pJump = pCommands->Add("Jump", "Jump", "Gamepad A", Ptr<CImageCel>(), &cRun, &CKeymapTestCommands::Run);
	pWalk = pCommands->AddHeld("Walk", "Walk", NULL, Ptr<CImageCel>(), &cRun, &CKeymapTestCommands::HeldValue);
	pWalk->SetContext("Walking");
	pWalk->AddDefaultKeys("W");
	pWalk->AddDefaultKeys("Gamepad Left Stick Up");
	AssertTrue(pCommands->BindKeys(&cTest.cInput));
	AssertTrue(cTest.cInput.AddGamepad(cTest.cDevices.GetGamepad()));
	AssertFalse(cTest.cInput.AddGamepad(cTest.cDevices.GetGamepad()));
	cTest.FocusField();

	//A button bound everywhere; one bound to nothing is only its key event.
	cTest.cDevices.Gamepad("Gamepad A", 1.0f);
	cTest.cDevices.Gamepad("Gamepad A", 0.0f);
	cTest.cDevices.Gamepad("Gamepad B", 1.0f);
	cTest.cDevices.Gamepad("Gamepad B", 0.0f);
	AssertLog("Jump;");
	AssertTrue(cTest.cInput.IsBound("Gamepad A", NULL));

	//The stick in the context: nothing a little off centre, then held, told again as it moves, and let go.
	cTest.pField->mszContext = "Walking";
	cTest.cDevices.Gamepad("Gamepad Left Stick Up", 0.1f);
	AssertLog("");
	cTest.cDevices.Gamepad("Gamepad Left Stick Up", 0.4f);
	AssertLog("Walk(down 40);");
	cTest.cDevices.Gamepad("Gamepad Left Stick Up", 1.0f);
	AssertLog("Walk(down 100);");
	AssertTrue(pWalk->IsDown());
	cTest.cDevices.Gamepad("Gamepad Left Stick Up", 0.1f);
	AssertLog("Walk(up 0);");
	AssertFalse(pWalk->IsDown());

	//A key is pushed all the way.
	cTest.cDevices.Tap("W");
	AssertLog("Walk(down 100);Walk(up 0);");
	cTest.pField->mszContext = NULL;
	cTest.cDevices.Gamepad("Gamepad Left Stick Up", 1.0f);
	cTest.cDevices.Gamepad("Gamepad Left Stick Up", 0.0f);
	AssertLog("");

	//Its keys, by name, are bound alone.
	AssertTrue(CComponentInput::IsGamepadKeys("Gamepad A"));
	AssertTrue(CComponentInput::IsGamepadKeys("Control+Gamepad A"));
	AssertFalse(CComponentInput::IsGamepadKeys("Button 2"));
	AssertFalse(CComponentInput::IsMouseKeys("Gamepad A"));
	sLogConfig = gcLogger.SetSilent();
	AssertFalse(cTest.cInput.BindKeys("Control+Gamepad B", CIC_Command, NULL));
	AssertFalse(cTest.cInput.BindKeys("Shift+Gamepad B", CIC_Command, "Walking"));
	gcLogger.SetConfig(&sLogConfig);
	szText.Init();
	AssertFalse(CheckCommandKeys(&pJump, COMPONENT_INPUT_GLOBAL_CONTEXT, pJump->GetKeyList(), "Control+Gamepad B", &cTest.cInput, &szText));
	AssertString("Ctrl+Gamepad B can't be its shortcut: a game controller's button or stick is a shortcut alone.", szText.Text());
	AssertTrue(CheckCommandKeys(&pJump, COMPONENT_INPUT_GLOBAL_CONTEXT, pJump->GetKeyList(), "Gamepad B", &cTest.cInput, &szText));
	AssertString("Gamepad B is free.", szText.Text());
	szText.Clear();
	AssertTrue(pWalk->AppendAllKeysText(&szText, " or "));
	AssertString("W or Gamepad Left Stick Up", szText.Text());
	szText.Kill();

	//Moved off it, the button gives nothing.
	AssertTrue(cTest.cInput.UnbindKeys("Gamepad A", NULL));
	cTest.cDevices.Gamepad("Gamepad A", 1.0f);
	cTest.cDevices.Gamepad("Gamepad A", 0.0f);
	AssertLog("");

	//Add Shortcut's field captures a button alone, whatever the keyboard holds.
	pField = OTMalloc<CKeyCaptureField>(cTest.pWindow, CJewelTheme::CreateDarkTheme(cTest.pWindow, GenerateMenuFont(cTest.pWindow)));
	AssertTrue(cTest.pGrid->AddComponent(pField, 0, 1, 2, 1, 1, 1));
	cTest.pWindow->Layout();
	cTest.pWindow->GetFocus()->SetFocus(pField);
	cTest.cDevices.Press("Left Shift");
	cTest.cDevices.Gamepad("Gamepad B", 1.0f);
	cTest.cDevices.Gamepad("Gamepad B", 0.0f);
	cTest.cDevices.Release("Left Shift");
	AssertString("Gamepad B", pField->GetKeys());
	AssertLog("");

	pField = NULL;
	pWalk = NULL;
	pJump = NULL;
	cTest.pWindow->SetCommands(NULL);
	pCommands = NULL;
	cTest.Kill();
	szLog.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestKeymap(void)
{
	BeginTests();
	ObjectsInit();

	TestKeymapUnbindKeys();
	TestKeymapContexts();
	TestKeymapContextFocus();
	TestKeymapCommandContexts();
	TestKeymapGiver();
	TestKeymapEditorKeys();
	TestKeymapInsert();
	TestKeymapDialog();
	TestKeymapCommands();
	TestKeymapHeldCommands();
	TestKeymapMouseButtons();
	TestKeymapGamepad();
	TestKeymapWindowCommands();
	TestKeymapFullscreen();
	TestKeymapEditCommands();
	TestKeymapEditCommandsStandard();
	TestKeymapFile();
	TestKeymapCapture();
	TestKeymapCaptureWhere();
	TestKeymapKeyQueries();

	ObjectsFlush();
	ObjectsKill();
	TestStatistics();
}
