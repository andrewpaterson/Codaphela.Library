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
#include "BaseLib/Logger.h"
#include "BaseLib/StringHelper.h"
#include "Voltage.h"
#include "FamilyVoltageConfiguration.h"


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CFamilyVoltageConfiguration::Init(const char* szFamily)
{
	mszFamily.Init(szFamily);
	macConfigurations.Init();
	mfTTLVcc = NoVoltage();
	mfCMOSVcc = NoVoltage();
	ForgetLevels();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CFamilyVoltageConfiguration::Kill(void)
{
	size					i;
	CVoltageConfiguration*	pcConfiguration;

	for (i = 0; i < macConfigurations.NumElements(); i++)
	{
		pcConfiguration = macConfigurations.Get(i);
		pcConfiguration->Kill();
	}
	macConfigurations.Kill();
	mszFamily.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Copies pcConfiguration in.  A logic level of TTL or CMOS, in any case,
// makes it that default configuration; any other is ignored.  Fails if
// the family already has a configuration at its VCC.
//
//////////////////////////////////////////////////////////////////////////
bool CFamilyVoltageConfiguration::Add(CVoltageConfiguration* pcConfiguration, const char* szLogicLevel)
{
	CChars	sz;
	CChars	szLevel;

	if (Get(pcConfiguration->GetVcc()) != NULL)
	{
		sz.Init(" Voltage configuration for Family [");
		sz.Append(mszFamily);
		sz.Append("], VCC [");
		AppendVoltage(&sz, pcConfiguration->GetVcc());
		sz.Append("] already added.");
		gcLogger.Error2(__METHOD__, sz.Text(), NULL);
		sz.Kill();
		return false;
	}

	macConfigurations.InsertIntoSorted(CompareVoltageConfigurationVcc, pcConfiguration, false);
	ForgetLevels();

	if (szLogicLevel != NULL)
	{
		szLevel.Init(szLogicLevel);
		if (szLevel.EqualsIgnoreCase(LOGIC_LEVEL_TTL))
		{
			mfTTLVcc = pcConfiguration->GetVcc();
		}
		else if (szLevel.EqualsIgnoreCase(LOGIC_LEVEL_CMOS))
		{
			mfCMOSVcc = pcConfiguration->GetVcc();
		}
		szLevel.Kill();
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// The configuration at exactly fVcc, or NULL.  No voltage (NaN) is checked
// first because under /fp:fast a NaN can compare equal to anything.
//
//////////////////////////////////////////////////////////////////////////
CVoltageConfiguration* CFamilyVoltageConfiguration::Get(float32 fVcc)
{
	size					i;
	CVoltageConfiguration*	pcConfiguration;

	if (!IsVoltage(fVcc))
	{
		return NULL;
	}

	for (i = 0; i < macConfigurations.NumElements(); i++)
	{
		pcConfiguration = macConfigurations.Get(i);
		if (pcConfiguration->GetVcc() == fVcc)
		{
			return pcConfiguration;
		}
	}
	return NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// A part works from the family's lowest VCC up, the lowest it has data
// for; a family with none works at any VCC above zero.  Below it the
// voltages are still worked out (from zero) but nothing slews.
//
//////////////////////////////////////////////////////////////////////////
bool CFamilyVoltageConfiguration::IsPowered(float32 fVcc)
{
	if (!IsVoltage(fVcc) || (fVcc <= 0.0f))
	{
		return false;
	}
	if (macConfigurations.NumElements() == 0)
	{
		return true;
	}
	return fVcc >= macConfigurations.Get(0)->GetVcc();
}


//////////////////////////////////////////////////////////////////////////
//
// An input's capacitance in picofarads, the same at every VCC: the first
// configuration's that has one, NaN if none does.
//
//////////////////////////////////////////////////////////////////////////
float32 CFamilyVoltageConfiguration::GetInputCapacitance(void)
{
	size	i;
	float32	fCapacitance;

	for (i = 0; i < macConfigurations.NumElements(); i++)
	{
		fCapacitance = macConfigurations.Get(i)->GetInputCapacitance();
		if (IsVoltage(fCapacitance))
		{
			return fCapacitance;
		}
	}
	return NoVoltage();
}


//////////////////////////////////////////////////////////////////////////
//
// The configuration with the lowest VCC at or above fVcc, or NULL.
//
//////////////////////////////////////////////////////////////////////////
CVoltageConfiguration* CFamilyVoltageConfiguration::GetEqualOrHigherConfiguration(float32 fVcc)
{
	size					i;
	CVoltageConfiguration*	pcConfiguration;

	for (i = 0; i < macConfigurations.NumElements(); i++)
	{
		pcConfiguration = macConfigurations.Get(i);
		if (pcConfiguration->GetVcc() >= fVcc)
		{
			return pcConfiguration;
		}
	}
	return NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// The configuration with the highest VCC below fVcc, or NULL.
//
//////////////////////////////////////////////////////////////////////////
CVoltageConfiguration* CFamilyVoltageConfiguration::GetLowerConfiguration(float32 fVcc)
{
	size					i;
	CVoltageConfiguration*	pcConfiguration;
	CVoltageConfiguration*	pcPrevious;

	pcPrevious = NULL;
	for (i = 0; i < macConfigurations.NumElements(); i++)
	{
		pcConfiguration = macConfigurations.Get(i);
		if (pcConfiguration->GetVcc() >= fVcc)
		{
			return pcPrevious;
		}
		pcPrevious = pcConfiguration;
	}
	return pcPrevious;
}


//////////////////////////////////////////////////////////////////////////
//
// The logic level the configuration at fVcc is the default one of, NULL
// for none.
//
//////////////////////////////////////////////////////////////////////////
const char* CFamilyVoltageConfiguration::GetLogicLevel(float32 fVcc)
{
	if (fVcc == mfTTLVcc)
	{
		return LOGIC_LEVEL_TTL;
	}
	else if (fVcc == mfCMOSVcc)
	{
		return LOGIC_LEVEL_CMOS;
	}
	return NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// The TTL or CMOS configuration, matched exactly as in Logicim, or NULL.
//
//////////////////////////////////////////////////////////////////////////
CVoltageConfiguration* CFamilyVoltageConfiguration::GetDefaultVoltageConfiguration(const char* szLogicLevel)
{
	if (StringCompare(szLogicLevel, LOGIC_LEVEL_TTL) == 0)
	{
		return Get(mfTTLVcc);
	}
	else if (StringCompare(szLogicLevel, LOGIC_LEVEL_CMOS) == 0)
	{
		return Get(mfCMOSVcc);
	}
	else
	{
		return NULL;
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CFamilyVoltageConfiguration::HasPower(float32 fVcc)
{
	return (fVcc != 0) && IsVoltage(fVcc);
}


//////////////////////////////////////////////////////////////////////////
//
// A voltage at fVcc from the configurations either side of it, see the
// class comment.  fHigherVoltage and fLowerVoltage are the voltage in
// pcHigher and pcLower; either can be NULL but not both.
//
//////////////////////////////////////////////////////////////////////////
float32 CFamilyVoltageConfiguration::InterpolateVoltage(float32 fHigherVoltage, float32 fLowerVoltage, CVoltageConfiguration* pcHigher, CVoltageConfiguration* pcLower, float32 fVcc)
{
	float32	fFraction;

	if (pcHigher != NULL)
	{
		if (pcHigher->GetVcc() == fVcc)
		{
			return fHigherVoltage;
		}
		else if (pcLower != NULL)
		{
			return LinearInterpolateVoltage(fHigherVoltage, fLowerVoltage, pcHigher->GetVcc(), pcLower->GetVcc(), fVcc);
		}
		else
		{
			return LinearInterpolateVoltage(fHigherVoltage, 0, pcHigher->GetVcc(), 0, fVcc);
		}
	}
	else
	{
		fFraction = fVcc / pcLower->GetVcc();
		return fLowerVoltage * fFraction;
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CFamilyVoltageConfiguration::ForgetLevels(void)
{
	size	i;

	for (i = 0; i < FAMILY_LEVELS_KEPT; i++)
	{
		masLevels[i].fVcc = 0.0f;
	}
	muiNextLevels = 0;
}


//////////////////////////////////////////////////////////////////////////
//
// Those at fVcc, which must have power, worked out if they aren't kept.
//
//////////////////////////////////////////////////////////////////////////
SFamilyLevels* CFamilyVoltageConfiguration::GetLevels(float32 fVcc)
{
	size			i;
	SFamilyLevels*	psLevels;

	for (i = 0; i < FAMILY_LEVELS_KEPT; i++)
	{
		if (masLevels[i].fVcc == fVcc)
		{
			return &masLevels[i];
		}
	}
	psLevels = &masLevels[muiNextLevels];
	muiNextLevels = (muiNextLevels + 1) % FAMILY_LEVELS_KEPT;
	CalculateLevels(psLevels, fVcc);
	return psLevels;
}


//////////////////////////////////////////////////////////////////////////
//
// With no configurations there are no voltages, and the slew rates are
// infinite.
//
//////////////////////////////////////////////////////////////////////////
void CFamilyVoltageConfiguration::CalculateLevels(SFamilyLevels* psLevels, float32 fVcc)
{
	CVoltageConfiguration*	pcHigher;
	CVoltageConfiguration*	pcLower;

	pcHigher = GetEqualOrHigherConfiguration(fVcc);
	pcLower = GetLowerConfiguration(fVcc);
	psLevels->fVcc = fVcc;
	psLevels->pcHigher = pcHigher;
	psLevels->pcLower = pcLower;
	if ((pcHigher == NULL) && (pcLower == NULL))
	{
		psLevels->fLowVoltageIn = NoVoltage();
		psLevels->fHighVoltageIn = NoVoltage();
		psLevels->fLowVoltageOut = NoVoltage();
		psLevels->fHighVoltageOut = NoVoltage();
		psLevels->fVoltsPerTimeLowToHigh = InfiniteVoltsPerTime();
		psLevels->fVoltsPerTimeHighToLow = InfiniteVoltsPerTime();
		return;
	}
	psLevels->fLowVoltageIn = InterpolateVoltage(pcHigher ? pcHigher->GetLowVoltageIn() : 0, pcLower ? pcLower->GetLowVoltageIn() : 0, pcHigher, pcLower, fVcc);
	psLevels->fHighVoltageIn = InterpolateVoltage(pcHigher ? pcHigher->GetHighVoltageIn() : 0, pcLower ? pcLower->GetHighVoltageIn() : 0, pcHigher, pcLower, fVcc);
	psLevels->fLowVoltageOut = InterpolateVoltage(pcHigher ? pcHigher->GetVoltageOut(false) : 0, pcLower ? pcLower->GetVoltageOut(false) : 0, pcHigher, pcLower, fVcc);
	psLevels->fHighVoltageOut = InterpolateVoltage(pcHigher ? pcHigher->GetVoltageOut(true) : 0, pcLower ? pcLower->GetVoltageOut(true) : 0, pcHigher, pcLower, fVcc);
	psLevels->fVoltsPerTimeLowToHigh = InterpolateVoltsPerTime(pcHigher ? pcHigher->GetVoltsPerTimeLowToHigh() : 0, pcLower ? pcLower->GetVoltsPerTimeLowToHigh() : 0, pcHigher, pcLower, fVcc);
	psLevels->fVoltsPerTimeHighToLow = InterpolateVoltsPerTime(pcHigher ? pcHigher->GetVoltsPerTimeHighToLow() : 0, pcLower ? pcLower->GetVoltsPerTimeHighToLow() : 0, pcHigher, pcLower, fVcc);
}


//////////////////////////////////////////////////////////////////////////
//
// Infinite when fVcc is outside the family's configurations.
//
//////////////////////////////////////////////////////////////////////////
float32 CFamilyVoltageConfiguration::InterpolateVoltsPerTime(float32 fHigher, float32 fLower, CVoltageConfiguration* pcHigher, CVoltageConfiguration* pcLower, float32 fVcc)
{
	if ((pcHigher != NULL) && (pcHigher->GetVcc() == fVcc))
	{
		return fHigher;
	}
	if ((pcHigher != NULL) && (pcLower != NULL))
	{
		return LinearInterpolateVoltage(fHigher, fLower, pcHigher->GetVcc(), pcLower->GetVcc(), fVcc);
	}
	return InfiniteVoltsPerTime();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
float32 CFamilyVoltageConfiguration::GetHighVoltageIn(float32 fVcc)
{
	return HasPower(fVcc) ? GetLevels(fVcc)->fHighVoltageIn : NoVoltage();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
float32 CFamilyVoltageConfiguration::GetLowVoltageIn(float32 fVcc)
{
	return HasPower(fVcc) ? GetLevels(fVcc)->fLowVoltageIn : NoVoltage();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
float32 CFamilyVoltageConfiguration::GetVoltageOut(bool bValue, float32 fVcc)
{
	SFamilyLevels*	psLevels;

	if (!HasPower(fVcc))
	{
		return NoVoltage();
	}
	psLevels = GetLevels(fVcc);
	return bValue ? psLevels->fHighVoltageOut : psLevels->fLowVoltageOut;
}


//////////////////////////////////////////////////////////////////////////
//
// The longest time when there is no power, or fVcc is outside the
// family's configurations.
//
//////////////////////////////////////////////////////////////////////////
int64 CFamilyVoltageConfiguration::CalculateHoldTime(float32 fOutVoltage, float32 fPortVoltage, float32 fVcc)
{
	SFamilyLevels*	psLevels;

	if (!HasPower(fVcc))
	{
		return MAX_INT64;
	}

	psLevels = GetLevels(fVcc);
	if (psLevels->pcHigher != NULL)
	{
		if (psLevels->pcHigher->GetVcc() == fVcc)
		{
			return psLevels->pcHigher->CalculateHoldTime(fOutVoltage, fPortVoltage);
		}
		if (psLevels->pcLower != NULL)
		{
			return LinearInterpolateTime(psLevels->pcHigher->CalculateHoldTime(fOutVoltage, fPortVoltage), psLevels->pcLower->CalculateHoldTime(fOutVoltage, fPortVoltage), psLevels->pcHigher->GetVcc(), psLevels->pcLower->GetVcc(), fVcc);
		}
	}
	return MAX_INT64;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
ETraceValue CFamilyVoltageConfiguration::GetValue(float32 fVoltage, float32 fVcc)
{
	SFamilyLevels*	psLevels;

	if (!HasPower(fVcc) || !IsVoltage(fVoltage))
	{
		return TV_Undriven;
	}

	psLevels = GetLevels(fVcc);
	if (fVoltage >= psLevels->fHighVoltageIn)
	{
		return TV_High;
	}

	if (fVoltage <= psLevels->fLowVoltageIn)
	{
		return TV_Low;
	}

	return TV_Unsettled;
}


//////////////////////////////////////////////////////////////////////////
//
// A port with no voltage starts from the low voltage out.
//
//////////////////////////////////////////////////////////////////////////
float32 CFamilyVoltageConfiguration::CalculateStartVoltage(float32 fPortVoltage, float32 fVcc)
{
	if (IsVoltage(fPortVoltage))
	{
		return fPortVoltage;
	}
	else
	{
		return GetVoltageOut(false, fVcc);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Infinite when there is no power, or fVcc is outside the family's
// configurations.
//
//////////////////////////////////////////////////////////////////////////
float32 CFamilyVoltageConfiguration::GetVoltsPerTimeLowToHigh(float32 fVcc)
{
	return HasPower(fVcc) ? GetLevels(fVcc)->fVoltsPerTimeLowToHigh : InfiniteVoltsPerTime();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
float32 CFamilyVoltageConfiguration::GetVoltsPerTimeHighToLow(float32 fVcc)
{
	return HasPower(fVcc) ? GetLevels(fVcc)->fVoltsPerTimeHighToLow : InfiniteVoltsPerTime();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
float32 CFamilyVoltageConfiguration::LinearInterpolateVoltage(float32 fHigherVoltage, float32 fLowerVoltage, float32 fHigherVcc, float32 fLowerVcc, float32 fVcc)
{
	float32	fFraction;

	fFraction = (fVcc - fLowerVcc) / (fHigherVcc - fLowerVcc);
	return fLowerVoltage + (fHigherVoltage - fLowerVoltage) * fFraction;
}


//////////////////////////////////////////////////////////////////////////
//
// The difference is scaled in float32 and truncated, as in Logicim.
//
//////////////////////////////////////////////////////////////////////////
int64 CFamilyVoltageConfiguration::LinearInterpolateTime(int64 iHigherTime, int64 iLowerTime, float32 fHigherVcc, float32 fLowerVcc, float32 fVcc)
{
	float32	fFraction;

	fFraction = (fVcc - fLowerVcc) / (fHigherVcc - fLowerVcc);
	return iLowerTime + (int64)((iHigherTime - iLowerTime) * fFraction);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
size CFamilyVoltageConfiguration::NumConfigurations(void) const { return macConfigurations.NumElements(); }
CVoltageConfiguration* CFamilyVoltageConfiguration::GetConfiguration(size uiIndex) { return macConfigurations.SafeGet(uiIndex); }
const char* CFamilyVoltageConfiguration::GetFamily(void) const { return mszFamily.Text(); }

