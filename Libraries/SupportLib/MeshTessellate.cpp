/** ---------------- COPYRIGHT NOTICE, DISCLAIMER, and LICENSE ------------- **

Copyright (c) 2026 Andrew Paterson

This file is part of The Codaphela Project: Codaphela SupportLib

Codaphela SupportLib is free software: you can redistribute it and/or modify
it under the terms of the GNU Lesser General Public License as published by
the Free Software Foundation, either version 3 of the License, or
(at your option) any later version.

Codaphela SupportLib is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU Lesser General Public License for more details.

You should have received a copy of the GNU Lesser General Public License
along with Codaphela SupportLib.  If not, see <http://www.gnu.org/licenses/>.

libpng is Copyright Glenn Randers-Pehrson
zlib is Copyright Jean-loup Gailly and Mark Adler

** ------------------------------------------------------------------------ **/
#include "BaseLib/HashMapTemplate.h"
#include "StandardLib/Objects.h"
#include "ColourARGB32.h"
#include "MeshTessellate.h"


//CMeshTessellate's parameter, as 3ds Max's: once when it's added.
static const SMeshModifierParameter gasMeshTessellateParameters[] =
{
	{ "Iterations",	MMPK_Whole,	MMPU_None,	0.0,	5.0,	1.0,	NULL,	0 },
};


#define MESH_TESSELLATE_FACES		4						//How many a face becomes.
#define MESH_TESSELLATE_FACE_POINTS	(NUM_FACE_CORNERS * 2)	//A face's points: its corners, then the middle of its edge from each to the next.


//Which of the old face's points each of the four faces' corners are.
static const int gaaiMeshTessellateFaces[MESH_TESSELLATE_FACES][NUM_FACE_CORNERS] =
{
	{ 0, 3, 5 },
	{ 3, 1, 4 },
	{ 5, 4, 2 },
	{ 3, 4, 5 },
};


typedef CHashMapTemplate<int64, int>	CMapMeshTessellateMiddles;  //The middle of each pair of corners, normals, UVs or colours.


//////////////////////////////////////////////////////////////////////////
//
// The index of the middle of two things, whichever way round they're
// given: iNext, and true in pbNew, when they haven't been asked for before.
//
//////////////////////////////////////////////////////////////////////////
static int MeshTessellateMiddle(CMapMeshTessellateMiddles* pmiiMiddles, int iA, int iB, int iNext, bool* pbNew)
{
	int64	iKey;
	int*	piMiddle;

	iKey = (iA < iB) ? (((int64)iA << 32) | iB) : (((int64)iB << 32) | iA);
	piMiddle = pmiiMiddles->FindOrAdd(&iKey, pbNew);
	if (*pbNew)
	{
		*piMiddle = iNext;
	}
	return *piMiddle;
}


//////////////////////////////////////////////////////////////////////////
//
// The skin of a corner in the middle of an edge: half of each end's.
//
//////////////////////////////////////////////////////////////////////////
static void MeshTessellateSkin(CMesh* pcOutput, CMesh* pcMesh, int iMiddle, int iA, int iB)
{
	CMeshSkinVert*	apcVerts[NUM_EDGE_CORNERS];
	float64			afShares[NUM_EDGE_CORNERS];

	apcVerts[0] = pcMesh->mcSkin.mcSkinVerts.Get(iA);
	apcVerts[1] = pcMesh->mcSkin.mcSkinVerts.Get(iB);
	afShares[0] = 0.5;
	afShares[1] = 0.5;
	pcOutput->mcSkin.mcSkinVerts.Get(iMiddle)->Mix(apcVerts, afShares, NUM_EDGE_CORNERS);
}


//////////////////////////////////////////////////////////////////////////
//
// The old mesh's corners, then one in the middle of each edge.  Each old
// face's points go in paiFacePoints.
//
//////////////////////////////////////////////////////////////////////////
static void MeshTessellateCorners(CMesh* pcOutput, CMesh* pcMesh, CArrayLargeInt* paiFacePoints)
{
	CMapMeshTessellateMiddles	miiMiddles;
	SFloat32Vec3				sMiddle;
	int*						piCorners;
	int*						piPoints;
	int							iFace;
	int							iNumFaces;
	int							iNumCorners;
	int							iNext;
	int							i;
	bool						bSkin;
	bool						bNew;

	bSkin = pcMesh->mcSkin.InUse();
	iNumCorners = pcMesh->NumCorners();
	for (i = 0; i < iNumCorners; i++)
	{
		pcOutput->AddCorner(pcMesh->GetPosition(i));
		if (bSkin)
		{
			pcOutput->mcSkin.mcSkinVerts.Get(i)->Copy(pcMesh->mcSkin.mcSkinVerts.Get(i));
		}
	}

	miiMiddles.Init();
	iNumFaces = pcMesh->NumFaces();
	for (iFace = 0; iFace < iNumFaces; iFace++)
	{
		piCorners = pcMesh->GetFaceCorners(iFace);
		piPoints = paiFacePoints->Get((lsize)iFace * MESH_TESSELLATE_FACE_POINTS);
		for (i = 0; i < NUM_FACE_CORNERS; i++)
		{
			//noinspection RepeatedExpression: a corner and the one after it; a function would take as many arguments as it has terms.
			iNext = piCorners[(i + 1) % NUM_FACE_CORNERS];
			piPoints[i] = piCorners[i];
			piPoints[NUM_FACE_CORNERS + i] = MeshTessellateMiddle(&miiMiddles, piCorners[i], iNext, pcOutput->NumCorners(), &bNew);
			if (bNew)
			{
				sMiddle = (*pcMesh->GetPosition(piCorners[i]) + *pcMesh->GetPosition(iNext)) * 0.5f;
				pcOutput->AddCorner(&sMiddle);
				if (bSkin)
				{
					MeshTessellateSkin(pcOutput, pcMesh, piPoints[NUM_FACE_CORNERS + i], piCorners[i], iNext);
				}
			}
		}
	}
	miiMiddles.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The corner normals, numbered after the new faces' flat ones, then those
// of the edges' middles.  An edge with a flat normal at either end has one
// in the middle.
//
//////////////////////////////////////////////////////////////////////////
static void MeshTessellateNormals(CMesh* pcOutput, CMesh* pcMesh)
{
	CMapMeshTessellateMiddles	miiMiddles;
	SFloat32Vec3				sMiddle;
	SFloat32Vec3*				psNormal;
	int*						piNormals;
	int							aiPoints[MESH_TESSELLATE_FACE_POINTS];
	int							iNumFaces;
	int							iNumNormals;
	int							iMoved;
	int							iFace;
	int							iNext;
	int							i;
	int							j;
	bool						bNew;

	iNumFaces = pcMesh->NumFaces();
	iMoved = pcOutput->NumFaces() - iNumFaces;
	iNumNormals = (int)pcMesh->mcNormals.mcNormals.NumElements();
	for (i = iNumFaces; i < iNumNormals; i++)
	{
		psNormal = pcMesh->mcNormals.mcNormals.Get(i);
		pcOutput->AddNormal(psNormal->x, psNormal->y, psNormal->z);
	}

	miiMiddles.Init();
	for (iFace = 0; iFace < iNumFaces; iFace++)
	{
		piNormals = pcMesh->mcNormals.mcFaces.Get(iFace)->aiCornerNormals;
		for (i = 0; i < NUM_FACE_CORNERS; i++)
		{
			iNext = piNormals[(i + 1) % NUM_FACE_CORNERS];
			aiPoints[i] = (piNormals[i] >= 0) ? (piNormals[i] + iMoved) : -1;
			aiPoints[NUM_FACE_CORNERS + i] = -1;
			if ((piNormals[i] >= 0) && (iNext >= 0))
			{
				aiPoints[NUM_FACE_CORNERS + i] = MeshTessellateMiddle(&miiMiddles, piNormals[i], iNext, (int)pcOutput->mcNormals.mcNormals.NumElements(), &bNew);
				if (bNew)
				{
					sMiddle = *pcMesh->mcNormals.mcNormals.Get(piNormals[i]) + *pcMesh->mcNormals.mcNormals.Get(iNext);
					sMiddle.Normalize();
					pcOutput->AddNormal(sMiddle.x, sMiddle.y, sMiddle.z);
				}
			}
		}
		for (j = 0; j < MESH_TESSELLATE_FACES; j++)
		{
			for (i = 0; i < NUM_FACE_CORNERS; i++)
			{
				pcOutput->mcNormals.mcFaces.Get((lsize)iFace * MESH_TESSELLATE_FACES + j)->aiCornerNormals[i] = aiPoints[gaaiMeshTessellateFaces[j][i]];
			}
		}
	}
	miiMiddles.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A layer's UVs, then those of the edges' middles.  A face that isn't
// textured is four that aren't.
//
//////////////////////////////////////////////////////////////////////////
static void MeshTessellateUVLayer(CMeshUVLayer* pcOutput, CMeshUVLayer* pcLayer)
{
	CMapMeshTessellateMiddles	miiMiddles;
	SFloat32Vec2				sMiddle;
	SFloat32Vec2*				psA;
	SFloat32Vec2*				psB;
	int*						piUVs;
	int							aiPoints[MESH_TESSELLATE_FACE_POINTS];
	int							iNext;
	int							i;
	int							j;
	lsize						uiFace;
	lsize						u;
	bool						bNew;

	pcOutput->miLayoutWidth = pcLayer->miLayoutWidth;
	pcOutput->miLayoutHeight = pcLayer->miLayoutHeight;
	for (u = 0; u < pcLayer->mcUVs.NumElements(); u++)
	{
		pcOutput->mcUVs.Add(pcLayer->mcUVs.Get(u));
	}

	miiMiddles.Init();
	for (uiFace = 0; uiFace < pcLayer->mcFaces.NumElements(); uiFace++)
	{
		piUVs = pcLayer->mcFaces.Get(uiFace)->aiUVs;
		if (piUVs[0] < 0)
		{
			continue;
		}
		for (i = 0; i < NUM_FACE_CORNERS; i++)
		{
			iNext = piUVs[(i + 1) % NUM_FACE_CORNERS];
			aiPoints[i] = piUVs[i];
			aiPoints[NUM_FACE_CORNERS + i] = MeshTessellateMiddle(&miiMiddles, piUVs[i], iNext, (int)pcOutput->mcUVs.NumElements(), &bNew);
			if (bNew)
			{
				psA = pcLayer->mcUVs.Get(piUVs[i]);
				psB = pcLayer->mcUVs.Get(iNext);
				sMiddle.Init((psA->x + psB->x) * 0.5f, (psA->y + psB->y) * 0.5f);
				pcOutput->mcUVs.Add(&sMiddle);
			}
		}
		for (j = 0; j < MESH_TESSELLATE_FACES; j++)
		{
			for (i = 0; i < NUM_FACE_CORNERS; i++)
			{
				pcOutput->mcFaces.Get(uiFace * MESH_TESSELLATE_FACES + j)->aiUVs[i] = aiPoints[gaaiMeshTessellateFaces[j][i]];
			}
		}
	}
	miiMiddles.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Each face's colours, and a new one in the middle of an edge between two
// different ones.  The mesh's own are already copied.
//
//////////////////////////////////////////////////////////////////////////
static void MeshTessellateColours(CMesh* pcOutput, CMesh* pcMesh)
{
	CMapMeshTessellateMiddles	miiMiddles;
	CArrayLargeUint32*			pauiColours;
	int*						piColours;
	int							aiPoints[MESH_TESSELLATE_FACE_POINTS];
	int							iFace;
	int							iNumFaces;
	int							iNext;
	int							i;
	int							j;
	bool						bNew;

	pauiColours = &pcOutput->mcColours.mcColours;
	miiMiddles.Init();
	iNumFaces = pcMesh->NumFaces();
	for (iFace = 0; iFace < iNumFaces; iFace++)
	{
		piColours = pcMesh->mcColours.mcFaces.Get(iFace)->aiCornerColours;
		for (i = 0; i < NUM_FACE_CORNERS; i++)
		{
			iNext = piColours[(i + 1) % NUM_FACE_CORNERS];
			aiPoints[i] = piColours[i];
			aiPoints[NUM_FACE_CORNERS + i] = piColours[i];
			if ((piColours[i] >= 0) && (iNext >= 0) && (piColours[i] != iNext))
			{
				aiPoints[NUM_FACE_CORNERS + i] = MeshTessellateMiddle(&miiMiddles, piColours[i], iNext, (int)pauiColours->NumElements(), &bNew);
				if (bNew)
				{
					pauiColours->Add(Weight32BitColours(pauiColours->GetValue(piColours[i]), pauiColours->GetValue(iNext), 0.5f));
				}
			}
		}
		for (j = 0; j < MESH_TESSELLATE_FACES; j++)
		{
			for (i = 0; i < NUM_FACE_CORNERS; i++)
			{
				pcOutput->mcColours.mcFaces.Get((lsize)iFace * MESH_TESSELLATE_FACES + j)->aiCornerColours[i] = aiPoints[gaaiMeshTessellateFaces[j][i]];
			}
		}
	}
	miiMiddles.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Each old face's four, from its points, with its name, material and
// smoothing groups.
//
//////////////////////////////////////////////////////////////////////////
static void MeshTessellateFaces(CMesh* pcOutput, CMesh* pcMesh, CArrayLargeInt* paiFacePoints)
{
	int*		piPoints;
	const int*	piFace;
	int			iFace;
	int			iNumFaces;
	int			iOutputFace;
	int			i;
	bool		bMaterials;
	bool		bSmoothing;

	bMaterials = pcMesh->mcMaterials.InUse();
	bSmoothing = pcMesh->mcSmoothing.InUse();
	iNumFaces = pcMesh->NumFaces();
	iOutputFace = 0;
	for (iFace = 0; iFace < iNumFaces; iFace++)
	{
		piPoints = paiFacePoints->Get((lsize)iFace * MESH_TESSELLATE_FACE_POINTS);
		for (i = 0; i < MESH_TESSELLATE_FACES; i++)
		{
			piFace = gaaiMeshTessellateFaces[i];
			pcOutput->AddFace(piPoints[piFace[0]], piPoints[piFace[1]], piPoints[piFace[2]]);
			pcOutput->SetFaceName(iOutputFace, pcMesh->GetFaceName(iFace));
			if (bMaterials)
			{
				pcOutput->mcMaterials.mcFaces.SetValue(iOutputFace, pcMesh->mcMaterials.mcFaces.GetValue(iFace));
			}
			if (bSmoothing)
			{
				pcOutput->mcSmoothing.mauiGroups.SetValue(iOutputFace, pcMesh->mcSmoothing.mauiGroups.GetValue(iFace));
			}
			iOutputFace++;
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CMeshTessellate::Init(int32 iIterations)
{
	PreInit();

	miIterations = iIterations;

	PostInit();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CMeshTessellate::Class(void)
{
	CMeshModifier::Class();
	U_Int32(miIterations);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
Ptr<CMesh> CMeshTessellate::Modify(ELifetime eLifetime, Ptr<CMesh> pMesh)
{
	Ptr<CMesh>	pOutput;
	int32		i;

	pOutput = pMesh;
	for (i = 0; i < miIterations; i++)
	{
		if ((pOutput->NumFaces() == 0) || (pOutput->NumFaces() > MESH_TESSELLATE_MAX_FACES))
		{
			break;
		}
		pOutput = Divide(eLifetime, &pOutput);
	}
	return pOutput;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
Ptr<CMesh> CMeshTessellate::Divide(ELifetime eLifetime, CMesh* pcMesh)
{
	Ptr<CMesh>		pOutput;
	CArrayLargeInt	aiFacePoints;
	size			uiNumLayers;
	size			i;

	pOutput = OLMalloc<CMesh>(eLifetime);
	pOutput->mcNormals.mbInUse = pcMesh->mcNormals.InUse();
	pOutput->mcColours.mbInUse = pcMesh->mcColours.InUse();
	pOutput->mcUVs.mbInUse = pcMesh->mcUVs.InUse();
	pOutput->mcSkin.mbInUse = pcMesh->mcSkin.InUse();
	pOutput->mcMaterials.mbInUse = pcMesh->mcMaterials.InUse();
	pOutput->mcSmoothing.mbInUse = pcMesh->mcSmoothing.InUse();
	CopyMeshDetails(&pOutput, pcMesh);
	uiNumLayers = pcMesh->mcUVs.InUse() ? pcMesh->mcUVs.mcLayers.NumElements() : 0;
	for (i = 0; i < uiNumLayers; i++)
	{
		pOutput->mcUVs.EnsureLayerExists(i, pOutput->GetConnectivity());
	}

	aiFacePoints.Init();
	aiFacePoints.Resize((lsize)pcMesh->NumFaces() * MESH_TESSELLATE_FACE_POINTS);
	MeshTessellateCorners(&pOutput, pcMesh, &aiFacePoints);
	MeshTessellateFaces(&pOutput, pcMesh, &aiFacePoints);
	aiFacePoints.Kill();

	if (pcMesh->mcNormals.InUse())
	{
		MeshTessellateNormals(&pOutput, pcMesh);
	}
	if (pcMesh->mcColours.InUse())
	{
		MeshTessellateColours(&pOutput, pcMesh);
	}
	for (i = 0; i < uiNumLayers; i++)
	{
		MeshTessellateUVLayer(pOutput->mcUVs.mcLayers.Get(i), pcMesh->mcUVs.mcLayers.Get(i));
	}
	return pOutput;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
const SMeshModifierParameter* CMeshTessellate::GetParameters(int32* piNumParameters)
{
	*piNumParameters = (int32)(sizeof(gasMeshTessellateParameters) / sizeof(gasMeshTessellateParameters[0]));
	return gasMeshTessellateParameters;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
float64 CMeshTessellate::ReadParameter(int32 iIndex)
{
	return miIterations;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CMeshTessellate::WriteParameter(int32 iIndex, float64 fValue)
{
	miIterations = (int32)fValue;
}
