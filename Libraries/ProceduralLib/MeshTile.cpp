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
#include "StandardLib/Objects.h"
#include "SupportLib/MeshEditor.h"
#include "SupportLib/MeshPlaneEditor.h"
#include "MeshTile.h"


static const char* gaszMeshTileFacings[STF_NumFacings] = { "Up", "Front", "Side" };


static const SMeshModifierParameter gasMeshTileParameters[] =
{
	{ "Size",			MMPK_Float,		MMPU_Length,	MESH_SHAPE_SMALLEST_LENGTH,		MESH_SHAPE_LARGEST_LENGTH,	1.0,		NULL,					0 },
	{ "Facing",			MMPK_Choice,	MMPU_None,		0.0,	STF_NumFacings - 1,			STF_Front,	gaszMeshTileFacings,	STF_NumFacings },
	{ "Depth",			MMPK_Float,		MMPU_Length,	-MESH_SHAPE_LARGEST_LENGTH,		MESH_SHAPE_LARGEST_LENGTH,	0.05,		NULL,					0 },
	{ "Edge blend",		MMPK_Float,		MMPU_None,		0.0,	0.5,						0.1,		NULL,					0 },
};
GENERATOR_TABLE(gasMeshTileParameters, MTL_NumSettings);


void CMeshTile::Class(void)
{
	CMeshGenerator::Class();
	M_Class();
}


const SMeshModifierParameter* CMeshTile::GetParameters(int32* piNumParameters)
{
	*piNumParameters = MTL_NumSettings;
	return gasMeshTileParameters;
}


ESolidTileFacing CMeshTile::GetFacing(void) const { return (ESolidTileFacing)WholeSetting(MTL_Facing); }
float32 CMeshTile::GetSize(void) const { return Setting(MTL_Size); }
bool CMeshTile::IsBlended(void) const { return Setting(MTL_Blend) > 0.0f; }
void CMeshTile::GetPeriod(SSolidPeriod* psDest) const { CSolidTile::GetPeriod(GetFacing(), GetSize(), psDest); }


//////////////////////////////////////////////////////////////////////////
//
// What makes a square of two faces about the origin that faces eFacing.
//
//////////////////////////////////////////////////////////////////////////
static Ptr<CMeshPlaneEditor> MakeSquare(ESolidTileFacing eFacing, float32 fSize)
{
	SFloat32Vec3	asWays[3];
	SFloat32Vec3	sRight;
	SFloat32Vec3	sUp;
	SFloat32Vec3	sStart;

	CSolidTile::GetWays(eFacing, asWays);
	sRight = asWays[0] * fSize;
	sUp = asWays[1] * fSize;
	sStart = (sRight + sUp) * -0.5f;
	return OTMalloc<CMeshPlaneEditor>(&sRight, &sUp, &sStart, 1, 1);
}


void CMeshTile::Generate(CMeshEditor* pcMeshEditor)
{
	MakeSquare(GetFacing(), GetSize())->Generate(pcMeshEditor);
}


//////////////////////////////////////////////////////////////////////////
//
// The image's texture, turned as the tile is.
//
//////////////////////////////////////////////////////////////////////////
Ptr<CSolidTexture> CMeshTile::PlaceTexture(ELifetime eLifetime, int32 iSlot, Ptr<CSolidTexture> pTexture)
{
	Ptr<CSolidTexture>	pTile;
	SFloat32Vec3		asWays[3];
	SFloat32Vec3		sOrigin;

	pTile = MakeImageTexture(eLifetime, pTexture);
	CSolidTile::GetWays(GetFacing(), asWays);
	sOrigin.Init(0.0f, 0.0f, 0.0f);
	pTile->Place(&sOrigin, &asWays[0], &asWays[1], 1.0f);
	return pTile;
}


Ptr<CSolidTexture> CMeshTile::MakeImageTexture(ELifetime eLifetime, Ptr<CSolidTexture> pTexture)
{
	return OLMalloc<CSolidTile>(eLifetime, pTexture, GetFacing(), GetSize(), Setting(MTL_Depth), Setting(MTL_Blend) * GetSize());
}


//////////////////////////////////////////////////////////////////////////
//
// Its corners' UVs are their places in the image, whose rows go down.
//
//////////////////////////////////////////////////////////////////////////
Ptr<CMesh> CMeshTile::MakeImageMesh(ELifetime eLifetime)
{
	Ptr<CMesh>		pMesh;
	CMeshUVLayer*	pcLayer;
	SMeshUVFace*	psUVs;
	SFloat32Vec3*	psPosition;
	int*			piCorners;
	int				iFace;
	int				i;

	pMesh = MakeSquare(STF_Front, GetSize())->Modify(eLifetime, OTMalloc<CMesh>());
	pMesh->mcUVs.mbInUse = true;
	pMesh->mcUVs.EnsureLayerExists(0, pMesh->GetConnectivity());
	pcLayer = pMesh->mcUVs.mcLayers.Get(0);
	for (i = 0; i < pMesh->NumCorners(); i++)
	{
		psPosition = pMesh->GetPosition(i);
		pcLayer->mcUVs.Add()->Init((psPosition->x / GetSize()) + 0.5f, 0.5f - (psPosition->y / GetSize()));
	}
	for (iFace = 0; iFace < pMesh->NumFaces(); iFace++)
	{
		piCorners = pMesh->GetFaceCorners(iFace);
		psUVs = pcLayer->mcFaces.Get(iFace);
		for (i = 0; i < NUM_FACE_CORNERS; i++)
		{
			psUVs->aiUVs[i] = piCorners[i];
		}
	}
	return pMesh;
}

