#include "BaseLib/GlobalMemoryAllocator.h"
#include "StandardLib/Objects.h"
#include "InputLib/Input.h"
#include "InputLib/NativeInput.h"
#include "InputLib/EvdevGamepad.h"
#include "WindowLib/Window.h"
#include "WindowLib/GridContainer.h"
#include "WindowLib/ComponentInput.h"
#include "WindowLib/CommandSet.h"
#include "WinRefLib/WinRefWindowFactory.h"
#include "TestLib/Assert.h"
#include "TickTestRefWindow.h"
#include "DataTestRefWindow.h"
#include "InputTestComponent.h"


#define AssertLog(e)	AssertString(e, szLog.Text()); szLog.Clear()


//////////////////////////////////////////////////////////////////////////
//
// Stands in for X11Lib's input: one game controller described by
// WinInputLib's standard gamepad and given the kernel's events, as an
// event device would read, through a CEvdevGamepad.
//
//////////////////////////////////////////////////////////////////////////
class CTestEvdevInput : public CNativeInput
{
public:
	CComponentInput*	mpcComponentInput;
	CEvdevGamepad		mcGamepad;
	int					miGamepad;
	bool				mbChanged;

	void Init(void)
	{
		mpcComponentInput = NULL;
		mcGamepad.Init();
		miGamepad = -1;
		mbChanged = false;
	}

	void Kill(void) override
	{
		mcGamepad.Kill();
	}

	void AddDevicesTo(CInputDevices* pcDevices) override
	{
		CInputDevice*	pcDevice;

		pcDevice = pcDevices->CreateDevice(pcDevices->GetDescription("XInput Gamepad: Standard XBox 360 Gamepad"));
		pcDevice->GenerateRestState();
		miGamepad = pcDevice->GetDeviceID();
	}

	void Update(CInputDevices* pcDevices, uint32 uiSequence) override
	{
		if (mbChanged)
		{
			pcDevices->GetDevice(miGamepad)->Process(mcGamepad.GetState(), uiSequence);
			mbChanged = false;
		}
	}

	//One event then the end of its report.
	void Report(uint16 uiType, uint16 uiCode, int32 iValue)
	{
		mcGamepad.Event(uiType, uiCode, iValue);
		mbChanged = mcGamepad.Event(EVDEV_EV_SYN, EVDEV_SYN_REPORT, 0);
		mpcComponentInput->Update();
	}

	void Button(uint16 uiCode, bool bDown) { Report(EVDEV_EV_KEY, uiCode, bDown ? 1 : 0); }
	void Axis(uint16 uiCode, int32 iValue) { Report(EVDEV_EV_ABS, uiCode, iValue); }
};


//Logs the commands run, and held ones with how far they're pushed in hundredths.
class CTestGamepadCommands
{
public:
	CChars*	mpszLog;

	void Run(CCommand* pcCommand)
	{
		mpszLog->Append(pcCommand->GetName());
		mpszLog->Append(';');
	}

	void Held(CCommand* pcCommand, bool bDown)
	{
		mpszLog->Append(pcCommand->GetName());
		mpszLog->Append(bDown ? "(down " : "(up ");
		mpszLog->Append((int)(pcCommand->GetValue() * 100.0f + 0.5f));
		mpszLog->Append(");");
	}
};


//////////////////////////////////////////////////////////////////////////
//
// The kernel's events as XInput's state: the buttons by where they are,
// the sticks' Y up, an axis's range the controller's, the direction pad
// a hat, a report counted only once it ends, and one with events lost
// ignored.
//
//////////////////////////////////////////////////////////////////////////
void TestComponentInputGamepadEvdev(void)
{
	CEvdevGamepad		cGamepad;
	SEvdevGamepadState*	psState;

	cGamepad.Init();
	psState = cGamepad.GetState();
	AssertFalse(cGamepad.Event(EVDEV_EV_KEY, EVDEV_BTN_SOUTH, 1));
	AssertInt(0, psState->wButtons);
	AssertTrue(cGamepad.Event(EVDEV_EV_SYN, EVDEV_SYN_REPORT, 0));
	AssertInt(0x1000, psState->wButtons);
	AssertFalse(cGamepad.Event(EVDEV_EV_SYN, EVDEV_SYN_REPORT, 0));
	cGamepad.Event(EVDEV_EV_KEY, EVDEV_BTN_SOUTH, 0);
	cGamepad.Event(EVDEV_EV_KEY, EVDEV_BTN_WEST, 1);
	cGamepad.Event(EVDEV_EV_KEY, EVDEV_BTN_NORTH, 1);
	cGamepad.Event(EVDEV_EV_KEY, EVDEV_BTN_TL, 1);
	cGamepad.Event(EVDEV_EV_KEY, EVDEV_BTN_START, 1);
	AssertTrue(cGamepad.Event(EVDEV_EV_SYN, EVDEV_SYN_REPORT, 0));
	AssertInt(0x4000 | 0x8000 | 0x0100 | 0x0010, psState->wButtons);

	//Sticks: the kernel's up is negative.
	cGamepad.Event(EVDEV_EV_ABS, EVDEV_ABS_X, 32767);
	cGamepad.Event(EVDEV_EV_ABS, EVDEV_ABS_Y, -32768);
	cGamepad.Event(EVDEV_EV_ABS, EVDEV_ABS_RY, 32767);
	AssertTrue(cGamepad.Event(EVDEV_EV_SYN, EVDEV_SYN_REPORT, 0));
	AssertInt(32767, psState->sThumbLX);
	AssertInt(32767, psState->sThumbLY);
	AssertInt(-32767, psState->sThumbRY);
	cGamepad.Event(EVDEV_EV_ABS, EVDEV_ABS_Y, 0);
	cGamepad.Event(EVDEV_EV_SYN, EVDEV_SYN_REPORT, 0);
	AssertInt(0, psState->sThumbLY);

	//A stick of 0 to 255, as many controllers' are, and a trigger of 0 to 1023.
	cGamepad.SetAxisRange(EVDEV_ABS_X, 0, 255);
	cGamepad.SetAxisRange(EVDEV_ABS_Z, 0, 1023);
	cGamepad.Event(EVDEV_EV_ABS, EVDEV_ABS_X, 0);
	cGamepad.Event(EVDEV_EV_ABS, EVDEV_ABS_Z, 1023);
	cGamepad.Event(EVDEV_EV_SYN, EVDEV_SYN_REPORT, 0);
	AssertInt(-32767 - 1, psState->sThumbLX);  //Not -32768: where int is 16 bits that is a long, and no AssertInt takes it.
	AssertInt(255, psState->bLeftTrigger);
	cGamepad.Event(EVDEV_EV_ABS, EVDEV_ABS_X, 255);
	cGamepad.Event(EVDEV_EV_ABS, EVDEV_ABS_Z, 0);
	cGamepad.Event(EVDEV_EV_KEY, EVDEV_BTN_TR2, 1);
	cGamepad.Event(EVDEV_EV_SYN, EVDEV_SYN_REPORT, 0);
	AssertInt(32767, psState->sThumbLX);
	AssertInt(0, psState->bLeftTrigger);
	AssertInt(255, psState->bRightTrigger);

	//The direction pad as a hat: up is negative.
	cGamepad.Event(EVDEV_EV_ABS, EVDEV_ABS_HAT0Y, -1);
	cGamepad.Event(EVDEV_EV_ABS, EVDEV_ABS_HAT0X, 1);
	cGamepad.Event(EVDEV_EV_SYN, EVDEV_SYN_REPORT, 0);
	AssertInt(0x0001 | 0x0008, psState->wButtons & 0x000F);
	cGamepad.Event(EVDEV_EV_ABS, EVDEV_ABS_HAT0Y, 0);
	cGamepad.Event(EVDEV_EV_ABS, EVDEV_ABS_HAT0X, 0);
	cGamepad.Event(EVDEV_EV_SYN, EVDEV_SYN_REPORT, 0);
	AssertInt(0, psState->wButtons & 0x000F);

	//Events lost: the rest of the report is ignored.
	cGamepad.Event(EVDEV_EV_SYN, EVDEV_SYN_DROPPED, 0);
	cGamepad.Event(EVDEV_EV_KEY, EVDEV_BTN_EAST, 1);
	AssertFalse(cGamepad.Event(EVDEV_EV_SYN, EVDEV_SYN_REPORT, 0));
	AssertInt(0, psState->wButtons & 0x2000);
	cGamepad.Event(EVDEV_EV_KEY, EVDEV_BTN_EAST, 1);
	AssertTrue(cGamepad.Event(EVDEV_EV_SYN, EVDEV_SYN_REPORT, 0));
	AssertInt(0x2000, psState->wButtons & 0x2000);
	cGamepad.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A controller described by WinInputLib's standard gamepad: added with
// AddGamepads, its sources named "Gamepad ...", a button bound runs its
// command, the left stick pushed up a held command as far as it's
// pushed, and the stick read as it is now (GetSourceValue, GetSourceAxis).
//
//////////////////////////////////////////////////////////////////////////
void TestComponentInputGamepadDevice(void)
{
	Ptr<CWinRefWindowFactory>	pNativeFactory;

	pNativeFactory = OMalloc<CWinRefWindowFactory>(&gcMemoryAllocator, 64, 32, (char*)NULL);
	{
		Ptr<CWindow>				pTestWindow;
		Ptr<CGridContainer>			pGrid;
		Ptr<CInputTestComponent>	pA;
		Ptr<CTickTestRefWindow>		pTick;
		SDataTestRefWindow			cData;
		CPointer					pNull;
		CChars						szLog;
		Ptr<CInput>					pInput;
		CTestEvdevInput				cEvdev;
		Ptr<CWindowInputSource>		pInputSource;
		CComponentInput				cComponentInput;
		Ptr<CCommandSet>			pCommands;
		CTestGamepadCommands		cRun;

		szLog.Init();
		pTick = OMalloc<CTickTestRefWindow>(&cData, 1);
		pTestWindow = OMalloc<CWindow>("Gamepad Window", &pNativeFactory, pTick, pNull, CFT_RGB, CCO_RGB, CRGB_24bit, ARGB_None);
		ORoot()->Add(pTestWindow);
		pGrid = OMalloc<CGridContainer>(pTestWindow);
		pTestWindow->SetContainer(pGrid);
		pA = OMalloc<CInputTestComponent>(pTestWindow, "A", &szLog, true);
		AssertTrue(pGrid->AddComponent(pA, 0, 0, 1, 1, 1, 1));
		pTestWindow->Layout();

		pInput = OMalloc<CInput>((CNativeInput*)NULL);
		ORoot()->Add(pInput);
		AssertTrue(pInput->Read("../../../Libraries/WinInputLib/xml"));
		cEvdev.Init();
		AssertTrue(pInput->AddNativeInput(&cEvdev));
		pInputSource = OMalloc<CWindowInputSource>(pInput);
		cComponentInput.Init(&pInputSource, &pTestWindow);
		cEvdev.mpcComponentInput = &cComponentInput;
		AssertSize(1, cComponentInput.AddGamepads());
		pTestWindow->SetComponentInput(&cComponentInput);

		cRun.mpszLog = &szLog;
		pCommands = OMalloc<CCommandSet>();
		pTestWindow->SetCommands(pCommands);
		pCommands->Add("Jump", "Jump", "Gamepad A", Ptr<CImageCel>(), &cRun, &CTestGamepadCommands::Run);
		pCommands->AddHeld("Walk", "Walk", "Gamepad Left Stick Up", Ptr<CImageCel>(), &cRun, &CTestGamepadCommands::Held);
		AssertTrue(pCommands->BindKeys(&cComponentInput));

		//Nothing has the focus: a button's key event goes nowhere, but what it's bound to runs.
		cEvdev.Button(EVDEV_BTN_SOUTH, true);
		AssertTrue(cComponentInput.IsSourceDown("Gamepad A"));
		cEvdev.Button(EVDEV_BTN_SOUTH, false);
		AssertFalse(cComponentInput.IsSourceDown("Gamepad A"));
		AssertLog("Jump;");
		cEvdev.Button(EVDEV_BTN_NORTH, true);
		AssertTrue(cComponentInput.IsSourceDown("Gamepad Y"));
		cEvdev.Button(EVDEV_BTN_NORTH, false);
		cEvdev.Axis(EVDEV_ABS_Z, 255);
		AssertTrue(cComponentInput.IsSourceDown("Gamepad Left Trigger"));
		cEvdev.Axis(EVDEV_ABS_Z, 0);
		AssertFalse(cComponentInput.IsSourceDown("Gamepad Left Trigger"));
		AssertLog("");

		//A little off centre is nothing; pushed further, the walk is as fast as it's pushed.
		cEvdev.Axis(EVDEV_ABS_Y, -4096);
		AssertString("", szLog.Text());
		cEvdev.Axis(EVDEV_ABS_Y, -16384);
		cEvdev.Axis(EVDEV_ABS_Y, -32768);
		cEvdev.Axis(EVDEV_ABS_Y, 0);
		cEvdev.Axis(EVDEV_ABS_Y, 32767);
		AssertString("Walk(down 50);Walk(down 100);Walk(up 0);", szLog.Text());
		szLog.Clear();

		//Read now, as a game reads its stick each step: nothing inside the dead zone, then from its edge to all the way.
		cEvdev.Axis(EVDEV_ABS_Y, 0);
		AssertFloat(0.0f, cComponentInput.GetSourceValue("Gamepad Left Stick Up"), 3);
		cEvdev.Axis(EVDEV_ABS_Y, -2048);
		AssertFloat(0.0f, cComponentInput.GetSourceValue("Gamepad Left Stick Up"), 3);
		AssertTrue(cComponentInput.GetSourceValue("Gamepad Left Stick Up", 0.0f) > 0.0f);
		cEvdev.Axis(EVDEV_ABS_Y, -16384);
		AssertFloat(0.5f, cComponentInput.GetSourceValue("Gamepad Left Stick Up", 0.0f), 2);
		AssertFloat(0.4f / 0.9f, cComponentInput.GetSourceValue("Gamepad Left Stick Up"), 2);
		AssertFloat(0.4f / 0.9f, cComponentInput.GetSourceAxis("Gamepad Left Stick Down", "Gamepad Left Stick Up"), 2);
		AssertFloat(0.0f, cComponentInput.GetSourceValue("Gamepad Left Stick Down"), 3);
		//Straight to the other side: the half it left reads 0, not where it was.
		cEvdev.Axis(EVDEV_ABS_Y, 32767);
		AssertFloat(0.0f, cComponentInput.GetSourceValue("Gamepad Left Stick Up"), 3);
		AssertFloat(-1.0f, cComponentInput.GetSourceAxis("Gamepad Left Stick Down", "Gamepad Left Stick Up"), 2);
		cEvdev.Axis(EVDEV_ABS_X, -32768);
		AssertFloat(-1.0f, cComponentInput.GetSourceAxis("Gamepad Left Stick Left", "Gamepad Left Stick Right"), 2);
		AssertFloat(1.0f, cComponentInput.GetSourceValue("Gamepad Left Stick Left"), 2);

		//Forgotten as the window loses the focus: at rest until let go.
		pInputSource->ForgetDown();
		AssertFloat(0.0f, cComponentInput.GetSourceValue("Gamepad Left Stick Left"), 3);
		cEvdev.Axis(EVDEV_ABS_X, 0);
		cEvdev.Axis(EVDEV_ABS_Y, 0);
		cEvdev.Axis(EVDEV_ABS_X, 32767);
		AssertFloat(1.0f, cComponentInput.GetSourceAxis("Gamepad Left Stick Left", "Gamepad Left Stick Right"), 2);
		cEvdev.Axis(EVDEV_ABS_X, 0);
		AssertFloat(0.0f, cComponentInput.GetSourceAxis("Gamepad Left Stick Left", "Gamepad Left Stick Right"), 3);
		szLog.Clear();

		pTestWindow->SetCommands(NULL);
		pCommands = NULL;
		pTestWindow->SetComponentInput(NULL);
		cComponentInput.Kill();
		cEvdev.mpcComponentInput = NULL;
		pInputSource = NULL;
		ORoot()->Remove(pInput);
		pInput = NULL;
		cEvdev.Kill();

		ORoot()->Remove(pTestWindow);
		pTestWindow = NULL;
		pTick = NULL;
		pGrid = NULL;
		pA = NULL;
		szLog.Kill();
	}

	pNativeFactory = NULL;
	AssertSize(0, gcObjects.NumFreeObjects());
	AssertTrue(ORoot()->RemoveAll());
	AssertSize(2, gcObjects.NumMemoryIndexes());
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestComponentInputGamepad(void)
{
	BeginTests();
	ObjectsInit();

	TestComponentInputGamepadEvdev();
	TestComponentInputGamepadDevice();

	ObjectsFlush();
	ObjectsKill();
	TestStatistics();
}
