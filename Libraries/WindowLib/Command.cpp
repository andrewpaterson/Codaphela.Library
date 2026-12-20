/** ---------------- COPYRIGHT NOTICE, DISCLAIMER, and LICENSE ------------- **

Copyright (c) 2026 Andrew Paterson

This file is part of The Codaphela Project: Codaphela WindowLib

Codaphela WindowLib is free software: you can redistribute it and/or modify
it under the terms of the GNU Lesser General Public License as published by
the Free Software Foundation, either version 3 of the License, or
(at your option) any later version.

Codaphela WindowLib is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU Lesser General Public License for more details.

You should have received a copy of the GNU Lesser General Public License
along with Codaphela WindowLib.  If not, see <http://www.gnu.org/licenses/>.

** ------------------------------------------------------------------------ **/
#include "BaseLib/StringHelper.h"
#include "StandardLib/ClassDefines.h"
#include "ComponentInput.h"
#include "Window.h"
#include "Command.h"


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CCommandKeyList::Init(void)
{
	maszContexts.Init();
	maszKeys.Init();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CCommandKeyList::Kill(void)
{
	maszKeys.Kill();
	maszContexts.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CCommandKeyList::Clear(void)
{
	maszKeys.ReInit();
	maszContexts.ReInit();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CCommandKeyList::Copy(CCommandKeyList* pcSource)
{
	size	i;

	Clear();
	for (i = 0; i < pcSource->NumKeys(); i++)
	{
		Add(pcSource->GetContext(i), pcSource->GetKeys(i));
	}
}


//////////////////////////////////////////////////////////////////////////
//
// False if they're there already.
//
//////////////////////////////////////////////////////////////////////////
bool CCommandKeyList::Add(const char* szContext, const char* szKeys)
{
	if (Contains(szContext, szKeys))
	{
		return false;
	}
	maszContexts.Add((char*)szContext);
	maszKeys.Add((char*)szKeys);
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// False if they weren't there.
//
//////////////////////////////////////////////////////////////////////////
bool CCommandKeyList::Remove(const char* szContext, const char* szKeys)
{
	size	uiIndex;

	uiIndex = Find(szContext, szKeys);
	if (uiIndex == ARRAY_ELEMENT_NOT_FOUND)
	{
		return false;
	}
	maszContexts.Remove(uiIndex);
	maszKeys.Remove(uiIndex);
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// The index of szKeys in szContext, ARRAY_ELEMENT_NOT_FOUND if they
// aren't there.
//
//////////////////////////////////////////////////////////////////////////
size CCommandKeyList::Find(const char* szContext, const char* szKeys)
{
	size	i;

	for (i = 0; i < maszKeys.NumElements(); i++)
	{
		if (maszKeys.Get(i)->Equals(szKeys) && maszContexts.Get(i)->Equals(szContext))
		{
			return i;
		}
	}
	return ARRAY_ELEMENT_NOT_FOUND;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether it has the same keys in the same contexts, in any order.
//
//////////////////////////////////////////////////////////////////////////
bool CCommandKeyList::HasSameKeys(CCommandKeyList* pcOther)
{
	size	i;

	if (NumKeys() != pcOther->NumKeys())
	{
		return false;
	}
	for (i = 0; i < NumKeys(); i++)
	{
		if (!pcOther->Contains(GetContext(i), GetKeys(i)))
		{
			return false;
		}
	}
	return true;
}


bool CCommandKeyList::Contains(const char* szContext, const char* szKeys) { return Find(szContext, szKeys) != ARRAY_ELEMENT_NOT_FOUND; }
bool CCommandKeyList::ContainsKeys(const char* szKeys) { return maszKeys.Contains((char*)szKeys); }  //In any context.
size CCommandKeyList::NumKeys(void) const { return maszKeys.NumElements(); }
char* CCommandKeyList::GetKeys(size uiIndex) { return maszKeys.GetText(uiIndex); }
char* CCommandKeyList::GetContext(size uiIndex) { return maszContexts.GetText(uiIndex); }


//////////////////////////////////////////////////////////////////////////
//
// szKeys (Global keys unless the command is told otherwise, see
// SetContext) are its defaults.  bHeld for a held command, whose psRun
// takes the command and whether its keys are down.
//
//////////////////////////////////////////////////////////////////////////
void CCommand::Init(const char* szName, const char* szCaption, const char* szKeys, Ptr<CImageCel> pIcon, SMemberCall* psRun, bool bRunAsks, bool bHeld)
{
	PreInit();
	mszName.Init(szName);
	mszCaption.Init(szCaption);
	maszContexts.Init();
	maszContexts.Add(COMPONENT_INPUT_GLOBAL_CONTEXT);
	mcKeys.Init();
	mcDefaultKeys.Init();
	mcBoundKeys.Init();
	mbGivesStandard = false;
	mbKeptByKeymap = true;
	mbListedInKeymap = true;
	AddDefaultKeys(szKeys);
	mpIcon = pIcon;
	msRun = *psRun;
	mbRunAsks = bRunAsks;
	msEnabled.Clear();
	msChecked.Clear();
	meStandard = CIC_Ignored;
	mbPosted = false;
	mbHeld = bHeld;
	mbDown = false;
	mfValue = 0.0f;
	mwPostWindow = (CEmbeddedObject*)NULL;
	PostInit();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CCommand::Class(void)
{
	Transient();  //The UI is built by code: never saved.
	U_String(mszName);
	U_String(mszCaption);
	U_Unknown(CArrayChars, maszContexts);
	U_Unknown(CCommandKeyList, mcKeys);
	U_Unknown(CCommandKeyList, mcDefaultKeys);
	U_Unknown(CCommandKeyList, mcBoundKeys);
	U_Bool(mbGivesStandard);
	U_Bool(mbKeptByKeymap);
	U_Bool(mbListedInKeymap);
	M_Pointer(mpIcon);
	U_Unknown(SMemberCall, msRun);
	U_Unknown(SMemberCall, msEnabled);
	U_Unknown(SMemberCall, msChecked);
	U_Enum(meStandard);
	U_Bool(mbRunAsks);
	U_Bool(mbPosted);
	U_Bool(mbHeld);
	U_Bool(mbDown);
	U_Float32(mfValue);
	W_Pointer(mwPostWindow);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CCommand::Free(void)
{
	//Its run, if it is posted, isn't made.  A window freed with it, or before it, is NULL here (a weak pointer is cleared
	//before the Free of any object freed with its object).
	if (mbPosted && mwPostWindow.IsNotNull())
	{
		((CWindow*)mwPostWindow.Object())->CancelPosted(this);
	}
	mcBoundKeys.Kill();
	mcDefaultKeys.Kill();
	mcKeys.Kill();
	maszContexts.Kill();
	mszCaption.Kill();
	mszName.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A command isn't saved; the application makes its commands each run.
//
//////////////////////////////////////////////////////////////////////////
bool CCommand::Save(CObjectWriter* pcFile) { return false; }
bool CCommand::Load(CObjectReader* pcFile) { return false; }


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CCommand::IsEnabled(void)
{
	return !msEnabled.IsSet() || msEnabled.Ask();
}


//////////////////////////////////////////////////////////////////////////
//
// Whether the command turns something on and off, and whether it is on.
//
//////////////////////////////////////////////////////////////////////////
bool CCommand::IsCheckable(void) const { return msChecked.IsSet(); }
bool CCommand::IsChecked(void) { return msChecked.IsSet() && msChecked.Ask(); }


//////////////////////////////////////////////////////////////////////////
//
// False, and nothing is run, if the command can't run now.  A posted
// command posts its run, made at its window's next tick (see SetPosted);
// if its window has gone it runs now.  A held command is pressed and let
// go (a menu's or a script's run); one already down is left down.
//
//////////////////////////////////////////////////////////////////////////
bool CCommand::Run(void)
{
	if (mbHeld)
	{
		if (mbDown)
		{
			return true;
		}
		return Press() && Release();
	}
	if (!IsEnabled())
	{
		return false;
	}
	if (mbPosted && mwPostWindow.IsNotNull())
	{
		((CWindow*)mwPostWindow.Object())->Post(this, &CCommand::RunNow);
		return true;
	}
	RunNow();
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// A held command's keys went down: it's told so.  False, and it isn't, if
// it can't run now.  A command that isn't held runs (Run).  fValue is how
// far its keys are pushed (GetValue).  Pressed again before it's let go,
// it's told again only if that changed: a stick pushed further.
//
//////////////////////////////////////////////////////////////////////////
bool CCommand::Press(float fValue)
{
	if (!mbHeld)
	{
		return Run();
	}
	if (mbDown)
	{
		if (fValue != mfValue)
		{
			mfValue = fValue;
			CallHeld(true);
		}
		return true;
	}
	if (!IsEnabled())
	{
		return false;
	}
	mbDown = true;
	mfValue = fValue;
	CallHeld(true);
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// A held command's keys came up: it's told so, enabled or not.  False if
// it isn't held or wasn't down.
//
//////////////////////////////////////////////////////////////////////////
bool CCommand::Release(void)
{
	if (!mbHeld || !mbDown)
	{
		return false;
	}
	mbDown = false;
	mfValue = 0.0f;
	CallHeld(false);
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CCommand::CallHeld(bool bDown)
{
	msRun.Call(this, &bDown);
}
bool CCommand::IsHeld(void) const { return mbHeld; }
bool CCommand::IsDown(void) const { return mbDown; }
float CCommand::GetValue(void) const { return mfValue; }


//////////////////////////////////////////////////////////////////////////
//
// What the command does, whether or not it can run now.
//
//////////////////////////////////////////////////////////////////////////
void CCommand::RunNow(void)
{
	if (mbRunAsks)
	{
		msRun.Ask();
	}
	else
	{
		msRun.Call(this);  //Only a function given the command takes it.
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The command's runs are posted to pWindow, made at its next tick (see
// CWindow::Post).  The window isn't held.  CCommandSet::AddPosted calls
// it.
//
//////////////////////////////////////////////////////////////////////////
void CCommand::SetPosted(Ptr<CWindow> pWindow)
{
	mbPosted = true;
	mwPostWindow = pWindow;
}


bool CCommand::IsPosted(void) const { return mbPosted; }


void CCommand::SetStandardCommand(EComponentInputCommand eStandard) { meStandard = eStandard; }  //A command without keys of its own shows eStandard's.
EComponentInputCommand CCommand::GetStandardCommand(void) const { return meStandard; }
void CCommand::SetGivesStandard(bool bGivesStandard) { mbGivesStandard = bGivesStandard; }  //Its keys give its standard command (SetStandardCommand) for the parts of the window to take.
bool CCommand::IsGivingStandard(void) const { return mbGivesStandard; }
const char* CCommand::GetName(void) const { return mszName.Text(); }
const char* CCommand::GetCaption(void) const { return mszCaption.Text(); }
size CCommand::NumContexts(void) const { return maszContexts.NumElements(); }
char* CCommand::GetContext(size uiIndex) { return maszContexts.GetText(uiIndex); }
char* CCommand::GetFirstContext(void) { return maszContexts.GetText(0); }
void CCommand::SetKeptByKeymap(bool bKept) { mbKeptByKeymap = bKept; }
bool CCommand::IsKeptByKeymap(void) const { return mbKeptByKeymap; }
void CCommand::SetListedInKeymap(bool bListed) { mbListedInKeymap = bListed; }
bool CCommand::IsListedInKeymap(void) const { return mbListedInKeymap; }
size CCommand::NumKeys(void) const { return mcKeys.NumKeys(); }
char* CCommand::GetKeys(size uiIndex) { return mcKeys.GetKeys(uiIndex); }
char* CCommand::GetKeysContext(size uiIndex) { return mcKeys.GetContext(uiIndex); }
size CCommand::NumDefaultKeys(void) const { return mcDefaultKeys.NumKeys(); }
char* CCommand::GetDefaultKeys(size uiIndex) { return mcDefaultKeys.GetKeys(uiIndex); }
char* CCommand::GetDefaultKeysContext(size uiIndex) { return mcDefaultKeys.GetContext(uiIndex); }
CCommandKeyList* CCommand::GetKeyList(void) { return &mcKeys; }
void CCommand::ClearKeys(void) { mcKeys.Clear(); }
Ptr<CImageCel> CCommand::GetIcon(void) const { return mpIcon; }


//////////////////////////////////////////////////////////////////////////
//
// The only context the command has keys in, in place of those it had;
// before any keys are given.
//
//////////////////////////////////////////////////////////////////////////
void CCommand::SetContext(const char* szContext)
{
	maszContexts.ReInit();
	maszContexts.Add((char*)szContext);
}


//////////////////////////////////////////////////////////////////////////
//
// Another context the command may have keys in.
//
//////////////////////////////////////////////////////////////////////////
void CCommand::AllowContext(const char* szContext)
{
	maszContexts.AddIfUnique(szContext);
}


bool CCommand::IsContextAllowed(const char* szContext) { return maszContexts.Contains((char*)szContext); }


//////////////////////////////////////////////////////////////////////////
//
// szContext, or the command's first context for NULL or "".
//
//////////////////////////////////////////////////////////////////////////
const char* CCommand::ToContext(const char* szContext)
{
	return StrEmpty(szContext) ? GetFirstContext() : szContext;
}


//////////////////////////////////////////////////////////////////////////
//
// szKeys named as CComponentInput names them, in pszDest (initialised).
// False if there are none or they can't be read.
//
//////////////////////////////////////////////////////////////////////////
bool CCommand::NameKeys(const char* szKeys, CChars* pszDest)
{
	return !StrEmpty(szKeys) && CComponentInput::NameKeys(szKeys, pszDest);
}


//////////////////////////////////////////////////////////////////////////
//
// The keys a menu shows: the first Global keys, else the first keys in
// any context.  "" for none.
//
//////////////////////////////////////////////////////////////////////////
char* CCommand::GetKeys(void)
{
	size	i;

	for (i = 0; i < mcKeys.NumKeys(); i++)
	{
		if (StringCompare(mcKeys.GetContext(i), COMPONENT_INPUT_GLOBAL_CONTEXT) == 0)
		{
			return mcKeys.GetKeys(i);
		}
	}
	return (mcKeys.NumKeys() > 0) ? mcKeys.GetKeys(0) : (char*)"";
}


//////////////////////////////////////////////////////////////////////////
//
// Whether szKeys, written any way CComponentInput reads, are the
// command's in szContext, or in any context for NULL.
//
//////////////////////////////////////////////////////////////////////////
bool CCommand::HasKeys(const char* szKeys, const char* szContext)
{
	CChars	szName;
	bool	bResult;

	szName.Init();
	bResult = NameKeys(szKeys, &szName) && (szContext ? mcKeys.Contains(szContext, szName.Text()) : mcKeys.ContainsKeys(szName.Text()));
	szName.Kill();
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
// Keys the command has in szContext (NULL for its first context) unless
// a user says otherwise.  NULL or "" adds none, and keys that can't be
// read aren't added.
//
//////////////////////////////////////////////////////////////////////////
void CCommand::AddDefaultKeys(const char* szKeys, const char* szContext)
{
	CChars	szName;

	szName.Init();
	if (NameKeys(szKeys, &szName) && mcDefaultKeys.Add(ToContext(szContext), szName.Text()))
	{
		mcKeys.Add(ToContext(szContext), szName.Text());
	}
	szName.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Other keys for the command in szContext (NULL for its first context),
// once they're next bound.  False if they can't be read, or the command
// has them there already.
//
//////////////////////////////////////////////////////////////////////////
bool CCommand::AddKeys(const char* szKeys, const char* szContext)
{
	CChars	szName;
	bool	bResult;

	szName.Init();
	bResult = NameKeys(szKeys, &szName) && mcKeys.Add(ToContext(szContext), szName.Text());
	szName.Kill();
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
// The command no longer has szKeys in szContext (NULL for its first
// context), once they're next bound.
//
//////////////////////////////////////////////////////////////////////////
void CCommand::RemoveKeys(const char* szKeys, const char* szContext)
{
	CChars	szName;

	szName.Init();
	if (NameKeys(szKeys, &szName))
	{
		mcKeys.Remove(ToContext(szContext), szName.Text());
	}
	szName.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// paszKeys, in its first context, in place of its keys.
//
//////////////////////////////////////////////////////////////////////////
void CCommand::SetKeys(CArrayChars* paszKeys)
{
	size	i;

	ClearKeys();
	for (i = 0; i < paszKeys->NumElements(); i++)
	{
		AddKeys(paszKeys->GetText(i));
	}
}


void CCommand::SetKeys(CCommandKeyList* pcKeys) { mcKeys.Copy(pcKeys); }  //In place of its keys.
void CCommand::ResetKeys(void) { mcKeys.Copy(&mcDefaultKeys); }  //The keys it was made with again, once they're next bound.
bool CCommand::HasDefaultKeys(void) { return mcKeys.HasSameKeys(&mcDefaultKeys); }  //Whether its keys are those it was made with, in any order.


//////////////////////////////////////////////////////////////////////////
//
// Gives pcInput the command's keys, each in its context: they give its
// standard command if it gives one, else run it (CIC_Command).  False if
// any couldn't be bound (a context pcInput hasn't).
//
//////////////////////////////////////////////////////////////////////////
bool CCommand::Bind(CComponentInput* pcInput)
{
	size	i;
	bool	bResult;

	bResult = true;
	for (i = 0; i < mcKeys.NumKeys(); i++)
	{
		if (pcInput->BindKeys(mcKeys.GetKeys(i), mbGivesStandard ? meStandard : CIC_Command, mcKeys.GetContext(i)))
		{
			mcBoundKeys.Add(mcKeys.GetContext(i), mcKeys.GetKeys(i));
		}
		else
		{
			bResult = false;
		}
	}
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
// Takes back from pcInput the keys Bind gave it.  A held command that's
// down is let go, as its keys may not be the ones it's bound to next.
//
//////////////////////////////////////////////////////////////////////////
void CCommand::Unbind(CComponentInput* pcInput)
{
	size	i;

	Release();

	for (i = 0; i < mcBoundKeys.NumKeys(); i++)
	{
		pcInput->UnbindKeys(mcBoundKeys.GetKeys(i), mcBoundKeys.GetContext(i));
	}
	mcBoundKeys.Clear();
}


//////////////////////////////////////////////////////////////////////////
//
// Appends the keys that run the command as a menu shows them (GetKeys),
// or those pcInput binds to the component command it stands for (pcInput
// can be NULL).  False, and nothing appended, if no key runs it.
//
//////////////////////////////////////////////////////////////////////////
bool CCommand::AppendKeysText(CChars* pszDest, CComponentInput* pcInput)
{
	if (mcKeys.NumKeys() > 0)
	{
		CComponentInput::AppendShortcutText(pszDest, GetKeys());
		return true;
	}
	if (!mbGivesStandard && (meStandard != CIC_Ignored) && (pcInput != NULL))
	{
		return pcInput->GetShortcutText(meStandard, pszDest);
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// Appends every key the command has, in every context, as a menu shows
// them, szOr between them ("W or Up"): for a line of help that says the
// user's keys.  The same keys in two contexts are said once.  False, and
// nothing appended, if it has none.
//
//////////////////////////////////////////////////////////////////////////
bool CCommand::AppendAllKeysText(CChars* pszDest, const char* szOr)
{
	size	i;
	size	j;
	bool	bSaid;
	bool	bAny;

	bAny = false;
	for (i = 0; i < mcKeys.NumKeys(); i++)
	{
		bSaid = false;
		for (j = 0; j < i; j++)
		{
			if (StringCompare(mcKeys.GetKeys(i), mcKeys.GetKeys(j)) == 0)
			{
				bSaid = true;
				break;
			}
		}
		if (bSaid)
		{
			continue;
		}
		if (bAny)
		{
			pszDest->Append(szOr);
		}
		CComponentInput::AppendShortcutText(pszDest, mcKeys.GetKeys(i));
		bAny = true;
	}
	return bAny;
}

