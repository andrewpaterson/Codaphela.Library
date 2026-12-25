/** ---------------- COPYRIGHT NOTICE, DISCLAIMER, and LICENSE ------------- **

Copyright (c) 2025 Andrew Paterson

This file is part of The Codaphela Project: Codaphela InputLib

Codaphela InputLib is free software: you can redistribute it and/or modify
it under the terms of the GNU Lesser General Public License as published by
the Free Software Foundation, either version 3 of the License, or
(at your option) any later version.

Codaphela InputLib is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU Lesser General Public License for more details.

You should have received a copy of the GNU Lesser General Public License
along with Codaphela InputLib.  If not, see <http://www.gnu.org/licenses/>.

Microsoft Windows is Copyright Microsoft Corporation

** ------------------------------------------------------------------------ **/
#include "KeyboardKeyList.h"


//The keys asked for, in the order they are pressed.
static const char*	gaszKeyboardKeys[] =
{
	"Play/Pause", "Volume Down", "Volume Up", "Mute Sound", "Left Control", "Left Special", "Left Alt",
	"Space", "Right Alt", "Right Special", "Menu", "Right Control", "Cursor Left", "Cursor Down",
	"Cursor Right", "Numpad 0", "Numpad .", "Esc", "F1", "F2", "F3", "F4", "F5", "F6", "F7", "F8", "F9",
	"F10", "F11", "F12", "PrtScn", "ScrLk", "Pause", "Calculator", "`", "1", "2", "3", "4", "5", "6", "7",
	"8", "9", "0", "-", "=", "Backspace", "Insert", "Home", "Page Up", "Num Lock", "Num Lock", "Numpad /",
	"Numpad *", "Numpad -", "Tab", "Q", "W", "E", "R", "T", "Y", "U", "I", "O", "P", "[", "]", "\\", "Delete",
	"End", "Page Down", "Numpad 7", "Numpad 8", "Numpad 9", "Numpad +", "Caps Lock", "Caps Lock", "A", "S",
	"D", "F", "G", "H", "J", "K", "L", ";", "'", "Enter", "Numpad 4", "Numpad 5", "Numpad 6", "Left Shift",
	"Z", "X", "C", "V", "B", "N", "M", ",", ".", "/", "Right Shift", "Cursor Up", "Numpad 1", "Numpad 2",
	"Numpad 3", "Numpad Enter", "Fuck"
};
#define NUM_KEYBOARD_KEYS	(sizeof(gaszKeyboardKeys) / sizeof(gaszKeyboardKeys[0]))


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CKeyboardKeyList::Init(void)
{
	size	i;

	maszKeys.Init();
	masKeys.Init();

	for (i = 0; i < NUM_KEYBOARD_KEYS; i++)
	{
		maszKeys.Add(gaszKeyboardKeys[i]);
	}

	miCurrent = 0;
	StartKey();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CKeyboardKeyList::Kill(void)
{
	masKeys.Kill();
	maszKeys.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
char* CKeyboardKeyList::GetCurrent(void)
{
	return maszKeys.Get(miCurrent)->Text();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CKeyboardKeyList::Next(void)
{
	if (miCurrent + 1 < maszKeys.NumElements())
	{
		miCurrent++;
		StartKey();
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The key miCurrent names is next to be pressed: an empty SWinKey for it.
//
//////////////////////////////////////////////////////////////////////////
void CKeyboardKeyList::StartKey(void)
{
	SWinKey*	psWinKey;

	mbFirst = true;
	psWinKey = masKeys.Add();
	memset(psWinKey, 0, sizeof(SWinKey));
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CKeyboardKeyList::Key(uint32 uiVkey, uint32 uiFlags)
{
	CChars	szEvent;

	szEvent.Init();
	if (mbFirst)
	{
		mbFirst = false;
		Pressed(uiVkey, uiFlags);
		szEvent.Append("Pressed: ");
		szEvent.Append(GetCurrent());
		szEvent.AppendNewLine();
	}
	else
	{
		Released(uiVkey, uiFlags);
		szEvent.Append("Released: ");
		szEvent.Append(GetCurrent());
		Next();
		szEvent.Append(" (Next: ");
		szEvent.Append(GetCurrent());
		szEvent.Append(")\n");
	}
	szEvent.Dump();
	szEvent.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CKeyboardKeyList::Pressed(uint32 uiVKey, uint32 uiFlags)
{
	SWinKey*	psWinKey;

	psWinKey = masKeys.Tail();
	psWinKey->uiVKey = uiVKey;
	psWinKey->uiPressedFlags = uiFlags;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CKeyboardKeyList::Released(uint32 uiVKey, uint32 uiFlags)
{
	SWinKey*	psWinKey;

	psWinKey = masKeys.Tail();
	if (psWinKey->uiVKey != uiVKey)
	{
		return;
	}
	psWinKey->uiReleasedFlags = uiFlags;
}


//////////////////////////////////////////////////////////////////////////
//
// A channel of a state, and the value it equals.
//
//////////////////////////////////////////////////////////////////////////
void CKeyboardKeyList::AppendChannel(CChars* psz, const char* szName, uint32 uiValue)
{
	psz->Append("          <Channel Name=\""); psz->Append(szName); psz->Append("\">\n");
	psz->Append("            <Equals>"); psz->Append(uiValue); psz->Append("</Equals>\n");
	psz->Append("          </Channel>\n");
}


//////////////////////////////////////////////////////////////////////////
//
// A state of a key: szValue, when it is sent with uiFlags.
//
//////////////////////////////////////////////////////////////////////////
void CKeyboardKeyList::AppendState(CChars* psz, uint32 uiVKey, uint32 uiFlags, const char* szValue)
{
	psz->Append("        <State>\n");
	AppendChannel(psz, "VKey", uiVKey);
	AppendChannel(psz, "Flags", uiFlags);
	psz->Append("          <Value Type=\"Numeric\">"); psz->Append(szValue); psz->Append("</Value>\n");
	psz->Append("        </State>\n");
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CKeyboardKeyList::ToString(CChars* psz)
{
	SWinKey*	psKey;
	size		i;
	size		uiNumElements;

	psz->Append("\
<Device Type=\"WinRaw\">\n\
  <Category>Keyboard</Category>\n\
  <ID>WinRAW Keyboard: Name(Terminal Server Keyboard Driver), Type(00000000), SubType(00000000), KeyboardMode(00000001), NumberOfFunctionKeys(0000000C), NumberOfIndicators(00000003), NumberOfKeysTotal(00000065)</ID>\n\
  <Friendly>Terminal Server Keyboard</Friendly>\n\
  <Sources Type=\"Defined\">\n\
    <Format Type=\"Named\">WinRAW Keyboard</Format>\n");

	uiNumElements = masKeys.NumElements();
	if (uiNumElements > 0)
	{
		uiNumElements--;
		for (i = 0; i < uiNumElements; i++)
		{
			psKey = masKeys.Get(i);

			psz->Append("      <Source Type=\"State\">\n");
			psz->Append("        <Friendly>"); psz->Append(maszKeys.Get(i)); psz->Append("</Friendly>\n");
			AppendState(psz, psKey->uiVKey, psKey->uiPressedFlags, "1.0");
			AppendState(psz, psKey->uiVKey, psKey->uiReleasedFlags, "0.0");
			psz->Append("      </Source>\n");
		}
	}

	psz->Append("\
  </Sources>\n\
</Device>\n");
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CKeyboardKeyList::Dump(void)
{
	CChars		sz;

	sz.Init();
	ToString(&sz);
	sz.Dump();
	sz.Kill();
}

