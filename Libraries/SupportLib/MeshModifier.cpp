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
#include <math.h>
#include "BaseLib/Logger.h"
#include "StandardLib/Objects.h"
#include "MeshModifier.h"


typedef CArrayTemplate<CArrayLargeInt>	CArrayMeshModifierUVMaps;


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CMeshModifier::Init(void)
{
	PreInit();
	PostInit();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CMeshModifier::Class(void)
{
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CMeshModifier::Free(void)
{
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
int32 CMeshModifier::NumParameters(void)
{
	int32	iNumParameters;

	GetParameters(&iNumParameters);
	return iNumParameters;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
const SMeshModifierParameter* CMeshModifier::GetParameter(int32 iIndex)
{
	const SMeshModifierParameter*	pasParameters;
	int32							iNumParameters;

	pasParameters = GetParameters(&iNumParameters);
	if ((iIndex < 0) || (iIndex >= iNumParameters))
	{
		return NULL;
	}
	return &pasParameters[iIndex];
}


//////////////////////////////////////////////////////////////////////////
//
// 0 for a parameter it hasn't.
//
//////////////////////////////////////////////////////////////////////////
float64 CMeshModifier::GetParameterValue(int32 iIndex)
{
	if (GetParameter(iIndex) == NULL)
	{
		return 0;
	}
	return ReadParameter(iIndex);
}


//////////////////////////////////////////////////////////////////////////
//
// A whole number, a bool and a choice are rounded to the nearest whole,
// and a bool and a choice kept to what they can be.
//
//////////////////////////////////////////////////////////////////////////
void CMeshModifier::SetParameterValue(int32 iIndex, float64 fValue)
{
	const SMeshModifierParameter*	psParameter;

	psParameter = GetParameter(iIndex);
	if (psParameter == NULL)
	{
		return;
	}

	if (psParameter->eKind != MMPK_Float)
	{
		fValue = floor(fValue + 0.5);
	}
	if (psParameter->eKind == MMPK_Bool)
	{
		fValue = (fValue != 0) ? 1 : 0;
	}
	else if (psParameter->eKind == MMPK_Choice)
	{
		if (fValue < 0)
		{
			fValue = 0;
		}
		else if (fValue > psParameter->iNumChoices - 1)
		{
			fValue = psParameter->iNumChoices - 1;
		}
	}
	WriteParameter(iIndex, fValue);
}


//////////////////////////////////////////////////////////////////////////
//
// Every parameter set to its default, a distance's a share of fSize.
//
//////////////////////////////////////////////////////////////////////////
void CMeshModifier::SetParameterDefaults(float64 fSize)
{
	const SMeshModifierParameter*	psParameter;
	int32							i;
	int32							iNumParameters;
	float64							fValue;

	iNumParameters = NumParameters();
	for (i = 0; i < iNumParameters; i++)
	{
		psParameter = GetParameter(i);
		fValue = psParameter->fDefault;
		if (psParameter->eUnits == MMPU_Distance)
		{
			fValue *= fSize;
		}
		SetParameterValue(i, fValue);
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
const SMeshModifierParameter* CMeshModifier::GetParameters(int32* piNumParameters)
{
	*piNumParameters = 0;
	return NULL;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
float64 CMeshModifier::ReadParameter(int32 iIndex)
{
	return 0;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CMeshModifier::WriteParameter(int32 iIndex, float64 fValue)
{
}


//////////////////////////////////////////////////////////////////////////
//
// A mesh with more than the modifier keeps is left as it is, rather than
// losing the rest.
//
//////////////////////////////////////////////////////////////////////////
bool CMeshModifier::CanRebuild(CMesh* pcMesh, int iKeeps)
{
	if ((pcMesh->mcUVs.InUse() && !(iKeeps & MESH_DETAIL_UVCOORDS)) ||
		(pcMesh->mcSkin.InUse() && !(iKeeps & MESH_DETAIL_SKIN)) ||
		(pcMesh->mcMaterials.InUse() && !(iKeeps & MESH_DETAIL_MATERIALS)))
	{
		gcLogger.Warning2(__METHOD__, " Can't keep a mesh's UVs, skin or materials.  It is left as it is.", NULL);
		return false;
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
Ptr<CMesh> CMeshModifier::CopyWithNormals(CMesh* pcMesh)
{
	Ptr<CMesh>	pOutput;

	pOutput = OMalloc<CMesh>();
	pOutput->mcNormals.mbInUse = true;
	pOutput->CopyFrom(pcMesh);
	return pOutput;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void SMeshRebuild::Init(SFloat32Vec3* pasCorners, int iNumCorners, int* paiFaceCorners)
{
	this->pasCorners = pasCorners;
	this->iNumCorners = iNumCorners;
	this->paiFaceCorners = paiFaceCorners;
	pacSkinVerts = NULL;
	pacUVLayers = NULL;
	pasNormals = NULL;
	pasNormalFaces = NULL;
	paiFaceOrder = NULL;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
Ptr<CMesh> CMeshModifier::BuildFromFaces(CMesh* pcMesh, SFloat32Vec3* pasCorners, int iNumCorners, int* paiFaceCorners)
{
	SMeshRebuild	sRebuild;

	sRebuild.Init(pasCorners, iNumCorners, paiFaceCorners);
	return BuildFromFaces(pcMesh, &sRebuild);
}


//A face's corners in their own order (SMeshRebuild::paiFaceOrder NULL).
static const int gaiMeshModifierInOrder[NUM_FACE_CORNERS] = { 0, 1, 2 };


//////////////////////////////////////////////////////////////////////////
//
// The weights of pcFrom, which a new corner's empty vert is given.
//
//////////////////////////////////////////////////////////////////////////
static void MeshModifierCopySkinVert(CMeshSkinVert* pcTo, CMeshSkinVert* pcFrom)
{
	size	i;

	for (i = 0; i < pcFrom->mcWeights.NumElements(); i++)
	{
		pcTo->mcWeights.Add(pcFrom->mcWeights.Get(i));
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The skin's matrices and bones, and the materials in their order, as a face
// names its material by its slot.
//
//////////////////////////////////////////////////////////////////////////
static void MeshModifierCopyMeshDetails(CMesh* pcOutput, CMesh* pcMesh)
{
	size	i;

	if (pcMesh->mcSkin.InUse())
	{
		for (i = 0; i < pcMesh->mcSkin.mcInverseSkinMatricies.NumElements(); i++)
		{
			pcOutput->mcSkin.mcInverseSkinMatricies.Add(pcMesh->mcSkin.mcInverseSkinMatricies.Get(i));
		}
		for (i = 0; i < pcMesh->mcSkin.mapBones.NumElements(); i++)
		{
			pcOutput->mcSkin.mapBones.Add(pcMesh->mcSkin.mapBones.Get(i));
		}
	}

	if (pcMesh->mcMaterials.InUse())
	{
		for (i = 0; i < pcMesh->mcMaterials.mapMaterials.NumElements(); i++)
		{
			pcOutput->mcMaterials.mapMaterials.Add(pcMesh->mcMaterials.mapMaterials.Get(i));
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// A new mesh of pcMesh's faces with their corners changed.  Only the corners,
// normals and UVs that are used are kept, in the order they're first used.
// Flat normals come first, so the corner normals are numbered after the faces
// that stay.
//
//////////////////////////////////////////////////////////////////////////
Ptr<CMesh> CMeshModifier::BuildFromFaces(CMesh* pcMesh, SMeshRebuild* psRebuild)
{
	Ptr<CMesh>					pOutput;
	CArrayMeshUVLayer*			pacUVLayers;
	CArrayLargeFloat32Vec3*		pasNormals;
	CArrayMeshFaceNormal*		pasNormalFaces;
	CArrayMeshSkinVert*			pacSkinVerts;
	CArrayLargeInt				aiOutputCorners;
	CArrayLargeInt				aiOutputNormals;
	CArrayLargeInt				aiNormalOrder;
	CArrayMeshModifierUVMaps	aaiOutputUVs;  //For each layer, each UV's index in the output, or -1.
	CArrayLargeInt*				paiOutputUVs;
	CMeshUVLayer*				pcUVLayer;
	CMeshUVLayer*				pcOutputUVLayer;
	SMeshUVFace*				psUVFace;
	SMeshUVFace*				psOutputUVFace;
	SMeshNormalFace*			psNormalFace;
	SMeshNormalFace*			psOutputNormalFace;
	SFloat32Vec3*				psNormal;
	int*						piFaceCorners;
	const int*					piOrder;
	int*						piColours;
	int*						piOutputCorner;
	int*						piOutputNormal;
	int*						piOutputUV;
	int							aiCorners[NUM_FACE_CORNERS];
	int							iNumFaces;
	int							iNumKept;
	int							iOutputFace;
	int							iFace;
	int							i;
	int							iNormal;
	int							iUV;
	bool						bNormals;
	bool						bColours;
	bool						bUVs;
	bool						bSkin;
	bool						bMaterials;
	size						uiNumLayers;
	size						uiLayer;
	lsize						u;

	bNormals = pcMesh->mcNormals.InUse();
	bColours = pcMesh->mcColours.InUse();
	bUVs = pcMesh->mcUVs.InUse();
	bSkin = pcMesh->mcSkin.InUse();
	bMaterials = pcMesh->mcMaterials.InUse();
	pacUVLayers = (psRebuild->pacUVLayers != NULL) ? psRebuild->pacUVLayers : &pcMesh->mcUVs.mcLayers;
	pasNormals = (psRebuild->pasNormals != NULL) ? psRebuild->pasNormals : &pcMesh->mcNormals.mcNormals;
	pasNormalFaces = (psRebuild->pasNormalFaces != NULL) ? psRebuild->pasNormalFaces : &pcMesh->mcNormals.mcFaces;
	pacSkinVerts = (psRebuild->pacSkinVerts != NULL) ? psRebuild->pacSkinVerts : &pcMesh->mcSkin.mcSkinVerts;

	pOutput = OMalloc<CMesh>();
	pOutput->mcNormals.mbInUse = bNormals;
	pOutput->mcColours.mbInUse = bColours;
	pOutput->mcUVs.mbInUse = bUVs;
	pOutput->mcSkin.mbInUse = bSkin;
	pOutput->mcMaterials.mbInUse = bMaterials;
	for (u = 0; u < pcMesh->mcColours.mcColours.NumElements(); u++)
	{
		pOutput->mcColours.mcColours.Add(pcMesh->mcColours.mcColours.GetValue(u));
	}
	MeshModifierCopyMeshDetails(&pOutput, pcMesh);

	uiNumLayers = bUVs ? pacUVLayers->NumElements() : 0;
	aaiOutputUVs.Init();
	for (uiLayer = 0; uiLayer < uiNumLayers; uiLayer++)
	{
		pcUVLayer = pacUVLayers->Get(uiLayer);
		pcOutputUVLayer = pOutput->mcUVs.EnsureLayerExists(uiLayer, pOutput->GetConnectivity());
		pcOutputUVLayer->miLayoutWidth = pcUVLayer->miLayoutWidth;
		pcOutputUVLayer->miLayoutHeight = pcUVLayer->miLayoutHeight;
		paiOutputUVs = aaiOutputUVs.Add();
		paiOutputUVs->Init();
		paiOutputUVs->Resize(pcUVLayer->mcUVs.NumElements());
		paiOutputUVs->SetArrayValues(-1);
	}

	iNumFaces = pcMesh->NumFaces();
	iNumKept = 0;
	for (iFace = 0; iFace < iNumFaces; iFace++)
	{
		if (psRebuild->paiFaceCorners[iFace * NUM_FACE_CORNERS] >= 0)
		{
			iNumKept++;
		}
	}

	aiOutputCorners.Init();
	aiOutputCorners.Resize(psRebuild->iNumCorners);
	aiOutputCorners.SetArrayValues(-1);
	aiOutputNormals.Init();
	aiOutputNormals.Resize(bNormals ? pasNormals->NumElements() : 0);
	aiOutputNormals.SetArrayValues(-1);
	aiNormalOrder.Init();

	iOutputFace = 0;
	for (iFace = 0; iFace < iNumFaces; iFace++)
	{
		piFaceCorners = &psRebuild->paiFaceCorners[iFace * NUM_FACE_CORNERS];
		piOrder = (psRebuild->paiFaceOrder != NULL) ? &psRebuild->paiFaceOrder[iFace * NUM_FACE_CORNERS] : gaiMeshModifierInOrder;
		if (piFaceCorners[0] >= 0)
		{
			for (i = 0; i < NUM_FACE_CORNERS; i++)
			{
				piOutputCorner = aiOutputCorners.Get(piFaceCorners[i]);
				if (*piOutputCorner < 0)
				{
					*piOutputCorner = pOutput->NumCorners();
					pOutput->AddCorner(&psRebuild->pasCorners[piFaceCorners[i]]);
					if (bSkin)
					{
						MeshModifierCopySkinVert(pOutput->mcSkin.mcSkinVerts.Get(*piOutputCorner), pacSkinVerts->Get(piFaceCorners[i]));
					}
				}
				aiCorners[i] = *piOutputCorner;
			}
			pOutput->AddFace(aiCorners[0], aiCorners[1], aiCorners[2]);
			pOutput->SetFaceName(iOutputFace, pcMesh->GetFaceName(iFace));

			if (bNormals)
			{
				psNormalFace = pasNormalFaces->Get(iFace);
				psOutputNormalFace = pOutput->mcNormals.mcFaces.Get(iOutputFace);
				for (i = 0; i < NUM_FACE_CORNERS; i++)
				{
					iNormal = psNormalFace->aiCornerNormals[piOrder[i]];
					if (iNormal >= 0)
					{
						piOutputNormal = aiOutputNormals.Get(iNormal);
						if (*piOutputNormal < 0)
						{
							*piOutputNormal = iNumKept + (int)aiNormalOrder.NumElements();
							aiNormalOrder.Add(iNormal);
						}
						iNormal = *piOutputNormal;
					}
					psOutputNormalFace->aiCornerNormals[i] = iNormal;
				}
			}

			if (bColours)
			{
				piColours = pcMesh->mcColours.mcFaces.Get(iFace)->aiCornerColours;
				for (i = 0; i < NUM_FACE_CORNERS; i++)
				{
					pOutput->mcColours.mcFaces.Get(iOutputFace)->aiCornerColours[i] = piColours[piOrder[i]];
				}
			}

			for (uiLayer = 0; uiLayer < uiNumLayers; uiLayer++)
			{
				pcUVLayer = pacUVLayers->Get(uiLayer);
				pcOutputUVLayer = pOutput->mcUVs.mcLayers.Get(uiLayer);
				psUVFace = pcUVLayer->mcFaces.Get(iFace);
				psOutputUVFace = pcOutputUVLayer->mcFaces.Get(iOutputFace);
				if (psUVFace->aiUVs[0] >= 0)
				{
					for (i = 0; i < NUM_FACE_CORNERS; i++)
					{
						iUV = psUVFace->aiUVs[piOrder[i]];
						piOutputUV = aaiOutputUVs.Get(uiLayer)->Get(iUV);
						if (*piOutputUV < 0)
						{
							*piOutputUV = (int)pcOutputUVLayer->mcUVs.NumElements();
							pcOutputUVLayer->mcUVs.Add(pcUVLayer->mcUVs.Get(iUV));
						}
						psOutputUVFace->aiUVs[i] = *piOutputUV;
					}
				}
			}

			if (bMaterials)
			{
				pOutput->mcMaterials.mcFaces.SetValue(iOutputFace, pcMesh->mcMaterials.mcFaces.GetValue(iFace));
			}
			iOutputFace++;
		}
	}

	for (u = 0; u < aiNormalOrder.NumElements(); u++)
	{
		psNormal = pasNormals->Get(aiNormalOrder.GetValue(u));
		pOutput->AddNormal(psNormal->x, psNormal->y, psNormal->z);
	}

	for (uiLayer = 0; uiLayer < uiNumLayers; uiLayer++)
	{
		aaiOutputUVs.Get(uiLayer)->Kill();
	}
	aaiOutputUVs.Kill();
	aiNormalOrder.Kill();
	aiOutputNormals.Kill();
	aiOutputCorners.Kill();
	return pOutput;
}

