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
#include "BaseLib/ArrayInt.h"
#include "BaseLib/GlobalMemory.h"
#include "StandardLib/ObjectReader.h"
#include "StandardLib/ObjectWriter.h"
#include "MeshConnectivity.h"
#include "MeshSkin.h"


//A skin weight being added up (CMeshSkinVert::Mix).
struct SMeshSkinWeightSum
{
	float64	fWeight;
	int		iMatrix;
};


typedef CArrayTemplate<SMeshSkinWeightSum>	CArrayMeshSkinWeightSum;


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
int CompareSkinWeight(const void* pv1, const void* pv2)
{
	SSkinWeight*	ps1;
	SSkinWeight*	ps2;

	ps1 = (SSkinWeight*)pv1;
	ps2 = (SSkinWeight*)pv2;

	if (ps1->fWeight < ps2->fWeight)
	{
		return 1;
	}
	if (ps1->fWeight > ps2->fWeight)
	{
		return -1;
	}
	return 0;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CMeshSkinVert::Init(void)
{
	mcWeights.Init();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CMeshSkinVert::Kill(void)
{
	mcWeights.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CMeshSkinVert::Load(CFileReader* pcFile)
{
	ReturnOnFalse(mcWeights.Read(pcFile));
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CMeshSkinVert::Save(CFileWriter* pcFile)
{
	return mcWeights.Write(pcFile);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CMeshSkinVert::SortSkinWeights(void)
{
	size			j;
	SSkinWeight*	psWeight;

	for (j = mcWeights.NumElements(); j > 0; j--)
	{
		psWeight = mcWeights.Get(j - 1);
		if (psWeight->fWeight == 0.0f)
		{
			mcWeights.RemoveAt(j - 1);
		}
	}

	mcWeights.QuickSort(&CompareSkinWeight);
}


//////////////////////////////////////////////////////////////////////////
//
// Its weights become pcFrom's.
//
//////////////////////////////////////////////////////////////////////////
void CMeshSkinVert::Copy(CMeshSkinVert* pcFrom)
{
	size	i;

	mcWeights.ReInit();
	for (i = 0; i < pcFrom->mcWeights.NumElements(); i++)
	{
		mcWeights.Add(pcFrom->mcWeights.Get(i));
	}
}


//////////////////////////////////////////////////////////////////////////
//
// How far apart two verts' weights are: the sum, over every matrix either
// uses, of the difference between its two weights.  0 when they're the
// same.
//
//////////////////////////////////////////////////////////////////////////
float64 CMeshSkinVert::WeightChange(CMeshSkinVert* pcOther)
{
	SSkinWeight*	psWeight1;
	SSkinWeight*	psWeight2;
	float64			fChange;
	float64			fOther;
	size			i;
	size			j;
	bool			bFound;

	fChange = 0.0;
	for (i = 0; i < mcWeights.NumElements(); i++)
	{
		psWeight1 = mcWeights.Get(i);
		fOther = 0.0;
		for (j = 0; j < pcOther->mcWeights.NumElements(); j++)
		{
			psWeight2 = pcOther->mcWeights.Get(j);
			if (psWeight2->iMatrix == psWeight1->iMatrix)
			{
				fOther = psWeight2->fWeight;
				break;
			}
		}
		fChange += fabs((float64)psWeight1->fWeight - fOther);
	}
	for (j = 0; j < pcOther->mcWeights.NumElements(); j++)
	{
		psWeight2 = pcOther->mcWeights.Get(j);
		bFound = false;
		for (i = 0; i < mcWeights.NumElements(); i++)
		{
			if (mcWeights.Get(i)->iMatrix == psWeight2->iMatrix)
			{
				bFound = true;
				break;
			}
		}
		if (!bFound)
		{
			fChange += psWeight2->fWeight;
		}
	}
	return fChange;
}


//////////////////////////////////////////////////////////////////////////
//
// The weights of iNumVerts verts, each a share of the mix as pafShares
// says, which this vert is given (it may be one of them).  They add up to
// one, largest first.
//
//////////////////////////////////////////////////////////////////////////
void CMeshSkinVert::Mix(CMeshSkinVert** papcVerts, float64* pafShares, int iNumVerts)
{
	CArrayMeshSkinWeightSum	asWeights;
	SMeshSkinWeightSum*		psWeight;
	CMeshSkinVert*			pcVert;
	SSkinWeight*			psSkinWeight;
	float64					fTotal;
	size					i;
	size					j;
	int						k;

	asWeights.Init();
	for (k = 0; k < iNumVerts; k++)
	{
		if (pafShares[k] == 0.0)
		{
			continue;
		}
		pcVert = papcVerts[k];
		for (i = 0; i < pcVert->mcWeights.NumElements(); i++)
		{
			psSkinWeight = pcVert->mcWeights.Get(i);
			psWeight = NULL;
			for (j = 0; j < asWeights.NumElements(); j++)
			{
				if (asWeights.Get(j)->iMatrix == psSkinWeight->iMatrix)
				{
					psWeight = asWeights.Get(j);
					break;
				}
			}
			if (psWeight == NULL)
			{
				psWeight = asWeights.Add();
				psWeight->iMatrix = psSkinWeight->iMatrix;
				psWeight->fWeight = 0.0;
			}
			psWeight->fWeight += pafShares[k] * psSkinWeight->fWeight;
		}
	}

	fTotal = 0.0;
	for (j = 0; j < asWeights.NumElements(); j++)
	{
		fTotal += asWeights.Get(j)->fWeight;
	}

	mcWeights.ReInit();
	if (fTotal > 0.0)
	{
		for (j = 0; j < asWeights.NumElements(); j++)
		{
			psWeight = asWeights.Get(j);
			psSkinWeight = mcWeights.Add();
			psSkinWeight->iMatrix = psWeight->iMatrix;
			psSkinWeight->fWeight = (float32)(psWeight->fWeight / fTotal);
		}
	}
	SortSkinWeights();
	asWeights.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CMeshSkin::Init(void)
{
	PreInit();

	CMeshDetail::Init();
	mcSkinVerts.Init();
	mcInverseSkinMatricies.Init();
	mapBones.Init();

	PostInit();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CMeshSkin::Free(void)
{
	KillSkinVerts();
	mcInverseSkinMatricies.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CMeshSkin::KillSkinVerts(void)
{
	KillMeshSkinVerts(&mcSkinVerts);
}


//////////////////////////////////////////////////////////////////////////
//
// Kills each vert and the array: one a modifier makes for SMeshRebuild.
//
//////////////////////////////////////////////////////////////////////////
void KillMeshSkinVerts(CArrayMeshSkinVert* pacSkinVerts)
{
	lsize	i;
	lsize	uiNumElements;

	uiNumElements = pacSkinVerts->NumElements();
	for (i = 0; i < uiNumElements; i++)
	{
		pacSkinVerts->Get(i)->Kill();
	}
	pacSkinVerts->Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CMeshSkin::Class(void)
{
	CMeshDetail::Class();

	U_Unknown(CArrayMeshSkinVert, mcSkinVerts);
	U_Unknown(CArrayFloat4x4, mcInverseSkinMatricies);
	M_Embedded(mapBones);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CMeshSkin::Clear(void)
{
	KillSkinVerts();
	mcSkinVerts.Init();

	mcInverseSkinMatricies.ReInit();
	mapBones.RemoveAll();
}


//////////////////////////////////////////////////////////////////////////
//
// The object system has loaded what Class() declares (whether it's in use,
// and the bones, which are embedded) before this, so Init, which would
// empty the bones, isn't called: the verts and matrices are read whole.
//
//////////////////////////////////////////////////////////////////////////
bool CMeshSkin::Load(CObjectReader* pcFile)
{
	CMeshSkinVert*	psSkinVert;
	lsize			i;
	lsize			uiNumElements;

	ReturnOnFalse(CMeshDetail::Load(pcFile));

	ReturnOnFalse(mcSkinVerts.ReadAllocatorAndHeader(pcFile, &uiNumElements));

	for (i = 0; i < uiNumElements; i++)
	{
		psSkinVert = mcSkinVerts.Add();
		if (psSkinVert == NULL)
		{
			return false;
		}
		ReturnOnFalse(psSkinVert->Load(pcFile));
	}

	ReturnOnFalse(mcInverseSkinMatricies.Read(pcFile));
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CMeshSkin::Save(CObjectWriter* pcFile)
{
	CMeshSkinVert*	psSkinVert;
	lsize			i;
	lsize			uiNumElements;

	ReturnOnFalse(CMeshDetail::Save(pcFile));

	ReturnOnFalse(mcSkinVerts.WriteAllocatorAndHeader(pcFile, MESH_SKIN_VERT_FILE_SIZE));

	uiNumElements = mcSkinVerts.NumElements();
	for (i = 0; i < uiNumElements; i++)
	{
		psSkinVert = mcSkinVerts.Get(i);
		ReturnOnFalse(psSkinVert->Save(pcFile));
	}

	ReturnOnFalse(mcInverseSkinMatricies.Write(pcFile));
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CMeshSkin::AddCorner(void)
{
	CMeshSkinVert*	pcSkinVert;

	if (mbInUse)
	{
		//Add gives NULL when out of memory: the skin is then shorter than the corners.
		pcSkinVert = mcSkinVerts.Add();
		if (pcSkinVert)
		{
			pcSkinVert->Init();
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The corners after it move down one, as the mesh's positions do.
//
//////////////////////////////////////////////////////////////////////////
void CMeshSkin::RemoveCorner(int iCorner)
{
	if ((iCorner >= 0) && ((lsize)iCorner < mcSkinVerts.NumElements()))
	{
		mcSkinVerts.Get(iCorner)->Kill();
		mcSkinVerts.RemoveAt(iCorner);
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
int CMeshSkin::GetFaceMatrixCount(int iVert1, int iVert2, int iVert3)
{
	CMeshSkinVert*	pcVert;
	CArrayInt		aiMatricies;
	int				iNumMatricies;

	aiMatricies.Init();

	pcVert = mcSkinVerts.Get(iVert1);
	PrivateAddMatricies(pcVert, &aiMatricies);

	pcVert = mcSkinVerts.Get(iVert2);
	PrivateAddMatricies(pcVert, &aiMatricies);

	pcVert = mcSkinVerts.Get(iVert3);
	PrivateAddMatricies(pcVert, &aiMatricies);

	aiMatricies.QuickSort();
	iNumMatricies = (int)aiMatricies.NumElements();
	aiMatricies.Kill();

	return iNumMatricies;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CMeshSkin::PrivateAddMatricies(CMeshSkinVert* pcVert, CArrayInt* paiMatricies)
{
	size			i;
	SSkinWeight*	psWeight;
	size			uiNumWeights;

	uiNumWeights = pcVert->mcWeights.NumElements();
	for (i = 0; i < uiNumWeights; i++)
	{
		psWeight = pcVert->mcWeights.Get(i);
		paiMatricies->AddIfUnique(psWeight->iMatrix);
	}
}

