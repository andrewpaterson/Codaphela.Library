/** ---------------- COPYRIGHT NOTICE, DISCLAIMER, and LICENSE ------------- **

Copyright (c) 2012 Andrew Paterson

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
#ifndef __INPUT_CHORD_H__
#define __INPUT_CHORD_H__
#include "BaseLib/MapPtrPtr.h"
#include "StandardLib/Action.h"
#include "InputDeviceValueHistory.h"
#include "InputCategoryGeneric.h"
#include "InputDeviceCopyContext.h"
#include "InputChordCriteria.h"


struct SMatchResult
{
	size	iIndex;
	size	iLength;
};


class CInputChords;
class CInputChordDesc;
class CInputChord : public CUnknown
{
CONSTRUCTABLE(CInputChord);
protected:
	UInputChordCriteria				muActionCriteria;
	size							miTotalCriteria;
	size							miUpdateCriteria;
	CArrayActionInputChordCriteria	masStartDeviceValue;
	CArrayActionInputChordCriteria	masScratchPadDeviceValue;  //Shouldn't this live elsewhere?
	CAction*						mpcAction;
	CInputChords*					mpcInputChords;
	CInputChordDesc*				mpcDesc;  //Optional.

	size							miMatchedCriteria;  //How many criteria match the input stream.
	uint32							muiEvictionAge;  //Milliseconds a partial match waits once let go of, 0 for the chords' age.

public:
	void							Init(CAction* pcAction, CInputChords* pcInputChords, CInputChordDesc* pcDesc);
	void							Kill(void);
	bool							Done(CInputChord** ppcMatching = NULL);  //Remember to call this after adding all criteria.
	void							Calculate(void);
	bool							MatchesSameAs(CInputChord* pcOther);
	bool							IsStart(SInputDeviceValue* psValue);
	void							Copy(CInputChord* pcSource, CInputDeviceCopyContext* pcContext, CInputChords* pcInputChords);

	CActiveInputChordCriteria*		AsActive(CInputSourceEvaluator* pcAction);
	CInactiveInputChordCriteria*	AsInactive(CInputSourceEvaluator* pcAction);
	CGroupInputChordCriteria*		AsGroup(void);
	COrderedInputChordCriteria*		AsOrdered(void);

	void							CalculateTotalCriteria(void);
	void							CalculatePotentialStart(void);
	void							CalculateLongestAction(void);
	SMatchResult					Match(CArrayInputDeviceTimeValue* pcHistory);
	size							FindMatchingStart(CArrayInputDeviceTimeValue* pcHistory, size iStartPos);

	CInputSourceEvaluator*			AddEvaluatorSpecificSource(CInputVirtualDeviceSource* pcSource, EInputChordType eType);
	CInputSourceEvaluator*			AddEvaluatorSpecificSource(CInputDevice* pcDevice, CInputSourceDesc* pcSource, EInputChordType eType);
	CInputSourceEvaluator*			AddEvaluatorGenericSource(CInputCategoryGeneric* pcGeneric, EInputChordType eType);
	CInputSourceEvaluator*			AddEvaluatorAnyToggleSource(void);

	void							Call(void* pvContext);

	CInputChordDesc*				GetDesc(void) const;
	UInputChordCriteria*			GetActionCriteria(void);
	CAction*						GetAction(void) const;
	size							GetTotalCriteria(void) const;
	size							GetUpdateCriteria(void) const;
	size							GetMatchedCriteria(void) const;
	void							SetMatchedCriteria(size iMatchedCriteria);
	void							SetEvictionAge(uint32 uiMilliseconds);
	uint32							GetEvictionAge(void) const;
	size							MatchActionEvent(CArrayInputDeviceTimeValue* pcHistory, size iStartPos);
	void							ToString(CChars* psz);
};


#endif // __INPUT_CHORD_H__

