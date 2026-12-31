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
#ifndef __MESH_LEAVES_H__
#define __MESH_LEAVES_H__
#include "Leaf.h"
#include "MeshFoliage.h"
#include "MeshSheet.h"


class CMeshGenerator;


//The rows of a generator's table that say what its leaves are like, an SLeaf's fields in their order, and how many faces they may have, for
//one that has leaves (GetMeshLeafSettings).
#define MESH_LEAF_PARAMETERS \
	{ "Leaf width",		MMPK_Float,	MMPU_None,		0.02,	2.0,						0.55,	NULL,	0,	true }, \
	{ "Widest at",		MMPK_Float,	MMPU_None,		0.1,	0.9,						0.45,	NULL,	0,	true }, \
	{ "Pointed",		MMPK_Float,	MMPU_None,		0.3,	4.0,						1.0,	NULL,	0,	true }, \
	{ "Lobes",			MMPK_Whole,	MMPU_None,		0.0,	12.0,						0.0,	NULL,	0,	true }, \
	{ "Lobe depth",		MMPK_Float,	MMPU_None,		0.0,	0.9,						0.4,	NULL,	0,	true }, \
	{ "Leaflets",		MMPK_Whole,	MMPU_None,		0.0,	24.0,						0.0,	NULL,	0,	true }, \
	{ "Fold",			MMPK_Float,	MMPU_Degrees,	0.0,	80.0,						20.0,	NULL,	0,	true }, \
	{ "Curl",			MMPK_Float,	MMPU_Degrees,	-180.0,	180.0,						35.0,	NULL,	0,	true }, \
	{ "Leaf rows",		MMPK_Whole,	MMPU_None,		2.0,	16.0,						3.0,	NULL,	0,	true }, \
	{ "Leaf faces",		MMPK_Whole,	MMPU_None,		0.0,	1000000.0,					50000.0,	NULL,	0,	true },


//Where each of MESH_LEAF_PARAMETERS is, from the first.
enum EMeshLeafSetting
{
	MLS_Width,
	MLS_Widest,
	MLS_Point,
	MLS_Lobes,
	MLS_LobeDepth,
	MLS_Leaflets,
	MLS_Fold,
	MLS_Curl,
	MLS_Rows,
	MLS_Faces,

	MLS_NumSettings,
};


//Where each variant is in the sheet, in its length.
struct SMeshLeafCell
{
	float32	fWidth;
	float32	fHeight;
	float32	fFoot;  //How far up the cell a leaf's foot is.
	float32	fFiner;  //How many times as many texels to a unit it has across as up: more than 1 for narrow leaves.
};


//Adds leaves to a mesh, each a copy of one of a kind's variants (CLeaf) turned and sized.
//
//A leaf has faces one way only, and is seen from both: whoever draws them gives them a material that's two sided (CMaterialProperties'
//mbTwoSided), as a generator says of their sheet (CMeshGenerator::IsSheetTwoSided).
//
//All of them have UVs in one sheet (MakeSheet) that has each variant once, pressed flat.  The sheet's mesh is where its texture is read:
//there each leaf is 1 long, its foot at the origin, along y with its middle at x 0, and the variants 3 apart in z.  So a texture
//says what a leaf is like and not how large it is, and may be told where its middle is.
//Design page: Docs/libraries/procedurallib/leaves.md
class CMeshLeaves : public CMeshFoliage
{
protected:
	CLeaf		macLeaves[LEAF_VARIANTS];
	int32		maiUVs[LEAF_VARIANTS];  //Where each variant's corners' UVs start.

public:
	void					Init(CMeshPart* pcPart, SLeaf* psLeaf, uint32 uiSeed);
	void					Kill(void);

	void					AddLeaf(SMeshLeaf* psPlace) override;
	int32					NumLeafFaces(void) override;

	static Ptr<CMeshSheet>	MakeSheet(ELifetime eLifetime, SLeaf* psLeaf, uint32 uiSeed);

protected:
	static void				MakeLeaves(CLeaf* pacLeaves, SLeaf* psLeaf, uint32 uiSeed, SMeshLeafCell* psCell);
	static void				AddUVs(CMesh* pcMesh, CLeaf* pcLeaf, int32 iVariant, SMeshLeafCell* psCell);
};


void	GetMeshLeafSettings(SLeaf* psLeaf, CMeshGenerator* pcGenerator, int32 iFirst);  //From its settings from iFirst on, MESH_LEAF_PARAMETERS.


#endif // __MESH_LEAVES_H__

