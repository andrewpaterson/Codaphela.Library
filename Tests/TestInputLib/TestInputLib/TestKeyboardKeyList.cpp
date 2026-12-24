#include "BaseLib/Chars.h"
#include "InputLib/KeyboardKeyList.h"
#include "TestLib/Assert.h"


//////////////////////////////////////////////////////////////////////////
//
// The list starts at its first key; a key pressed then released is kept
// and the next one started; Kill frees the keys as well as their names.
//
//////////////////////////////////////////////////////////////////////////
void TestKeyboardKeyListKeys(void)
{
	CKeyboardKeyList	cList;
	CChars				sz;

	cList.Init();
	AssertString("Play/Pause", cList.GetCurrent());
	AssertSize(1, cList.masKeys.NumElements());

	cList.Pressed(179, 2);
	cList.Released(179, 3);
	cList.Next();
	AssertString("Volume Down", cList.GetCurrent());
	AssertSize(2, cList.masKeys.NumElements());
	AssertInt(179, cList.masKeys.Get(0)->uiVKey);
	AssertInt(2, cList.masKeys.Get(0)->uiPressedFlags);
	AssertInt(3, cList.masKeys.Get(0)->uiReleasedFlags);

	sz.Init();
	cList.ToString(&sz);
	AssertTrue(sz.Contains("<Friendly>Play/Pause</Friendly>"));
	AssertFalse(sz.Contains("<Friendly>Volume Down</Friendly>"));
	sz.Kill();

	cList.Kill();
	//noinspection KillPaths: what the Kill leaves is what is tested.
	AssertSize(0, cList.masKeys.NumElements());
	//noinspection KillPaths: as above.
	AssertNull(cList.masKeys.GetData());
	//noinspection KillPaths: as above.
	AssertSize(0, cList.maszKeys.NumElements());
}


//////////////////////////////////////////////////////////////////////////
//
// Next at the last key stays there: GetCurrent names a key always.
//
//////////////////////////////////////////////////////////////////////////
void TestKeyboardKeyListLast(void)
{
	CKeyboardKeyList	cList;
	size				i;
	size				uiNumKeys;

	cList.Init();
	uiNumKeys = cList.maszKeys.NumElements();
	for (i = 0; i < uiNumKeys + 2; i++)
	{
		cList.Next();
	}
	AssertSize(uiNumKeys - 1, cList.miCurrent);
	AssertSize(uiNumKeys, cList.masKeys.NumElements());
	AssertString(cList.maszKeys.Get(uiNumKeys - 1)->Text(), cList.GetCurrent());
	cList.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestKeyboardKeyList(void)
{
	BeginTests();

	TestKeyboardKeyListKeys();
	TestKeyboardKeyListLast();

	TestStatistics();
}
