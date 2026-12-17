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
#include "InputChordCriteria.h"


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void KillActionCriteria(UInputChordCriteria* puCriteria)
{
	switch (puCriteria->eType.eAction)
	{
	case BAA_Unknown:
		break;
	case BAA_Active:
		puCriteria->cActive.Kill();
		break;
	case BAA_Inactive:
		puCriteria->cInactive.Kill();
		break;
	case BAA_Group:
		puCriteria->cGroup.Kill();
		break;
	case BAA_Ordered:
		puCriteria->cOrdered.Kill();
		break;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Kills each criteria in pausCriteria (a group's or an ordered criteria's
// array of UInputChordCriteria), then the array.
//
//////////////////////////////////////////////////////////////////////////
//noinspection NearDuplicate: kill each then the array, as CLinePositionCache::KillRows does its rows; each element here is a union killed by its kind.
static void KillActionCriterias(CArrayBlock* pausCriteria)
{
	size	i;
	size	uiNumElements;

	uiNumElements = pausCriteria->NumElements();
	for (i = 0; i < uiNumElements; i++)
	{
		KillActionCriteria((UInputChordCriteria*)pausCriteria->Get(i));
	}
	pausCriteria->Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A criteria that pcEvaluator is active, added to pausCriteria.
//
//////////////////////////////////////////////////////////////////////////
static CActiveInputChordCriteria* AddActiveCriteria(CArrayBlock* pausCriteria, CInputSourceEvaluator* pcEvaluator)
{
	UInputChordCriteria*	puCriteria;

	puCriteria = (UInputChordCriteria*)pausCriteria->Add();
	puCriteria->cActive.Init(pcEvaluator);
	return &puCriteria->cActive;
}


//////////////////////////////////////////////////////////////////////////
//
// A criteria that pcEvaluator is inactive, added to pausCriteria.
//
//////////////////////////////////////////////////////////////////////////
static CInactiveInputChordCriteria* AddInactiveCriteria(CArrayBlock* pausCriteria, CInputSourceEvaluator* pcEvaluator)
{
	UInputChordCriteria*	puCriteria;

	puCriteria = (UInputChordCriteria*)pausCriteria->Add();
	puCriteria->cInactive.Init(pcEvaluator);
	return &puCriteria->cInactive;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void ToStringActionCriteria(UInputChordCriteria* puCriteria, CChars* psz)
{
	switch (puCriteria->eType.eAction)
	{
	case BAA_Unknown:
		psz->Append("BAA_Unknown\n");
		break;
	case BAA_Active:
		puCriteria->cActive.ToString(psz);
		break;
	case BAA_Inactive:
		puCriteria->cInactive.ToString(psz);
		break;
	case BAA_Group:
		puCriteria->cGroup.ToString(psz);
		break;
	case BAA_Ordered:
		puCriteria->cOrdered.ToString(psz);
		break;
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CActionInputChordCriteria::SetEvaluator(CInputSourceEvaluator* pcEvaluator)
{
	mpcEvaluator = pcEvaluator;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CActiveInputChordCriteria::Init(CInputSourceEvaluator* pcEvaluator)
{
	mpcEvaluator = pcEvaluator;
	eAction = BAA_Active;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CActiveInputChordCriteria::Kill(void)
{
	eAction = BAA_Unknown;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CActiveInputChordCriteria::ToArray(CArrayActionInputChordCriteria* pcDest)
{
	CActionInputChordCriteria*	psCriteria;

	pcDest->FakeSetUsedElements(Size());
	psCriteria = pcDest->Get(0);
	psCriteria->mpcEvaluator = mpcEvaluator;
	psCriteria->eAction = eAction;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
size CActiveInputChordCriteria::Size(void) const
{
	return 1;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CActiveInputChordCriteria::ToString(CChars* psz)
{
	psz->Append(" --- CActiveInputChordCriteria ---\n");
	mpcEvaluator->ToString(psz);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CInactiveInputChordCriteria::Init(CInputSourceEvaluator* pcEvaluator)
{
	mpcEvaluator = pcEvaluator;
	eAction = BAA_Inactive;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CInactiveInputChordCriteria::Kill(void)
{
	eAction = BAA_Unknown;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CInactiveInputChordCriteria::ToArray(CArrayActionInputChordCriteria* pcDest)
{
	CActionInputChordCriteria*	psCriteria;

	pcDest->FakeSetUsedElements(Size());
	psCriteria = pcDest->Get(0);
	psCriteria->mpcEvaluator = mpcEvaluator;
	psCriteria->eAction = eAction;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
size CInactiveInputChordCriteria::Size(void) const
{
	return 1;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CInactiveInputChordCriteria::ToString(CChars* psz)
{
	psz->Append(" --- CInactiveInputChordCriteria ---\n");
	mpcEvaluator->ToString(psz);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CGroupInputChordCriteria::Init(void)
{
	mausBasicActionCriteria.Init(sizeof(UInputChordCriteria));
	eAction = BAA_Group;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CGroupInputChordCriteria::Kill(void)
{
	KillActionCriterias(&mausBasicActionCriteria);
	eAction = BAA_Unknown;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CGroupInputChordCriteria::ToArray(CArrayActionInputChordCriteria* pcDest)
{
	CActionInputChordCriteria*	psCriteria;
	size						i;
	UInputChordCriteria*		puCriteria;
	CInputSourceEvaluator*		pcEvaluator;
	size						uiSize;

	uiSize = Size();
	pcDest->FakeSetUsedElements(uiSize);
	for (i = 0; i < uiSize; i++)
	{
		puCriteria = (UInputChordCriteria*)mausBasicActionCriteria.Get(i);
		switch (puCriteria->eType.eAction)
		{
		case BAA_Active:
			pcEvaluator = puCriteria->cActive.mpcEvaluator;
			break;
		case BAA_Inactive:
			pcEvaluator = puCriteria->cInactive.mpcEvaluator;
			break;
		default:
			pcEvaluator = NULL;
		}

		if (pcEvaluator)
		{
			psCriteria = pcDest->Get(i);

			psCriteria->mpcEvaluator = pcEvaluator;
			psCriteria->eAction = puCriteria->eType.eAction;
		}
		else
		{
			pcDest->FakeSetUsedElements(0);
			return;
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
size CGroupInputChordCriteria::Size(void) const
{
	return mausBasicActionCriteria.NumElements();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CGroupInputChordCriteria::ToString(CChars* psz)
{
	size					i;
	UInputChordCriteria*	puCriteria;
	size					uiSize;

	psz->Append(" --- CGroupInputChordCriteria ---\n");

	uiSize = Size();
	for (i = 0; i < uiSize; i++)
	{
		puCriteria = (UInputChordCriteria*)mausBasicActionCriteria.Get(i);
		switch (puCriteria->eType.eAction)
		{
		case BAA_Active:
			puCriteria->cActive.ToString(psz);
			break;
		case BAA_Inactive:
			puCriteria->cInactive.ToString(psz);
			break;
		case BAA_Group:
		case BAA_Ordered:
		case BAA_Unknown:
			break;
		}
	}
}

//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
CActiveInputChordCriteria* CGroupInputChordCriteria::AddActiveAction(CInputSourceEvaluator* pcAction)
{
	return AddActiveCriteria(&mausBasicActionCriteria, pcAction);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
CInactiveInputChordCriteria* CGroupInputChordCriteria::AddInactiveAction(CInputSourceEvaluator* pcAction)
{
	return AddInactiveCriteria(&mausBasicActionCriteria, pcAction);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void COrderedInputChordCriteria::Init(void)
{
	mausBasicActionCriteria.Init(sizeof(UInputChordCriteria));
	eAction = BAA_Ordered;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void COrderedInputChordCriteria::Kill(void)
{
	KillActionCriterias(&mausBasicActionCriteria);
	eAction = BAA_Unknown;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
size COrderedInputChordCriteria::Size(void)
{
	return Size(mausBasicActionCriteria.NumElements() - 1);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
size COrderedInputChordCriteria::Size(size iLastIndexInclusive)
{
	size					i;
	UInputChordCriteria*	puCriteria;
	size					iSize;

	iSize = 0;
	if (iLastIndexInclusive != MAX_UINT)
	{
		if (iLastIndexInclusive >= mausBasicActionCriteria.NumElements())
		{
			iLastIndexInclusive = mausBasicActionCriteria.NumElements() - 1;
		}

		for (i = 0; i <= iLastIndexInclusive; i++)
		{
			puCriteria = (UInputChordCriteria*)mausBasicActionCriteria.Get(i);
			switch (puCriteria->eType.eAction)
			{
			case BAA_Active:
				iSize += puCriteria->cActive.Size();
				break;
			case BAA_Inactive:
				iSize += puCriteria->cInactive.Size();
				break;
			case BAA_Group:
				iSize += puCriteria->cGroup.Size();
				break;
			case BAA_Ordered:
				iSize += puCriteria->cOrdered.Size();
				break;
			default:
				return 0;
			}
		}
	}
	return iSize;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void COrderedInputChordCriteria::ToString(CChars* psz)
{
	size					i;
	UInputChordCriteria*	puCriteria;
	size					uiNumElements;

	psz->Append(" --- COrderedInputChordCriteria ---\n");

	uiNumElements = mausBasicActionCriteria.NumElements();
	for (i = 0; i < uiNumElements; i++)
	{
		puCriteria = (UInputChordCriteria*)mausBasicActionCriteria.Get(i);
		switch (puCriteria->eType.eAction)
		{
		case BAA_Active:
			puCriteria->cActive.ToString(psz);
			break;
		case BAA_Inactive:
			puCriteria->cInactive.ToString(psz);
			break;
		case BAA_Group:
			puCriteria->cGroup.ToString(psz);
			break;
		case BAA_Ordered:
			puCriteria->cOrdered.ToString(psz);
			break;
		case BAA_Unknown:
			break;
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
CActiveInputChordCriteria* COrderedInputChordCriteria::AddActiveAction(CInputSourceEvaluator* pcAction)
{
	return AddActiveCriteria(&mausBasicActionCriteria, pcAction);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
CInactiveInputChordCriteria* COrderedInputChordCriteria::AddInactiveAction(CInputSourceEvaluator* pcAction)
{
	return AddInactiveCriteria(&mausBasicActionCriteria, pcAction);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
CGroupInputChordCriteria* COrderedInputChordCriteria::AddGroupAction(void)
{
	UInputChordCriteria*	puCriteria;

	puCriteria = (UInputChordCriteria*)mausBasicActionCriteria.Add();
	puCriteria->cGroup.Init();
	return &puCriteria->cGroup;
}


//////////////////////////////////////////////////////////////////////////
//
// Its criteria follow each other where it is in this one.
//
//////////////////////////////////////////////////////////////////////////
COrderedInputChordCriteria* COrderedInputChordCriteria::AddOrderedAction(void)
{
	UInputChordCriteria*	puCriteria;

	puCriteria = (UInputChordCriteria*)mausBasicActionCriteria.Add();
	puCriteria->cOrdered.Init();
	return &puCriteria->cOrdered;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void COrderedInputChordCriteria::RemoveLastAction(void)
{
	UInputChordCriteria*	puCriteria;

	puCriteria = (UInputChordCriteria*)mausBasicActionCriteria.Tail();
	if (puCriteria != NULL)
	{
		KillActionCriteria(puCriteria);
		mausBasicActionCriteria.RemoveTail();
	}
}

