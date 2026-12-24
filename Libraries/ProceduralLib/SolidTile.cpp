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
#include <math.h>
#include "StandardLib/ClassDefines.h"
#include "StandardLib/Objects.h"
#include "SolidTile.h"


void CSolidTile::Init(Ptr<CSolidTexture> pMaterial, ESolidTileFacing eFacing, float32 fSize, float32 fDepth, float32 fBlend)
{
	PreInit();
	CSolidTexture::Init();
	mpMaterial = pMaterial;
	GetWays(eFacing, masWays);
	mfSize = fSize;
	mfDepth = fDepth;
	mfBlend = fBlend;
	PostInit();
}


void CSolidTile::Class(void)
{
	Transient();
	CSolidTexture::Class();
	M_Pointer(mpMaterial);
	U_3Float32Array(masWays, 3);
	U_Float32(mfSize);
	U_Float32(mfDepth);
	U_Float32(mfBlend);
}


void CSolidTile::GetWays(ESolidTileFacing eFacing, SFloat32Vec3* asWays)
{
	asWays[0].Init(1.0f, 0.0f, 0.0f);
	asWays[1].Init(0.0f, 1.0f, 0.0f);
	if (eFacing == STF_Up)
	{
		asWays[1].Init(0.0f, 0.0f, -1.0f);
	}
	else if (eFacing == STF_Side)
	{
		asWays[0].Init(0.0f, 0.0f, -1.0f);
	}
	Float32Vec3Cross(&asWays[2], &asWays[0], &asWays[1]);
}


//////////////////////////////////////////////////////////////////////////
//
// The tile's size along the two axes it lies along, and nothing across it.
//
//////////////////////////////////////////////////////////////////////////
void CSolidTile::GetPeriod(ESolidTileFacing eFacing, float32 fSize, SSolidPeriod* psDest)
{
	psDest->Init(fSize, fSize, fSize);
	psDest->afLengths[(eFacing == STF_Up) ? 1 : ((eFacing == STF_Side) ? 0 : 2)] = 0.0f;
}


//////////////////////////////////////////////////////////////////////////
//
// How much of what's at the opposite edge there is at a place along a side:
// none until the strip, and all at its end, with no crease at either.
//
//////////////////////////////////////////////////////////////////////////
float32 CSolidTile::GetShare(float32 fAlong)
{
	float32	f;

	if (mfBlend <= 0.0f)
	{
		return 0.0f;
	}
	f = 1.0f - ((mfSize * 0.5f) - fAlong) / mfBlend;
	f = fmaxf(0.0f, fminf(1.0f, f));
	return f * f * (3.0f - 2.0f * f);
}


void CSolidTile::ReadMaterial(float32 x, float32 y, float32 z, SFloat32Vec3* psNormal, float32 fWidth, SSolidSample* psSample)
{
	SFloat32Vec3	sPosition;

	sPosition = masWays[0] * x + masWays[1] * y + masWays[2] * (z + mfDepth);
	mpMaterial->Sample(&sPosition, psNormal, fWidth, psSample);
}


//////////////////////////////////////////////////////////////////////////
//
// Along the tile at y, where fShare is of what's a tile's size to the left.
//
//////////////////////////////////////////////////////////////////////////
void CSolidTile::ReadRow(SFloat32Vec3* psPosition, float32 y, float32 fShare, SFloat32Vec3* psNormal, float32 fWidth, SSolidSample* psSample)
{
	SSolidSample	sOpposite;

	if (fShare < 1.0f)
	{
		ReadMaterial(psPosition->x, y, psPosition->z, psNormal, fWidth, psSample);
	}
	if (fShare > 0.0f)
	{
		ReadMaterial(psPosition->x - mfSize, y, psPosition->z, psNormal, fWidth, &sOpposite);
		if (fShare < 1.0f)
		{
			psSample->Blend(&sOpposite, fShare);
		}
		else
		{
			*psSample = sOpposite;
		}
	}
}


void CSolidTile::TextureSample(SFloat32Vec3* psPosition, SFloat32Vec3* psNormal, float32 fWidth, SSolidSample* psSample)
{
	SSolidSample	sOpposite;
	SFloat32Vec3	sNormal;
	float32			fAcross;
	float32			fUp;

	sNormal = masWays[0] * psNormal->x + masWays[1] * psNormal->y + masWays[2] * psNormal->z;
	fAcross = GetShare(psPosition->x);
	fUp = GetShare(psPosition->y);
	if (fUp < 1.0f)
	{
		ReadRow(psPosition, psPosition->y, fAcross, &sNormal, fWidth, psSample);
	}
	if (fUp > 0.0f)
	{
		ReadRow(psPosition, psPosition->y - mfSize, fAcross, &sNormal, fWidth, &sOpposite);
		if (fUp < 1.0f)
		{
			psSample->Blend(&sOpposite, fUp);
		}
		else
		{
			*psSample = sOpposite;
		}
	}
}

