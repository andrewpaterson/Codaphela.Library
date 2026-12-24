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
#include "Voltage.h"
#include "TraceDrives.h"


//////////////////////////////////////////////////////////////////////////
//
// Adds the drive if it is strong, or isn't, as bStrong, and the others
// leave the trace below it.  A weak one doesn't count against strong ones.
//
//////////////////////////////////////////////////////////////////////////
void CTraceDrives::Raise(STraceDrive* psDrive, bool bStrong)
{
	float32	fVoltage;

	if (((psDrive->fResistance == 0.0f) != bStrong) || (!bStrong && HasStrong()))
	{
		return;
	}
	fVoltage = GetVoltage();
	if (!IsVoltage(fVoltage) || (psDrive->fVoltage > fVoltage))
	{
		Add(psDrive->fVoltage, psDrive->fResistance);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The supplies', or with none the average of the strong drives, or with
// none the weak drives' voltage; NaN with no drives.
//
//////////////////////////////////////////////////////////////////////////
float32 CTraceDrives::GetVoltage(void) const
{
	float32	fResistance;

	if (muiSupplies > 0)
	{
		return mfSupplySum / muiSupplies;
	}
	if (muiStrong == 1)
	{
		return mfStrongSum;
	}
	if (muiStrong > 1)
	{
		return mfStrongSum / muiStrong;
	}
	return GetWeakVoltage(&fResistance);
}


//////////////////////////////////////////////////////////////////////////
//
// The weak drives' voltages weighted by their conductance, and their
// resistance in parallel; NaN with no weak drives.
//
//////////////////////////////////////////////////////////////////////////
float32 CTraceDrives::GetWeakVoltage(float32* pfResistance) const
{
	if (mfWeakConductance > 0.0f)
	{
		*pfResistance = 1.0f / mfWeakConductance;
		return mfWeakCurrent / mfWeakConductance;
	}
	*pfResistance = 0.0f;
	return NoVoltage();
}


//////////////////////////////////////////////////////////////////////////
//
// Of the strong drives, or of the weak ones with none; NaN with no drives.
//
//////////////////////////////////////////////////////////////////////////
float32 CTraceDrives::GetMinimumVoltage(void) const { return (muiStrong + muiWeak > 0) ? mfMinimum : NoVoltage(); }
float32 CTraceDrives::GetMaximumVoltage(void) const { return (muiStrong + muiWeak > 0) ? mfMaximum : NoVoltage(); }

