/** ---------------- COPYRIGHT NOTICE, DISCLAIMER, and LICENSE ------------- **

Copyright (c) 2026 Andrew Paterson

This file is part of The Codaphela Project: Codaphela SupportLib

Codaphela SupportLib is free software: you can redistribute it and/or modify
it under the terms of the GNU Lesser General Public License as published by
the Free Software Foundation, either version 3 of the License, or
(at your option) any later version.

Codaphela SupportLib is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU Lesser General Public License for more details.

You should have received a copy of the GNU Lesser General Public License
along with Codaphela SupportLib.  If not, see <http://www.gnu.org/licenses/>.

libpng is Copyright Glenn Randers-Pehrson
zlib is Copyright Jean-loup Gailly and Mark Adler

** ------------------------------------------------------------------------ **/
#include "StandardLib/Objects.h"
#include "MeshModifierStack.h"


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CMeshModifierStack::Init(Ptr<CMesh> pSource)
{
	PreInit();

	maModifiers.Init();
	maiEnabled.Init();
	miShown = MESH_MODIFIER_STACK_ALL;
	mpSource = pSource;
	mpOutput = NULL;
	muiChanges = 0;

	PostInit();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CMeshModifierStack::Free(void)
{
	maiEnabled.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CMeshModifierStack::Class(void)
{
	M_Embedded(maModifiers);
	U_Unknown(CArrayInt, maiEnabled);
	U_Int32(miShown);
	M_Pointer(mpSource);
	M_Pointer(mpOutput);
	U_Size(muiChanges);
}


//////////////////////////////////////////////////////////////////////////
//
// The rest of what Class() declares is loaded by the object system: the
// modifiers with their settings, the source, the output if it was made
// (so a loaded editor draws without running its stack) and the changes.
// The modifiers' flags are read here.
//
//////////////////////////////////////////////////////////////////////////
bool CMeshModifierStack::Load(CObjectReader* pcFile)
{
	return maiEnabled.ReadInts(pcFile);
}


//////////////////////////////////////////////////////////////////////////
//
// As Load.  The output is only ever set when it is up to date: any change
// lets it go.
//
//////////////////////////////////////////////////////////////////////////
bool CMeshModifierStack::Save(CObjectWriter* pcFile)
{
	return maiEnabled.WriteInts(pcFile);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CMeshModifierStack::ReInit(void)
{
	maModifiers.RemoveAll();
	maiEnabled.RemoveAll();
	miShown = MESH_MODIFIER_STACK_ALL;
	Changed();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CMeshModifierStack::AddModifier(Ptr<CMeshModifier> pModifier)
{
	maModifiers.Add(pModifier);
	maiEnabled.Add(MESH_MODIFIER_ENABLED);
	Changed();
}


//////////////////////////////////////////////////////////////////////////
//
// pModifier goes before the modifier at iIndex, or after the last if
// iIndex is the number of modifiers.  It is on.
//
//////////////////////////////////////////////////////////////////////////
//noinspection NearDuplicate: inserting and removing a modifier are each two lines, the modifier and its flag: one function handed what differs would be longer than both.
bool CMeshModifierStack::InsertModifier(int iIndex, Ptr<CMeshModifier> pModifier)
{
	if ((iIndex < 0) || (iIndex > NumModifiers()) || pModifier.IsNull())
	{
		return false;
	}

	maModifiers.Insert(iIndex, pModifier);
	maiEnabled.InsertAt(MESH_MODIFIER_ENABLED, iIndex);
	Changed();
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// The modifier is freed if the stack was all that held it.
//
//////////////////////////////////////////////////////////////////////////
//noinspection NearDuplicate: inserting and removing a modifier are each two lines, the modifier and its flag: one function handed what differs would be longer than both.
bool CMeshModifierStack::RemoveModifier(int iIndex)
{
	if ((iIndex < 0) || (iIndex >= NumModifiers()))
	{
		return false;
	}

	maModifiers.RemoveAt(iIndex);
	maiEnabled.RemoveAt(iIndex);
	Changed();
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// The modifier at iFrom ends up at iTo, the ones between moving up or down
// one, with its flag.
//
//////////////////////////////////////////////////////////////////////////
bool CMeshModifierStack::MoveModifier(int iFrom, int iTo)
{
	Ptr<CMeshModifier>	pModifier;
	int					iEnabled;
	int					iNumModifiers;

	iNumModifiers = NumModifiers();
	if ((iFrom < 0) || (iFrom >= iNumModifiers) || (iTo < 0) || (iTo >= iNumModifiers))
	{
		return false;
	}
	if (iFrom == iTo)
	{
		return true;
	}

	pModifier = maModifiers.Get(iFrom);
	iEnabled = maiEnabled.GetValue(iFrom);
	maModifiers.RemoveAt(iFrom);
	maiEnabled.RemoveAt(iFrom);
	maModifiers.Insert(iTo, pModifier);
	maiEnabled.InsertAt(iEnabled, iTo);
	Changed();
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// A change only if it changes the flag.
//
//////////////////////////////////////////////////////////////////////////
void CMeshModifierStack::SetEnabled(int iIndex, bool bEnabled)
{
	int		iFlags;

	if ((iIndex < 0) || (iIndex >= NumModifiers()) || (IsEnabled(iIndex) == bEnabled))
	{
		return;
	}

	iFlags = maiEnabled.GetValue(iIndex);
	iFlags = bEnabled ? (iFlags | MESH_MODIFIER_ENABLED) : (iFlags & ~MESH_MODIFIER_ENABLED);
	maiEnabled.SetValue(iIndex, iFlags);
	Changed();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CMeshModifierStack::IsEnabled(int iIndex)
{
	return HasFlag(iIndex, MESH_MODIFIER_ENABLED);
}


//////////////////////////////////////////////////////////////////////////
//
// A change only if it changes the flag.
//
//////////////////////////////////////////////////////////////////////////
void CMeshModifierStack::SetAlwaysShown(int iIndex, bool bAlways)
{
	int		iFlags;

	if ((iIndex < 0) || (iIndex >= NumModifiers()) || (IsAlwaysShown(iIndex) == bAlways))
	{
		return;
	}

	iFlags = maiEnabled.GetValue(iIndex);
	iFlags = bAlways ? (iFlags | MESH_MODIFIER_ALWAYS_SHOWN) : (iFlags & ~MESH_MODIFIER_ALWAYS_SHOWN);
	maiEnabled.SetValue(iIndex, iFlags);
	Changed();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CMeshModifierStack::IsAlwaysShown(int iIndex)
{
	return HasFlag(iIndex, MESH_MODIFIER_ALWAYS_SHOWN);
}


//////////////////////////////////////////////////////////////////////////
//
// The modifier at iIndex has iFlag (MESH_MODIFIER_ENABLED or
// MESH_MODIFIER_ALWAYS_SHOWN); false past the ends.
//
//////////////////////////////////////////////////////////////////////////
bool CMeshModifierStack::HasFlag(int iIndex, int iFlag)
{
	if ((iIndex < 0) || (iIndex >= NumModifiers()))
	{
		return false;
	}
	return (maiEnabled.GetValue(iIndex) & iFlag) != 0;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
int CMeshModifierStack::IndexOf(Ptr<CMeshModifier> pModifier)
{
	int		i;
	int		iNumModifiers;

	iNumModifiers = NumModifiers();
	for (i = 0; i < iNumModifiers; i++)
	{
		if (&maModifiers.Get(i) == &pModifier)
		{
			return i;
		}
	}
	return -1;
}


//////////////////////////////////////////////////////////////////////////
//
// The output is made of the first iNumShown modifiers (those of them that
// are on), and of any after them that are always shown, or of them all
// with MESH_MODIFIER_STACK_ALL.  A change only if it changes the count.
//
//////////////////////////////////////////////////////////////////////////
void CMeshModifierStack::SetShown(int iNumShown)
{
	if (iNumShown < 0)
	{
		iNumShown = MESH_MODIFIER_STACK_ALL;
	}
	if (iNumShown == miShown)
	{
		return;
	}

	miShown = iNumShown;
	Changed();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
int CMeshModifierStack::GetShown(void) const
{
	return miShown;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
Ptr<CMesh> CMeshModifierStack::GetSource(void) const
{
	return mpSource;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
Ptr<CMesh> CMeshModifierStack::GetOutput(void)
{
	Ptr<CMeshModifier>	pModifier;
	Ptr<CMesh>			pMesh;
	size				i;
	size				uiNumElements;
	int					iFlags;

	if (mpOutput.IsNull())
	{
		if (mpSource.IsNull())
		{
			mpSource = OLMalloc<CMesh>(Lifetime());
		}

		pMesh = mpSource;
		uiNumElements = maModifiers.NumElements();
		for (i = 0; i < uiNumElements; i++)
		{
			iFlags = maiEnabled.GetValue(i);
			if (((iFlags & MESH_MODIFIER_ENABLED) != 0) && ((miShown == MESH_MODIFIER_STACK_ALL) || (i < (size)miShown) || ((iFlags & MESH_MODIFIER_ALWAYS_SHOWN) != 0)))
			{
				pModifier = maModifiers.Get(i);
				pMesh = pModifier->Modify(Lifetime(), pMesh);
			}
		}
		mpOutput = pMesh;
	}
	return mpOutput;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CMeshModifierStack::SetOutput(Ptr<CMesh> pOutput)
{
	Changed();
	mpOutput = pOutput;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CMeshModifierStack::Touch(void)
{
	Changed();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CMeshModifierStack::ClearOutput(void)
{
	mpOutput = NULL;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
size CMeshModifierStack::NumChanges(void) const
{
	return muiChanges;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CMeshModifierStack::Changed(void)
{
	mpOutput = NULL;
	muiChanges++;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CMeshModifierStack::Flatten(void)
{
	mpSource = GetOutput();
	ReInit();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
Ptr<CMeshModifier> CMeshModifierStack::GetModifier(int iIndex)
{
	return maModifiers.Get(iIndex);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
int CMeshModifierStack::NumModifiers(void)
{
	return (int)maModifiers.NumElements();
}


