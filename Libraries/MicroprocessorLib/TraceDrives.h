/** ---------------- COPYRIGHT NOTICE, DISCLAIMER, and LICENSE ------------- **

Copyright (c) 2026 Andrew Paterson

This file is part of The Codaphela Project: Codaphela MicroprocessorLib

Codaphela MicroprocessorLib is free software: you can redistribute it and/or modify
it under the terms of the GNU Lesser General Public License as published by
the Free Software Foundation, either version 3 of the License, or
(at your option) any later version.

Codaphela MicroprocessorLib is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU Lesser General Public License for more details.

You should have received a copy of the GNU Lesser General Public License
along with Codaphela MicroprocessorLib.  If not, see <http://www.gnu.org/licenses/>.

** ------------------------------------------------------------------------ **/
#ifndef __TRACE_DRIVES_H__
#define __TRACE_DRIVES_H__
#include "BaseLib/PrimitiveTypes.h"
#include "BaseLib/ArrayTemplate.h"


struct STraceDrive
{
	float32		fVoltage;
	float32		fResistance;  //0 for a strong drive.
};


typedef CArrayTemplate<STraceDrive>	CArrayTraceDrive;


class CPort;


//The drives on a trace at a time, added up as each is added: strong ones (no resistance) average; weak ones share by
//conductance, as a divider does, and count only when there are no strong ones (CTrace::GetVoltage).  A supply holds the
//trace whatever else drives it: the others only widen its range.  A drive that only raises the trace, one beyond a
//switch, is added after the rest, the strong ones first.
//Every read of a trace adds its drives up, so what each port's needs is inline.
class CTraceDrives
{
protected:
	size		muiStrong;
	size		muiWeak;
	size		muiSupplies;  //Strong ones too.
	CPort*		mpcStrong;  //The last strong one's port, if it has one.
	float32		mfStrongSum;
	float32		mfSupplySum;
	float32		mfWeakCurrent;
	float32		mfWeakConductance;
	float32		mfMinimum;  //Of the strong drives while there are any.
	float32		mfMaximum;

public:
	void		Init(void);
	void		Add(float32 fVoltage, float32 fResistance);
	void		AddPort(CPort* pcPort, float32 fVoltage, float32 fResistance);
	void		AddSupply(float32 fVoltage);
	void		Raise(STraceDrive* psDrive, bool bStrong);

	bool		HasStrong(void) const;
	CPort*		GetOnlyStrong(void) const;
	float32		GetVoltage(void) const;
	float32		GetWeakVoltage(float32* pfResistance) const;
	float32		GetMinimumVoltage(void) const;
	float32		GetMaximumVoltage(void) const;

protected:
	void		AddToRange(float32 fVoltage, bool bFirst);
};


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
inline void CTraceDrives::Init(void)
{
	muiStrong = 0;
	muiWeak = 0;
	muiSupplies = 0;
	mpcStrong = NULL;
	mfStrongSum = 0.0f;
	mfSupplySum = 0.0f;
	mfWeakCurrent = 0.0f;
	mfWeakConductance = 0.0f;
	mfMinimum = 0.0f;
	mfMaximum = 0.0f;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
inline void CTraceDrives::AddToRange(float32 fVoltage, bool bFirst)
{
	if (bFirst || (fVoltage < mfMinimum))
	{
		mfMinimum = fVoltage;
	}
	if (bFirst || (fVoltage > mfMaximum))
	{
		mfMaximum = fVoltage;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// No voltage is no drive, so isn't added.
//
//////////////////////////////////////////////////////////////////////////
inline void CTraceDrives::Add(float32 fVoltage, float32 fResistance)
{
	if (fResistance == 0.0f)
	{
		AddToRange(fVoltage, muiStrong == 0);
		mfStrongSum += fVoltage;
		muiStrong++;
	}
	else if (fResistance > 0.0f)
	{
		if (muiStrong == 0)
		{
			AddToRange(fVoltage, muiWeak == 0);
		}
		mfWeakCurrent += fVoltage / fResistance;
		mfWeakConductance += 1.0f / fResistance;
		muiWeak++;
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
inline void CTraceDrives::AddPort(CPort* pcPort, float32 fVoltage, float32 fResistance)
{
	Add(fVoltage, fResistance);
	if (fResistance == 0.0f)
	{
		mpcStrong = pcPort;
	}
}


inline void CTraceDrives::AddSupply(float32 fVoltage)
{
	Add(fVoltage, 0.0f);
	mfSupplySum += fVoltage;
	muiSupplies++;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
inline bool CTraceDrives::HasStrong(void) const { return muiStrong > 0; }
inline CPort* CTraceDrives::GetOnlyStrong(void) const { return (muiStrong == 1) ? mpcStrong : NULL; }  //NULL if there are others.


#endif // __TRACE_DRIVES_H__

