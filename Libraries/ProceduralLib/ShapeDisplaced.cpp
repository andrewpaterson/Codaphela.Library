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
#include "BaseLib/FloatHelper.h"
#include "StandardLib/ClassDefines.h"
#include "ShapeDisplaced.h"


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CShapeDisplaced::Init(Ptr<CShape> pShape, Ptr<CSolidTexture> pTexture, float32 fAmount, float32 fWidth)
{
	PreInit();
	CShape::Init();
	mpShape = pShape;
	mpTexture = pTexture;
	mfAmount = fAmount;
	mfWidth = fWidth;
	mfReach = 0.0f;
	Measure();
	PostInit();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CShapeDisplaced::Class(void)
{
	CShape::Class();
	M_Pointer(mpShape);
	M_Pointer(mpTexture);
	U_Float32(mfAmount);
	U_Float32(mfWidth);
	U_Float32(mfReach);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CShapeDisplaced::Free(void)
{
	CShape::Free();
}


//////////////////////////////////////////////////////////////////////////
//
// The texture's height under a point fDistance from the shape: at the
// point moved onto the shape's surface along its normal, sampled with
// that normal (up where the shape has none, as at a sphere's centre).
// So the height is the same all along the normal, as a solid texture's
// isn't, and the moved surface doesn't fold over where the texture
// changes along it.
//
//////////////////////////////////////////////////////////////////////////
float32 CShapeDisplaced::Height(SFloat32Vec3* psPosition, float32 fDistance)
{
	SFloat32Vec3	sNormal;
	SFloat32Vec3	sOnSurface;
	SSolidSample	sSample;
	float32			fLength;

	mpShape->Gradient(&sNormal, psPosition);
	fLength = sNormal.Magnitude();
	if (fLength > 0.0f)
	{
		sNormal = sNormal / fLength;
	}
	else
	{
		sNormal.Init(0, 1, 0);
	}
	sOnSurface = *psPosition - sNormal * fDistance;
	sSample.Init();
	mpTexture->Sample(&sOnSurface, &sNormal, mfWidth, &sSample);
	return sSample.fHeight;
}


//////////////////////////////////////////////////////////////////////////
//
// The shape's distance less the height: the surface is where the shape's
// distance is the height.
//
//////////////////////////////////////////////////////////////////////////
float32 CShapeDisplaced::Distance(SFloat32Vec3* psPosition)
{
	float32	fDistance;

	fDistance = mpShape->Distance(psPosition);
	if (mfAmount == 0.0f)
	{
		return fDistance;
	}
	return fDistance - mfAmount * Height(psPosition, fDistance);
}


//////////////////////////////////////////////////////////////////////////
//
// The shape's, grown by the reach each way; endless bounds aren't grown.
//
//////////////////////////////////////////////////////////////////////////
void CShapeDisplaced::GetBounds(SFloat32Bounds* psDest)
{
	mpShape->GetBounds(psDest);
	if (psDest->IsEmpty() || (psDest->sMaximum.x >= FLOAT32_BOUNDS_LARGEST) || (psDest->sMinimum.x <= -FLOAT32_BOUNDS_LARGEST))
	{
		return;
	}
	psDest->sMinimum.Init(psDest->sMinimum.x - mfReach, psDest->sMinimum.y - mfReach, psDest->sMinimum.z - mfReach);
	psDest->sMaximum.Init(psDest->sMaximum.x + mfReach, psDest->sMaximum.y + mfReach, psDest->sMaximum.z + mfReach);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CShapeDisplaced::IsExact(void)
{
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// How far the height moves the surface at most: read under points across
// the shape's bounds, the furthest grown by SHAPE_DISPLACED_MARGIN.
//
//////////////////////////////////////////////////////////////////////////
void CShapeDisplaced::Measure(void)
{
	SFloat32Bounds	sBounds;
	SFloat32Vec3	sSize;
	SFloat32Vec3	sPosition;
	float32			fFurthest;
	int				x;
	int				y;
	int				z;

	mfReach = 0.0f;
	if ((mfAmount == 0.0f) || mpShape.IsNull() || mpTexture.IsNull())
	{
		return;
	}
	mpShape->GetBounds(&sBounds);
	if (sBounds.IsEmpty() || (sBounds.sMaximum.x >= FLOAT32_BOUNDS_LARGEST) || (sBounds.sMinimum.x <= -FLOAT32_BOUNDS_LARGEST))
	{
		return;
	}

	sBounds.GetSize(&sSize);
	fFurthest = 0.0f;
	for (z = 0; z < SHAPE_DISPLACED_MEASURES; z++)
	{
		for (y = 0; y < SHAPE_DISPLACED_MEASURES; y++)
		{
			for (x = 0; x < SHAPE_DISPLACED_MEASURES; x++)
			{
				sPosition.Init(sBounds.sMinimum.x + sSize.x * (x + 0.5f) / SHAPE_DISPLACED_MEASURES,
							   sBounds.sMinimum.y + sSize.y * (y + 0.5f) / SHAPE_DISPLACED_MEASURES,
							   sBounds.sMinimum.z + sSize.z * (z + 0.5f) / SHAPE_DISPLACED_MEASURES);
				fFurthest = maxf(fFurthest, fabsf(Height(&sPosition, mpShape->Distance(&sPosition))));
			}
		}
	}
	mfReach = fabsf(mfAmount) * fFurthest * SHAPE_DISPLACED_MARGIN;
}
