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
#include "BaseLib/FloatHelper.h"
#include "StandardLib/ClassDefines.h"
#include "StandardLib/Objects.h"
#include "MeshSheet.h"


#define MESH_SHEET_TEXELS	8	//An image's sides are so many of these.


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CMeshSheet::Init(void)
{
	Init(1.0f, 1.0f, 1.0f);
}


void CMeshSheet::Init(float32 fWidth, float32 fHeight, float32 fFiner)
{
	PreInit();
	mpMesh = OLMalloc<CMesh>(Lifetime());
	mpMesh->mcNormals.mbInUse = true;
	mpMesh->mcUVs.mbInUse = true;
	mpMesh->mcUVs.EnsureLayerExists(0, mpMesh->GetConnectivity());
	mfWidth = fWidth;
	mfHeight = fHeight;
	mfFiner = fFiner;
	miSlot = 0;
	mbTwoSided = false;
	PostInit();
}


void CMeshSheet::Class(void)
{
	M_Pointer(mpMesh);
	U_Float32(mfWidth);
	U_Float32(mfHeight);
	U_Float32(mfFiner);
	U_Int32(miSlot);
	U_Bool(mbTwoSided);
}


void CMeshSheet::Free(void) {}


void CMeshSheet::AddFace(int32 iCorner1, int32 iCorner2, int32 iCorner3)
{
	SMeshUVFace*	psUVs;

	mpMesh->AddFace(iCorner1, iCorner2, iCorner3);
	psUVs = mpMesh->mcUVs.mcLayers.Get(0)->mcFaces.Get(mpMesh->NumFaces() - 1);
	psUVs->aiUVs[0] = iCorner1;
	psUVs->aiUVs[1] = iCorner2;
	psUVs->aiUVs[2] = iCorner3;
}


//////////////////////////////////////////////////////////////////////////
//
// One of its own mesh, for a bake that lays its image's size on it.
//
//////////////////////////////////////////////////////////////////////////
Ptr<CMeshSheet> CMeshSheet::Copy(ELifetime eLifetime)
{
	Ptr<CMeshSheet>	pCopy;

	pCopy = OLMalloc<CMeshSheet>(eLifetime, mfWidth, mfHeight, mfFiner);
	pCopy->mpMesh = OLMalloc<CMesh>(eLifetime);
	pCopy->mpMesh->CopyFrom(&mpMesh);
	pCopy->miSlot = miSlot;
	pCopy->mbTwoSided = mbTwoSided;
	return pCopy;
}


static int32 MeshSheetSide(float32 fTexels)
{
	return (int32)(fTexels / MESH_SHEET_TEXELS + 0.999f) * MESH_SHEET_TEXELS;
}


//////////////////////////////////////////////////////////////////////////
//
// One too large for iLargest has as many texels a unit as fit, both ways.
//
//////////////////////////////////////////////////////////////////////////
void CMeshSheet::GetImageSize(int32* piWidth, int32* piHeight, float32 fTexelsPerUnit, int32 iLargest)
{
	float32	fTexels;

	fTexels = fTexelsPerUnit * mfFiner;
	if (iLargest > 0)
	{
		fTexels = minf(fTexels, (float32)iLargest / maxf(mfWidth, mfHeight));
	}
	*piWidth = MeshSheetSide(mfWidth * fTexels);
	*piHeight = MeshSheetSide(mfHeight * fTexels);
}

