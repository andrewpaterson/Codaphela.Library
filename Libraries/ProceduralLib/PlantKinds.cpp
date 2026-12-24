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
#include "MeshPlant.h"
#include "PlantKinds.h"


//Many blades from the ground, so narrow they're all vein, the outer ones leaning furthest: a stem of no height for each.
static const SGeneratorValue gasGrassShape[] =
{
	{ MPS_Size,				0.35 },
	{ MPS_Stems,			70.0 },
	{ MPS_Spread,			0.3 },
	{ MPS_Height,			0.0 },
	{ MPS_Lean,				40.0 },
	{ MPS_Leaves,			1.0 },
	{ MPS_LeafSize,			1.0 },
	{ MPS_TopAngle,			0.0 },
	{ MPS_LeafWidth,		0.03 },
	{ MPS_LeafWidest,		0.3 },
	{ MPS_LeafFold,			25.0 },
	{ MPS_LeafCurl,			65.0 },
	{ MPS_LeafRows,			5.0 },
};

//Thin upright stems with a few long leaves close to them.
static const SGeneratorValue gasReedsShape[] =
{
	{ MPS_Size,				1.6 },
	{ MPS_Stems,			24.0 },
	{ MPS_Spread,			0.18 },
	{ MPS_Height,			1.0 },
	{ MPS_Thickness,		0.005 },
	{ MPS_Lean,				9.0 },
	{ MPS_Bend,				6.0 },
	{ MPS_Leaves,			5.0 },
	{ MPS_LeafSize,			0.45 },
	{ MPS_LeafAngle,		28.0 },
	{ MPS_TopAngle,			14.0 },
	{ MPS_TopSize,			0.7 },
	{ MPS_LeavesFrom,		0.2 },
	{ MPS_LeafTurn,			175.0 },
	{ MPS_LeafWidth,		0.05 },
	{ MPS_LeafWidest,		0.3 },
	{ MPS_LeafCurl,			40.0 },
	{ MPS_LeafRows,			4.0 },
};

//A ring of fronds from one point, each a leaf of many leaflets, the inner ones standing up.
static const SGeneratorValue gasFernShape[] =
{
	{ MPS_Size,				0.7 },
	{ MPS_Stems,			1.0 },
	{ MPS_Height,			0.0 },
	{ MPS_Lean,				0.0 },
	{ MPS_Leaves,			14.0 },
	{ MPS_LeafSize,			1.0 },
	{ MPS_LeafAngle,		62.0 },
	{ MPS_TopAngle,			20.0 },
	{ MPS_TopSize,			0.7 },
	{ MPS_LeafDroop,		0.0 },
	{ MPS_LeafWidth,		0.42 },
	{ MPS_LeafWidest,		0.35 },
	{ MPS_LeafPoint,		0.8 },
	{ MPS_Leaflets,			18.0 },
	{ MPS_LeafFold,			10.0 },
	{ MPS_LeafCurl,			55.0 },
};

//A few stems with broad leaves up them, the lowest largest.
static const SGeneratorValue gasLeafyShape[] =
{
	{ MPS_LeafAngle,		65.0 },
	{ MPS_LeavesFrom,		0.25 },
	{ MPS_LeafWidth,		0.5 },
	{ MPS_LeafWidest,		0.4 },
	{ MPS_LeafPoint,		1.2 },
	{ MPS_LeafFold,			15.0 },
	{ MPS_LeafCurl,			45.0 },
	{ MPS_LeafRows,			4.0 },
};

//One thick stem, its trunk, with long leaves of leaflets at its top.
static const SGeneratorValue gasPalmShape[] =
{
	{ MPS_Size,				4.0 },
	{ MPS_Stems,			1.0 },
	{ MPS_Height,			1.0 },
	{ MPS_Thickness,		0.03 },
	{ MPS_Lean,				4.0 },
	{ MPS_Bend,				14.0 },
	{ MPS_Taper,			0.7 },
	{ MPS_Steps,			10.0 },
	{ MPS_Sides,			12.0 },
	{ MPS_Leaves,			24.0 },
	{ MPS_LeafSize,			0.6 },
	{ MPS_LeafAngle,		110.0 },
	{ MPS_TopAngle,			15.0 },
	{ MPS_TopSize,			0.7 },
	{ MPS_LeavesFrom,		0.96 },
	{ MPS_LeafWidth,		0.4 },
	{ MPS_LeafWidest,		0.45 },
	{ MPS_LeafPoint,		0.6 },
	{ MPS_Leaflets,			24.0 },
	{ MPS_LeafFold,			25.0 },
	{ MPS_LeafCurl,			65.0 },
};


static const SPlantSpecies gasPlantKinds[] =
{
	{
		"Grass", GENERATOR_VALUES(gasGrassShape), { 0.5f },
		{ { 104, 134, 58 }, { 88, 116, 50 }, { 0.02f, 0.3f, 0.02f }, 0.0f, 0.0f, 0.02f, 0.0f },
		{ { 92, 132, 48 }, { 106, 146, 58 }, 0.3f },
	},
	{
		"Reeds", GENERATOR_VALUES(gasReedsShape), { 0.6f },
		{ { 142, 146, 82 }, { 116, 116, 66 }, { 0.02f, 0.25f, 0.02f }, 0.0f, 0.0f, 0.02f, 0.0f },
		{ { 118, 136, 66 }, { 130, 148, 78 }, 0.25f },
	},
	{
		"Fern", GENERATOR_VALUES(gasFernShape), { 0.08f },
		{ { 86, 92, 46 }, { 66, 60, 34 }, { 0.02f, 0.2f, 0.02f }, 0.0f, 0.0f, 0.02f, 0.0f },
		{ { 66, 118, 42 }, { 112, 120, 62 }, 0.3f },
	},
	{
		"Leafy", GENERATOR_VALUES(gasLeafyShape), { 0.2f },
		{ { 92, 124, 58 }, { 74, 98, 48 }, { 0.02f, 0.2f, 0.02f }, 0.0f, 0.0f, 0.02f, 0.0f },
		{ { 54, 112, 44 }, { 134, 170, 96 }, 0.5f },
	},
	{
		"Palm", GENERATOR_VALUES(gasPalmShape), { 0.5f },
		{ { 138, 120, 96 }, { 78, 64, 50 }, { 0.6f, 0.09f, 0.2f }, 0.012f, 0.014f, 0.03f, 0.0f },
		{ { 74, 116, 48 }, { 146, 156, 84 }, 0.45f },
	},
};


int32 NumPlantKinds(void) { return (int32)(sizeof(gasPlantKinds) / sizeof(SPlantSpecies)); }
const SPlantSpecies* GetPlantKind(int32 iKind) { return ((iKind >= 0) && (iKind < NumPlantKinds())) ? &gasPlantKinds[iKind] : NULL; }

