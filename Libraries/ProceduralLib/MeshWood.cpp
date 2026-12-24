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
#include "BaseLib/Numbers.h"
#include "StandardLib/Objects.h"
#include "MeshGenerator.h"
#include "MeshShapeEditor.h"
#include "MeshWood.h"


#define MESH_WOOD_LARGEST		16.0f	//The solid's largest cell, in smallest ones.
#define MESH_WOOD_STRIP_LONG	4.0f	//How long the strips are, in the widest one's width.
#define MESH_WOOD_GAP			0.1f	//Between strips, a share of the thinnest one's width.
#define MESH_WOOD_FINER			8.0f
#define MESH_WOOD_STRIP_SIDES	16
#define MESH_WOOD_TIP			0.5f	//How far past its last joint a tube comes to a point, in its radius there.


//Where the strips are in their sheet, in the wood's units.
struct SMeshWoodStrips
{
	float32	fWidth;
	float32	fHeight;
	float32	afFrom[MESH_WOOD_STRIPS];
	float32	afWidths[MESH_WOOD_STRIPS];
};


static void GetMeshWoodStrips(SMeshWoodStrips* psStrips, float32 fTwig)
{
	float32	fGap;
	int32	i;

	fGap = 2.0f * N_PI * fTwig * MESH_WOOD_GAP;
	psStrips->fWidth = fGap;
	for (i = 0; i < MESH_WOOD_STRIPS; i++)
	{
		psStrips->afFrom[i] = psStrips->fWidth;
		psStrips->afWidths[i] = 2.0f * N_PI * fTwig * (float32)(1 << i);
		psStrips->fWidth += psStrips->afWidths[i] + fGap;
	}
	psStrips->fHeight = psStrips->afWidths[MESH_WOOD_STRIPS - 1] * MESH_WOOD_STRIP_LONG;
}


//The strip nearest a tube's thickness.
static int32 GetMeshWoodStrip(float32 fRadius, float32 fTwig)
{
	int32	iStrip;

	iStrip = 0;
	while ((iStrip < MESH_WOOD_STRIPS - 1) && (fRadius > fTwig * (float32)(1 << iStrip) * 1.414f))
	{
		iStrip++;
	}
	return iStrip;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CMeshWood::Init(CMeshEditor* pcMeshEditor, SMeshWood* psWood)
{
	CMesh*	pcMesh;

	msWood = *psWood;
	mpcMeshEditor = pcMeshEditor;
	masNormals.Init();
	pcMesh = &pcMeshEditor->mpMesh;
	pcMesh->mcUVs.mbInUse = true;
	pcMesh->mcUVs.EnsureLayerExists(0, pcMesh->GetConnectivity());
	pcMesh->mcNormals.mbInUse = pcMesh->mcNormals.InUse() || (pcMesh->NumFaces() == 0);
	miFirstCorner = pcMesh->NumCorners();
	miFirstFace = pcMesh->NumFaces();
}


void CMeshWood::Kill(void) { masNormals.Kill(); }


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CMeshWood::AddSolid(CShapeStems* pcShape, float32 fSmallest, int32* piStop)
{
	Ptr<CMeshShapeEditor>	pMesher;
	CMesh*					pcMesh;
	SFloat32Vec3			sNormal;
	int						iFace;
	int						i;

	pcMesh = &mpcMeshEditor->mpMesh;
	iFace = pcMesh->NumFaces();
	pMesher = OTMalloc<CMeshShapeEditor>(Ptr<CShape>(pcShape), fSmallest, fSmallest * MESH_WOOD_LARGEST);
	pMesher->SetStop(piStop);
	pMesher->Generate(mpcMeshEditor);
	CMeshGenerator::GiveSlot(mpcMeshEditor, iFace, msWood.iSolidSlot);
	for (i = miFirstCorner + (int)masNormals.NumElements(); i < pcMesh->NumCorners(); i++)
	{
		pcShape->Gradient(&sNormal, pcMesh->GetPosition(i));
		sNormal.Normalize();
		masNormals.Add(&sNormal);
	}
}


void CMeshWood::AddTubes(CStems* pcStems, float32 fLeast)
{
	int32	iSolid;
	int		iFace;
	lsize	u;

	iFace = mpcMeshEditor->mpMesh->NumFaces();
	for (u = 0; u < pcStems->NumStems(); u++)
	{
		iSolid = (fLeast > 0.0f) ? pcStems->NumThicker(pcStems->GetStem(u), fLeast) : 0;
		AddTube(pcStems, pcStems->GetStem(u), (iSolid < 2) ? 0 : iSolid - 1);
	}
	CMeshGenerator::GiveSlot(mpcMeshEditor, iFace, msWood.iTubeSlot);
}


void CMeshWood::AddRing(SFloat32Vec3* psCentre, SFloat32Vec3* psAcross, SFloat32Vec3* psOther, float32 fRadius, int32 iSides)
{
	SFloat32Vec3	sOut;
	SFloat32Vec3	sPosition;
	float32			fAngle;
	int32			i;

	for (i = 0; i < iSides; i++)
	{
		fAngle = i * 2.0f * N_PI / iSides;
		sOut = *psAcross * cosf(fAngle) + *psOther * sinf(fAngle);
		sPosition = *psCentre + sOut * fRadius;
		mpcMeshEditor->AddCorner(&sPosition);
		masNormals.Add(&sOut);
	}
}


void CMeshWood::AddTubeFace(int32 iCorner1, int32 iCorner2, int32 iCorner3, int32 iUV1, int32 iUV2, int32 iUV3)
{
	CMeshUVLayer*	pcLayer;
	SMeshUVFace*	psFace;

	mpcMeshEditor->AddFace(iCorner1, iCorner2, iCorner3);
	pcLayer = mpcMeshEditor->mpMesh->mcUVs.mcLayers.Get(0);
	psFace = pcLayer->mcFaces.Get(mpcMeshEditor->mpMesh->NumFaces() - 1);
	psFace->aiUVs[0] = iUV1;
	psFace->aiUVs[1] = iUV2;
	psFace->aiUVs[2] = iUV3;
}


//A tube's flat foot, seen from below.
void CMeshWood::AddFoot(int32 iRing, int32 iUV, int32 iSides)
{
	int32	i;

	for (i = 1; i < iSides - 1; i++)
	{
		AddTubeFace(iRing, iRing + i + 1, iRing + i, iUV, iUV + i + 1, iUV + i);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The faces between a ring and the one added after it.
//
//////////////////////////////////////////////////////////////////////////
void CMeshWood::AddSleeve(int32 iRing, int32 iUV, int32 iSides)
{
	int32	iOther;
	int32	iNextRing;
	int32	iNextUV;
	int32	i;

	iNextRing = iRing + iSides;
	iNextUV = iUV + iSides + 1;
	for (i = 0; i < iSides; i++)
	{
		iOther = (i + 1) % iSides;
		AddTubeFace(iRing + i, iRing + iOther, iNextRing + iOther, iUV + i, iUV + i + 1, iNextUV + i + 1);
		AddTubeFace(iRing + i, iNextRing + iOther, iNextRing + i, iUV + i, iNextUV + i + 1, iNextUV + i);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The rings turn no more than the stem does: each one's way across is the
// last's with what's along the stem there taken out.  A ring has a UV more
// than its corners, as it starts at one side of the strip and ends at the
// other.  Where the strip's end is nearer than the next ring, the way
// along it turns back.
//
//////////////////////////////////////////////////////////////////////////
void CMeshWood::AddTube(CStems* pcStems, SStem* psStem, int32 iFrom)
{
	SMeshWoodStrips	sStrips;
	SStemJoint*		psJoint;
	SFloat32Vec3	sWay;
	SFloat32Vec3	sBefore;
	SFloat32Vec3	sAcross;
	SFloat32Vec3	sOther;
	SFloat32Vec3	sTip;
	CMesh*			pcMesh;
	float32			fLength;
	float32			fUp;
	float32			fTurn;
	float32			fRadius;
	int32			iSides;
	int32			iStrip;
	int32			iJoints;
	int32			iRing;
	int32			iUV;
	int32			i;
	int32			j;

	iJoints = psStem->iNum - iFrom;
	if (iJoints < 2)
	{
		return;
	}
	GetMeshWoodStrips(&sStrips, msWood.fTwig);
	pcMesh = &mpcMeshEditor->mpMesh;
	psJoint = pcStems->GetJoint(psStem->iFirst + iFrom);
	fRadius = psJoint->fRadius;
	iStrip = GetMeshWoodStrip(fRadius, msWood.fTwig);
	iSides = (int32)(msWood.iSides * sqrtf(fRadius / (msWood.fTwig * (float32)(1 << (MESH_WOOD_STRIPS - 1)))) + 0.5f);
	iSides = (iSides < 3) ? 3 : ((iSides > MESH_WOOD_SIDES) ? MESH_WOOD_SIDES : iSides);

	fUp = GeneratorRandom(0, 0, psStem->iNumber) * sStrips.fHeight;
	fTurn = 1.0f;
	sBefore = psJoint[1].sPosition - psJoint[0].sPosition;
	sBefore.Normalize();
	sAcross.Init((fabsf(sBefore.x) < 0.7f) ? 1.0f : 0.0f, 0.0f, (fabsf(sBefore.x) < 0.7f) ? 0.0f : 1.0f);
	iRing = pcMesh->NumCorners();
	iUV = (int32)pcMesh->mcUVs.mcLayers.Get(0)->mcUVs.NumElements();
	for (i = 0; i < iJoints; i++)
	{
		sWay = sBefore;
		if (i < iJoints - 1)
		{
			sWay = psJoint[i + 1].sPosition - psJoint[i].sPosition;
			fLength = (float32)sWay.Magnitude();
			sWay /= fLength;
		}
		else
		{
			fLength = psJoint[i].fRadius * MESH_WOOD_TIP;
		}
		sTip = sWay;
		sWay += sBefore;
		sBefore = sTip;
		sWay.Normalize();
		sAcross -= sWay * Float32Vec3Dot(&sAcross, &sWay);
		sAcross.Normalize();
		Float32Vec3Cross(&sOther, &sAcross, &sWay);  //So the ring goes anticlockwise seen from its end.
		sOther *= -1.0f;
		AddRing(&psJoint[i].sPosition, &sAcross, &sOther, psJoint[i].fRadius, iSides);
		for (j = 0; j <= iSides; j++)
		{
			pcMesh->AddUV((sStrips.afFrom[iStrip] + sStrips.afWidths[iStrip] * j / iSides) / sStrips.fWidth, fUp / sStrips.fHeight);
		}
		if (i > 0)
		{
			AddSleeve(iRing, iUV, iSides);
			iRing += iSides;
			iUV += iSides + 1;
		}
		else
		{
			AddFoot(iRing, iUV, iSides);
		}
		if ((fUp + fLength * fTurn > sStrips.fHeight) || (fUp + fLength * fTurn < 0.0f))
		{
			fTurn = -fTurn;
		}
		fUp = minf(maxf(fUp + fLength * fTurn, 0.0f), sStrips.fHeight);
	}

	sTip = psJoint[iJoints - 1].sPosition + sBefore * fLength;
	mpcMeshEditor->AddCorner(&sTip);
	masNormals.Add(&sBefore);
	pcMesh->AddUV((sStrips.afFrom[iStrip] + sStrips.afWidths[iStrip] * 0.5f) / sStrips.fWidth, fUp / sStrips.fHeight);
	for (i = 0; i < iSides; i++)
	{
		AddTubeFace(iRing + i, iRing + (i + 1) % iSides, iRing + iSides, iUV + i, iUV + i + 1, iUV + iSides + 1);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// A corner's normal is its number after the faces' own, which come first.
// A mesh with faces already and no normals is left with none.
//
//////////////////////////////////////////////////////////////////////////
void CMeshWood::Finish(void)
{
	CMesh*				pcMesh;
	SMeshNormalFace*	psFace;
	SFloat32Vec3*		psNormal;
	int*				piCorners;
	int					iFirst;
	int					iFace;
	size				uiNormal;
	int					i;

	pcMesh = &mpcMeshEditor->mpMesh;
	if (!pcMesh->mcNormals.InUse())
	{
		return;
	}
	iFirst = (int)pcMesh->mcNormals.mcNormals.NumElements();
	for (uiNormal = 0; uiNormal < masNormals.NumElements(); uiNormal++)
	{
		psNormal = masNormals.Get(uiNormal);
		pcMesh->AddNormal(psNormal->x, psNormal->y, psNormal->z);
	}
	for (iFace = miFirstFace; iFace < pcMesh->NumFaces(); iFace++)
	{
		psFace = pcMesh->mcNormals.mcFaces.Get(iFace);
		piCorners = pcMesh->GetFaceCorners(iFace);
		for (i = 0; i < NUM_FACE_CORNERS; i++)
		{
			psFace->aiCornerNormals[i] = piCorners[i] - miFirstCorner + iFirst;
		}
	}
}


//Straight out from each strip's axis: a normal for every two corners, which are one above the other and have UVs of the same numbers.
static void GiveStripNormals(CMesh* pcMesh)
{
	SMeshUVFace*		psUVs;
	SMeshNormalFace*	psNormals;
	float32				fAngle;
	int					iFirst;
	int					iFace;
	int					iStrip;
	int					i;

	iFirst = (int)pcMesh->mcNormals.mcNormals.NumElements();
	for (iStrip = 0; iStrip < MESH_WOOD_STRIPS; iStrip++)
	{
		for (i = 0; i <= MESH_WOOD_STRIP_SIDES; i++)
		{
			fAngle = i * 2.0f * N_PI / MESH_WOOD_STRIP_SIDES;
			pcMesh->AddNormal(cosf(fAngle), 0.0f, -sinf(fAngle));
		}
	}
	for (iFace = 0; iFace < pcMesh->NumFaces(); iFace++)
	{
		psUVs = pcMesh->mcUVs.mcLayers.Get(0)->mcFaces.Get(iFace);
		psNormals = pcMesh->mcNormals.mcFaces.Get(iFace);
		for (i = 0; i < NUM_FACE_CORNERS; i++)
		{
			psNormals->aiCornerNormals[i] = iFirst + psUVs->aiUVs[i] / 2;
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Each strip is baked from an upright tube as thick as its thickest are,
// standing somewhere of its own so no two are alike.
//
//////////////////////////////////////////////////////////////////////////
Ptr<CMeshSheet> CMeshWood::MakeSheet(ELifetime eLifetime, float32 fTwig)
{
	SMeshWoodStrips		sStrips;
	Ptr<CMeshSheet>		pSheet;
	CMesh*				pcMesh;
	CMeshUVLayer*		pcLayer;
	SMeshUVFace*		psUVs;
	SFloat32Vec3		sOut;
	SFloat32Vec3		sPosition;
	float32				fRadius;
	float32				fAngle;
	int					aiCorners[NUM_FACE_CORNERS];
	int					iFirst;
	int					iStrip;
	int					i;
	int					j;
	int					k;

	GetMeshWoodStrips(&sStrips, fTwig);
	pSheet = OLMalloc<CMeshSheet>(eLifetime, sStrips.fWidth, sStrips.fHeight, MESH_WOOD_FINER);
	pcMesh = &pSheet->mpMesh;
	for (iStrip = 0; iStrip < MESH_WOOD_STRIPS; iStrip++)
	{
		fRadius = fTwig * (float32)(1 << iStrip);
		for (i = 0; i <= MESH_WOOD_STRIP_SIDES; i++)
		{
			fAngle = i * 2.0f * N_PI / MESH_WOOD_STRIP_SIDES;
			sOut.Init(cosf(fAngle), 0.0f, -sinf(fAngle));
			for (j = 0; j < 2; j++)
			{
				sPosition = sOut * fRadius + SFloat32Vec3(iStrip * 3.0f, j * sStrips.fHeight, 0.0f);
				pcMesh->AddCorner(&sPosition);
				pcMesh->AddUV((sStrips.afFrom[iStrip] + sStrips.afWidths[iStrip] * i / MESH_WOOD_STRIP_SIDES) / sStrips.fWidth, (float32)j);
			}
		}
	}
	pcLayer = pcMesh->mcUVs.mcLayers.Get(0);
	for (iStrip = 0; iStrip < MESH_WOOD_STRIPS; iStrip++)
	{
		for (i = 0; i < MESH_WOOD_STRIP_SIDES; i++)
		{
			iFirst = (iStrip * (MESH_WOOD_STRIP_SIDES + 1) + i) * 2;
			for (j = 0; j < 2; j++)
			{
				aiCorners[0] = iFirst;
				aiCorners[1] = (j == 0) ? iFirst + 2 : iFirst + 3;
				aiCorners[2] = (j == 0) ? iFirst + 3 : iFirst + 1;
				pcMesh->AddFace(aiCorners[0], aiCorners[1], aiCorners[2]);
				psUVs = pcLayer->mcFaces.Get(pcMesh->NumFaces() - 1);
				for (k = 0; k < NUM_FACE_CORNERS; k++)
				{
					psUVs->aiUVs[k] = aiCorners[k];
				}
			}
		}
	}
	GiveStripNormals(pcMesh);
	return pSheet;
}

