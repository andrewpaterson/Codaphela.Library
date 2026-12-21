#include "BaseLib/Logger.h"
#include "BaseLib/TypeNames.h"
#include "BaseLib/TypeConverter.h"
#include "BaseLib/GlobalDataTypesIO.h"
#include "BaseLib/Timer.h"
#include "StandardLib/Objects.h"
#include "InputLib/Input.h"
//#include "WinInputLib/WinInput.h"
#include "TestLib/Assert.h"
#include "Player.h"


struct STestEventValue
{
	char*	szName;
	float	fValue;
};


typedef CArrayTemplate<STestEventValue> CArrayTestEventValue;


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void AssertEvents(CInput* pcInput, CProgramDeviceDetail* pcDetail, CPlayer* pcPlayer, char* szExpectedAction, char* szFirstEvent, ...)
{
	va_list						vaMarker;
	char*						pc;
	size						iCount;
	CArrayTestEventValue		cArray;
	size						iLen;
	float						fValue;
	size						i;
	STestEventValue*			pcEvent;

	cArray.Init();
	pcPlayer->GetEvents()->ReInit();

	iCount = 0;
	pc = szFirstEvent;
	va_start(vaMarker, szFirstEvent);
	while (pc != NULL)
	{
		pcEvent =  cArray.Add();

		pcEvent->szName = pc;
		iLen = (int)strlen(pc);
		fValue = (float)atof(&pc[iLen+1]);
		pcEvent->fValue = fValue;

		iCount++;
		pc = va_arg(vaMarker, char*);
	}

	for (i = 0; i < cArray.NumElements()-1; i++)
	{
		pcEvent = cArray.Get(i);
		pcDetail->AddEvent(pcEvent->szName, pcEvent->fValue);
		pcInput->Update();
		AssertSize(0, pcPlayer->GetEvents()->NumElements());
	}

	pcEvent = cArray.Get(i);
	pcDetail->AddEvent(pcEvent->szName, pcEvent->fValue);
	pcInput->Update();
	AssertSize(1, pcPlayer->GetEvents()->NumElements());
	AssertString(szExpectedAction, pcPlayer->GetEvents()->GetText(0));

	cArray.Kill();

	va_end(vaMarker);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
CProgramDeviceDetail* AddProgrammaticDevice(CProgramInput*	pcProgram)
{
	CProgramDeviceDetail*	pcDetail;

	pcDetail = pcProgram->AddDetail("Programmatic: Device 1", "Happy Device");
	pcDetail->AddSource("W");
	pcDetail->AddSource("A");
	pcDetail->AddSource("S");
	pcDetail->AddSource("D");
	pcDetail->AddSource("Left Control");
	pcDetail->AddSource("Space");
	pcDetail->AddSource("Cursor Left");
	pcDetail->AddSource("Cursor Right");
	pcDetail->AddSource("Cursor Up");
	pcDetail->AddSource("Cursor Down");
	pcDetail->AddSource("Right Control");
	pcDetail->AddSource("Left Shift");
	pcDetail->AddSource("B");
	return pcDetail;
}


//////////////////////////////////////////////////////////////////////////
//
// Adds one input, updates at uiTime and checks what the chords let
// through, as "Source value" or "[Chord]" separated by ", ".
//
//////////////////////////////////////////////////////////////////////////
void AssertChordsEvents(CInput* pcInput, CProgramDeviceDetail* pcDetail, CInputVirtualDevice* pcVirtual, char* szSource, float fValue, uint32 uiTime, char* szExpected)
{
	CChars					sz;
	CChars						szExpectedAt;
	CArrayInputChordsEvent*		pasEvents;
	SInputChordsEvent*			psEvent;
	CArrayInputDeviceTimeValue*	pasHistory;
	SInputDeviceTimeValue*		psHistory;
	size						i;

	if (szSource)
	{
		pcDetail->AddEvent(szSource, fValue);
	}
	pcInput->Update(uiTime);

	//The time is in both so a failure says which update it was.
	szExpectedAt.Init();
	szExpectedAt.Append((int)uiTime);
	szExpectedAt.Append(": ");
	szExpectedAt.Append(szExpected);

	sz.Init();
	sz.Append((int)uiTime);
	sz.Append(": ");
	pasEvents = pcVirtual->GetChords()->GetEvents();
	for (i = 0; i < pasEvents->NumElements(); i++)
	{
		psEvent = pasEvents->Get(i);
		if (i != 0)
		{
			sz.Append(", ");
		}
		if (psEvent->pcChord)
		{
			sz.Append("[");
			sz.Append(psEvent->pcChord->GetAction()->GetName());
			sz.Append("]");
		}
		else
		{
			sz.Append(psEvent->sValue.pcSource->GetFriendlyName());
			sz.Append(" ");
			sz.Append((int)psEvent->sValue.fValue);
		}
	}
	//On a failure the held inputs are shown too; c is carried.
	if (strcmp(szExpectedAt.Text(), sz.Text()) != 0)
	{
		pasHistory = &pcVirtual->GetChords()->macHistory;
		sz.Append(" | held:");
		for (i = 0; i < pasHistory->NumElements(); i++)
		{
			psHistory = pasHistory->Get(i);
			sz.Append(" ");
			sz.Append(psHistory->pcSource->GetFriendlyName());
			sz.Append((int)psHistory->fValue);
			sz.Append(psHistory->bCarried ? "c" : "");
		}
		sz.Append(pcVirtual->GetChords()->mpcPending ? " (pending)" : "");
	}
	AssertString(szExpectedAt.Text(), sz.Text());
	sz.Kill();
	szExpectedAt.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Left Control and Space, in either order, within the eviction age.
//
//////////////////////////////////////////////////////////////////////////
void TestInputChordsHeldAndEvicted(void)
{
	Ptr<CInput>					pInput;
	CPlayer						cPlayer;
	CProgramDeviceDetail*		pcDetail;
	CInputVirtualDevice*		pcVirtual;
	CInputDevice*				pcDevice;
	CInputChord*				pcChord;
	CGroupInputChordCriteria*	pcGroup;
	COrderedInputChordCriteria*	pcOrdered;

	pInput = OPMalloc<CInput>((CNativeInput*)NULL);
	ORoot()->Add(pInput);
	pcDetail = AddProgrammaticDevice(pInput->GetProgramInput());
	pInput->AddProgramInput();
	cPlayer.Init();

	pcDevice = pInput->GetDevices()->GetFirstVirtualDeviceInCategoryKeyboard(pInput->GetProgramInput()->GetCategoryName(), false)->GetDefaultDevice();
	pcVirtual = pInput->GetDevices()->CreateVirtualDevice("Held");
	AssertBool(true, pcVirtual->AddSources(pcDevice, "W", "Left Control", "Space", NULL));

	pcChord = pcVirtual->AddChordAction(pInput->GetActions()->AddAction("Control Space", &cPlayer, &CPlayer::Up));
	pcGroup = pcChord->AsGroup();
	pcGroup->AddActiveAction(pcChord->AddEvaluatorSpecificSource(pcDevice, pcDevice->GetSource("Left Control"), ICT_Toggle));
	pcGroup->AddActiveAction(pcChord->AddEvaluatorSpecificSource(pcDevice, pcDevice->GetSource("Space"), ICT_Toggle));
	AssertBool(true, pcChord->Done());

	//Tap control then Space: control is let go before the chord ends.
	pcChord = pcVirtual->AddChordAction(pInput->GetActions()->AddAction("Tap Control Space", &cPlayer, &CPlayer::Up));
	pcOrdered = pcChord->AsOrdered();
	pcOrdered->AddActiveAction(pcChord->AddEvaluatorSpecificSource(pcDevice, pcDevice->GetSource("Left Control"), ICT_Toggle));
	pcOrdered->AddInactiveAction(pcChord->AddEvaluatorSpecificSource(pcDevice, pcDevice->GetSource("Left Control"), ICT_Toggle));
	pcOrdered->AddActiveAction(pcChord->AddEvaluatorSpecificSource(pcDevice, pcDevice->GetSource("Space"), ICT_Toggle));
	AssertBool(true, pcChord->Done());
	pcVirtual->Enable();

	//W can't be part of a chord so it isn't held.
	AssertChordsEvents(&pInput, pcDetail, pcVirtual, "W", 1.0f, 0, "W 1");
	AssertChordsEvents(&pInput, pcDetail, pcVirtual, "W", 0.0f, 10, "W 0");

	//The chord completes in time; only the chord is let through.
	AssertChordsEvents(&pInput, pcDetail, pcVirtual, "Left Control", 1.0f, 1000, "");
	AssertChordsEvents(&pInput, pcDetail, pcVirtual, NULL, 0.0f, 1100, "");
	AssertChordsEvents(&pInput, pcDetail, pcVirtual, "Space", 1.0f, 1200, "[Control Space]");
	AssertSize(1, cPlayer.GetEvents()->NumElements());
	AssertString("Control Space: Up", cPlayer.GetEvents()->GetText(0));
	cPlayer.GetEvents()->ReInit();
	AssertChordsEvents(&pInput, pcDetail, pcVirtual, "Left Control", 0.0f, 1250, "Left Control 0");
	AssertChordsEvents(&pInput, pcDetail, pcVirtual, "Space", 0.0f, 1260, "Space 0");

	//Either order.
	AssertChordsEvents(&pInput, pcDetail, pcVirtual, "Space", 1.0f, 1500, "");
	AssertChordsEvents(&pInput, pcDetail, pcVirtual, "Left Control", 1.0f, 1550, "[Control Space]");
	AssertSize(1, cPlayer.GetEvents()->NumElements());
	cPlayer.GetEvents()->ReInit();
	AssertChordsEvents(&pInput, pcDetail, pcVirtual, "Space", 0.0f, 1600, "Space 0");
	AssertChordsEvents(&pInput, pcDetail, pcVirtual, "Left Control", 0.0f, 1610, "Left Control 0");

	//A held input never ages, however long until Space.
	AssertChordsEvents(&pInput, pcDetail, pcVirtual, "Left Control", 1.0f, 2000, "");
	AssertChordsEvents(&pInput, pcDetail, pcVirtual, NULL, 0.0f, 2400, "");
	AssertChordsEvents(&pInput, pcDetail, pcVirtual, "Space", 1.0f, 2500, "[Control Space]");
	AssertSize(1, cPlayer.GetEvents()->NumElements());
	cPlayer.GetEvents()->ReInit();

	//Control is still down so it is carried; Space again is the chord again.  The releases are let through.
	AssertChordsEvents(&pInput, pcDetail, pcVirtual, "Space", 0.0f, 2510, "Space 0");
	AssertChordsEvents(&pInput, pcDetail, pcVirtual, "Space", 1.0f, 2520, "[Control Space]");
	AssertChordsEvents(&pInput, pcDetail, pcVirtual, "Space", 0.0f, 2530, "Space 0");
	AssertChordsEvents(&pInput, pcDetail, pcVirtual, "Space", 1.0f, 2540, "[Control Space]");
	AssertSize(2, cPlayer.GetEvents()->NumElements());
	cPlayer.GetEvents()->ReInit();
	AssertChordsEvents(&pInput, pcDetail, pcVirtual, "Space", 0.0f, 2550, "Space 0");
	AssertChordsEvents(&pInput, pcDetail, pcVirtual, "Left Control", 0.0f, 2560, "Left Control 0");
	AssertChordsEvents(&pInput, pcDetail, pcVirtual, "Space", 1.0f, 2570, "");
	AssertChordsEvents(&pInput, pcDetail, pcVirtual, "Space", 0.0f, 2580, "Space 1, Space 0");

	//A press no chord can take is let through; the carried inputs were used by their chord so they aren't.
	AssertChordsEvents(&pInput, pcDetail, pcVirtual, "Left Control", 1.0f, 2600, "");
	AssertChordsEvents(&pInput, pcDetail, pcVirtual, "Space", 1.0f, 2610, "[Control Space]");
	cPlayer.GetEvents()->ReInit();
	AssertChordsEvents(&pInput, pcDetail, pcVirtual, "W", 1.0f, 2620, "W 1");
	AssertChordsEvents(&pInput, pcDetail, pcVirtual, "W", 0.0f, 2630, "W 0");
	AssertChordsEvents(&pInput, pcDetail, pcVirtual, "Space", 0.0f, 2640, "Space 0");
	AssertChordsEvents(&pInput, pcDetail, pcVirtual, "Left Control", 0.0f, 2650, "Left Control 0");

	//Once everything is let go a partial chord has 300ms from the last release.
	AssertChordsEvents(&pInput, pcDetail, pcVirtual, "Left Control", 1.0f, 2800, "");
	AssertChordsEvents(&pInput, pcDetail, pcVirtual, "Left Control", 0.0f, 2810, "");
	AssertChordsEvents(&pInput, pcDetail, pcVirtual, NULL, 0.0f, 3110, "");
	AssertChordsEvents(&pInput, pcDetail, pcVirtual, NULL, 0.0f, 3111, "Left Control 1, Left Control 0");
	AssertChordsEvents(&pInput, pcDetail, pcVirtual, "Left Control", 1.0f, 3200, "");
	AssertChordsEvents(&pInput, pcDetail, pcVirtual, "Left Control", 0.0f, 3210, "");
	AssertChordsEvents(&pInput, pcDetail, pcVirtual, "Space", 1.0f, 3500, "[Tap Control Space]");
	AssertSize(1, cPlayer.GetEvents()->NumElements());
	cPlayer.GetEvents()->ReInit();
	AssertChordsEvents(&pInput, pcDetail, pcVirtual, "Space", 0.0f, 3510, "Space 0");

	//An input that isn't the chord's next lets the held one through, in order.  Control is still down and can start a
	//chord so it is carried: Space after is still control and space, as shift held while typing is for shift+tab after.
	AssertChordsEvents(&pInput, pcDetail, pcVirtual, "Left Control", 1.0f, 4000, "");
	AssertChordsEvents(&pInput, pcDetail, pcVirtual, "W", 1.0f, 4050, "Left Control 1, W 1");
	AssertSize(0, cPlayer.GetEvents()->NumElements());
	AssertChordsEvents(&pInput, pcDetail, pcVirtual, "W", 0.0f, 4060, "W 0");
	AssertChordsEvents(&pInput, pcDetail, pcVirtual, "Space", 1.0f, 4070, "[Control Space]");
	AssertSize(1, cPlayer.GetEvents()->NumElements());
	cPlayer.GetEvents()->ReInit();
	AssertChordsEvents(&pInput, pcDetail, pcVirtual, "Space", 0.0f, 4080, "Space 0");
	AssertChordsEvents(&pInput, pcDetail, pcVirtual, "Left Control", 0.0f, 4090, "Left Control 0");
	AssertChordsEvents(&pInput, pcDetail, pcVirtual, "Space", 1.0f, 4100, "");
	AssertChordsEvents(&pInput, pcDetail, pcVirtual, "Space", 0.0f, 4110, "Space 1, Space 0");

	cPlayer.Kill();
	ORoot()->Remove(pInput);
	pInput = NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// How long until held inputs are evicted, so a window waiting for events
// wakes in time to let them through.  Nothing is waiting while nothing is
// held or something held is still down.
//
//////////////////////////////////////////////////////////////////////////
void TestInputChordsEvictionDelay(void)
{
	Ptr<CInput>					pInput;
	CPlayer						cPlayer;
	CProgramDeviceDetail*		pcDetail;
	CInputVirtualDevice*		pcVirtual;
	CInputDevice*				pcDevice;
	CInputChord*				pcChord;
	CGroupInputChordCriteria*	pcGroup;
	COrderedInputChordCriteria*	pcOrdered;
	CInputChords*				pcChords;
	uint32						uiDelay;

	pInput = OPMalloc<CInput>((CNativeInput*)NULL);
	ORoot()->Add(pInput);
	pcDetail = AddProgrammaticDevice(pInput->GetProgramInput());
	pInput->AddProgramInput();
	cPlayer.Init();

	pcDevice = pInput->GetDevices()->GetFirstVirtualDeviceInCategoryKeyboard(pInput->GetProgramInput()->GetCategoryName(), false)->GetDefaultDevice();
	pcVirtual = pInput->GetDevices()->CreateVirtualDevice("Delay");
	AssertBool(true, pcVirtual->AddSources(pcDevice, "W", "Left Control", "Space", NULL));
	pcChord = pcVirtual->AddChordAction(pInput->GetActions()->AddAction("Control Space", &cPlayer, &CPlayer::Up));
	pcGroup = pcChord->AsGroup();
	pcGroup->AddActiveAction(pcChord->AddEvaluatorSpecificSource(pcDevice, pcDevice->GetSource("Left Control"), ICT_Toggle));
	pcGroup->AddActiveAction(pcChord->AddEvaluatorSpecificSource(pcDevice, pcDevice->GetSource("Space"), ICT_Toggle));
	AssertBool(true, pcChord->Done());

	//Control tapped then Space: once control is let go the chord can still match, so control is held until it can't.
	pcChord = pcVirtual->AddChordAction(pInput->GetActions()->AddAction("Tap Control Space", &cPlayer, &CPlayer::Up));
	pcOrdered = pcChord->AsOrdered();
	pcOrdered->AddActiveAction(pcChord->AddEvaluatorSpecificSource(pcDevice, pcDevice->GetSource("Left Control"), ICT_Toggle));
	pcOrdered->AddInactiveAction(pcChord->AddEvaluatorSpecificSource(pcDevice, pcDevice->GetSource("Left Control"), ICT_Toggle));
	pcOrdered->AddActiveAction(pcChord->AddEvaluatorSpecificSource(pcDevice, pcDevice->GetSource("Space"), ICT_Toggle));
	AssertBool(true, pcChord->Done());
	pcVirtual->Enable();
	pcChords = pcVirtual->GetChords();

	//Nothing held.
	AssertChordsEvents(&pInput, pcDetail, pcVirtual, NULL, 0.0f, 0, "");
	AssertFalse(pcChords->GetEvictionDelay(&uiDelay));
	AssertChordsEvents(&pInput, pcDetail, pcVirtual, "W", 1.0f, 10, "W 1");
	AssertFalse(pcChords->GetEvictionDelay(&uiDelay));
	AssertChordsEvents(&pInput, pcDetail, pcVirtual, "W", 0.0f, 20, "W 0");

	//Held while it is down: it never ages.
	AssertChordsEvents(&pInput, pcDetail, pcVirtual, "Left Control", 1.0f, 1000, "");
	AssertFalse(pcChords->GetEvictionDelay(&uiDelay));
	AssertChordsEvents(&pInput, pcDetail, pcVirtual, NULL, 0.0f, 1500, "");
	AssertFalse(pcChords->GetEvictionDelay(&uiDelay));

	//Let go, the partial chord has 300ms from the release, so it is evicted by the update 301ms after it.
	AssertChordsEvents(&pInput, pcDetail, pcVirtual, "Left Control", 0.0f, 2000, "");
	AssertTrue(pcChords->GetEvictionDelay(&uiDelay));
	AssertInt(301, uiDelay);
	AssertChordsEvents(&pInput, pcDetail, pcVirtual, NULL, 0.0f, 2100, "");
	AssertTrue(pcChords->GetEvictionDelay(&uiDelay));
	AssertInt(201, uiDelay);
	AssertChordsEvents(&pInput, pcDetail, pcVirtual, NULL, 0.0f, 2300, "");
	AssertTrue(pcChords->GetEvictionDelay(&uiDelay));
	AssertInt(1, uiDelay);
	AssertChordsEvents(&pInput, pcDetail, pcVirtual, NULL, 0.0f, 2301, "Left Control 1, Left Control 0");
	AssertFalse(pcChords->GetEvictionDelay(&uiDelay));

	//A completed chord leaves nothing to evict.
	AssertChordsEvents(&pInput, pcDetail, pcVirtual, "Space", 1.0f, 3000, "");
	AssertChordsEvents(&pInput, pcDetail, pcVirtual, "Left Control", 1.0f, 3010, "[Control Space]");
	AssertFalse(pcChords->GetEvictionDelay(&uiDelay));
	AssertChordsEvents(&pInput, pcDetail, pcVirtual, "Space", 0.0f, 3020, "Space 0");
	AssertChordsEvents(&pInput, pcDetail, pcVirtual, "Left Control", 0.0f, 3030, "Left Control 0");
	AssertFalse(pcChords->GetEvictionDelay(&uiDelay));

	cPlayer.Kill();
	ORoot()->Remove(pInput);
	pInput = NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// A tapped key and then another, each chord with its own eviction age: a
// partial chord waits as long as the longest of the chords that could
// still match it, which can be shorter than the chords' 300ms.
//
//////////////////////////////////////////////////////////////////////////
void AddTapChord(CInput* pcInput, CPlayer* pcPlayer, CInputVirtualDevice* pcVirtual, CInputDevice* pcDevice, char* szName, char* szTapped, char* szNext, uint32 uiEvictionAge)
{
	CInputChord*				pcChord;
	COrderedInputChordCriteria*	pcOrdered;

	pcChord = pcVirtual->AddChordAction(pcInput->GetActions()->AddAction(szName, pcPlayer, &CPlayer::Up));
	pcOrdered = pcChord->AsOrdered();
	pcOrdered->AddActiveAction(pcChord->AddEvaluatorSpecificSource(pcDevice, pcDevice->GetSource(szTapped), ICT_Toggle));
	pcOrdered->AddInactiveAction(pcChord->AddEvaluatorSpecificSource(pcDevice, pcDevice->GetSource(szTapped), ICT_Toggle));
	pcOrdered->AddActiveAction(pcChord->AddEvaluatorSpecificSource(pcDevice, pcDevice->GetSource(szNext), ICT_Toggle));
	pcChord->SetEvictionAge(uiEvictionAge);
	AssertBool(true, pcChord->Done());
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestInputChordsEvictionAge(void)
{
	Ptr<CInput>					pInput;
	CPlayer						cPlayer;
	CProgramDeviceDetail*		pcDetail;
	CInputVirtualDevice*		pcVirtual;
	CInputDevice*				pcDevice;

	pInput = OPMalloc<CInput>((CNativeInput*)NULL);
	ORoot()->Add(pInput);
	pcDetail = AddProgrammaticDevice(pInput->GetProgramInput());
	pInput->AddProgramInput();
	cPlayer.Init();

	pcDevice = pInput->GetDevices()->GetFirstVirtualDeviceInCategoryKeyboard(pInput->GetProgramInput()->GetCategoryName(), false)->GetDefaultDevice();
	pcVirtual = pInput->GetDevices()->CreateVirtualDevice("Ages");
	AssertBool(true, pcVirtual->AddSources(pcDevice, "W", "B", "Left Control", "Space", NULL));
	AddTapChord(&pInput, &cPlayer, pcVirtual, pcDevice, "Slow", "Left Control", "Space", 500);
	AddTapChord(&pInput, &cPlayer, pcVirtual, pcDevice, "Usual", "Left Control", "W", 0);
	AddTapChord(&pInput, &cPlayer, pcVirtual, pcDevice, "Quick", "B", "W", 100);
	AddTapChord(&pInput, &cPlayer, pcVirtual, pcDevice, "Default", "Space", "W", 0);
	pcVirtual->Enable();

	//Control could start Slow or Usual, so it waits Slow's 500ms; Slow still matches after 300ms.
	AssertChordsEvents(&pInput, pcDetail, pcVirtual, "Left Control", 1.0f, 1000, "");
	AssertChordsEvents(&pInput, pcDetail, pcVirtual, "Left Control", 0.0f, 1010, "");
	AssertChordsEvents(&pInput, pcDetail, pcVirtual, NULL, 0.0f, 1400, "");
	AssertChordsEvents(&pInput, pcDetail, pcVirtual, "Space", 1.0f, 1450, "[Slow]");
	cPlayer.GetEvents()->ReInit();
	AssertChordsEvents(&pInput, pcDetail, pcVirtual, "Space", 0.0f, 1460, "Space 0");

	//Usual completes after 300ms too, while Slow could still match.
	AssertChordsEvents(&pInput, pcDetail, pcVirtual, "Left Control", 1.0f, 2000, "");
	AssertChordsEvents(&pInput, pcDetail, pcVirtual, "Left Control", 0.0f, 2010, "");
	AssertChordsEvents(&pInput, pcDetail, pcVirtual, "W", 1.0f, 2400, "[Usual]");
	cPlayer.GetEvents()->ReInit();
	AssertChordsEvents(&pInput, pcDetail, pcVirtual, "W", 0.0f, 2410, "W 0");

	//500ms after the release Control is let through.
	AssertChordsEvents(&pInput, pcDetail, pcVirtual, "Left Control", 1.0f, 3000, "");
	AssertChordsEvents(&pInput, pcDetail, pcVirtual, "Left Control", 0.0f, 3010, "");
	AssertChordsEvents(&pInput, pcDetail, pcVirtual, NULL, 0.0f, 3510, "");
	AssertChordsEvents(&pInput, pcDetail, pcVirtual, NULL, 0.0f, 3511, "Left Control 1, Left Control 0");

	//Quick waits only 100ms.
	AssertChordsEvents(&pInput, pcDetail, pcVirtual, "B", 1.0f, 4000, "");
	AssertChordsEvents(&pInput, pcDetail, pcVirtual, "B", 0.0f, 4010, "");
	AssertChordsEvents(&pInput, pcDetail, pcVirtual, NULL, 0.0f, 4110, "");
	AssertChordsEvents(&pInput, pcDetail, pcVirtual, NULL, 0.0f, 4111, "B 1, B 0");

	//A chord without its own age waits the chords' 300ms.
	AssertChordsEvents(&pInput, pcDetail, pcVirtual, "Space", 1.0f, 5000, "");
	AssertChordsEvents(&pInput, pcDetail, pcVirtual, "Space", 0.0f, 5010, "");
	AssertChordsEvents(&pInput, pcDetail, pcVirtual, NULL, 0.0f, 5310, "");
	AssertChordsEvents(&pInput, pcDetail, pcVirtual, NULL, 0.0f, 5311, "Space 1, Space 0");
	AssertSize(0, cPlayer.GetEvents()->NumElements());

	cPlayer.Kill();
	ORoot()->Remove(pInput);
	pInput = NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// The time of each value read by an update (CInputDeviceValue::uiTime):
// on uiTime's clock, as long before it as the native input said it had
// it (CInputDeviceValues::SetTick), but not before the last update.
//
//////////////////////////////////////////////////////////////////////////
void AssertValueTimes(CInputDevice* pcDevice, uint32 uiEarliest, uint32 uiLatest)
{
	CInputDeviceValue*	pcValue;
	size				uiValues;

	uiValues = 0;
	pcValue = pcDevice->GetInputValues()->StartIteration();
	while (pcValue)
	{
		AssertTrue((pcValue->uiTime >= uiEarliest) && (pcValue->uiTime <= uiLatest));
		uiValues++;
		pcValue = pcDevice->GetInputValues()->Iterate(pcValue);
	}
	AssertTrue(uiValues > 0);
}


//////////////////////////////////////////////////////////////////////////
//
// The chords judge an input's age from when it came, not when it was
// read (WindowThreads.txt item B): B tapped 150 ms before the update
// that read it is let through at the next, Quick's 100 ms having gone.
//
//////////////////////////////////////////////////////////////////////////
void TestInputChordsEventTimes(void)
{
	Ptr<CInput>				pInput;
	CPlayer					cPlayer;
	CProgramDeviceDetail*	pcDetail;
	CInputVirtualDevice*	pcVirtual;
	CInputDevice*			pcDevice;

	pInput = OPMalloc<CInput>((CNativeInput*)NULL);
	ORoot()->Add(pInput);
	pcDetail = AddProgrammaticDevice(pInput->GetProgramInput());
	pInput->AddProgramInput();
	cPlayer.Init();

	pcDevice = pInput->GetDevices()->GetFirstVirtualDeviceInCategoryKeyboard(pInput->GetProgramInput()->GetCategoryName(), false)->GetDefaultDevice();
	pcVirtual = pInput->GetDevices()->CreateVirtualDevice("Times");
	AssertBool(true, pcVirtual->AddSources(pcDevice, "W", "B", NULL));
	AddTapChord(&pInput, &cPlayer, pcVirtual, pcDevice, "Quick", "B", "W", 100);
	pcVirtual->Enable();

	//With no time given, an input came when it was read.
	AssertChordsEvents(&pInput, pcDetail, pcVirtual, NULL, 0.0f, 1000, "");
	pcDetail->AddEvent("W", 1.0f);
	pInput->Update(1010);
	AssertValueTimes(pcDevice, 1010, 1010);
	AssertChordsEvents(&pInput, pcDetail, pcVirtual, "W", 0.0f, 1020, "W 0");

	//Tapped 150 ms before the update at 1200 that reads it: Quick's 100 ms have gone, so it is let through at once.
	pcDevice->GetInputValues()->SetTick(GetDebugTickCount() - 150);
	pcDetail->AddEvent("B", 1.0f);
	AssertChordsEvents(&pInput, pcDetail, pcVirtual, "B", 0.0f, 1200, "B 1, B 0");
	pcDevice->GetInputValues()->SetTick(-1);
	AssertValueTimes(pcDevice, 1045, 1050);

	//Tapped as it is read, it waits the 100 ms.
	pcDetail->AddEvent("B", 1.0f);
	AssertChordsEvents(&pInput, pcDetail, pcVirtual, "B", 0.0f, 1250, "");
	AssertChordsEvents(&pInput, pcDetail, pcVirtual, NULL, 0.0f, 1350, "");
	AssertChordsEvents(&pInput, pcDetail, pcVirtual, NULL, 0.0f, 1351, "B 1, B 0");

	//Said to be long ago, it came no earlier than the last update.
	pcDevice->GetInputValues()->SetTick(GetDebugTickCount() - 100000);
	pcDetail->AddEvent("W", 1.0f);
	pInput->Update(1400);
	pcDevice->GetInputValues()->SetTick(-1);
	AssertValueTimes(pcDevice, 1351, 1351);

	cPlayer.Kill();
	ORoot()->Remove(pInput);
	pInput = NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// Both controls down in either order, then A down, then szLast down if
// it isn't NULL.  There are no releases in the chord.
//
//////////////////////////////////////////////////////////////////////////
void AddControlsChord(CInput* pcInput, CInputVirtualDevice* pcVirtual, CInputDevice* pcDevice, CPlayer* pcPlayer, char* szName, char* szLast)
{
	CInputChord*				pcChord;
	COrderedInputChordCriteria*	pcOrdered;
	CGroupInputChordCriteria*	pcGroup;

	pcChord = pcVirtual->AddChordAction(pcInput->GetActions()->AddAction(szName, pcPlayer, &CPlayer::Up));
	pcOrdered = pcChord->AsOrdered();
	pcGroup = pcOrdered->AddGroupAction();
	pcGroup->AddActiveAction(pcChord->AddEvaluatorSpecificSource(pcDevice, pcDevice->GetSource("Left Control"), ICT_Toggle));
	pcGroup->AddActiveAction(pcChord->AddEvaluatorSpecificSource(pcDevice, pcDevice->GetSource("Right Control"), ICT_Toggle));
	pcOrdered->AddActiveAction(pcChord->AddEvaluatorSpecificSource(pcDevice, pcDevice->GetSource("A"), ICT_Toggle));
	if (szLast)
	{
		pcOrdered->AddActiveAction(pcChord->AddEvaluatorSpecificSource(pcDevice, pcDevice->GetSource(szLast), ICT_Toggle));
	}
	pcChord->Done();
}


//////////////////////////////////////////////////////////////////////////
//
// The controls then A is the start of the controls then A then D.  The
// shorter waits to see if the longer matches.
//
//////////////////////////////////////////////////////////////////////////
void TestInputChordsPrefix(void)
{
	Ptr<CInput>					pInput;
	CPlayer						cPlayer;
	CProgramDeviceDetail*		pcDetail;
	CInputVirtualDevice*		pcVirtual;
	CInputDevice*				pcDevice;

	pInput = OPMalloc<CInput>((CNativeInput*)NULL);
	ORoot()->Add(pInput);
	pcDetail = AddProgrammaticDevice(pInput->GetProgramInput());
	pInput->AddProgramInput();
	cPlayer.Init();

	pcDevice = pInput->GetDevices()->GetFirstVirtualDeviceInCategoryKeyboard(pInput->GetProgramInput()->GetCategoryName(), false)->GetDefaultDevice();
	pcVirtual = pInput->GetDevices()->CreateVirtualDevice("Prefix");
	AssertBool(true, pcVirtual->AddSources(pcDevice, "W", "A", "D", "Left Control", "Right Control", NULL));
	AddControlsChord(&pInput, pcVirtual, pcDevice, &cPlayer, "Controls A", NULL);
	AddControlsChord(&pInput, pcVirtual, pcDevice, &cPlayer, "Controls A D", "D");
	pcVirtual->Enable();

	//The longer chord matches; the shorter is never called.
	AssertChordsEvents(&pInput, pcDetail, pcVirtual, "Left Control", 1.0f, 0, "");
	AssertChordsEvents(&pInput, pcDetail, pcVirtual, "Right Control", 1.0f, 10, "");
	AssertChordsEvents(&pInput, pcDetail, pcVirtual, "A", 1.0f, 20, "");
	AssertSize(0, cPlayer.GetEvents()->NumElements());
	AssertChordsEvents(&pInput, pcDetail, pcVirtual, "D", 1.0f, 30, "[Controls A D]");
	AssertSize(1, cPlayer.GetEvents()->NumElements());
	AssertString("Controls A D: Up", cPlayer.GetEvents()->GetText(0));
	cPlayer.GetEvents()->ReInit();
	AssertChordsEvents(&pInput, pcDetail, pcVirtual, "D", 0.0f, 40, "D 0");
	AssertChordsEvents(&pInput, pcDetail, pcVirtual, "A", 0.0f, 50, "A 0");
	AssertChordsEvents(&pInput, pcDetail, pcVirtual, "Left Control", 0.0f, 60, "Left Control 0");
	AssertChordsEvents(&pInput, pcDetail, pcVirtual, "Right Control", 0.0f, 70, "Right Control 0");

	//Letting go of A stops the longer chord so the shorter is called, then the release is let through.
	AssertChordsEvents(&pInput, pcDetail, pcVirtual, "Right Control", 1.0f, 1000, "");
	AssertChordsEvents(&pInput, pcDetail, pcVirtual, "Left Control", 1.0f, 1010, "");
	AssertChordsEvents(&pInput, pcDetail, pcVirtual, "A", 1.0f, 1020, "");
	AssertChordsEvents(&pInput, pcDetail, pcVirtual, "A", 0.0f, 1030, "[Controls A], A 0");
	AssertSize(1, cPlayer.GetEvents()->NumElements());
	AssertString("Controls A: Up", cPlayer.GetEvents()->GetText(0));
	cPlayer.GetEvents()->ReInit();
	AssertChordsEvents(&pInput, pcDetail, pcVirtual, "Left Control", 0.0f, 1040, "Left Control 0");
	AssertChordsEvents(&pInput, pcDetail, pcVirtual, "Right Control", 0.0f, 1050, "Right Control 0");

	//An input that isn't part of a chord does the same.
	AssertChordsEvents(&pInput, pcDetail, pcVirtual, "Left Control", 1.0f, 2000, "");
	AssertChordsEvents(&pInput, pcDetail, pcVirtual, "Right Control", 1.0f, 2010, "");
	AssertChordsEvents(&pInput, pcDetail, pcVirtual, "A", 1.0f, 2020, "");
	AssertChordsEvents(&pInput, pcDetail, pcVirtual, "W", 1.0f, 2030, "[Controls A], W 1");
	AssertSize(1, cPlayer.GetEvents()->NumElements());
	cPlayer.GetEvents()->ReInit();
	AssertChordsEvents(&pInput, pcDetail, pcVirtual, "W", 0.0f, 2040, "W 0");
	AssertChordsEvents(&pInput, pcDetail, pcVirtual, "A", 0.0f, 2050, "A 0");
	AssertChordsEvents(&pInput, pcDetail, pcVirtual, "Left Control", 0.0f, 2060, "Left Control 0");
	AssertChordsEvents(&pInput, pcDetail, pcVirtual, "Right Control", 0.0f, 2070, "Right Control 0");

	//Held down the shorter chord waits however long; letting go of A calls it.  The controls are carried, D can't use them.
	AssertChordsEvents(&pInput, pcDetail, pcVirtual, "Left Control", 1.0f, 3000, "");
	AssertChordsEvents(&pInput, pcDetail, pcVirtual, "Right Control", 1.0f, 3010, "");
	AssertChordsEvents(&pInput, pcDetail, pcVirtual, "A", 1.0f, 3020, "");
	AssertChordsEvents(&pInput, pcDetail, pcVirtual, NULL, 0.0f, 3500, "");
	AssertChordsEvents(&pInput, pcDetail, pcVirtual, "A", 0.0f, 3510, "[Controls A], A 0");
	AssertSize(1, cPlayer.GetEvents()->NumElements());
	AssertString("Controls A: Up", cPlayer.GetEvents()->GetText(0));
	cPlayer.GetEvents()->ReInit();
	AssertChordsEvents(&pInput, pcDetail, pcVirtual, "D", 1.0f, 3520, "D 1");

	//With the controls still down A again is the shorter chord again.
	AssertChordsEvents(&pInput, pcDetail, pcVirtual, "D", 0.0f, 3530, "D 0");
	AssertChordsEvents(&pInput, pcDetail, pcVirtual, "Left Control", 0.0f, 3540, "Left Control 0");
	AssertChordsEvents(&pInput, pcDetail, pcVirtual, "Right Control", 0.0f, 3550, "Right Control 0");
	AssertChordsEvents(&pInput, pcDetail, pcVirtual, "Left Control", 1.0f, 3600, "");
	AssertChordsEvents(&pInput, pcDetail, pcVirtual, "Right Control", 1.0f, 3610, "");
	AssertChordsEvents(&pInput, pcDetail, pcVirtual, "A", 1.0f, 3620, "");
	AssertChordsEvents(&pInput, pcDetail, pcVirtual, "A", 0.0f, 3630, "[Controls A], A 0");
	AssertChordsEvents(&pInput, pcDetail, pcVirtual, "A", 1.0f, 3640, "");
	AssertChordsEvents(&pInput, pcDetail, pcVirtual, "A", 0.0f, 3650, "[Controls A], A 0");
	AssertSize(2, cPlayer.GetEvents()->NumElements());
	cPlayer.GetEvents()->ReInit();

	cPlayer.Kill();
	ORoot()->Remove(pInput);
	pInput = NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// Left Control and Left Shift down in either order.
//
//////////////////////////////////////////////////////////////////////////
void AddControlShiftGroup(COrderedInputChordCriteria* pcOrdered, CInputChord* pcChord, CInputDevice* pcDevice)
{
	CGroupInputChordCriteria*	pcGroup;

	pcGroup = pcOrdered->AddGroupAction();
	pcGroup->AddActiveAction(pcChord->AddEvaluatorSpecificSource(pcDevice, pcDevice->GetSource("Left Control"), ICT_Toggle));
	pcGroup->AddActiveAction(pcChord->AddEvaluatorSpecificSource(pcDevice, pcDevice->GetSource("Left Shift"), ICT_Toggle));
}


//////////////////////////////////////////////////////////////////////////
//
// An ordered chord of the sources named, each pressed in turn; with
// szGroupWith the first is a group of it and that source, in either
// order.  Not Done.
//
//////////////////////////////////////////////////////////////////////////
static CInputChord* AddOrderedChord(CInput* pcInput, CPlayer* pcPlayer, CInputVirtualDevice* pcVirtual, CInputDevice* pcDevice, char* szName, char* szGroupWith, size uiNumSources,
									const char** paszSources)
{
	CInputChord*				pcChord;
	COrderedInputChordCriteria*	pcOrdered;
	CGroupInputChordCriteria*	pcGroup;
	size						i;

	pcChord = pcVirtual->AddChordAction(pcInput->GetActions()->AddAction(szName, pcPlayer, &CPlayer::Up));
	pcOrdered = pcChord->AsOrdered();
	for (i = 0; i < uiNumSources; i++)
	{
		if ((i == 0) && szGroupWith)
		{
			pcGroup = pcOrdered->AddGroupAction();
			pcGroup->AddActiveAction(pcChord->AddEvaluatorSpecificSource(pcDevice, pcDevice->GetSource(paszSources[0]), ICT_Toggle));
			pcGroup->AddActiveAction(pcChord->AddEvaluatorSpecificSource(pcDevice, pcDevice->GetSource(szGroupWith), ICT_Toggle));
		}
		else
		{
			pcOrdered->AddActiveAction(pcChord->AddEvaluatorSpecificSource(pcDevice, pcDevice->GetSource(paszSources[i]), ICT_Toggle));
		}
	}
	return pcChord;
}


//////////////////////////////////////////////////////////////////////////
//
// CInputChord::MatchesSameAs, through Done: a chord the same inputs would
// complete as one already there isn't added, and Done says which it
// matched.  A different key, a different modifier and a different order
// don't match; a group matches whichever way round it was made.  Chords
// of more inputs than the matching holds in itself (CHORD_OVERLAP_EMBEDDED
// in InputChord.cpp, 8) are matched the same way.
//
//////////////////////////////////////////////////////////////////////////
void TestInputChordsMatchSame(void)
{
	static const char*		aszControlA[] = { "Left Control", "A" };
	static const char*		aszControlB[] = { "Left Control", "B" };
	static const char*		aszShiftA[] = { "Left Shift", "A" };
	static const char*		aszAControl[] = { "A", "Left Control" };
	static const char*		aszShiftControl[] = { "Left Shift", "A" };
	static const char*		aszLong[] = { "A", "B", "A", "B", "A", "B", "A", "B", "A", "B", "W" };
	static const char*		aszLongOther[] = { "A", "B", "A", "B", "A", "B", "A", "B", "A", "B", "A" };
	static const char*		aszNine[] = { "A", "B", "A", "B", "A", "B", "A", "B", "W" };
	Ptr<CInput>				pInput;
	CPlayer					cPlayer;
	CInputVirtualDevice*	pcVirtual;
	CInputDevice*			pcDevice;
	CInputChord*			pcControlA;
	CInputChord*			pcGrouped;
	CInputChord*			pcLong;
	CInputChord*			pcChord;
	CInputChord*			pcMatching;

	pInput = OPMalloc<CInput>((CNativeInput*)NULL);
	ORoot()->Add(pInput);
	AddProgrammaticDevice(pInput->GetProgramInput());
	pInput->AddProgramInput();
	cPlayer.Init();

	pcDevice = pInput->GetDevices()->GetFirstVirtualDeviceInCategoryKeyboard(pInput->GetProgramInput()->GetCategoryName(), false)->GetDefaultDevice();
	pcVirtual = pInput->GetDevices()->CreateVirtualDevice("Match");
	AssertBool(true, pcVirtual->AddSources(pcDevice, "W", "A", "B", "Left Control", "Left Shift", NULL));

	pcControlA = AddOrderedChord(&pInput, &cPlayer, pcVirtual, pcDevice, "Control A", NULL, 2, aszControlA);
	AssertBool(true, pcControlA->Done(&pcMatching));
	AssertNull(pcMatching);

	//The same chord again matches the first, and isn't kept.
	pcChord = AddOrderedChord(&pInput, &cPlayer, pcVirtual, pcDevice, "Control A again", NULL, 2, aszControlA);
	AssertBool(false, pcChord->Done(&pcMatching));
	AssertPointer(pcControlA, pcMatching);

	//Another key, another modifier, the other order and one input more don't.
	pcChord = AddOrderedChord(&pInput, &cPlayer, pcVirtual, pcDevice, "Control B", NULL, 2, aszControlB);
	AssertBool(true, pcChord->Done(&pcMatching));
	AssertNull(pcMatching);
	AssertBool(false, pcChord->MatchesSameAs(pcControlA));
	AssertBool(false, pcControlA->MatchesSameAs(pcChord));
	pcChord = AddOrderedChord(&pInput, &cPlayer, pcVirtual, pcDevice, "Shift A", NULL, 2, aszShiftA);
	AssertBool(true, pcChord->Done(&pcMatching));
	AssertNull(pcMatching);
	pcChord = AddOrderedChord(&pInput, &cPlayer, pcVirtual, pcDevice, "A Control", NULL, 2, aszAControl);
	AssertBool(true, pcChord->Done(&pcMatching));
	AssertNull(pcMatching);
	AssertBool(true, pcControlA->MatchesSameAs(pcControlA));

	//A group is its inputs in either order: (shift+control) a matches (control+shift) a.
	pcGrouped = AddOrderedChord(&pInput, &cPlayer, pcVirtual, pcDevice, "Shift Control A", "Left Control", 2, aszShiftControl);
	AssertBool(true, pcGrouped->Done(&pcMatching));
	AssertNull(pcMatching);
	pcChord = AddOrderedChord(&pInput, &cPlayer, pcVirtual, pcDevice, "Control Shift A", "Left Shift", 2, aszControlA);
	AssertBool(false, pcChord->Done(&pcMatching));
	AssertPointer(pcGrouped, pcMatching);

	//Eleven inputs in eleven blocks: more than the matching holds in itself.
	pcLong = AddOrderedChord(&pInput, &cPlayer, pcVirtual, pcDevice, "Long", NULL, 11, aszLong);
	AssertBool(true, pcLong->Done(&pcMatching));
	AssertNull(pcMatching);
	pcChord = AddOrderedChord(&pInput, &cPlayer, pcVirtual, pcDevice, "Long again", NULL, 11, aszLong);
	AssertBool(false, pcChord->Done(&pcMatching));
	AssertPointer(pcLong, pcMatching);
	pcChord = AddOrderedChord(&pInput, &cPlayer, pcVirtual, pcDevice, "Long other", NULL, 11, aszLongOther);
	AssertBool(true, pcChord->Done(&pcMatching));
	AssertNull(pcMatching);

	//Nine, one more than it holds, against itself and against the shorter and the longer.
	pcChord = AddOrderedChord(&pInput, &cPlayer, pcVirtual, pcDevice, "Nine", NULL, 9, aszNine);
	AssertBool(true, pcChord->Done(&pcMatching));
	AssertNull(pcMatching);
	AssertBool(true, pcChord->MatchesSameAs(pcChord));
	AssertBool(false, pcChord->MatchesSameAs(pcLong));
	AssertBool(false, pcChord->MatchesSameAs(pcControlA));
	pcChord = AddOrderedChord(&pInput, &cPlayer, pcVirtual, pcDevice, "Nine again", NULL, 9, aszNine);
	AssertBool(false, pcChord->Done(&pcMatching));
	AssertNotNull(pcMatching);

	cPlayer.Kill();
	ORoot()->Remove(pInput);
	pInput = NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// Three chords that start the same:
//   ((ctrl+shift) a)						ctrl and shift in either order, then a.
//   ((ctrl+shift) (a+b))					ctrl and shift in either order, then a and b in either order.  All four
//											stay down; letting one go before the last is down stops the chord.
//   (((ctrl+shift) a) (-ctrl-shift-a) b)	ctrl and shift in either order then a, then all three let go in any
//											order, then b.
//
//////////////////////////////////////////////////////////////////////////
void TestInputChordsCommonStart(void)
{
	Ptr<CInput>					pInput;
	CPlayer						cPlayer;
	CProgramDeviceDetail*		pcDetail;
	CInputVirtualDevice*		pcVirtual;
	CInputDevice*				pcDevice;
	CInputChord*				pcChord;
	COrderedInputChordCriteria*	pcOrdered;
	COrderedInputChordCriteria*	pcInner;
	CGroupInputChordCriteria*	pcGroup;
	CInputChord*				pcMatching;
	CInputChord*				pcAPlusB;

	pInput = OPMalloc<CInput>((CNativeInput*)NULL);
	ORoot()->Add(pInput);
	pcDetail = AddProgrammaticDevice(pInput->GetProgramInput());
	pInput->AddProgramInput();
	cPlayer.Init();

	pcDevice = pInput->GetDevices()->GetFirstVirtualDeviceInCategoryKeyboard(pInput->GetProgramInput()->GetCategoryName(), false)->GetDefaultDevice();
	pcVirtual = pInput->GetDevices()->CreateVirtualDevice("Common Start");
	AssertBool(true, pcVirtual->AddSources(pcDevice, "W", "A", "B", "Left Control", "Left Shift", NULL));

	pcChord = pcVirtual->AddChordAction(pInput->GetActions()->AddAction("CS A", &cPlayer, &CPlayer::Up));
	pcOrdered = pcChord->AsOrdered();
	AddControlShiftGroup(pcOrdered, pcChord, pcDevice);
	pcOrdered->AddActiveAction(pcChord->AddEvaluatorSpecificSource(pcDevice, pcDevice->GetSource("A"), ICT_Toggle));
	AssertBool(true, pcChord->Done(&pcMatching));
	AssertNull(pcMatching);
	AssertSize(3, pcChord->GetTotalCriteria());

	pcChord = pcVirtual->AddChordAction(pInput->GetActions()->AddAction("CS A+B", &cPlayer, &CPlayer::Up));
	pcOrdered = pcChord->AsOrdered();
	AddControlShiftGroup(pcOrdered, pcChord, pcDevice);
	pcGroup = pcOrdered->AddGroupAction();
	pcGroup->AddActiveAction(pcChord->AddEvaluatorSpecificSource(pcDevice, pcDevice->GetSource("A"), ICT_Toggle));
	pcGroup->AddActiveAction(pcChord->AddEvaluatorSpecificSource(pcDevice, pcDevice->GetSource("B"), ICT_Toggle));
	AssertBool(true, pcChord->Done());
	AssertSize(4, pcChord->GetTotalCriteria());
	pcAPlusB = pcChord;

	//ctrl, shift, a then b: (a+b) matches that too so both would be called.  The new chord isn't added.
	pcChord = pcVirtual->AddChordAction(pInput->GetActions()->AddAction("CS A then B", &cPlayer, &CPlayer::Up));
	pcOrdered = pcChord->AsOrdered();
	pcInner = pcOrdered->AddOrderedAction();
	AddControlShiftGroup(pcInner, pcChord, pcDevice);
	pcInner->AddActiveAction(pcChord->AddEvaluatorSpecificSource(pcDevice, pcDevice->GetSource("A"), ICT_Toggle));
	pcOrdered->AddActiveAction(pcChord->AddEvaluatorSpecificSource(pcDevice, pcDevice->GetSource("B"), ICT_Toggle));
	AssertBool(false, pcChord->Done(&pcMatching));
	AssertPointer(pcAPlusB, pcMatching);

	//The same chord written the other way round.
	pcChord = pcVirtual->AddChordAction(pInput->GetActions()->AddAction("SC B+A", &cPlayer, &CPlayer::Up));
	pcOrdered = pcChord->AsOrdered();
	pcGroup = pcOrdered->AddGroupAction();
	pcGroup->AddActiveAction(pcChord->AddEvaluatorSpecificSource(pcDevice, pcDevice->GetSource("Left Shift"), ICT_Toggle));
	pcGroup->AddActiveAction(pcChord->AddEvaluatorSpecificSource(pcDevice, pcDevice->GetSource("Left Control"), ICT_Toggle));
	pcGroup = pcOrdered->AddGroupAction();
	pcGroup->AddActiveAction(pcChord->AddEvaluatorSpecificSource(pcDevice, pcDevice->GetSource("B"), ICT_Toggle));
	pcGroup->AddActiveAction(pcChord->AddEvaluatorSpecificSource(pcDevice, pcDevice->GetSource("A"), ICT_Toggle));
	AssertBool(false, pcChord->Done(&pcMatching));
	AssertPointer(pcAPlusB, pcMatching);

	//Four long but b can't be second, so nothing else matches it.
	pcChord = pcVirtual->AddChordAction(pInput->GetActions()->AddAction("C B S A", &cPlayer, &CPlayer::Up));
	pcOrdered = pcChord->AsOrdered();
	pcOrdered->AddActiveAction(pcChord->AddEvaluatorSpecificSource(pcDevice, pcDevice->GetSource("Left Control"), ICT_Toggle));
	pcOrdered->AddActiveAction(pcChord->AddEvaluatorSpecificSource(pcDevice, pcDevice->GetSource("B"), ICT_Toggle));
	pcOrdered->AddActiveAction(pcChord->AddEvaluatorSpecificSource(pcDevice, pcDevice->GetSource("Left Shift"), ICT_Toggle));
	pcOrdered->AddActiveAction(pcChord->AddEvaluatorSpecificSource(pcDevice, pcDevice->GetSource("A"), ICT_Toggle));
	AssertBool(true, pcChord->Done(&pcMatching));
	AssertNull(pcMatching);
	pcVirtual->GetChords()->RemoveChord(pcChord);

	//The inner ordered criteria are made before anything follows them in the outer.
	pcChord = pcVirtual->AddChordAction(pInput->GetActions()->AddAction("CS A, B", &cPlayer, &CPlayer::Up));
	pcOrdered = pcChord->AsOrdered();
	pcInner = pcOrdered->AddOrderedAction();
	AddControlShiftGroup(pcInner, pcChord, pcDevice);
	pcInner->AddActiveAction(pcChord->AddEvaluatorSpecificSource(pcDevice, pcDevice->GetSource("A"), ICT_Toggle));
	pcGroup = pcOrdered->AddGroupAction();
	pcGroup->AddInactiveAction(pcChord->AddEvaluatorSpecificSource(pcDevice, pcDevice->GetSource("Left Control"), ICT_Toggle));
	pcGroup->AddInactiveAction(pcChord->AddEvaluatorSpecificSource(pcDevice, pcDevice->GetSource("Left Shift"), ICT_Toggle));
	pcGroup->AddInactiveAction(pcChord->AddEvaluatorSpecificSource(pcDevice, pcDevice->GetSource("A"), ICT_Toggle));
	pcOrdered->AddActiveAction(pcChord->AddEvaluatorSpecificSource(pcDevice, pcDevice->GetSource("B"), ICT_Toggle));
	AssertBool(true, pcChord->Done());
	AssertSize(7, pcChord->GetTotalCriteria());

	pcVirtual->Enable();

	//ctrl, shift, a then b with a still down: only (a+b).
	AssertChordsEvents(&pInput, pcDetail, pcVirtual, "Left Control", 1.0f, 0, "");
	AssertChordsEvents(&pInput, pcDetail, pcVirtual, "Left Shift", 1.0f, 10, "");
	AssertChordsEvents(&pInput, pcDetail, pcVirtual, "A", 1.0f, 20, "");
	AssertChordsEvents(&pInput, pcDetail, pcVirtual, "B", 1.0f, 30, "[CS A+B]");
	AssertSize(1, cPlayer.GetEvents()->NumElements());
	AssertString("CS A+B: Up", cPlayer.GetEvents()->GetText(0));
	cPlayer.GetEvents()->ReInit();
	AssertChordsEvents(&pInput, pcDetail, pcVirtual, "B", 0.0f, 40, "B 0");
	AssertChordsEvents(&pInput, pcDetail, pcVirtual, "A", 0.0f, 50, "A 0");
	AssertChordsEvents(&pInput, pcDetail, pcVirtual, "Left Shift", 0.0f, 60, "Left Shift 0");
	AssertChordsEvents(&pInput, pcDetail, pcVirtual, "Left Control", 0.0f, 70, "Left Control 0");

	//shift, ctrl, b then a: only (a+b) takes b first.
	AssertChordsEvents(&pInput, pcDetail, pcVirtual, "Left Shift", 1.0f, 1000, "");
	AssertChordsEvents(&pInput, pcDetail, pcVirtual, "Left Control", 1.0f, 1010, "");
	AssertChordsEvents(&pInput, pcDetail, pcVirtual, "B", 1.0f, 1020, "");
	AssertChordsEvents(&pInput, pcDetail, pcVirtual, "A", 1.0f, 1030, "[CS A+B]");
	AssertSize(1, cPlayer.GetEvents()->NumElements());
	cPlayer.GetEvents()->ReInit();
	AssertChordsEvents(&pInput, pcDetail, pcVirtual, "A", 0.0f, 1040, "A 0");
	AssertChordsEvents(&pInput, pcDetail, pcVirtual, "B", 0.0f, 1050, "B 0");
	AssertChordsEvents(&pInput, pcDetail, pcVirtual, "Left Control", 0.0f, 1060, "Left Control 0");
	AssertChordsEvents(&pInput, pcDetail, pcVirtual, "Left Shift", 0.0f, 1070, "Left Shift 0");

	//ctrl, shift, a, all let go in any order, then b: (ctrl+shift) a waits through the releases and the longest is called.
	AssertChordsEvents(&pInput, pcDetail, pcVirtual, "Left Control", 1.0f, 2000, "");
	AssertChordsEvents(&pInput, pcDetail, pcVirtual, "Left Shift", 1.0f, 2010, "");
	AssertChordsEvents(&pInput, pcDetail, pcVirtual, "A", 1.0f, 2020, "");
	AssertChordsEvents(&pInput, pcDetail, pcVirtual, "Left Shift", 0.0f, 2030, "");
	AssertChordsEvents(&pInput, pcDetail, pcVirtual, "A", 0.0f, 2040, "");
	AssertChordsEvents(&pInput, pcDetail, pcVirtual, "Left Control", 0.0f, 2050, "");
	AssertSize(0, cPlayer.GetEvents()->NumElements());
	AssertChordsEvents(&pInput, pcDetail, pcVirtual, "B", 1.0f, 2060, "[CS A, B]");
	AssertSize(1, cPlayer.GetEvents()->NumElements());
	AssertString("CS A, B: Up", cPlayer.GetEvents()->GetText(0));
	cPlayer.GetEvents()->ReInit();
	AssertChordsEvents(&pInput, pcDetail, pcVirtual, "B", 0.0f, 2070, "B 0");

	//Letting go of a keeps (-ctrl-shift-a) b going, W stops it so (ctrl+shift) a is called and the rest let through.
	AssertChordsEvents(&pInput, pcDetail, pcVirtual, "Left Control", 1.0f, 2500, "");
	AssertChordsEvents(&pInput, pcDetail, pcVirtual, "Left Shift", 1.0f, 2510, "");
	AssertChordsEvents(&pInput, pcDetail, pcVirtual, "A", 1.0f, 2520, "");
	AssertChordsEvents(&pInput, pcDetail, pcVirtual, "A", 0.0f, 2530, "");
	AssertChordsEvents(&pInput, pcDetail, pcVirtual, "W", 1.0f, 2540, "[CS A], A 0, W 1");
	AssertSize(1, cPlayer.GetEvents()->NumElements());
	AssertString("CS A: Up", cPlayer.GetEvents()->GetText(0));
	cPlayer.GetEvents()->ReInit();
	AssertChordsEvents(&pInput, pcDetail, pcVirtual, "W", 0.0f, 2550, "W 0");
	AssertChordsEvents(&pInput, pcDetail, pcVirtual, "Left Shift", 0.0f, 2560, "Left Shift 0");
	AssertChordsEvents(&pInput, pcDetail, pcVirtual, "Left Control", 0.0f, 2570, "Left Control 0");

	//Letting go of ctrl before b is down stops (a+b), and b with shift and a still down stops (-ctrl-shift-a) b.
	AssertChordsEvents(&pInput, pcDetail, pcVirtual, "Left Control", 1.0f, 2700, "");
	AssertChordsEvents(&pInput, pcDetail, pcVirtual, "Left Shift", 1.0f, 2710, "");
	AssertChordsEvents(&pInput, pcDetail, pcVirtual, "A", 1.0f, 2720, "");
	AssertChordsEvents(&pInput, pcDetail, pcVirtual, "Left Control", 0.0f, 2730, "");
	AssertChordsEvents(&pInput, pcDetail, pcVirtual, "B", 1.0f, 2740, "[CS A], Left Control 0, B 1");
	AssertSize(1, cPlayer.GetEvents()->NumElements());
	cPlayer.GetEvents()->ReInit();
	AssertChordsEvents(&pInput, pcDetail, pcVirtual, "B", 0.0f, 2750, "B 0");
	AssertChordsEvents(&pInput, pcDetail, pcVirtual, "A", 0.0f, 2760, "A 0");
	AssertChordsEvents(&pInput, pcDetail, pcVirtual, "Left Shift", 0.0f, 2770, "Left Shift 0");

	//All let go but no b: (ctrl+shift) a is called 300ms after the last release, then the releases are let through.
	AssertChordsEvents(&pInput, pcDetail, pcVirtual, "Left Control", 1.0f, 2800, "");
	AssertChordsEvents(&pInput, pcDetail, pcVirtual, "Left Shift", 1.0f, 2810, "");
	AssertChordsEvents(&pInput, pcDetail, pcVirtual, "A", 1.0f, 2820, "");
	AssertChordsEvents(&pInput, pcDetail, pcVirtual, "A", 0.0f, 2830, "");
	AssertChordsEvents(&pInput, pcDetail, pcVirtual, "Left Control", 0.0f, 2840, "");
	AssertChordsEvents(&pInput, pcDetail, pcVirtual, "Left Shift", 0.0f, 2850, "");
	AssertChordsEvents(&pInput, pcDetail, pcVirtual, NULL, 0.0f, 3150, "");
	AssertChordsEvents(&pInput, pcDetail, pcVirtual, NULL, 0.0f, 3151, "[CS A], A 0, Left Control 0, Left Shift 0");
	AssertSize(1, cPlayer.GetEvents()->NumElements());
	cPlayer.GetEvents()->ReInit();

	//ctrl, shift, a then W, which no chord has.  The carried keys are dropped so their releases are let through.
	AssertChordsEvents(&pInput, pcDetail, pcVirtual, "Left Control", 1.0f, 3200, "");
	AssertChordsEvents(&pInput, pcDetail, pcVirtual, "Left Shift", 1.0f, 3210, "");
	AssertChordsEvents(&pInput, pcDetail, pcVirtual, "A", 1.0f, 3220, "");
	AssertChordsEvents(&pInput, pcDetail, pcVirtual, "W", 1.0f, 3230, "[CS A], W 1");
	AssertSize(1, cPlayer.GetEvents()->NumElements());
	cPlayer.GetEvents()->ReInit();
	AssertChordsEvents(&pInput, pcDetail, pcVirtual, "W", 0.0f, 3240, "W 0");
	AssertChordsEvents(&pInput, pcDetail, pcVirtual, "A", 0.0f, 3250, "A 0");
	AssertChordsEvents(&pInput, pcDetail, pcVirtual, "Left Shift", 0.0f, 3260, "Left Shift 0");
	AssertChordsEvents(&pInput, pcDetail, pcVirtual, "Left Control", 0.0f, 3270, "Left Control 0");

	//ctrl, shift, a held: nothing ages while they are down.  Letting go keeps (-ctrl-shift-a) b going, then 300ms after
	//the last release (ctrl+shift) a is called.
	AssertChordsEvents(&pInput, pcDetail, pcVirtual, "Left Control", 1.0f, 4000, "");
	AssertChordsEvents(&pInput, pcDetail, pcVirtual, "Left Shift", 1.0f, 4010, "");
	AssertChordsEvents(&pInput, pcDetail, pcVirtual, "A", 1.0f, 4020, "");
	AssertChordsEvents(&pInput, pcDetail, pcVirtual, NULL, 0.0f, 4400, "");
	AssertChordsEvents(&pInput, pcDetail, pcVirtual, "A", 0.0f, 4410, "");
	AssertChordsEvents(&pInput, pcDetail, pcVirtual, "Left Shift", 0.0f, 4420, "");
	AssertChordsEvents(&pInput, pcDetail, pcVirtual, "Left Control", 0.0f, 4430, "");
	AssertChordsEvents(&pInput, pcDetail, pcVirtual, NULL, 0.0f, 4730, "");
	AssertChordsEvents(&pInput, pcDetail, pcVirtual, NULL, 0.0f, 4731, "[CS A], A 0, Left Shift 0, Left Control 0");
	AssertSize(1, cPlayer.GetEvents()->NumElements());
	cPlayer.GetEvents()->ReInit();

	//ctrl, shift, b then W: nothing matches so all are let through in order.
	AssertChordsEvents(&pInput, pcDetail, pcVirtual, "Left Control", 1.0f, 5000, "");
	AssertChordsEvents(&pInput, pcDetail, pcVirtual, "Left Shift", 1.0f, 5010, "");
	AssertChordsEvents(&pInput, pcDetail, pcVirtual, "B", 1.0f, 5020, "");
	AssertChordsEvents(&pInput, pcDetail, pcVirtual, "W", 1.0f, 5030, "Left Control 1, Left Shift 1, B 1, W 1");
	AssertSize(0, cPlayer.GetEvents()->NumElements());

	cPlayer.Kill();
	ORoot()->Remove(pInput);
	pInput = NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether any chord has an evaluator for a source is kept for the source
// once asked (as a movement asks it, DRGViewerFixes F2), and forgotten
// when an evaluator is added.
//
//////////////////////////////////////////////////////////////////////////
void TestInputChordsChordSource(void)
{
	Ptr<CInput>					pInput;
	CPlayer						cPlayer;
	CProgramDeviceDetail*		pcDetail;
	CInputVirtualDevice*		pcVirtual;
	CInputDevice*				pcDevice;
	CInputChord*				pcChord;
	CGroupInputChordCriteria*	pcGroup;
	CInputChords*				pcChords;
	SInputDeviceValue			sW;
	SInputDeviceValue			sSpace;

	pInput = OPMalloc<CInput>((CNativeInput*)NULL);
	ORoot()->Add(pInput);
	pcDetail = AddProgrammaticDevice(pInput->GetProgramInput());
	pInput->AddProgramInput();
	cPlayer.Init();

	pcDevice = pInput->GetDevices()->GetFirstVirtualDeviceInCategoryKeyboard(pInput->GetProgramInput()->GetCategoryName(), false)->GetDefaultDevice();
	pcVirtual = pInput->GetDevices()->CreateVirtualDevice("Sources");
	AssertBool(true, pcVirtual->AddSources(pcDevice, "W", "Left Control", "Space", NULL));
	pcChord = pcVirtual->AddChordAction(pInput->GetActions()->AddAction("Control Space", &cPlayer, &CPlayer::Up));
	pcGroup = pcChord->AsGroup();
	pcGroup->AddActiveAction(pcChord->AddEvaluatorSpecificSource(pcDevice, pcDevice->GetSource("Left Control"), ICT_Toggle));
	pcGroup->AddActiveAction(pcChord->AddEvaluatorSpecificSource(pcDevice, pcDevice->GetSource("Space"), ICT_Toggle));
	AssertBool(true, pcChord->Done());
	pcChords = pcVirtual->GetChords();

	sW.Init(pcDevice, pcDevice->GetSource("W"), 1.0f);
	sSpace.Init(pcDevice, pcDevice->GetSource("Space"), 1.0f);
	AssertSize(0, pcChords->masChordSources.NumElements());
	AssertFalse(pcChords->IsChordSource(&sW));
	AssertTrue(pcChords->IsChordSource(&sSpace));
	AssertSize(2, pcChords->masChordSources.NumElements());

	//Asked again, with another value, the answers are those kept.
	sW.fValue = 0.0f;
	AssertFalse(pcChords->IsChordSource(&sW));
	AssertTrue(pcChords->IsChordSource(&sSpace));
	AssertSize(2, pcChords->masChordSources.NumElements());

	//A chord using W forgets them, and W is a chord's source now.
	pcChord = pcVirtual->AddChordAction(pInput->GetActions()->AddAction("Control W", &cPlayer, &CPlayer::Up));
	pcGroup = pcChord->AsGroup();
	pcGroup->AddActiveAction(pcChord->AddEvaluatorSpecificSource(pcDevice, pcDevice->GetSource("Left Control"), ICT_Toggle));
	pcGroup->AddActiveAction(pcChord->AddEvaluatorSpecificSource(pcDevice, pcDevice->GetSource("W"), ICT_Toggle));
	AssertBool(true, pcChord->Done());
	AssertSize(0, pcChords->masChordSources.NumElements());
	AssertTrue(pcChords->IsChordSource(&sW));
	AssertSize(1, pcChords->masChordSources.NumElements());

	cPlayer.Kill();
	ORoot()->Remove(pInput);
	pInput = NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// A virtual device lets through the events of its history sources only,
// looked up in masHistoryLookup: sources added in any order, one added
// later, one added twice, and none once they are cleared.
//
//////////////////////////////////////////////////////////////////////////
void AssertHistorySources(CInputVirtualDevice* pcVirtual, CInputDevice* pcDevice, const char* szExpected)
{
	const char*				aszNames[] = { "W", "A", "S", "D", "Left Control", "Space", "Cursor Left", "Cursor Right", "Cursor Up", "Cursor Down", "Right Control", "Left Shift", "B" };
	SInputDeviceValueSource	sSource;
	CChars					sz;
	size					i;

	sz.Init();
	for (i = 0; i < sizeof(aszNames) / sizeof(aszNames[0]); i++)
	{
		sSource.pcDevice = pcDevice;
		sSource.pcSource = pcDevice->GetSource(aszNames[i]);
		if (pcVirtual->ContainsHistorySource(&sSource))
		{
			if (!sz.Empty())
			{
				sz.Append(", ");
			}
			sz.Append(aszNames[i]);
		}
	}
	AssertString(szExpected, sz.Text());
	sz.Kill();
}


void TestInputVirtualDeviceHistorySources(void)
{
	Ptr<CInput>					pInput;
	CProgramDeviceDetail*		pcDetail;
	CInputVirtualDevice*		pcVirtual;
	CInputDevice*				pcDevice;
	SInputDeviceValueSource		sSource;

	pInput = OPMalloc<CInput>((CNativeInput*)NULL);
	ORoot()->Add(pInput);
	pcDetail = AddProgrammaticDevice(pInput->GetProgramInput());
	pInput->AddProgramInput();
	pcDevice = pInput->GetDevices()->GetFirstVirtualDeviceInCategoryKeyboard(pInput->GetProgramInput()->GetCategoryName(), false)->GetDefaultDevice();
	AssertNotNull(pcDetail);

	pcVirtual = pInput->GetDevices()->CreateVirtualDevice("History");
	AssertHistorySources(pcVirtual, pcDevice, "");
	AssertBool(true, pcVirtual->AddSources(pcDevice, "Left Shift", "W", "Cursor Down", "A", NULL));
	AssertHistorySources(pcVirtual, pcDevice, "W, A, Cursor Down, Left Shift");

	AssertBool(true, pcVirtual->AddSource(pcDevice, "Space"));
	AssertBool(true, pcVirtual->AddSource(pcDevice, "W"));
	AssertHistorySources(pcVirtual, pcDevice, "W, A, Space, Cursor Down, Left Shift");

	sSource.pcDevice = NULL;
	sSource.pcSource = pcDevice->GetSource("W");
	AssertFalse(pcVirtual->ContainsHistorySource(&sSource));

	pcVirtual->ClearSources();
	AssertHistorySources(pcVirtual, pcDevice, "");
	AssertBool(true, pcVirtual->AddSource(pcDevice, "B"));
	AssertHistorySources(pcVirtual, pcDevice, "B");

	ORoot()->Remove(pInput);
	pInput = NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// An input held only from the stack reads the devices' XML.  Its data
// formats are in a collection embedded in an object embedded in its
// devices, and used to be freed as they were added.
//
//////////////////////////////////////////////////////////////////////////
void TestInputReadHeldFromStack(void)
{
	Ptr<CInput>		pInput;
	size			uiBefore;

	uiBefore = gcObjects.NumMemoryIndexes();
	pInput = OPMalloc<CInput>((CNativeInput*)NULL);
	AssertTrue(pInput->Read((char*)"../../../Libraries/WinInputLib/xml"));
	AssertNotNull(pInput->GetDevices()->mcDataFormats.Get((char*)"WinRAW Mouse"));
	gcObjects.ValidateObjectsConsistency();
	pInput = NULL;
	AssertLong(uiBefore, gcObjects.NumMemoryIndexes());
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestInputChords(void)
{
	TypesInit();
	TypeConverterInit();
	MemoryInit();
	DataIOInit();
	ObjectsInit();

	BeginTests();

	Ptr<CInput>					pInput;
	CPlayer						cPlayer1;
	CPlayer						cPlayer2;
	CProgramDeviceDetail*		pcDetail;
	CInputVirtualDevice*		pcPlayer1;
	bool						bResult;
	CInputDevice*				pcDevice;
	CInputVirtualDevice*		pcPlayer2;
	CInputChord*				pcChord;
	COrderedInputChordCriteria*	pcOrdered;
	CGroupInputChordCriteria*	pcGroup;

	pInput = OPMalloc<CInput>((CNativeInput*)NULL);
	ORoot()->Add(pInput);
	pcDetail = AddProgrammaticDevice(pInput->GetProgramInput());
	pInput->AddProgramInput();
	
	cPlayer1.Init();
	pcPlayer1 = pInput->GetDevices()->GetFirstVirtualDeviceInCategoryKeyboard(pInput->GetProgramInput()->GetCategoryName(), false);
	pcDevice = pcPlayer1->GetDefaultDevice();

	pcPlayer1 = pInput->GetDevices()->CreateVirtualDevice("Player 1");
	bResult = pcPlayer1->AddSources(pcDevice, "W", "A", "S", "D", "Left Control", NULL);
	AssertBool(true, bResult);

	pcPlayer1->AddOrderedAction(pInput->GetActions()->AddAction("Player 1 Up", &cPlayer1, &CPlayer::Up), "W", "W", NULL);
	pcPlayer1->AddOrderedAction(pInput->GetActions()->AddAction("Player 1 Down", &cPlayer1, &CPlayer::Down), "S", "W", "W", "W", NULL);
	pcPlayer1->AddOrderedAction(pInput->GetActions()->AddAction("Player 1 Left", &cPlayer1, &CPlayer::Left), "A", "D", "A", "A", NULL);
	pcPlayer1->AddOrderedAction(pInput->GetActions()->AddAction("Player 1 Right", &cPlayer1, &CPlayer::Right), "A", "D", "A", "D", NULL);

	pcPlayer1->Enable();

	pcDetail->AddEvent("W", 1.0f);
	pInput->Update();
	AssertSize(0, cPlayer1.GetEvents()->NumElements());

	pcDetail->AddEvent("W", 0.0f);
	pInput->Update();
	AssertSize(0, cPlayer1.GetEvents()->NumElements());

	pcDetail->AddEvent("W", 1.0f);
	pInput->Update();
	AssertSize(1, cPlayer1.GetEvents()->NumElements());
	AssertString("Player 1 Up: Up", cPlayer1.GetEvents()->GetText(0));
	cPlayer1.GetEvents()->ReInit();

	pcDetail->AddEvent("W", 0.0f);
	pInput->Update();
	AssertSize(0, cPlayer1.GetEvents()->NumElements());

	AssertEvents(&pInput, pcDetail, &cPlayer1, "Player 1 Up: Up",  "W\0 1", "W\0 0", "W\0 1", NULL);
	pcDetail->AddEvent("W", 0.0f);
	pInput->Update();

	AssertEvents(&pInput, pcDetail, &cPlayer1, "Player 1 Down: Down",  "S\0 1", "S\0 0", "W\0 1", "W\0 0", "W\0 1", "W\0 0", "W\0 1", NULL);
	pcDetail->AddEvent("W", 0.0f);
	pInput->Update();

	AssertEvents(&pInput, pcDetail, &cPlayer1, "Player 1 Left: Left",  "A\0 1", "A\0 0", "D\0 1", "D\0 0", "A\0 1", "A\0 0", "A\0 1", NULL);
	pcDetail->AddEvent("A", 0.0f);
	pInput->Update();

	AssertEvents(&pInput, pcDetail, &cPlayer1, "Player 1 Right: Right",  "A\0 1", "A\0 0", "D\0 1", "D\0 0", "A\0 1", "A\0 0", "D\0 1", NULL);
	pcDetail->AddEvent("D", 0.0f);
	pInput->Update();

	AssertEvents(&pInput, pcDetail, &cPlayer1, "Player 1 Up: Up",  "S\0 1", "S\0 0", "A\0 1", "A\0 0", "W\0 1", "W\0 0", "W\0 1", NULL);
	pcDetail->AddEvent("W", 0.0f);
	pInput->Update();

	cPlayer2.Init();
	pcPlayer2 = pInput->GetDevices()->CreateVirtualDevice("Player 2");
	bResult = pcPlayer2->AddSources(pcDevice, "Cursor Up", "Cursor Left", "Cursor Down", "Cursor Right", "Right Control", NULL);
	AssertBool(true, bResult);

	pcChord = pcPlayer2->AddChordAction(pInput->GetActions()->AddAction("Player 2 Up", &cPlayer2, &CPlayer::Up));
	pcOrdered = pcChord->AsOrdered();
	pcGroup = pcOrdered->AddGroupAction();
	pcGroup->AddActiveAction(pcChord->AddEvaluatorSpecificSource(pcDevice, pcDevice->GetSource("Cursor Left"), ICT_Toggle));
	pcGroup->AddActiveAction(pcChord->AddEvaluatorSpecificSource(pcDevice, pcDevice->GetSource("Cursor Right"), ICT_Toggle));
	pcGroup = pcOrdered->AddGroupAction();
	pcGroup->AddInactiveAction(pcChord->AddEvaluatorSpecificSource(pcDevice, pcDevice->GetSource("Cursor Left"), ICT_Toggle));
	pcGroup->AddInactiveAction(pcChord->AddEvaluatorSpecificSource(pcDevice, pcDevice->GetSource("Cursor Right"), ICT_Toggle));
	pcOrdered->AddActiveAction(pcChord->AddEvaluatorSpecificSource(pcDevice, pcDevice->GetSource("Cursor Up"), ICT_Toggle));
	pcOrdered->AddInactiveAction(pcChord->AddEvaluatorSpecificSource(pcDevice, pcDevice->GetSource("Cursor Up"), ICT_Toggle));
	pcChord->Done();
	pcChord = pcPlayer2->AddChordAction(pInput->GetActions()->AddAction("Player 2 Down", &cPlayer2, &CPlayer::Down));
	pcOrdered = pcChord->AsOrdered();
	pcGroup = pcOrdered->AddGroupAction();
	pcGroup->AddActiveAction(pcChord->AddEvaluatorSpecificSource(pcDevice, pcDevice->GetSource("Cursor Left"), ICT_Toggle));
	pcGroup->AddActiveAction(pcChord->AddEvaluatorSpecificSource(pcDevice, pcDevice->GetSource("Cursor Right"), ICT_Toggle));
	pcGroup = pcOrdered->AddGroupAction();
	pcGroup->AddInactiveAction(pcChord->AddEvaluatorSpecificSource(pcDevice, pcDevice->GetSource("Cursor Left"), ICT_Toggle));
	pcGroup->AddInactiveAction(pcChord->AddEvaluatorSpecificSource(pcDevice, pcDevice->GetSource("Cursor Right"), ICT_Toggle));
	pcOrdered->AddActiveAction(pcChord->AddEvaluatorSpecificSource(pcDevice, pcDevice->GetSource("Cursor Down"), ICT_Toggle));
	pcOrdered->AddInactiveAction(pcChord->AddEvaluatorSpecificSource(pcDevice, pcDevice->GetSource("Cursor Down"), ICT_Toggle));
	pcChord->Done();
	pcPlayer2->Enable();

	AssertEvents(&pInput, pcDetail, &cPlayer2, "Player 2 Up: Up", "Cursor Left\0 1", "Cursor Right\0 1", "Cursor Left\0 0", "Cursor Right\0 0", "Cursor Up\0 1", "Cursor Up\0 0", NULL);
	AssertEvents(&pInput, pcDetail, &cPlayer2, "Player 2 Up: Up", "Cursor Left\0 1", "Cursor Right\0 1", "Cursor Right\0 0", "Cursor Left\0 0", "Cursor Up\0 1", "Cursor Up\0 0", NULL);
	AssertEvents(&pInput, pcDetail, &cPlayer2, "Player 2 Up: Up", "Cursor Right\0 1", "Cursor Left\0 1", "Cursor Left\0 0", "Cursor Right\0 0", "Cursor Up\0 1", "Cursor Up\0 0", NULL);
	AssertEvents(&pInput, pcDetail, &cPlayer2, "Player 2 Up: Up", "Cursor Right\0 1", "Cursor Left\0 1", "Cursor Right\0 0", "Cursor Left\0 0", "Cursor Up\0 1", "Cursor Up\0 0", NULL);

	AssertEvents(&pInput, pcDetail, &cPlayer2, "Player 2 Down: Down", "Cursor Left\0 1", "Cursor Right\0 1", "Cursor Left\0 0", "Cursor Right\0 0", "Cursor Down\0 1", "Cursor Down\0 0", NULL);
	AssertEvents(&pInput, pcDetail, &cPlayer2, "Player 2 Down: Down", "Cursor Left\0 1", "Cursor Right\0 1", "Cursor Right\0 0", "Cursor Left\0 0", "Cursor Down\0 1", "Cursor Down\0 0", NULL);
	AssertEvents(&pInput, pcDetail, &cPlayer2, "Player 2 Down: Down", "Cursor Right\0 1", "Cursor Left\0 1", "Cursor Left\0 0", "Cursor Right\0 0", "Cursor Down\0 1", "Cursor Down\0 0", NULL);
	AssertEvents(&pInput, pcDetail, &cPlayer2, "Player 2 Down: Down", "Cursor Right\0 1", "Cursor Left\0 1", "Cursor Right\0 0", "Cursor Left\0 0", "Cursor Down\0 1", "Cursor Down\0 0", NULL);

	cPlayer1.GetEvents()->ReInit();
	pcDetail->AddEvent("W", 1.0f);
	pInput->Update();
	AssertSize(0, cPlayer1.GetEvents()->NumElements());

	pcDetail->AddEvent("Cursor Left", 1.0f);
	pInput->Update();
	AssertSize(0, cPlayer1.GetEvents()->NumElements());

	pcDetail->AddEvent("W", 0.0f);
	pInput->Update();
	AssertSize(0, cPlayer1.GetEvents()->NumElements());

	pcDetail->AddEvent("W", 1.0f);
	pInput->Update();
	AssertSize(1, cPlayer1.GetEvents()->NumElements());
	AssertString("Player 1 Up: Up", cPlayer1.GetEvents()->GetText(0));
	cPlayer1.GetEvents()->ReInit();

	cPlayer2.Kill();
	cPlayer1.Kill();
	ORoot()->Remove(pInput);
	pInput = NULL;

	TestInputChordsHeldAndEvicted();
	TestInputChordsEvictionAge();
	TestInputChordsEventTimes();
	TestInputChordsEvictionDelay();
	TestInputChordsPrefix();
	TestInputChordsCommonStart();
	TestInputChordsMatchSame();
	TestInputChordsChordSource();
	TestInputVirtualDeviceHistorySources();
	TestInputReadHeldFromStack();

	TestStatistics();

	ObjectsFlush();
	ObjectsKill();
	DataIOKill();
	MemoryKill();
	TypeConverterKill();
	TypesKill();
}

