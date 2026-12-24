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

//Leaves near the ground, and a flower at the end of each bare stem.
static const SGeneratorValue gasDaisyShape[] =
{
	{ MPS_Size,				0.35 },
	{ MPS_Stems,			9.0 },
	{ MPS_Spread,			0.12 },
	{ MPS_Height,			0.9 },
	{ MPS_Thickness,		0.008 },
	{ MPS_Lean,				22.0 },
	{ MPS_Bend,				-8.0 },
	{ MPS_Leaves,			5.0 },
	{ MPS_LeafSize,			0.35 },
	{ MPS_LeafAngle,		80.0 },
	{ MPS_TopAngle,			55.0 },
	{ MPS_LeavesFrom,		0.0 },
	{ MPS_LeavesTo,			0.12 },
	{ MPS_TopSize,			0.4 },
	{ MPS_LeafWidth,		0.3 },
	{ MPS_LeafWidest,		0.65 },
	{ MPS_Flowers,			1.0 },
	{ MPS_FlowerStalk,		0.05 },
	{ MPS_FlowerSize,		0.16 },
	{ MPS_Petals,			18.0 },
	{ MPS_PetalsOpen,		84.0 },
	{ MPS_Centre,			0.42 },
	{ MPS_PetalWidth,		0.24 },
	{ MPS_PetalPoint,		0.6 },
};

//One tall stem with bells up it that hang, largest at the bottom.
static const SGeneratorValue gasFoxgloveShape[] =
{
	{ MPS_Size,				1.2 },
	{ MPS_Stems,			2.0 },
	{ MPS_Height,			1.0 },
	{ MPS_Thickness,		0.01 },
	{ MPS_Lean,				6.0 },
	{ MPS_Bend,				4.0 },
	{ MPS_Leaves,			12.0 },
	{ MPS_LeafSize,			0.28 },
	{ MPS_LeavesFrom,		0.0 },
	{ MPS_LeavesTo,			0.45 },
	{ MPS_LeafWidth,		0.35 },
	{ MPS_LeafWidest,		0.4 },
	{ MPS_Flowers,			26.0 },
	{ MPS_FlowersFrom,		0.42 },
	{ MPS_FlowerStalk,		0.018 },
	{ MPS_FlowerAngle,		110.0 },
	{ MPS_FlowerSize,		0.075 },
	{ MPS_Petals,			5.0 },
	{ MPS_PetalsOpen,		12.0 },
	{ MPS_Centre,			0.18 },
	{ MPS_PetalWidth,		0.62 },
	{ MPS_PetalFold,		25.0 },
	{ MPS_PetalCurl,		45.0 },
};

//Few stems, and a flower of many rings on each, its inner petals closed.
static const SGeneratorValue gasRoseShape[] =
{
	{ MPS_Size,				0.6 },
	{ MPS_Stems,			5.0 },
	{ MPS_Spread,			0.1 },
	{ MPS_Height,			0.9 },
	{ MPS_Thickness,		0.01 },
	{ MPS_Lean,				24.0 },
	{ MPS_Leaves,			10.0 },
	{ MPS_LeafSize,			0.28 },
	{ MPS_LeafAngle,		60.0 },
	{ MPS_LeavesTo,			0.85 },
	{ MPS_LeafWidth,		0.6 },
	{ MPS_Leaflets,			2.0 },
	{ MPS_Flowers,			1.0 },
	{ MPS_FlowerSize,		0.11 },
	{ MPS_Petals,			6.0 },
	{ MPS_PetalRings,		5.0 },
	{ MPS_PetalsOpen,		80.0 },
	{ MPS_InnerOpen,		8.0 },
	{ MPS_InnerSize,		0.55 },
	{ MPS_Centre,			0.1 },
	{ MPS_PetalWidth,		0.95 },
	{ MPS_PetalWidest,		0.65 },
	{ MPS_PetalFold,		18.0 },
	{ MPS_PetalCurl,		-35.0 },
};


static const SPlantFlower gsDaisyFlower = { { { 236, 236, 228 }, { 214, 214, 206 }, 0.2f }, { { 226, 176, 40 }, { 168, 116, 22 }, { 0.16f, 0.16f, 0.16f }, 0.03f, 0.02f, 0.03f, 0.0f } };
static const SPlantFlower gsFoxgloveFlower = { { { 172, 74, 148 }, { 206, 130, 188 }, 0.25f }, { { 224, 206, 214 }, { 128, 40, 96 }, { 0.3f, 0.3f, 0.3f }, 0.06f, 0.0f, 0.05f, 0.0f } };
static const SPlantFlower gsRoseFlower = { { { 168, 30, 42 }, { 142, 22, 36 }, 0.3f }, { { 210, 168, 70 }, { 150, 104, 34 }, { 0.2f, 0.2f, 0.2f }, 0.04f, 0.02f, 0.03f, 0.0f } };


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
	{
		"Daisy", GENERATOR_VALUES(gasDaisyShape), { 0.5f },
		{ { 96, 128, 62 }, { 78, 104, 52 }, { 0.02f, 0.2f, 0.02f }, 0.0f, 0.0f, 0.02f, 0.0f },
		{ { 66, 112, 46 }, { 104, 142, 72 }, 0.35f }, &gsDaisyFlower,
	},
	{
		"Foxglove", GENERATOR_VALUES(gasFoxgloveShape), { 0.25f },
		{ { 104, 132, 74 }, { 86, 108, 62 }, { 0.02f, 0.2f, 0.02f }, 0.0f, 0.0f, 0.02f, 0.0f },
		{ { 76, 116, 58 }, { 132, 160, 104 }, 0.2f }, &gsFoxgloveFlower,
	},
	{
		"Rose", GENERATOR_VALUES(gasRoseShape), { 0.4f },
		{ { 84, 106, 52 }, { 92, 66, 44 }, { 0.02f, 0.2f, 0.02f }, 0.0f, 0.0f, 0.02f, 0.0f },
		{ { 44, 88, 40 }, { 96, 128, 76 }, 0.4f }, &gsRoseFlower,
	},
};


int32 NumPlantKinds(void) { return (int32)(sizeof(gasPlantKinds) / sizeof(SPlantSpecies)); }
const SPlantSpecies* GetPlantKind(int32 iKind) { return ((iKind >= 0) && (iKind < NumPlantKinds())) ? &gasPlantKinds[iKind] : NULL; }

