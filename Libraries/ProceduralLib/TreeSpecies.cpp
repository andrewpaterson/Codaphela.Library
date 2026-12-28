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


//A broad round crown on a clear trunk, crooked and thick, and leaves with a few deep lobes.
static const SGeneratorValue gasOakShape[] =
{
	{ MTS_Growth,			2.3 },
	{ MTS_Trunk,			0.52 },
	{ MTS_Angle,			55.0 },
	{ MTS_Forks,			0.1 },
	{ MTS_Thickness,		1.3 },
	{ MTS_Wander,			0.13 },
	{ MTS_LeafYears,		4.0 },
	{ MTS_LeafSize,			1.0 },
	{ MTS_LeafWidth,		0.6 },
	{ MTS_LeafWidest,		0.6 },
	{ MTS_LeafLobes,		4.0 },
	{ MTS_LeafLobeDepth,	0.4 },
};

//Slim and light, its branches going up, with small toothed leaves that hang.
static const SGeneratorValue gasBirchShape[] =
{
	{ MTS_Growth,			1.9 },
	{ MTS_Trunk,			0.56 },
	{ MTS_Angle,			36.0 },
	{ MTS_Rise,				0.02 },
	{ MTS_Thickness,		0.8 },
	{ MTS_Roots,			3.0 },
	{ MTS_Leaves,			5.0 },
	{ MTS_LeafYears,		4.0 },
	{ MTS_LeafSize,			0.8 },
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
	{ MTS_Leaves,			2.0 },
	{ MTS_LeafYears,		3.0 },
	{ MTS_LeafSize,			2.8 },
	{ MTS_LeafAngle,		65.0 },
	{ MTS_LeafWidth,		0.6 },
	{ MTS_Leaflets,			5.0 },
	{ MTS_LeafFold,			10.0 },
	{ MTS_LeafCurl,			15.0 },
	{ MTS_LeafRows,			2.0 },
};

//A round crown that hangs.  Each of its leaves is a whole hanging twig, a long stalk with narrow leaves (leaflets) along it, and its branches go up as
//a willow's do.
static const SGeneratorValue gasWillowShape[] =
{
	{ MTS_Growth,			2.4 },
	{ MTS_Trunk,			0.52 },
	{ MTS_Angle,			40.0 },
	{ MTS_Light,			0.2 },
	{ MTS_Rise,				0.05 },
	{ MTS_Forks,			0.08 },
	{ MTS_Thickness,		1.1 },
	{ MTS_Leaves,			1.0 },
	{ MTS_LeafSize,			7.0 },
	{ MTS_LeafAngle,		30.0 },
	{ MTS_LeafDroop,		3.0 },
	{ MTS_LeafWidth,		0.25 },
	{ MTS_LeafWidest,		0.4 },
	{ MTS_Leaflets,			6.0 },
	{ MTS_LeafRows,			5.0 },
};

//Many thin stems from close to the ground, and leaves down to it.
static const SGeneratorValue gasBushShape[] =
{
	{ MTS_Growth,			1.15 },
	{ MTS_Trunk,			0.4 },
	{ MTS_Angle,			80.0 },
	{ MTS_Light,			0.1 },
	{ MTS_Rise,				0.05 },
	{ MTS_Forks,			0.5 },
	{ MTS_Thickness,		0.6 },
	{ MTS_Joint,			0.09 },
	{ MTS_Buds,				3.0 },
	{ MTS_Wander,			0.2 },
	{ MTS_Shade,			0.05 },
	{ MTS_Roots,			0.0 },
	{ MTS_Flare,			0.0 },
	{ MTS_Solid,			0.0 },
	{ MTS_LeafSize,			1.1 },
	{ MTS_LeafWidth,		0.65 },
};

//A round crown in blossom, before it has leaves.
static const SGeneratorValue gasCherryShape[] =
{
	{ MTS_Growth,			1.9 },
	{ MTS_Trunk,			0.52 },
	{ MTS_Angle,			52.0 },
	{ MTS_Rise,				0.05 },
	{ MTS_Forks,			0.12 },
	{ MTS_Wander,			0.1 },
	{ MTS_Roots,			3.0 },
	{ MTS_Leaves,			0.0 },
	{ MTS_LeafSize,			0.6 },
	{ MTS_LeafWidth,		0.5 },
	{ MTS_LeafYears,		4.0 },
	{ MTS_Flowers,			7.0 },
	{ MTS_FlowerSize,		0.5 },
	{ MTS_Centre,			0.0 },
	{ MTS_PetalWidth,		0.85 },
	{ MTS_PetalWidest,		0.65 },
	{ MTS_PetalRows,		2.0 },
};

//A stout trunk whose limbs go up into a broad crown, and large leaves of five lobes: two on each side and the tip.
static const SGeneratorValue gasPlaneShape[] =
{
	{ MTS_Growth,			2.5 },
	{ MTS_Trunk,			0.53 },
	{ MTS_Angle,			50.0 },
	{ MTS_Rise,				0.06 },
	{ MTS_Forks,			0.06 },
	{ MTS_Thickness,		1.35 },
	{ MTS_Wander,			0.12 },
	{ MTS_Flare,			0.45 },
	{ MTS_Solid,			0.2 },
	{ MTS_Sides,			10.0 },
	{ MTS_LeafSize,			0.85 },
	{ MTS_LeafAngle,		60.0 },
	{ MTS_LeafDroop,		0.6 },
	{ MTS_LeafWidth,		1.45 },
	{ MTS_LeafWidest,		0.4 },
	{ MTS_LeafPoint,		0.6 },
	{ MTS_LeafLobes,		2.0 },
	{ MTS_LeafLobeDepth,	0.5 },
	{ MTS_LeafFold,			14.0 },
	{ MTS_LeafCurl,			30.0 },
	{ MTS_LeafRows,			4.0 },
};

//A narrow spire, whose branches go up beside the trunk.
static const SGeneratorValue gasPoplarShape[] =
{
	{ MTS_Growth,			2.4 },
	{ MTS_Trunk,			0.58 },
	{ MTS_Angle,			45.0 },
	{ MTS_Light,			0.0 },
	{ MTS_Rise,				0.2 },
	{ MTS_Forks,			0.0 },
	{ MTS_Buds,				2.0 },
	{ MTS_Wander,			0.05 },
	{ MTS_Leaves,			6.0 },
	{ MTS_LeafYears,		5.0 },
	{ MTS_LeafSize,			0.8 },
	{ MTS_LeafWidth,		0.95 },
	{ MTS_LeafWidest,		0.3 },
	{ MTS_LeafPoint,		0.9 },
};

//A fir's rings of level branches on a taller, thinner tree.
static const SGeneratorValue gasPineShape[] =
{
	{ MTS_Growth,			1.15 },
	{ MTS_Trunk,			0.605 },
	{ MTS_Angle,			90.0 },
	{ MTS_Light,			0.0 },
	{ MTS_Rise,				-0.05 },
	{ MTS_Forks,			0.0 },
	{ MTS_Buds,				3.0 },
	{ MTS_Turn,				60.0 },
	{ MTS_Wander,			0.03 },
	{ MTS_Roots,			4.0 },
	{ MTS_Leaves,			2.0 },
	{ MTS_LeafYears,		3.0 },
	{ MTS_LeafSize,			2.2 },
	{ MTS_LeafAngle,		65.0 },
	{ MTS_LeafWidth,		0.6 },
	{ MTS_Leaflets,			5.0 },
	{ MTS_LeafFold,			10.0 },
	{ MTS_LeafCurl,			15.0 },
	{ MTS_LeafRows,			2.0 },
};

//Upright, with fans for leaves, in autumn.
static const SGeneratorValue gasGinkgoShape[] =
{
	{ MTS_Growth,			2.1 },
	{ MTS_Trunk,			0.555 },
	{ MTS_Angle,			48.0 },
	{ MTS_Light,			0.2 },
	{ MTS_Rise,				0.1 },
	{ MTS_Forks,			0.02 },
	{ MTS_Leaves,			5.0 },
	{ MTS_LeafYears,		3.0 },
	{ MTS_LeafSize,			0.75 },
	{ MTS_LeafDroop,		0.5 },
	{ MTS_LeafWidth,		1.5 },
	{ MTS_LeafWidest,		0.8 },
	{ MTS_LeafPoint,		0.8 },
	{ MTS_LeafFold,			10.0 },
	{ MTS_LeafCurl,			15.0 },
};


static const SPlantFlower gsCherryFlower = { { { 242, 200, 212 }, { 226, 150, 176 }, 0.2f }, { { 214, 170, 90 }, { 150, 70, 80 }, { 0.2f, 0.2f, 0.2f }, 0.04f, 0.0f, 0.03f, 0.0f } };


static const SPlantSpecies gasTreeSpecies[] =
{
	{
		"Oak", GENERATOR_VALUES(gasOakShape), { 0.35f },
		{ { 118, 104, 86 }, { 48, 40, 32 }, { 0.05f, 0.22f, 0.05f }, 0.014f, 0.02f, 0.06f, 0.0f },
		{ { 62, 98, 34 }, { 128, 150, 82 }, 0.35f },
	},
	{
		"Birch", GENERATOR_VALUES(gasBirchShape), { 0.3f },
		{ { 226, 222, 212 }, { 52, 48, 46 }, { 0.3f, 0.05f, 0.3f }, 0.0f, 0.003f, 0.04f, 0.2f, SBK_Marks },
		{ { 104, 142, 48 }, { 158, 180, 92 }, 0.3f },
	},
	{
		"Fir", GENERATOR_VALUES(gasFirShape), { 0.12f },
		{ { 122, 92, 72 }, { 70, 50, 40 }, { 0.05f, 0.07f, 0.05f }, 0.008f, 0.008f, 0.05f, 0.0f },
		{ { 32, 68, 40 }, { 86, 74, 46 }, 0.15f },
	},
	{
		"Willow", GENERATOR_VALUES(gasWillowShape), { 0.25f },
		{ { 132, 122, 104 }, { 66, 58, 48 }, { 0.06f, 0.3f, 0.06f }, 0.016f, 0.018f, 0.09f, 0.0f },
		{ { 118, 148, 72 }, { 172, 188, 122 }, 0.25f },
	},
	{
		"Bush", GENERATOR_VALUES(gasBushShape), { 0.0f },
		{ { 110, 92, 72 }, { 72, 58, 46 }, { 0.04f, 0.1f, 0.04f }, 0.004f, 0.004f, 0.04f, 0.0f },
		{ { 58, 104, 44 }, { 120, 152, 84 }, 0.45f },
	},
	{
		"Cherry", GENERATOR_VALUES(gasCherryShape), { 0.3f },
		{ { 108, 72, 62 }, { 66, 44, 40 }, { 0.14f, 0.03f, 0.14f }, 0.0f, 0.004f, 0.03f, 0.2f, SBK_Marks },
		{ { 104, 126, 62 }, { 150, 150, 96 }, 0.4f }, &gsCherryFlower,
	},
	{
		"Plane", GENERATOR_VALUES(gasPlaneShape), { 0.35f },
		{ { 222, 212, 178 }, { 104, 96, 80 }, { 0.17f, 0.17f, 0.17f }, 0.0f, 0.004f, 0.1f, 0.0f, SBK_Flakes },
		{ { 92, 122, 52 }, { 158, 174, 96 }, 0.3f },
	},
	{
		"Poplar", GENERATOR_VALUES(gasPoplarShape), { 0.0f },
		{ { 116, 116, 104 }, { 54, 52, 46 }, { 0.05f, 0.26f, 0.05f }, 0.012f, 0.014f, 0.07f, 0.0f },
		{ { 88, 124, 50 }, { 160, 178, 104 }, 0.4f },
	},
	{
		"Pine", GENERATOR_VALUES(gasPineShape), { 0.1f },
		{ { 146, 92, 62 }, { 62, 42, 34 }, { 0.07f, 0.13f, 0.07f }, 0.012f, 0.014f, 0.05f, 0.0f },
		{ { 52, 84, 48 }, { 94, 78, 50 }, 0.15f },
	},
	{
		"Ginkgo", GENERATOR_VALUES(gasGinkgoShape), { 0.35f },
		{ { 122, 114, 98 }, { 62, 56, 48 }, { 0.05f, 0.2f, 0.05f }, 0.012f, 0.014f, 0.06f, 0.0f },
		{ { 216, 174, 52 }, { 232, 204, 110 }, 0.3f },
	},
};


int32 NumTreeSpecies(void) { return (int32)(sizeof(gasTreeSpecies) / sizeof(SPlantSpecies)); }
const SPlantSpecies* GetTreeSpecies(int32 iSpecies) { return ((iSpecies >= 0) && (iSpecies < NumTreeSpecies())) ? &gasTreeSpecies[iSpecies] : NULL; }

