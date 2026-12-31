/** ---------------- COPYRIGHT NOTICE, DISCLAIMER, and LICENSE ------------- **

Copyright (c) 2026 Andrew Paterson

This file is part of The Codaphela Project: Codaphela ProceduralLib

Codaphela ProceduralLib is free software: you can redistribute it and/or modify
it under the terms of the GNU Lesser General Public License as published by
the Free Software Foundation, either version 3 of the License, or
(at your option) any later version.

Codaphela ProceduralLib is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU Lesser General Public License for more details.

You should have received a copy of the GNU Lesser General Public License
along with Codaphela ProceduralLib.  If not, see <http://www.gnu.org/licenses/>.

** ------------------------------------------------------------------------ **/
#include "StandardLib/ClassDefines.h"
#include "CreatureTies.h"


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void SCreatureTie::Init(void)
{
	uiWho = BEHAVIOUR_NONE;
	uiKind = CTI_None;
	iFeeling = 0;
	uiReason = CTR_None;
	uiMet = 0;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CTieTable::Init(uint16 uiWhos)
{
	size	ui;

	PreInit();
	masTies.Init();
	masTies.GrowToAtLeastNumElements((size)uiWhos * TIES_EACH);
	for (ui = 0; ui < masTies.NumElements(); ui++)
	{
		masTies.Get(ui)->Init();
	}
	PostInit();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CTieTable::Class(void)
{
	U_Unknown(CArrayTemplate<SCreatureTie>, masTies);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CTieTable::Free(void)
{
	masTies.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CTieTable::Save(CObjectWriter* pcFile)
{
	return masTies.Write(pcFile);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CTieTable::Load(CObjectReader* pcFile)
{
	return masTies.Read(pcFile);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
SCreatureTie* CTieTable::Get(uint16 uiWho, uint8 uiTie) { return masTies.Get((size)uiWho * TIES_EACH + uiTie); }
bool CTieTable::IsKept(const SCreatureTie* psTie) const { return (psTie->uiKind == CTI_Family) || (psTie->uiKind == CTI_Partner); }


//////////////////////////////////////////////////////////////////////////
//
// Each of those that they've somebody at the other end of, or NULL after the last.  One may be undone or changed on the way.
//
//////////////////////////////////////////////////////////////////////////
SCreatureTie* CTieTable::GetFirst(uint16 uiWho) { return (Get(uiWho, 0)->uiWho != BEHAVIOUR_NONE) ? Get(uiWho, 0) : GetNext(uiWho, Get(uiWho, 0)); }
SCreatureTie* CTieTable::GetNext(uint16 uiWho, SCreatureTie* psTie)
{
	SCreatureTie*	psEnd;

	psEnd = Get(uiWho, 0) + TIES_EACH;
	for (psTie++; psTie < psEnd; psTie++)
	{
		if (psTie->uiWho != BEHAVIOUR_NONE)
		{
			return psTie;
		}
	}
	return NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// NULL if they've none to them.
//
//////////////////////////////////////////////////////////////////////////
SCreatureTie* CTieTable::Find(uint16 uiWho, uint16 uiOther)
{
	SCreatureTie*	psTie;
	uint8			ui;

	for (ui = 0; ui < TIES_EACH; ui++)
	{
		psTie = Get(uiWho, ui);
		if (psTie->uiWho == uiOther)
		{
			return psTie;
		}
	}
	return NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// 0 for a stranger.
//
//////////////////////////////////////////////////////////////////////////
int8 CTieTable::GetFeeling(uint16 uiWho, uint16 uiOther)
{
	SCreatureTie*	psTie;

	psTie = Find(uiWho, uiOther);
	return (psTie == NULL) ? (int8)0 : psTie->iFeeling;
}


//////////////////////////////////////////////////////////////////////////
//
// In place of the one there was, or of the weakest if they've as many as they
// can.  One as strong as the weakest takes its place if it's one of the
// creatures' own kinds.  False if it would be weaker than all of those.
//
//////////////////////////////////////////////////////////////////////////
bool CTieTable::Add(uint16 uiWho, uint16 uiOther, uint8 uiKind, int8 iFeeling, uint8 uiReason, uint16 uiDay)
{
	SCreatureTie*	psTie;
	SCreatureTie*	psWeakest;
	int8			iWeakest;
	int8			iStrength;
	uint8			ui;

	psWeakest = Find(uiWho, uiOther);
	if (psWeakest == NULL)
	{
		iWeakest = (iFeeling < 0) ? (int8)-iFeeling : iFeeling;
		for (ui = 0; ui < TIES_EACH; ui++)
		{
			psTie = Get(uiWho, ui);
			if (psTie->uiWho == BEHAVIOUR_NONE)
			{
				psWeakest = psTie;
				break;
			}
			iStrength = (psTie->iFeeling < 0) ? (int8)-psTie->iFeeling : psTie->iFeeling;
			if (!IsKept(psTie) && ((iStrength < iWeakest) || ((iStrength == iWeakest) && (uiKind < CTI_Own))))
			{
				psWeakest = psTie;
				iWeakest = iStrength;
			}
		}
	}
	if (psWeakest == NULL)
	{
		return false;
	}
	psWeakest->uiWho = uiOther;
	psWeakest->uiKind = uiKind;
	psWeakest->iFeeling = iFeeling;
	psWeakest->uiReason = uiReason;
	psWeakest->uiMet = (uint8)uiDay;
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CTieTable::Remove(uint16 uiWho, uint16 uiOther)
{
	SCreatureTie*	psTie;

	psTie = Find(uiWho, uiOther);
	if (psTie != NULL)
	{
		psTie->Init();
	}
}


//////////////////////////////////////////////////////////////////////////
//
// What they feel for someone from now on, by so much more or less than they did.
// Nothing for a stranger.  The reason is only a new one's if it moved them the way
// they feel.
//
//////////////////////////////////////////////////////////////////////////
int8 CTieTable::Change(uint16 uiWho, uint16 uiOther, int8 iBy, uint8 uiReason, uint16 uiDay)
{
	SCreatureTie*	psTie;
	int16			iFeeling;

	psTie = Find(uiWho, uiOther);
	if (psTie == NULL)
	{
		return 0;
	}
	iFeeling = (int16)((int16)psTie->iFeeling + iBy);
	iFeeling = (iFeeling > TIE_MOST) ? (int16)TIE_MOST : ((iFeeling < -TIE_MOST) ? (int16)-TIE_MOST : iFeeling);
	psTie->iFeeling = (int8)iFeeling;
	psTie->uiMet = (uint8)uiDay;
	if ((iFeeling < 0) == (iBy < 0))
	{
		psTie->uiReason = uiReason;
	}
	return psTie->iFeeling;
}

