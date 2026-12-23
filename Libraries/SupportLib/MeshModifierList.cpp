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
#include "BaseLib/StringHelper.h"
#include "StandardLib/Objects.h"
#include "MeshCornerMerge.h"
#include "MeshDisplace.h"
#include "MeshEdgeCollapse.h"
#include "MeshFixReversed.h"
#include "MeshFlatFaces.h"
#include "MeshMergeNormals.h"
#include "MeshQuantise.h"
#include "MeshRemoveDegenerate.h"
#include "MeshSmoothFaces.h"
#include "MeshSmoothGroups.h"
#include "MeshTessellate.h"
#include "MeshUnwrap.h"
#include "MeshWeldCorners.h"
#include "MeshXForm.h"
#include "SceneFileGeneral.h"
#include "MeshModifierList.h"


//////////////////////////////////////////////////////////////////////////
//
// Each modifier made with any settings: MakeListedMeshModifier sets its
// parameters to their defaults.
//
//////////////////////////////////////////////////////////////////////////
static Ptr<CMeshModifier> MakeMeshCornerMerge(ELifetime eLifetime) { return OLMalloc<CMeshCornerMerge>(eLifetime, 0.0f); }
static Ptr<CMeshModifier> MakeMeshDisplace(ELifetime eLifetime) { return OLMalloc<CMeshDisplace>(eLifetime, Ptr<CSolidTexture>(NULL), 0.0f); }
static Ptr<CMeshModifier> MakeMeshEdgeCollapse(ELifetime eLifetime) { return OLMalloc<CMeshEdgeCollapse>(eLifetime, 0.0f, 0.0f, 0.0f, 0.0f); }
static Ptr<CMeshModifier> MakeMeshFixReversed(ELifetime eLifetime) { return OLMalloc<CMeshFixReversed>(eLifetime); }
static Ptr<CMeshModifier> MakeMeshFlatFaces(ELifetime eLifetime) { return OLMalloc<CMeshFlatFaces>(eLifetime); }
static Ptr<CMeshModifier> MakeMeshMergeNormals(ELifetime eLifetime) { return OLMalloc<CMeshMergeNormals>(eLifetime, 0.0f); }
static Ptr<CMeshModifier> MakeMeshQuantise(ELifetime eLifetime) { return OLMalloc<CMeshQuantise>(eLifetime, (int32)MESH_QUANTISE_NONE, (int32)MESH_QUANTISE_NONE, (int32)MESH_QUANTISE_NONE); }
static Ptr<CMeshModifier> MakeMeshRemoveDegenerate(ELifetime eLifetime) { return OLMalloc<CMeshRemoveDegenerate>(eLifetime); }
static Ptr<CMeshModifier> MakeMeshSmoothFaces(ELifetime eLifetime) { return OLMalloc<CMeshSmoothFaces>(eLifetime); }
static Ptr<CMeshModifier> MakeMeshSmoothGroups(ELifetime eLifetime) { return OLMalloc<CMeshSmoothGroups>(eLifetime, 1u); }
static Ptr<CMeshModifier> MakeMeshTessellate(ELifetime eLifetime) { return OLMalloc<CMeshTessellate>(eLifetime, 0); }
static Ptr<CMeshModifier> MakeMeshUnwrap(ELifetime eLifetime) { return OLMalloc<CMeshUnwrap>(eLifetime, SCENE_TEXEL_DENSITY); }
static Ptr<CMeshModifier> MakeMeshWeldCorners(ELifetime eLifetime) { return OLMalloc<CMeshWeldCorners>(eLifetime); }
static Ptr<CMeshModifier> MakeMeshXForm(ELifetime eLifetime) { return OLMalloc<CMeshXForm>(eLifetime); }


//The list, in its names' order.
static const SMeshModifierListItem gasMeshModifierList[] =
{
	{ "Corner merge",		"CMeshCornerMerge",			MakeMeshCornerMerge },
	{ "Displace",			"CMeshDisplace",			MakeMeshDisplace },
	{ "Edge collapse",		"CMeshEdgeCollapse",		MakeMeshEdgeCollapse },
	{ "Fix reversed",		"CMeshFixReversed",			MakeMeshFixReversed },
	{ "Flat faces",			"CMeshFlatFaces",			MakeMeshFlatFaces },
	{ "Merge normals",		"CMeshMergeNormals",		MakeMeshMergeNormals },
	{ "Quantise",			"CMeshQuantise",			MakeMeshQuantise },
	{ "Remove degenerate",	"CMeshRemoveDegenerate",	MakeMeshRemoveDegenerate },
	{ "Smooth faces",		"CMeshSmoothFaces",			MakeMeshSmoothFaces },
	{ "Smooth groups",		"CMeshSmoothGroups",		MakeMeshSmoothGroups },
	{ "Tessellate",			"CMeshTessellate",			MakeMeshTessellate },
	{ "Unwrap",				"CMeshUnwrap",				MakeMeshUnwrap },
	{ "Weld corners",		"CMeshWeldCorners",			MakeMeshWeldCorners },
	{ "XForm",				"CMeshXForm",				MakeMeshXForm },
};


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
int32 NumListedMeshModifiers(void)
{
	return (int32)(sizeof(gasMeshModifierList) / sizeof(gasMeshModifierList[0]));
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
const SMeshModifierListItem* GetListedMeshModifier(int32 iIndex)
{
	if ((iIndex < 0) || (iIndex >= NumListedMeshModifiers()))
	{
		return NULL;
	}
	return &gasMeshModifierList[iIndex];
}


//////////////////////////////////////////////////////////////////////////
//
// NULL past the last.
//
//////////////////////////////////////////////////////////////////////////
Ptr<CMeshModifier> MakeListedMeshModifier(ELifetime eLifetime, int32 iIndex, float64 fSize)
{
	const SMeshModifierListItem*	psItem;
	Ptr<CMeshModifier>				pModifier;

	psItem = GetListedMeshModifier(iIndex);
	if (psItem == NULL)
	{
		return NULL;
	}

	pModifier = psItem->fMake(eLifetime);
	pModifier->SetParameterDefaults(fSize);
	return pModifier;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
const char* GetMeshModifierName(CMeshModifier* pcModifier)
{
	const char*	szClassName;
	size		uiIndex;

	szClassName = pcModifier->ClassName();
	uiIndex = FindStringInTable(szClassName, &gasMeshModifierList[0].szClassName, sizeof(gasMeshModifierList[0]), NumListedMeshModifiers());
	if (uiIndex == ARRAY_ELEMENT_NOT_FOUND)
	{
		return szClassName;
	}
	return gasMeshModifierList[uiIndex].szName;
}


//////////////////////////////////////////////////////////////////////////
//
// Made with any settings, as MakeListedMeshModifier makes one, then given
// the modifier's.
//
//////////////////////////////////////////////////////////////////////////
Ptr<CMeshModifier> CopyListedMeshModifier(ELifetime eLifetime, CMeshModifier* pcModifier)
{
	Ptr<CMeshModifier>	pCopy;
	size				uiIndex;
	int32				i;
	int32				iNumParameters;

	uiIndex = FindStringInTable(pcModifier->ClassName(), &gasMeshModifierList[0].szClassName, sizeof(gasMeshModifierList[0]), NumListedMeshModifiers());
	if (uiIndex == ARRAY_ELEMENT_NOT_FOUND)
	{
		return NULL;
	}

	pCopy = gasMeshModifierList[uiIndex].fMake(eLifetime);
	iNumParameters = pcModifier->NumParameters();
	for (i = 0; i < iNumParameters; i++)
	{
		pCopy->SetParameterValue(i, pcModifier->GetParameterValue(i));
	}
	return pCopy;
}
