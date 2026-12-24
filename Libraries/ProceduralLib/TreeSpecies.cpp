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
#include "MeshTree.h"
#include "TreeSpecies.h"


//Broad and crooked, with a thick trunk, and leaves with a few deep lobes.
static const SGeneratorValue gasOakShape[] =
{
	{ MTS_Growth,			2.3 },
	{ MTS_Trunk,			0.505 },
	{ MTS_Angle,			55.0 },
	{ MTS_Forks,			0.1 },
	{ MTS_Thickness,		1.3 },
	{ MTS_Wander,			0.13 },
	{ MTS_LeafSize,			1.0 },
	{ MTS_LeafWidth,		0.6 },
	{ MTS_LeafWidest,		0.6 },
	{ MTS_LeafLobes,		4.0 },
	{ MTS_LeafLobeDepth,	0.4 },
};

//Slim and light, its branches going up and their ends hanging, with small toothed leaves.
static const SGeneratorValue gasBirchShape[] =
{
	{ MTS_Growth,			1.9 },
	{ MTS_Trunk,			0.54 },
	{ MTS_Angle,			42.0 },
	{ MTS_Rise,				-0.02 },
	{ MTS_Thickness,		0.8 },
	{ MTS_Roots,			3.0 },
	{ MTS_Leaves,			4.0 },
	{ MTS_LeafYears,		3.0 },
	{ MTS_LeafSize,			0.7 },
	{ MTS_LeafDroop,		0.9 },
	{ MTS_LeafWidth,		0.75 },
	{ MTS_LeafWidest,		0.35 },
	{ MTS_LeafLobes,		7.0 },
	{ MTS_LeafLobeDepth,	0.15 },
};

//One straight trunk with rings of level branches, longest at the bottom, and sprigs of needles that last for years.
static const SGeneratorValue gasFirShape[] =
{
	{ MTS_Growth,			1.4 },
	{ MTS_Trunk,			0.58 },
	{ MTS_Angle,			80.0 },
	{ MTS_Light,			0.05 },
	{ MTS_Rise,				-0.03 },
	{ MTS_Forks,			0.0 },
	{ MTS_Buds,				3.0 },
	{ MTS_Turn,				60.0 },
	{ MTS_Wander,			0.03 },
	{ MTS_Roots,			4.0 },
	{ MTS_Leaves,			3.0 },
	{ MTS_LeafYears,		6.0 },
	{ MTS_LeafSize,			1.8 },
	{ MTS_LeafAngle,		65.0 },
	{ MTS_LeafWidth,		0.6 },
	{ MTS_Leaflets,			5.0 },
	{ MTS_LeafFold,			10.0 },
	{ MTS_LeafCurl,			15.0 },
	{ MTS_LeafRows,			2.0 },
};

//Broad, with long twigs that hang, and narrow leaves.
static const SGeneratorValue gasWillowShape[] =
{
	{ MTS_Growth,			2.4 },
	{ MTS_Trunk,			0.48 },
	{ MTS_Angle,			50.0 },
	{ MTS_Light,			0.12 },
	{ MTS_Rise,				-0.22 },
	{ MTS_Forks,			0.08 },
	{ MTS_Thickness,		1.1 },
	{ MTS_LeafSize,			1.5 },
	{ MTS_LeafAngle,		35.0 },
	{ MTS_LeafDroop,		1.6 },
	{ MTS_LeafWidth,		0.17 },
	{ MTS_LeafWidest,		0.4 },
};

//Many thin stems from the ground and no trunk.
static const SGeneratorValue gasBushShape[] =
{
	{ MTS_Growth,			1.3 },
	{ MTS_Trunk,			0.4 },
	{ MTS_Angle,			65.0 },
	{ MTS_Light,			0.1 },
	{ MTS_Forks,			0.5 },
	{ MTS_Thickness,		0.6 },
	{ MTS_Joint,			0.07 },
	{ MTS_Buds,				4.0 },
	{ MTS_Wander,			0.2 },
	{ MTS_Shade,			0.1 },
	{ MTS_Roots,			0.0 },
	{ MTS_Flare,			0.0 },
	{ MTS_Solid,			0.0 },
	{ MTS_LeafSize,			1.3 },
	{ MTS_LeafWidth,		0.65 },
};

//Small and round, in blossom, with its first few leaves.
static const SGeneratorValue gasCherryShape[] =
{
	{ MTS_Growth,			1.9 },
	{ MTS_Trunk,			0.46 },
	{ MTS_Angle,			52.0 },
	{ MTS_Rise,				0.05 },
	{ MTS_Forks,			0.12 },
	{ MTS_Wander,			0.1 },
	{ MTS_Roots,			3.0 },
	{ MTS_Leaves,			1.0 },
	{ MTS_LeafSize,			0.6 },
	{ MTS_LeafWidth,		0.5 },
	{ MTS_LeafYears,		4.0 },
	{ MTS_Flowers,			5.0 },
	{ MTS_FlowerSize,		0.4 },
	{ MTS_Centre,			0.0 },
	{ MTS_PetalWidth,		0.85 },
	{ MTS_PetalWidest,		0.65 },
	{ MTS_PetalRows,		2.0 },
};


static const SPlantFlower gsCherryFlower = { { { 242, 200, 212 }, { 226, 150, 176 }, 0.2f }, { { 214, 170, 90 }, { 150, 70, 80 }, { 0.2f, 0.2f, 0.2f }, 0.04f, 0.0f, 0.03f, 0.0f } };


static const SPlantSpecies gasTreeSpecies[] =
{
	{
		"Oak", GENERATOR_VALUES(gasOakShape), { 0.22f },
		{ { 118, 104, 86 }, { 48, 40, 32 }, { 0.05f, 0.22f, 0.05f }, 0.014f, 0.02f, 0.06f, 0.0f },
		{ { 62, 98, 34 }, { 128, 150, 82 }, 0.35f },
	},
	{
		"Birch", GENERATOR_VALUES(gasBirchShape), { 0.22f },
		{ { 226, 222, 212 }, { 52, 48, 46 }, { 0.12f, 0.022f, 0.12f }, 0.0f, 0.003f, 0.02f, 0.12f },
		{ { 104, 142, 48 }, { 158, 180, 92 }, 0.3f },
	},
	{
		"Fir", GENERATOR_VALUES(gasFirShape), { 0.12f },
		{ { 122, 92, 72 }, { 70, 50, 40 }, { 0.05f, 0.07f, 0.05f }, 0.008f, 0.008f, 0.05f, 0.0f },
		{ { 32, 68, 40 }, { 86, 74, 46 }, 0.15f },
	},
	{
		"Willow", GENERATOR_VALUES(gasWillowShape), { 0.28f },
		{ { 132, 122, 104 }, { 66, 58, 48 }, { 0.06f, 0.3f, 0.06f }, 0.016f, 0.018f, 0.09f, 0.0f },
		{ { 118, 148, 72 }, { 172, 188, 122 }, 0.25f },
	},
	{
		"Bush", GENERATOR_VALUES(gasBushShape), { 0.02f },
		{ { 110, 92, 72 }, { 72, 58, 46 }, { 0.04f, 0.1f, 0.04f }, 0.004f, 0.004f, 0.04f, 0.0f },
		{ { 58, 104, 44 }, { 120, 152, 84 }, 0.45f },
	},
	{
		"Cherry", GENERATOR_VALUES(gasCherryShape), { 0.25f },
		{ { 108, 72, 62 }, { 66, 44, 40 }, { 0.14f, 0.03f, 0.14f }, 0.003f, 0.004f, 0.03f, 0.1f },
		{ { 104, 126, 62 }, { 150, 150, 96 }, 0.4f }, &gsCherryFlower,
	},
};


int32 NumTreeSpecies(void) { return (int32)(sizeof(gasTreeSpecies) / sizeof(SPlantSpecies)); }
const SPlantSpecies* GetTreeSpecies(int32 iSpecies) { return ((iSpecies >= 0) && (iSpecies < NumTreeSpecies())) ? &gasTreeSpecies[iSpecies] : NULL; }

