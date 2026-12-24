/** ---------------- COPYRIGHT NOTICE, DISCLAIMER, and LICENSE ------------- **

Copyright (c) 2026 Andrew Paterson

This file is part of The Codaphela Project: Codaphela RasterLib

Codaphela RasterLib is free software: you can redistribute it and/or modify
it under the terms of the GNU Lesser General Public License as published by
the Free Software Foundation, either version 3 of the License, or
(at your option) any later version.

Codaphela RasterLib is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU Lesser General Public License for more details.

You should have received a copy of the GNU Lesser General Public License
along with Codaphela RasterLib.  If not, see <http://www.gnu.org/licenses/>.

** ------------------------------------------------------------------------ **/
#include <math.h>
#include "RasterLights.h"


//The light the rasteriser has always had.
#define RASTER_DEFAULT_AMBIENT	64
#define RASTER_DEFAULT_DIFFUSE	192


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void SRasterShade::Init(int32 iGrey)
{
	r = iGrey;
	g = iGrey;
	b = iGrey;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void SRasterShade::Init(int32 iRed, int32 iGreen, int32 iBlue)
{
	r = iRed;
	g = iGreen;
	b = iBlue;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool SRasterShade::IsGrey(void) const
{
	return (r == g) && (g == b);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
int32 SRasterShade::Largest(void) const
{
	int32	iLargest;

	iLargest = (r > g) ? r : g;
	return (b > iLargest) ? b : iLargest;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CRasterLights::Init(void)
{
	masDirectional.Init();
	masPoint.Init();
	Default();
}


//////////////////////////////////////////////////////////////////////////
//
// From over the viewer's shoulder.
//
//////////////////////////////////////////////////////////////////////////
void CRasterLights::Default(void)
{
	SRasterUnitVec3	sTowards;

	Clear();
	msAmbient.Init(RASTER_DEFAULT_AMBIENT);
	sTowards.Init(SRasterUnit::FromRaw(4096), SRasterUnit::FromRaw(6144), SRasterUnit::FromRaw(14336));
	AddDirectional(&sTowards, RASTER_DEFAULT_DIFFUSE, true);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CRasterLights::Kill(void)
{
	masPoint.Kill();
	masDirectional.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CRasterLights::Clear(void)
{
	msAmbient.Init(0);
	masDirectional.ReInit();
	masPoint.ReInit();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CRasterLights::SetAmbient(int32 iAmount)
{
	msAmbient.Init(iAmount);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CRasterLights::SetAmbient(SRasterShade* psAmount)
{
	msAmbient = *psAmount;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CRasterLights::AddDirectional(SRasterUnitVec3* psTowards, int32 iAmount, bool bOnScreen)
{
	SRasterShade	sAmount;

	sAmount.Init(iAmount);
	return AddDirectional(psTowards, &sAmount, bOnScreen);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CRasterLights::AddDirectional(SRasterUnitVec3* psTowards, SRasterShade* psAmount, bool bOnScreen)
{
	SRasterDirectionalLight*	psLight;

	if (masDirectional.NumElements() >= RASTER_MAX_DIRECTIONAL_LIGHTS)
	{
		return false;
	}
	psLight = masDirectional.Add();
	psLight->sTowards = *psTowards;
	psLight->sAmount = *psAmount;
	psLight->bOnScreen = bOnScreen;
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// Where what the light adds is less than a shade even facing it.  Past
// iStart it's iAmount * iStart / distance falling off as the distance, and
// iAmount * (iStart / distance) squared as its square.  A start of less than
// one is one, as nothing falls off from nothing.
//
//////////////////////////////////////////////////////////////////////////
static int64 RasterReach(int32 iAmount, ERasterLightDecay eDecay, int32 iStart, int32 iRange)
{
	int64	iReach;

	if (iAmount <= 0)
	{
		return 0;
	}
	if (iStart < 1)
	{
		iStart = 1;
	}

	if (eDecay == RLD_Linear)
	{
		iReach = (int64)iAmount * iStart + 1;
	}
	else if (eDecay == RLD_Square)
	{
		iReach = (int64)iStart * (RasterSquareRoot((uint64)iAmount) + 1);
	}
	else
	{
		iReach = RASTER_MAX_REACH;
	}

	if ((iRange > 0) && (iRange < iReach))
	{
		iReach = iRange;
	}
	return (iReach < RASTER_MAX_REACH) ? iReach : RASTER_MAX_REACH;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CRasterLights::AddPoint(SInt32Vec3* psPosition, int32 iAmount, ERasterLightDecay eDecay, int32 iStart, int32 iRange)
{
	SRasterShade	sAmount;

	sAmount.Init(iAmount);
	return AddPoint(psPosition, &sAmount, eDecay, iStart, iRange);
}


//////////////////////////////////////////////////////////////////////////
//
// Its reach is its brightest channel's: the others add less than a shade
// sooner, and add nothing past it anyway.
//
//////////////////////////////////////////////////////////////////////////
bool CRasterLights::AddPoint(SInt32Vec3* psPosition, SRasterShade* psAmount, ERasterLightDecay eDecay, int32 iStart, int32 iRange)
{
	SRasterPointLight*	psLight;
	int32				iAmount;

	if (masPoint.NumElements() >= RASTER_MAX_POINT_LIGHTS)
	{
		return false;
	}
	//noinspection UnguardedParameter: the test's 0 is the amount of the overload that takes a number.
	iAmount = psAmount->Largest();
	psLight = masPoint.Add();
	psLight->sPosition = *psPosition;
	psLight->sAmount = *psAmount;
	psLight->sAxis.Init(SRasterUnit::FromRaw(0), SRasterUnit::FromRaw(0), SRasterUnit::FromRaw(0));
	psLight->iCosInner = 0;
	psLight->iCosOuter = 0;
	psLight->bCone = false;
	psLight->iAmount = iAmount;
	psLight->iStart = (iStart < 1) ? 1 : iStart;
	psLight->eDecay = eDecay;
	psLight->iReach = (int32)RasterReach(iAmount, eDecay, iStart, iRange);
	psLight->uiReachSquared = (uint64)psLight->iReach * (uint64)psLight->iReach;
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// A point light with a cone: fInner and fOuter are radians from psAxis.
// An inner wider than the outer is the outer.
//
//////////////////////////////////////////////////////////////////////////
bool CRasterLights::AddSpot(SInt32Vec3* psPosition, SRasterShade* psAmount, ERasterLightDecay eDecay, int32 iStart, int32 iRange, SRasterUnitVec3* psAxis, float32 fInner, float32 fOuter)
{
	SRasterPointLight*	psLight;

	if (!AddPoint(psPosition, psAmount, eDecay, iStart, iRange))
	{
		return false;
	}
	if (fInner > fOuter)
	{
		fInner = fOuter;
	}
	psLight = masPoint.Tail();
	psLight->sAxis = *psAxis;
	psLight->iCosInner = SRasterUnit::FromFloat(cosf(fInner)).miRaw;
	psLight->iCosOuter = SRasterUnit::FromFloat(cosf(fOuter)).miRaw;
	psLight->bCone = true;
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether every light is grey, so that every vertex's shade is.
//
//////////////////////////////////////////////////////////////////////////
bool CRasterLights::IsGrey(void)
{
	size	i;

	if (!msAmbient.IsGrey())
	{
		return false;
	}
	for (i = 0; i < masDirectional.NumElements(); i++)
	{
		if (!masDirectional.Get(i)->sAmount.IsGrey())
		{
			return false;
		}
	}
	for (i = 0; i < masPoint.NumElements(); i++)
	{
		if (!masPoint.Get(i)->sAmount.IsGrey())
		{
			return false;
		}
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// The whole part of the square root, a bit at a time.
//
//////////////////////////////////////////////////////////////////////////
uint32 RasterSquareRoot(uint64 uiValue)
{
	uint64	uiResult;
	uint64	uiBit;

	uiResult = 0;
	uiBit = (uint64)1 << 62;
	while (uiBit > uiValue)
	{
		uiBit >>= 2;
	}
	while (uiBit != 0)
	{
		if (uiValue >= uiResult + uiBit)
		{
			uiValue -= uiResult + uiBit;
			uiResult = (uiResult >> 1) + uiBit;
		}
		else
		{
			uiResult >>= 1;
		}
		uiBit >>= 2;
	}
	return (uint32)uiResult;
}


//////////////////////////////////////////////////////////////////////////
//
// What one channel of a point light adds, iFacing being how much it faces
// the light (the normal's dot with the way to it over the distance).
//
//////////////////////////////////////////////////////////////////////////
static int32 RasterPointChannel(SRasterPointLight* psLight, int64 iFacing, int64 iLength, int32 iAmount)
{
	int64	iShade;

	iShade = (iFacing * iAmount) >> SRasterUnit::Bits;
	if (iLength > psLight->iStart)
	{
		if (psLight->eDecay == RLD_Linear)
		{
			iShade = iShade * psLight->iStart / iLength;
		}
		else if (psLight->eDecay == RLD_Square)
		{
			iShade = iShade * psLight->iStart / iLength;
			iShade = iShade * psLight->iStart / iLength;
		}
	}
	return (int32)iShade;
}


//////////////////////////////////////////////////////////////////////////
//
// Adds what a point light adds to the shade at psPosition to psShade, with
// psNormal the normal there (raw SRasterUnits), both in the space the
// instances are put in.  Nothing from its reach on.  Each channel is worked
// out as a grey light's one shade is, so a grey light adds the same to each.
//
//////////////////////////////////////////////////////////////////////////
void RasterPointShade(SRasterPointLight* psLight, SInt64Vec3* psNormal, SInt32Vec3* psPosition, SRasterShade* psShade)
{
	int64	iX;
	int64	iY;
	int64	iZ;
	int64	iReach;
	int64	iDot;
	int64	iLength;
	int64	iFacing;
	int64	iCos;
	uint64	uiSquared;

	iReach = psLight->iReach;
	iX = (int64)psLight->sPosition.x - psPosition->x;
	iY = (int64)psLight->sPosition.y - psPosition->y;
	iZ = (int64)psLight->sPosition.z - psPosition->z;
	if ((iX >= iReach) || (iX <= -iReach) || (iY >= iReach) || (iY <= -iReach) || (iZ >= iReach) || (iZ <= -iReach))
	{
		return;
	}
	uiSquared = (uint64)(iX * iX) + (uint64)(iY * iY) + (uint64)(iZ * iZ);
	if (uiSquared >= psLight->uiReachSquared)
	{
		return;
	}

	iDot = psNormal->x * iX + psNormal->y * iY + psNormal->z * iZ;
	if (iDot <= 0)
	{
		return;
	}
	iLength = RasterSquareRoot(uiSquared);
	iFacing = iDot / iLength;
	if (psLight->bCone)
	{
		//The cosine of the angle from the axis to the position: the axis dotted with the way from the light.
		iCos = -((int64)psLight->sAxis.x.miRaw * iX + (int64)psLight->sAxis.y.miRaw * iY + (int64)psLight->sAxis.z.miRaw * iZ) / iLength;
		if (iCos <= psLight->iCosOuter)
		{
			return;
		}
		if (iCos < psLight->iCosInner)
		{
			iFacing = iFacing * (iCos - psLight->iCosOuter) / (psLight->iCosInner - psLight->iCosOuter);
		}
	}
	if (psLight->sAmount.IsGrey())
	{
		iFacing = RasterPointChannel(psLight, iFacing, iLength, psLight->sAmount.r);
		psShade->r += (int32)iFacing;
		psShade->g += (int32)iFacing;
		psShade->b += (int32)iFacing;
	}
	else
	{
		psShade->r += RasterPointChannel(psLight, iFacing, iLength, psLight->sAmount.r);
		psShade->g += RasterPointChannel(psLight, iFacing, iLength, psLight->sAmount.g);
		psShade->b += RasterPointChannel(psLight, iFacing, iLength, psLight->sAmount.b);
	}
}
