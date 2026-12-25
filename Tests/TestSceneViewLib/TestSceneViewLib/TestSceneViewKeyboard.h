#ifndef __TEST_SCENE_VIEW_KEYBOARD_H__
#define __TEST_SCENE_VIEW_KEYBOARD_H__
#include "InputLib/Input.h"


//A keyboard with the keys the view's tests press, and a mouse.
class CTestSceneViewKeyboard
{
public:
	CInput*					mpcInput;  //Held by the root from Init to Kill.
	CProgramDeviceDetail*	mpcKeyboard;
	CProgramDeviceDetail*	mpcMouse;
	CComponentInput*		mpcComponentInput;

	//noinspection DuplicatedCode: each test's devices are its own, with the keys and buttons it presses.
	void Init(void)
	{
		CProgramInput*	pcProgram;
		Ptr<CInput>		pInput;
		size			i;
		const char*		aszKeys[] = { "Left Shift", "Left Control", "Left Alt", "W", "I", "Z", "Y", "[", "]", "Space", "Cursor Up", "Escape", "G", "T", "F3", "F4" };

		mpcComponentInput = NULL;
		pInput = OTMalloc<CInput>((CNativeInput*)NULL);
		ORoot()->Add(pInput);
		mpcInput = &pInput;
		pcProgram = mpcInput->GetProgramInput();
		pcProgram->AddDetail("Programmatic: Keyboard", "Test Keyboard");
		pcProgram->AddDetail("Programmatic: Mouse", "Test Mouse");
		mpcKeyboard = pcProgram->macPDeviceDetails.Get(0);
		mpcMouse = pcProgram->macPDeviceDetails.Get(1);
		for (i = 0; i < sizeof(aszKeys) / sizeof(aszKeys[0]); i++)
		{
			mpcKeyboard->AddSource((char*)aszKeys[i]);
		}
		mpcMouse->AddSource("Button 1");
		mpcMouse->AddSource("Button 2");
		mpcMouse->AddSource("Button 3");
		mpcInput->AddProgramInput();
	}

	void Kill(void)
	{
		ORoot()->Remove(mpcInput);
		mpcInput = NULL;
	}

	CInputDevice* GetKeyboard(void) { return mpcInput->GetDevices()->GetDevice(mpcKeyboard->miUniqueID); }
	CInputDevice* GetMouse(void) { return mpcInput->GetDevices()->GetDevice(mpcMouse->miUniqueID); }
	void PressButton(const char* szButton) { mpcMouse->AddEvent((char*)szButton, 1.0f); mpcComponentInput->Update(); }
	void ReleaseButton(const char* szButton) { mpcMouse->AddEvent((char*)szButton, 0.0f); mpcComponentInput->Update(); }
	void Press(const char* szKey) { mpcKeyboard->AddEvent((char*)szKey, 1.0f); mpcComponentInput->Update(); }
	void Release(const char* szKey) { mpcKeyboard->AddEvent((char*)szKey, 0.0f); mpcComponentInput->Update(); }
	void Tap(const char* szKey) { Press(szKey); Release(szKey); }
	void With(const char* szModifier, const char* szKey) { Press(szModifier); Tap(szKey); Release(szModifier); }
};


#endif // __TEST_SCENE_VIEW_KEYBOARD_H__

