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
#include "ShapeRock.h"
#include "MeshRock.h"


#define MESH_ROCK_LARGEST	8.0f	//The largest cell, in smallest ones.
#define MESH_ROCK_COARSE	2.5f	//How many times larger a coarse one's cells are.


static const SMeshModifierParameter gasMeshRockParameters[] =
{
	{ "Radius",			MMPK_Float,	MMPU_Length,	MESH_SHAPE_SMALLEST_LENGTH,	MESH_SHAPE_LARGEST_LENGTH,	1.0,	NULL,	0 },
	{ "Flatness",		MMPK_Float,	MMPU_None,		0.0,	0.9,						0.35,	NULL,	0 },
	{ "Cuts",			MMPK_Whole,	MMPU_None,		0.0,	SHAPE_ROCK_CUTS,			14.0,	NULL,	0 },
	{ "Sharpness",		MMPK_Float,	MMPU_None,		0.0,	1.0,						0.8,	NULL,	0 },
	{ "Roughness",		MMPK_Float,	MMPU_None,		0.0,	1.0,						0.5,	NULL,	0 },
	{ "Rough size",		MMPK_Float,	MMPU_None,		0.05,	2.0,						0.6,	NULL,	0 },
	{ "Detail",			MMPK_Whole,	MMPU_None,		8.0,	96.0,						40.0,	NULL,	0 },
	{ "Seed",			MMPK_Whole,	MMPU_Seed,		0.0,	MESH_GENERATOR_LAST_SEED,	1.0,	NULL,	0 },
};
GENERATOR_TABLE(gasMeshRockParameters, MRS_NumSettings);


void CMeshRock::Class(void)
{
	CMeshGenerator::Class();
	M_Class();
}


const SMeshModifierParameter* CMeshRock::GetParameters(int32* piNumParameters)
{
	*piNumParameters = MRS_NumSettings;
	return gasMeshRockParameters;
}


float32 CMeshRock::SmallestCell(void) { return 2.0f * Setting(MRS_Radius) / Setting(MRS_Detail); }


//////////////////////////////////////////////////////////////////////////
//
// The bumps are as fine as the whole rock's cells show, coarse or not.
//
//////////////////////////////////////////////////////////////////////////
Ptr<CShape> CMeshRock::MakeShape(ELifetime eLifetime)
{
	SShapeRock	sRock;

	sRock.fRadius = Setting(MRS_Radius);
	sRock.fFlatness = Setting(MRS_Flatness);
	sRock.iCuts = WholeSetting(MRS_Cuts);
	sRock.fSharpness = Setting(MRS_Sharpness);
	sRock.fRoughness = Setting(MRS_Roughness);
	sRock.fRoughSize = Setting(MRS_RoughSize);
	sRock.fWidth = SmallestCell() / sRock.fRadius;
	sRock.uiSeed = (uint32)WholeSetting(MRS_Seed);
	return OLMalloc<CShapeRock>(eLifetime, &sRock);
}


void CMeshRock::Generate(CMeshEditor* pcMeshEditor)
{
	float32	fSmallest;

	fSmallest = SmallestCell() * (IsCoarse() ? MESH_ROCK_COARSE : 1.0f);
	GenerateShape(pcMeshEditor, MakeShape(LT_Transient), fSmallest, fSmallest * MESH_ROCK_LARGEST);
}

