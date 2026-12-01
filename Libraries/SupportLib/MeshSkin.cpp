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
#include "BaseLib/ArrayInt.h"
#include "BaseLib/GlobalMemory.h"
#include "StandardLib/ObjectReader.h"
#include "StandardLib/ObjectWriter.h"
#include "MeshDefines.h"
#include "MeshConnectivity.h"
#include "MeshSkin.h"


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
int CompareSkinWeight(const void* arg1, const void* arg2)
{
	SSkinWeight*	ps1;
	SSkinWeight*	ps2;

	ps1 = (SSkinWeight*)arg1;
	ps2 = (SSkinWeight*)arg2;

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
	CMeshSkinVert*	psSkinVert;
	lsize			i;
	lsize			uiNumElements;

	uiNumElements = mcSkinVerts.NumElements();
	for (i = 0; i < uiNumElements; i++)
	{
		psSkinVert = mcSkinVerts.Get(i);
		psSkinVert->Kill();
	}
	mcSkinVerts.Kill();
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

	ReturnOnFalse(mcSkinVerts.ReadAllocatorAndHeader(pcFile));

	uiNumElements = mcSkinVerts.NumElements();
	for (i = 0; i < uiNumElements; i++)
	{
		psSkinVert = mcSkinVerts.Get(i);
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

	ReturnOnFalse(mcSkinVerts.WriteAllocatorAndHeader(pcFile));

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

