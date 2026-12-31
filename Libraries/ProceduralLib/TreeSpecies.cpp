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

//A narrow cone of flat tiers down to the ground.
static const SGeneratorValue gasFirShape[] =
{
	{ MTS_Growth,			1.29 },
	{ MTS_Trunk,			0.595 },
	{ MTS_Angle,			82.7 },
	{ MTS_Light,			0.082 },
	{ MTS_Rise,				-0.025 },
	{ MTS_Forks,			0.011 },
	{ MTS_Shade,			0.331 },
	{ MTS_Buds,				2.0 },
	{ MTS_Turn,				60.0 },
	{ MTS_Wander,			0.026 },
	{ MTS_BudYears,			3.0 },
	{ MTS_Roots,			4.0 },
	{ MTS_LeafSize,			2.8 },
	{ MTS_Leaves,			2.0 },
	{ MTS_LeafYears,		3.0 },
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

//A dense round bush of tiny leaves, green down to the ground.
static const SGeneratorValue gasBoxShape[] =
{
	{ MTS_Growth,			1.15 },
	{ MTS_Trunk,			0.4 },
	{ MTS_Angle,			80.0 },
	{ MTS_Light,			0.1 },
	{ MTS_Rise,				0.05 },
	{ MTS_Forks,			0.4 },
	{ MTS_Thickness,		0.6 },
	{ MTS_Joint,			0.09 },
	{ MTS_Buds,				5.0 },
	{ MTS_Wander,			0.2 },
	{ MTS_Shade,			0.05 },
	{ MTS_Roots,			0.0 },
	{ MTS_Flare,			0.0 },
	{ MTS_Solid,			0.0 },
	{ MTS_Leaves,			8.0 },
	{ MTS_LeafYears,		5.0 },
	{ MTS_LeafSize,			0.55 },
	{ MTS_LeafWidth,		0.55 },
	{ MTS_LeafWidest,		0.5 },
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
	{ MTS_Leaves,			4.0 },
	{ MTS_LeafSize,			0.6 },
	{ MTS_LeafWidth,		0.5 },
	{ MTS_LeafYears,		4.0 },
	{ MTS_Flowers,			7.0 },
	{ MTS_FlowerSize,		0.55 },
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

//A bare trunk to half its height, and a loose crown of a few clumps at the ends of its branches.
static const SGeneratorValue gasPineShape[] =
{
	{ MTS_Growth,			2.1 },
	{ MTS_Trunk,			0.522 },
	{ MTS_Angle,			36.0 },
	{ MTS_Light,			0.165 },
	{ MTS_Rise,				0.138 },
	{ MTS_Forks,			0.059 },
	{ MTS_Shade,			0.426 },
	{ MTS_Buds,				5.0 },
	{ MTS_Turn,				60.0 },
	{ MTS_Wander,			0.064 },
	{ MTS_BudYears,			3.0 },
	{ MTS_Roots,			4.0 },
	{ MTS_LeafSize,			2.2 },
	{ MTS_Leaves,			2.0 },
	{ MTS_LeafYears,		3.0 },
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

//A huge trunk, and a few thick crooked limbs high on it, mostly bare.
static const SGeneratorValue gasBaobabShape[] =
{
	{ MTS_Growth,			1.34 },
	{ MTS_Trunk,			0.49 },
	{ MTS_Angle,			75.7 },
	{ MTS_Rise,				0.272 },
	{ MTS_Forks,			0.026 },
	{ MTS_Thickness,		3.6 },
	{ MTS_Thicken,			2.0 },
	{ MTS_Wander,			0.084 },
	{ MTS_Roots,			6.0 },
	{ MTS_Flare,			0.35 },
	{ MTS_Solid,			0.15 },
	{ MTS_Leaves,			3.0 },
	{ MTS_LeafYears,		1.0 },
	{ MTS_LeafSize,			1.1 },
	{ MTS_LeafWidth,		0.45 },
	{ MTS_Light,			0.341 },
	{ MTS_Buds,				2.0 },
	{ MTS_Shade,			0.505 },
	{ MTS_BudYears,			1.0 },
};

//A fir's shape on a great trunk that's wide at its foot, bare a long way up.
static const SGeneratorValue gasGiantSequoiaShape[] =
{
	{ MTS_Growth,			1.35 },
	{ MTS_Trunk,			0.65 },
	{ MTS_Angle,			53.2 },
	{ MTS_Light,			0.384 },
	{ MTS_Rise,				0.064 },
	{ MTS_Forks,			0.015 },
	{ MTS_Buds,				5.0 },
	{ MTS_Turn,				60.0 },
	{ MTS_Thickness,		4.0 },
	{ MTS_Wander,			0.048 },
	{ MTS_Roots,			8.0 },
	{ MTS_Flare,			1.0 },
	{ MTS_Shade,			0.366 },
	{ MTS_BudYears,			4.0 },
	{ MTS_Leaves,			4.0 },
	{ MTS_LeafYears,		3.0 },
	{ MTS_LeafSize,			2.4 },
	{ MTS_LeafAngle,		65.0 },
	{ MTS_LeafWidth,		0.6 },
	{ MTS_Leaflets,			5.0 },
	{ MTS_LeafFold,			10.0 },
	{ MTS_LeafCurl,			15.0 },
	{ MTS_LeafRows,			2.0 },
};

//A low dome on several crooked stems, its leaves cut into deep fingers.
static const SGeneratorValue gasJapaneseMapleShape[] =
{
	{ MTS_Growth,			1.6 },
	{ MTS_Trunk,			0.48 },
	{ MTS_Angle,			62.0 },
	{ MTS_Light,			0.25 },
	{ MTS_Rise,				0.02 },
	{ MTS_Forks,			0.12 },
	{ MTS_Thickness,		0.9 },
	{ MTS_Wander,			0.14 },
	{ MTS_Roots,			3.0 },
	{ MTS_Leaves,			4.0 },
	{ MTS_LeafYears,		3.0 },
	{ MTS_LeafSize,			1.0 },
	{ MTS_LeafWidth,		1.2 },
	{ MTS_LeafWidest,		0.45 },
	{ MTS_LeafLobes,		3.0 },
	{ MTS_LeafLobeDepth,	0.75 },
	{ MTS_LeafDroop,		0.5 },
	{ MTS_LeafRows,			4.0 },
};

//A dense egg of a crown, with leaves of five points, in autumn.
static const SGeneratorValue gasSugarMapleShape[] =
{
	{ MTS_Growth,			2.3 },
	{ MTS_Trunk,			0.535 },
	{ MTS_Angle,			46.0 },
	{ MTS_Rise,				0.07 },
	{ MTS_Forks,			0.05 },
	{ MTS_Thickness,		1.1 },
	{ MTS_Leaves,			4.0 },
	{ MTS_LeafYears,		3.0 },
	{ MTS_LeafSize,			1.0 },
	{ MTS_LeafWidth,		1.35 },
	{ MTS_LeafWidest,		0.4 },
	{ MTS_LeafLobes,		2.0 },
	{ MTS_LeafLobeDepth,	0.5 },
	{ MTS_LeafDroop,		0.6 },
	{ MTS_LeafRows,			4.0 },
};

//A thin flat crown spread over a bare trunk.
static const SGeneratorValue gasUmbrellaThornShape[] =
{
	{ MTS_Growth,			1.47 },
	{ MTS_Trunk,			0.505 },
	{ MTS_Angle,			33.0 },
	{ MTS_Light,			0.185 },
	{ MTS_Rise,				0.027 },
	{ MTS_Forks,			0.036 },
	{ MTS_Thickness,		0.9 },
	{ MTS_Shade,			0.267 },
	{ MTS_Wander,			0.149 },
	{ MTS_Leaves,			5.0 },
	{ MTS_LeafYears,		2.0 },
	{ MTS_LeafSize,			0.8 },
	{ MTS_LeafWidth,		0.5 },
	{ MTS_Leaflets,			6.0 },
	{ MTS_Buds,				3.0 },
	{ MTS_BudYears,			1.0 },
};

//Forked over and over, each time alike, so that the ends make one flat dome of sword leaves.
static const SGeneratorValue gasDragonsBloodTreeShape[] =
{
	{ MTS_Growth,			1.43 },
	{ MTS_Trunk,			0.493 },
	{ MTS_Angle,			51.7 },
	{ MTS_Light,			0.4 },
	{ MTS_Rise,				0.228 },
	{ MTS_Forks,			0.281 },
	{ MTS_Buds,				4.0 },
	{ MTS_Turn,				60.0 },
	{ MTS_Thickness,		2.2 },
	{ MTS_Shade,			0.225 },
	{ MTS_Wander,			0.058 },
	{ MTS_Leaves,			8.0 },
	{ MTS_LeafYears,		1.0 },
	{ MTS_LeafSize,			3.0 },
	{ MTS_LeafAngle,		45.0 },
	{ MTS_LeafWidth,		0.08 },
	{ MTS_LeafWidest,		0.2 },
	{ MTS_LeafCurl,			10.0 },
	{ MTS_LeafRows,			2.0 },
	{ MTS_BudYears,			3.0 },
};

//A wide open crown, violet with blossom before its leaves.
static const SGeneratorValue gasJacarandaShape[] =
{
	{ MTS_Growth,			2.1 },
	{ MTS_Trunk,			0.5 },
	{ MTS_Angle,			56.0 },
	{ MTS_Rise,				0.05 },
	{ MTS_Forks,			0.12 },
	{ MTS_Wander,			0.12 },
	{ MTS_Roots,			3.0 },
	{ MTS_Leaves,			3.0 },
	{ MTS_LeafSize,			1.1 },
	{ MTS_LeafWidth,		0.5 },
	{ MTS_LeafYears,		4.0 },
	{ MTS_Leaflets,			10.0 },
	{ MTS_Flowers,			7.0 },
	{ MTS_FlowerSize,		0.75 },
	{ MTS_Centre,			0.0 },
	{ MTS_PetalWidth,		0.75 },
	{ MTS_PetalWidest,		0.65 },
	{ MTS_PetalsOpen,		45.0 },
	{ MTS_PetalRows,		2.0 },
};

//A dark flame, its branches close up beside the trunk.
static const SGeneratorValue gasItalianCypressShape[] =
{
	{ MTS_Growth,			1.5 },
	{ MTS_Trunk,			0.61 },
	{ MTS_Angle,			70.0 },
	{ MTS_Light,			0.1 },
	{ MTS_Rise,				0.35 },
	{ MTS_Forks,			0.015 },
	{ MTS_Buds,				3.0 },
	{ MTS_Turn,				45.0 },
	{ MTS_Wander,			0.026 },
	{ MTS_Roots,			3.0 },
	{ MTS_Leaves,			6.0 },
	{ MTS_LeafYears,		5.0 },
	{ MTS_LeafSize,			1.9 },
	{ MTS_LeafAngle,		28.0 },
	{ MTS_LeafWidth,		0.4 },
	{ MTS_Leaflets,			5.0 },
	{ MTS_LeafFold,			10.0 },
	{ MTS_LeafRows,			2.0 },
	{ MTS_Shade,			0.13 },
	{ MTS_BudYears,			4.0 },
};

//A wide parasol at the top of a tall bare trunk.
static const SGeneratorValue gasStonePineShape[] =
{
	{ MTS_Growth,			1.74 },
	{ MTS_Trunk,			0.472 },
	{ MTS_Angle,			41.1 },
	{ MTS_Light,			0.246 },
	{ MTS_Rise,				0.026 },
	{ MTS_Forks,			0.005 },
	{ MTS_Thickness,		1.2 },
	{ MTS_Shade,			0.533 },
	{ MTS_Buds,				3.0 },
	{ MTS_Wander,			0.071 },
	{ MTS_BudYears,			3.0 },
	{ MTS_Leaves,			3.0 },
	{ MTS_LeafYears,		2.0 },
	{ MTS_LeafSize,			1.8 },
	{ MTS_LeafAngle,		65.0 },
	{ MTS_LeafWidth,		0.6 },
	{ MTS_Leaflets,			5.0 },
	{ MTS_LeafFold,			10.0 },
	{ MTS_LeafCurl,			15.0 },
	{ MTS_LeafRows,			2.0 },
};

//A narrow spire whose lower branches hang, with sprigs hanging from them.
static const SGeneratorValue gasNorwaySpruceShape[] =
{
	{ MTS_Growth,			1.69 },
	{ MTS_Trunk,			0.609 },
	{ MTS_Angle,			49.8 },
	{ MTS_Light,			0.066 },
	{ MTS_Rise,				-0.056 },
	{ MTS_Forks,			0.001 },
	{ MTS_Buds,				1.0 },
	{ MTS_Turn,				45.0 },
	{ MTS_Wander,			0.084 },
	{ MTS_Roots,			4.0 },
	{ MTS_Shade,			0.134 },
	{ MTS_BudYears,			5.0 },
	{ MTS_Leaves,			4.0 },
	{ MTS_LeafYears,		6.0 },
	{ MTS_LeafSize,			2.2 },
	{ MTS_LeafAngle,		65.0 },
	{ MTS_LeafWidth,		0.6 },
	{ MTS_Leaflets,			5.0 },
	{ MTS_LeafFold,			10.0 },
	{ MTS_LeafCurl,			15.0 },
	{ MTS_LeafRows,			2.0 },
	{ MTS_LeafDroop,		0.9 },
};

//A tall broad crown, dense to the ground, on smooth grey bark.
static const SGeneratorValue gasEuropeanBeechShape[] =
{
	{ MTS_Growth,			2.4 },
	{ MTS_Trunk,			0.525 },
	{ MTS_Angle,			54.0 },
	{ MTS_Rise,				0.03 },
	{ MTS_Forks,			0.05 },
	{ MTS_Thickness,		1.2 },
	{ MTS_Leaves,			5.0 },
	{ MTS_LeafYears,		4.0 },
	{ MTS_LeafSize,			0.8 },
	{ MTS_LeafAngle,		70.0 },
	{ MTS_LeafWidth,		0.65 },
	{ MTS_LeafWidest,		0.5 },
};

//A great dense dome of large leaves, with white candles standing on it.
static const SGeneratorValue gasHorseChestnutShape[] =
{
	{ MTS_Growth,			2.1 },
	{ MTS_Trunk,			0.52 },
	{ MTS_Angle,			55.0 },
	{ MTS_Rise,				0.05 },
	{ MTS_Forks,			0.04 },
	{ MTS_Thickness,		1.3 },
	{ MTS_Leaves,			4.0 },
	{ MTS_LeafYears,		3.0 },
	{ MTS_LeafSize,			1.9 },
	{ MTS_LeafWidth,		0.75 },
	{ MTS_LeafWidest,		0.65 },
	{ MTS_LeafDroop,		0.7 },
	{ MTS_Leaflets,			3.0 },
	{ MTS_Flowers,			1.0 },
	{ MTS_FlowerSize,		1.0 },
	{ MTS_Petals,			8.0 },
	{ MTS_PetalRings,		5.0 },
	{ MTS_PetalsOpen,		42.0 },
	{ MTS_InnerOpen,		3.0 },
	{ MTS_InnerSize,		1.0 },
	{ MTS_Centre,			0.0 },
	{ MTS_PetalWidth,		0.35 },
	{ MTS_PetalRows,		2.0 },
};

//A short thick twisted trunk under a loose silver crown.
static const SGeneratorValue gasOliveShape[] =
{
	{ MTS_Growth,			1.6 },
	{ MTS_Trunk,			0.48 },
	{ MTS_Angle,			58.0 },
	{ MTS_Rise,				0.03 },
	{ MTS_Forks,			0.16 },
	{ MTS_Thickness,		2.0 },
	{ MTS_Wander,			0.2 },
	{ MTS_Roots,			6.0 },
	{ MTS_Flare,			0.7 },
	{ MTS_Leaves,			6.0 },
	{ MTS_LeafYears,		3.0 },
	{ MTS_LeafSize,			0.75 },
	{ MTS_LeafWidth,		0.22 },
	{ MTS_LeafWidest,		0.5 },
};

//A low wide umbrella, scarlet over feathery leaves.
static const SGeneratorValue gasFlameTreeShape[] =
{
	{ MTS_Growth,			2.04 },
	{ MTS_Trunk,			0.468 },
	{ MTS_Angle,			34.6 },
	{ MTS_Light,			0.379 },
	{ MTS_Rise,				0.182 },
	{ MTS_Forks,			0.167 },
	{ MTS_Thickness,		1.2 },
	{ MTS_Shade,			0.127 },
	{ MTS_Wander,			0.027 },
	{ MTS_Roots,			6.0 },
	{ MTS_Flare,			0.9 },
	{ MTS_Leaves,			2.0 },
	{ MTS_LeafYears,		2.0 },
	{ MTS_LeafSize,			1.6 },
	{ MTS_LeafWidth,		0.5 },
	{ MTS_Leaflets,			9.0 },
	{ MTS_Flowers,			5.0 },
	{ MTS_FlowerSize,		0.65 },
	{ MTS_Centre,			0.0 },
	{ MTS_PetalWidth,		0.8 },
	{ MTS_PetalWidest,		0.7 },
	{ MTS_PetalRows,		2.0 },
	{ MTS_Buds,				2.0 },
	{ MTS_BudYears,			4.0 },
};

//A straight trunk with rings of ropes for branches, armoured in stiff leaves.
static const SGeneratorValue gasMonkeyPuzzleShape[] =
{
	{ MTS_Growth,			1.38 },
	{ MTS_Trunk,			0.522 },
	{ MTS_Angle,			74.7 },
	{ MTS_Light,			0.126 },
	{ MTS_Rise,				0.3 },
	{ MTS_Forks,			0.002 },
	{ MTS_Buds,				4.0 },
	{ MTS_Turn,				36.0 },
	{ MTS_Thickness,		1.8 },
	{ MTS_Wander,			0.1 },
	{ MTS_Shade,			0.185 },
	{ MTS_Leaves,			8.0 },
	{ MTS_LeafYears,		8.0 },
	{ MTS_LeafSize,			0.8 },
	{ MTS_LeafAngle,		50.0 },
	{ MTS_LeafWidth,		0.45 },
	{ MTS_LeafWidest,		0.25 },
	{ MTS_LeafPoint,		1.2 },
	{ MTS_LeafCurl,			-20.0 },
	{ MTS_LeafRows,			2.0 },
	{ MTS_BudYears,			1.0 },
};

//Smooth pale limbs in an open crown of hanging leaves.
static const SGeneratorValue gasRiverRedGumShape[] =
{
	{ MTS_Growth,			2.3 },
	{ MTS_Trunk,			0.5 },
	{ MTS_Angle,			46.0 },
	{ MTS_Rise,				0.02 },
	{ MTS_Forks,			0.1 },
	{ MTS_Thickness,		1.3 },
	{ MTS_Wander,			0.15 },
	{ MTS_Leaves,			5.0 },
	{ MTS_LeafYears,		2.0 },
	{ MTS_LeafSize,			1.1 },
	{ MTS_LeafDroop,		2.2 },
	{ MTS_LeafWidth,		0.16 },
	{ MTS_LeafWidest,		0.35 },
	{ MTS_LeafCurl,			20.0 },
};

//Several stems from low down, with large pink cups on bare twigs.
static const SGeneratorValue gasSaucerMagnoliaShape[] =
{
	{ MTS_Growth,			1.6 },
	{ MTS_Trunk,			0.48 },
	{ MTS_Angle,			50.0 },
	{ MTS_Rise,				0.08 },
	{ MTS_Forks,			0.12 },
	{ MTS_Thickness,		0.9 },
	{ MTS_Wander,			0.1 },
	{ MTS_Roots,			3.0 },
	{ MTS_Leaves,			3.0 },
	{ MTS_LeafSize,			1.2 },
	{ MTS_LeafWidth,		0.55 },
	{ MTS_LeafYears,		2.0 },
	{ MTS_Flowers,			1.0 },
	{ MTS_FlowerSize,		1.1 },
	{ MTS_Petals,			5.0 },
	{ MTS_PetalRings,		2.0 },
	{ MTS_PetalsOpen,		32.0 },
	{ MTS_InnerOpen,		12.0 },
	{ MTS_InnerSize,		0.95 },
	{ MTS_Centre,			0.15 },
	{ MTS_PetalWidth,		0.6 },
	{ MTS_PetalWidest,		0.6 },
	{ MTS_PetalFold,		25.0 },
	{ MTS_PetalCurl,		-25.0 },
};

//Wide level shelves, one over another, from a massive trunk.
static const SGeneratorValue gasCedarOfLebanonShape[] =
{
	{ MTS_Growth,			2.1 },
	{ MTS_Trunk,			0.53 },
	{ MTS_Angle,			84.0 },
	{ MTS_Light,			0.0 },
	{ MTS_Rise,				0.01 },
	{ MTS_Forks,			0.08 },
	{ MTS_Buds,				2.0 },
	{ MTS_Turn,				70.0 },
	{ MTS_Thickness,		1.6 },
	{ MTS_Shade,			0.35 },
	{ MTS_Wander,			0.05 },
	{ MTS_Roots,			6.0 },
	{ MTS_Leaves,			5.0 },
	{ MTS_LeafYears,		3.0 },
	{ MTS_LeafSize,			1.3 },
	{ MTS_LeafAngle,		80.0 },
	{ MTS_LeafWidth,		0.6 },
	{ MTS_Leaflets,			5.0 },
	{ MTS_LeafFold,			10.0 },
	{ MTS_LeafCurl,			15.0 },
	{ MTS_LeafRows,			2.0 },
};

//Slender and white, with a small gold crown of round leaves that hang.
static const SGeneratorValue gasQuakingAspenShape[] =
{
	{ MTS_Growth,			1.2 },
	{ MTS_Trunk,			0.561 },
	{ MTS_Angle,			41.1 },
	{ MTS_Rise,				0.239 },
	{ MTS_Forks,			0.051 },
	{ MTS_Thickness,		0.75 },
	{ MTS_Roots,			2.0 },
	{ MTS_Flare,			0.2 },
	{ MTS_Leaves,			5.0 },
	{ MTS_LeafYears,		3.0 },
	{ MTS_LeafSize,			0.75 },
	{ MTS_LeafDroop,		1.2 },
	{ MTS_LeafWidth,		1.0 },
	{ MTS_LeafWidest,		0.4 },
	{ MTS_LeafPoint,		0.8 },
	{ MTS_Light,			0.209 },
	{ MTS_Buds,				3.0 },
	{ MTS_Wander,			0.027 },
	{ MTS_Shade,			0.109 },
	{ MTS_BudYears,			5.0 },
};

//A few thick arms forked at odd angles, each with a ball of daggers at its end.
static const SGeneratorValue gasJoshuaTreeShape[] =
{
	{ MTS_Growth,			1.42 },
	{ MTS_Trunk,			0.543 },
	{ MTS_Angle,			29.1 },
	{ MTS_Light,			0.323 },
	{ MTS_Rise,				0.153 },
	{ MTS_Forks,			0.525 },
	{ MTS_Thickness,		3.2 },
	{ MTS_Thicken,			3.0 },
	{ MTS_Shade,			0.115 },
	{ MTS_Wander,			0.134 },
	{ MTS_Roots,			2.0 },
	{ MTS_Flare,			0.3 },
	{ MTS_Leaves,			8.0 },
	{ MTS_LeafYears,		4.0 },
	{ MTS_LeafSize,			2.0 },
	{ MTS_LeafAngle,		60.0 },
	{ MTS_LeafWidth,		0.1 },
	{ MTS_LeafWidest,		0.2 },
	{ MTS_LeafCurl,			0.0 },
	{ MTS_LeafRows,			2.0 },
	{ MTS_Buds,				2.0 },
	{ MTS_BudYears,			4.0 },
};

//A smooth stout trunk that forks and forks to a round crown of rosettes.
static const SGeneratorValue gasQuiverTreeShape[] =
{
	{ MTS_Growth,			1.45 },
	{ MTS_Trunk,			0.476 },
	{ MTS_Angle,			24.7 },
	{ MTS_Light,			0.132 },
	{ MTS_Rise,				0.08 },
	{ MTS_Forks,			0.324 },
	{ MTS_Buds,				2.0 },
	{ MTS_Turn,				90.0 },
	{ MTS_Thickness,		2.4 },
	{ MTS_Thicken,			2.2 },
	{ MTS_Shade,			0.244 },
	{ MTS_Wander,			0.056 },
	{ MTS_Roots,			3.0 },
	{ MTS_Flare,			0.8 },
	{ MTS_Leaves,			8.0 },
	{ MTS_LeafYears,		1.0 },
	{ MTS_LeafSize,			1.7 },
	{ MTS_LeafAngle,		50.0 },
	{ MTS_LeafWidth,		0.14 },
	{ MTS_LeafWidest,		0.25 },
	{ MTS_LeafCurl,			-20.0 },
	{ MTS_LeafRows,			3.0 },
	{ MTS_BudYears,			5.0 },
};

//A wide mound of long dark leaves, with a round truss at the end of every shoot.
static const SGeneratorValue gasRhododendronShape[] =
{
	{ MTS_Growth,			1.3 },
	{ MTS_Trunk,			0.42 },
	{ MTS_Angle,			72.0 },
	{ MTS_Light,			0.15 },
	{ MTS_Rise,				0.06 },
	{ MTS_Forks,			0.4 },
	{ MTS_Thickness,		0.7 },
	{ MTS_Joint,			0.09 },
	{ MTS_Buds,				3.0 },
	{ MTS_Wander,			0.18 },
	{ MTS_Shade,			0.08 },
	{ MTS_Roots,			0.0 },
	{ MTS_Flare,			0.0 },
	{ MTS_Solid,			0.0 },
	{ MTS_Leaves,			5.0 },
	{ MTS_LeafYears,		2.0 },
	{ MTS_LeafSize,			1.7 },
	{ MTS_LeafWidth,		0.32 },
	{ MTS_LeafWidest,		0.55 },
	{ MTS_LeafDroop,		0.5 },
	{ MTS_Flowers,			1.0 },
	{ MTS_FlowerSize,		1.0 },
	{ MTS_Petals,			9.0 },
	{ MTS_PetalRings,		4.0 },
	{ MTS_PetalsOpen,		95.0 },
	{ MTS_InnerOpen,		10.0 },
	{ MTS_InnerSize,		0.9 },
	{ MTS_Centre,			0.0 },
	{ MTS_PetalWidth,		0.55 },
	{ MTS_PetalWidest,		0.75 },
	{ MTS_PetalRows,		2.0 },
};

//Long arching shoots, nearly hidden by papery magenta bracts.
static const SGeneratorValue gasBougainvilleaShape[] =
{
	{ MTS_Growth,			1.6 },
	{ MTS_Trunk,			0.44 },
	{ MTS_Angle,			70.0 },
	{ MTS_Light,			0.1 },
	{ MTS_Rise,				-0.03 },
	{ MTS_Forks,			0.35 },
	{ MTS_Thickness,		0.6 },
	{ MTS_Joint,			0.09 },
	{ MTS_Buds,				2.0 },
	{ MTS_Wander,			0.2 },
	{ MTS_Shade,			0.1 },
	{ MTS_Roots,			0.0 },
	{ MTS_Flare,			0.0 },
	{ MTS_Solid,			0.0 },
	{ MTS_Leaves,			2.0 },
	{ MTS_LeafYears,		3.0 },
	{ MTS_LeafSize,			0.8 },
	{ MTS_LeafWidth,		0.7 },
	{ MTS_LeafWidest,		0.35 },
	{ MTS_Flowers,			5.0 },
	{ MTS_FlowerSize,		0.75 },
	{ MTS_Petals,			3.0 },
	{ MTS_PetalsOpen,		50.0 },
	{ MTS_Centre,			0.0 },
	{ MTS_PetalWidth,		0.9 },
	{ MTS_PetalWidest,		0.45 },
	{ MTS_PetalPoint,		0.9 },
	{ MTS_PetalRows,		2.0 },
};

//Upright stems in a tall round bush, with a long cone of blossom at each tip.
static const SGeneratorValue gasLilacShape[] =
{
	{ MTS_Growth,			1.5 },
	{ MTS_Trunk,			0.46 },
	{ MTS_Angle,			48.0 },
	{ MTS_Light,			0.15 },
	{ MTS_Rise,				0.14 },
	{ MTS_Forks,			0.35 },
	{ MTS_Thickness,		0.7 },
	{ MTS_Joint,			0.09 },
	{ MTS_Buds,				2.0 },
	{ MTS_Turn,				90.0 },
	{ MTS_Wander,			0.12 },
	{ MTS_Shade,			0.1 },
	{ MTS_Roots,			0.0 },
	{ MTS_Flare,			0.0 },
	{ MTS_Solid,			0.0 },
	{ MTS_Leaves,			3.0 },
	{ MTS_LeafYears,		3.0 },
	{ MTS_LeafSize,			1.5 },
	{ MTS_LeafWidth,		0.8 },
	{ MTS_LeafWidest,		0.3 },
	{ MTS_LeafPoint,		1.1 },
	{ MTS_Flowers,			1.0 },
	{ MTS_FlowerSize,		1.0 },
	{ MTS_Petals,			8.0 },
	{ MTS_PetalRings,		6.0 },
	{ MTS_PetalsOpen,		70.0 },
	{ MTS_InnerOpen,		4.0 },
	{ MTS_InnerSize,		1.2 },
	{ MTS_Centre,			0.0 },
	{ MTS_PetalWidth,		0.5 },
	{ MTS_PetalWidest,		0.7 },
	{ MTS_PetalRows,		2.0 },
	{ MTS_PetalPoint,		0.5 },
};

//A dense spiny mound, yellow all over.
static const SGeneratorValue gasGorseShape[] =
{
	{ MTS_Growth,			1.3 },
	{ MTS_Trunk,			0.42 },
	{ MTS_Angle,			62.0 },
	{ MTS_Light,			0.1 },
	{ MTS_Rise,				0.08 },
	{ MTS_Forks,			0.4 },
	{ MTS_Thickness,		0.6 },
	{ MTS_Joint,			0.07 },
	{ MTS_Buds,				4.0 },
	{ MTS_Wander,			0.16 },
	{ MTS_Shade,			0.05 },
	{ MTS_Roots,			0.0 },
	{ MTS_Flare,			0.0 },
	{ MTS_Solid,			0.0 },
	{ MTS_Leaves,			5.0 },
	{ MTS_LeafYears,		2.0 },
	{ MTS_LeafSize,			1.1 },
	{ MTS_LeafAngle,		50.0 },
	{ MTS_LeafWidth,		0.08 },
	{ MTS_LeafWidest,		0.2 },
	{ MTS_LeafRows,			2.0 },
	{ MTS_Flowers,			5.0 },
	{ MTS_FlowerSize,		0.45 },
	{ MTS_Petals,			4.0 },
	{ MTS_PetalsOpen,		45.0 },
	{ MTS_Centre,			0.0 },
	{ MTS_PetalWidth,		0.8 },
	{ MTS_PetalRows,		2.0 },
};

//A leafy bush with a few great flowers, open flat.
static const SGeneratorValue gasHibiscusShape[] =
{
	{ MTS_Growth,			1.4 },
	{ MTS_Trunk,			0.44 },
	{ MTS_Angle,			58.0 },
	{ MTS_Light,			0.12 },
	{ MTS_Rise,				0.1 },
	{ MTS_Forks,			0.35 },
	{ MTS_Thickness,		0.7 },
	{ MTS_Joint,			0.09 },
	{ MTS_Buds,				2.0 },
	{ MTS_Wander,			0.15 },
	{ MTS_Shade,			0.07 },
	{ MTS_Roots,			0.0 },
	{ MTS_Flare,			0.0 },
	{ MTS_Solid,			0.0 },
	{ MTS_Leaves,			4.0 },
	{ MTS_LeafYears,		3.0 },
	{ MTS_LeafSize,			1.35 },
	{ MTS_LeafWidth,		0.7 },
	{ MTS_LeafWidest,		0.35 },
	{ MTS_LeafPoint,		1.1 },
	{ MTS_LeafLobes,		5.0 },
	{ MTS_LeafLobeDepth,	0.15 },
	{ MTS_Flowers,			1.0 },
	{ MTS_FlowerSize,		0.75 },
	{ MTS_Petals,			5.0 },
	{ MTS_PetalsOpen,		68.0 },
	{ MTS_Centre,			0.16 },
	{ MTS_PetalWidth,		0.95 },
	{ MTS_PetalWidest,		0.7 },
	{ MTS_PetalCurl,		30.0 },
};

//A smooth pale trunk under a round crown of light green, its branches going up and out.
static const SGeneratorValue gasWhiteStinkwoodShape[] =
{
	{ MTS_Growth,			2.2 },
	{ MTS_Trunk,			0.525 },
	{ MTS_Angle,			48.0 },
	{ MTS_Rise,				0.04 },
	{ MTS_Forks,			0.08 },
	{ MTS_Thickness,		1.2 },
	{ MTS_Wander,			0.12 },
	{ MTS_Leaves,			5.0 },
	{ MTS_LeafYears,		3.0 },
	{ MTS_LeafSize,			0.8 },
	{ MTS_LeafDroop,		0.7 },
	{ MTS_LeafWidth,		0.5 },
	{ MTS_LeafWidest,		0.35 },
	{ MTS_LeafPoint,		1.3 },
};

//A wide dense dome of dark glossy leaves, low on a short grey trunk.
static const SGeneratorValue gasChineseHackberryShape[] =
{
	{ MTS_Growth,			2.3 },
	{ MTS_Trunk,			0.5 },
	{ MTS_Angle,			60.0 },
	{ MTS_Rise,				0.03 },
	{ MTS_Forks,			0.12 },
	{ MTS_Thickness,		1.3 },
	{ MTS_Wander,			0.13 },
	{ MTS_Leaves,			5.0 },
	{ MTS_LeafYears,		4.0 },
	{ MTS_LeafSize,			0.8 },
	{ MTS_LeafWidth,		0.6 },
	{ MTS_LeafWidest,		0.4 },
	{ MTS_LeafPoint,		1.1 },
};

//Crooked and dark, with an uneven crown of long feathery leaves that droop.
static const SGeneratorValue gasCommonHookThornShape[] =
{
	{ MTS_Growth,			1.9 },
	{ MTS_Trunk,			0.5 },
	{ MTS_Angle,			50.0 },
	{ MTS_Rise,				0.03 },
	{ MTS_Forks,			0.16 },
	{ MTS_Thickness,		1.1 },
	{ MTS_Wander,			0.24 },
	{ MTS_Leaves,			6.0 },
	{ MTS_LeafYears,		3.0 },
	{ MTS_LeafSize,			1.5 },
	{ MTS_LeafDroop,		1.6 },
	{ MTS_LeafWidth,		0.4 },
	{ MTS_Leaflets,			9.0 },
	{ MTS_LeafRows,			3.0 },
};

//A round weeping crown of fine olive green, wider than its short dark trunk is high.
static const SGeneratorValue gasKareeShape[] =
{
	{ MTS_Growth,			2.0 },
	{ MTS_Trunk,			0.48 },
	{ MTS_Angle,			58.0 },
	{ MTS_Rise,				-0.01 },
	{ MTS_Forks,			0.12 },
	{ MTS_Thickness,		1.3 },
	{ MTS_Wander,			0.18 },
	{ MTS_Leaves,			3.0 },
	{ MTS_LeafYears,		4.0 },
	{ MTS_LeafSize,			1.9 },
	{ MTS_LeafAngle,		40.0 },
	{ MTS_LeafDroop,		2.6 },
	{ MTS_LeafWidth,		0.4 },
	{ MTS_LeafWidest,		0.4 },
	{ MTS_Leaflets,			4.0 },
	{ MTS_LeafRows,			4.0 },
};

//A tall straight column of long soft needles, in tufts that hang at the ends of short branches.
static const SGeneratorValue gasCanaryIslandPineShape[] =
{
	{ MTS_Growth,			1.55 },
	{ MTS_Trunk,			0.6 },
	{ MTS_Angle,			62.0 },
	{ MTS_Light,			0.15 },
	{ MTS_Rise,				0.1 },
	{ MTS_Forks,			0.01 },
	{ MTS_Thickness,		1.1 },
	{ MTS_Shade,			0.33 },
	{ MTS_Buds,				4.0 },
	{ MTS_Turn,				60.0 },
	{ MTS_Wander,			0.05 },
	{ MTS_BudYears,			4.0 },
	{ MTS_Roots,			4.0 },
	{ MTS_Leaves,			4.0 },
	{ MTS_LeafYears,		2.0 },
	{ MTS_LeafSize,			2.6 },
	{ MTS_LeafAngle,		50.0 },
	{ MTS_LeafDroop,		0.8 },
	{ MTS_LeafWidth,		0.55 },
	{ MTS_Leaflets,			7.0 },
	{ MTS_LeafFold,			10.0 },
	{ MTS_LeafCurl,			30.0 },
	{ MTS_LeafRows,			2.0 },
};

//A close round head of dark narrow leaves, grey beneath, on a rough crooked trunk.
static const SGeneratorValue gasWildOliveShape[] =
{
	{ MTS_Growth,			1.8 },
	{ MTS_Trunk,			0.47 },
	{ MTS_Angle,			60.0 },
	{ MTS_Rise,				0.03 },
	{ MTS_Forks,			0.18 },
	{ MTS_Thickness,		1.6 },
	{ MTS_Wander,			0.18 },
	{ MTS_Roots,			5.0 },
	{ MTS_Flare,			0.6 },
	{ MTS_Leaves,			8.0 },
	{ MTS_LeafYears,		5.0 },
	{ MTS_LeafSize,			0.95 },
	{ MTS_LeafWidth,		0.26 },
	{ MTS_LeafWidest,		0.5 },
};

//Thick dark limbs that go up steeply into a dense crown of feathery deep green.
static const SGeneratorValue gasAnkleThornShape[] =
{
	{ MTS_Growth,			2.1 },
	{ MTS_Trunk,			0.52 },
	{ MTS_Angle,			46.0 },
	{ MTS_Rise,				0.07 },
	{ MTS_Forks,			0.1 },
	{ MTS_Thickness,		1.8 },
	{ MTS_Wander,			0.13 },
	{ MTS_Leaves,			6.0 },
	{ MTS_LeafYears,		3.0 },
	{ MTS_LeafSize,			1.2 },
	{ MTS_LeafWidth,		0.5 },
	{ MTS_Leaflets,			7.0 },
	{ MTS_LeafRows,			2.0 },
};

//A tall trunk as black as iron, and a loose crown of narrow grey-blue leaves that hang.
static const SGeneratorValue gasRedIronbarkShape[] =
{
	{ MTS_Growth,			2.2 },
	{ MTS_Trunk,			0.55 },
	{ MTS_Angle,			40.0 },
	{ MTS_Rise,				0.05 },
	{ MTS_Forks,			0.08 },
	{ MTS_Thickness,		1.3 },
	{ MTS_Wander,			0.13 },
	{ MTS_Leaves,			6.0 },
	{ MTS_LeafYears,		3.0 },
	{ MTS_LeafSize,			1.1 },
	{ MTS_LeafDroop,		2.2 },
	{ MTS_LeafWidth,		0.18 },
	{ MTS_LeafWidest,		0.35 },
	{ MTS_LeafCurl,			20.0 },
};

//A straight stout grey-green trunk and a tall crown of large lobed leaves, with pink bells among them.
static const SGeneratorValue gasPinkFlameTreeShape[] =
{
	{ MTS_Growth,			1.9 },
	{ MTS_Trunk,			0.58 },
	{ MTS_Angle,			52.0 },
	{ MTS_Rise,				0.06 },
	{ MTS_Forks,			0.03 },
	{ MTS_Thickness,		1.6 },
	{ MTS_Wander,			0.07 },
	{ MTS_Roots,			5.0 },
	{ MTS_Flare,			0.6 },
	{ MTS_Leaves,			4.0 },
	{ MTS_LeafYears,		2.0 },
	{ MTS_LeafSize,			1.5 },
	{ MTS_LeafDroop,		0.7 },
	{ MTS_LeafWidth,		1.2 },
	{ MTS_LeafWidest,		0.45 },
	{ MTS_LeafLobes,		2.0 },
	{ MTS_LeafLobeDepth,	0.45 },
	{ MTS_LeafRows,			4.0 },
	{ MTS_Flowers,			3.0 },
	{ MTS_FlowerSize,		1.1 },
	{ MTS_Petals,			5.0 },
	{ MTS_PetalsOpen,		40.0 },
	{ MTS_Centre,			0.0 },
	{ MTS_PetalWidth,		0.6 },
	{ MTS_PetalRows,		2.0 },
};

//Broad and low branched, often leaning, its leaves just starting to turn.
static const SGeneratorValue gasRiverBushwillowShape[] =
{
	{ MTS_Growth,			2.2 },
	{ MTS_Trunk,			0.49 },
	{ MTS_Angle,			58.0 },
	{ MTS_Rise,				0.01 },
	{ MTS_Forks,			0.14 },
	{ MTS_Thickness,		1.4 },
	{ MTS_Wander,			0.17 },
	{ MTS_Leaves,			5.0 },
	{ MTS_LeafYears,		4.0 },
	{ MTS_LeafSize,			0.95 },
	{ MTS_LeafDroop,		0.9 },
	{ MTS_LeafWidth,		0.45 },
	{ MTS_LeafWidest,		0.45 },
	{ MTS_LeafPoint,		1.2 },
};

//A tall spire of fine grey-green twigs that droop like hair.
static const SGeneratorValue gasRiverOakShape[] =
{
	{ MTS_Growth,			1.9 },
	{ MTS_Trunk,			0.585 },
	{ MTS_Angle,			50.0 },
	{ MTS_Light,			0.1 },
	{ MTS_Rise,				0.08 },
	{ MTS_Forks,			0.03 },
	{ MTS_Thickness,		1.1 },
	{ MTS_Shade,			0.24 },
	{ MTS_Buds,				2.0 },
	{ MTS_Wander,			0.07 },
	{ MTS_Leaves,			3.0 },
	{ MTS_LeafYears,		4.0 },
	{ MTS_LeafSize,			2.4 },
	{ MTS_LeafAngle,		40.0 },
	{ MTS_LeafDroop,		1.8 },
	{ MTS_LeafWidth,		0.35 },
	{ MTS_LeafWidest,		0.5 },
	{ MTS_Leaflets,			9.0 },
	{ MTS_LeafFold,			10.0 },
	{ MTS_LeafRows,			2.0 },
};

//A rounded open crown of fine leaves over dark bark, gold with balls of blossom.
static const SGeneratorValue gasSweetThornShape[] =
{
	{ MTS_Growth,			1.9 },
	{ MTS_Trunk,			0.49 },
	{ MTS_Angle,			54.0 },
	{ MTS_Rise,				0.03 },
	{ MTS_Forks,			0.13 },
	{ MTS_Thickness,		1.1 },
	{ MTS_Wander,			0.17 },
	{ MTS_Leaves,			6.0 },
	{ MTS_LeafYears,		3.0 },
	{ MTS_LeafSize,			1.1 },
	{ MTS_LeafWidth,		0.5 },
	{ MTS_Leaflets,			7.0 },
	{ MTS_LeafRows,			2.0 },
	{ MTS_Flowers,			1.0 },
	{ MTS_FlowerSize,		0.34 },
	{ MTS_Petals,			9.0 },
	{ MTS_PetalRings,		3.0 },
	{ MTS_PetalsOpen,		88.0 },
	{ MTS_InnerOpen,		10.0 },
	{ MTS_InnerSize,		1.0 },
	{ MTS_Centre,			0.3 },
	{ MTS_PetalWidth,		0.35 },
	{ MTS_PetalRows,		2.0 },
};

//A straight leader in a broad cone: high branches go up, middle ones out and low ones down.
static const SGeneratorValue gasPinOakShape[] =
{
	{ MTS_Growth,			1.9 },
	{ MTS_Trunk,			0.565 },
	{ MTS_Angle,			68.0 },
	{ MTS_Light,			0.1 },
	{ MTS_Rise,				0.0 },
	{ MTS_Forks,			0.03 },
	{ MTS_Thickness,		1.1 },
	{ MTS_Wander,			0.08 },
	{ MTS_Leaves,			4.0 },
	{ MTS_LeafYears,		3.0 },
	{ MTS_LeafSize,			1.0 },
	{ MTS_LeafWidth,		0.8 },
	{ MTS_LeafWidest,		0.5 },
	{ MTS_LeafLobes,		3.0 },
	{ MTS_LeafLobeDepth,	0.7 },
	{ MTS_LeafRows,			4.0 },
};

//Smooth trunk and limbs of powdery yellow-green, seen all the way up through a thin open crown.
static const SGeneratorValue gasFeverTreeShape[] =
{
	{ MTS_Growth,			2.0 },
	{ MTS_Trunk,			0.505 },
	{ MTS_Angle,			46.0 },
	{ MTS_Rise,				0.04 },
	{ MTS_Forks,			0.12 },
	{ MTS_Thickness,		1.1 },
	{ MTS_Wander,			0.12 },
	{ MTS_Leaves,			4.0 },
	{ MTS_LeafYears,		3.0 },
	{ MTS_LeafSize,			0.95 },
	{ MTS_LeafWidth,		0.5 },
	{ MTS_Leaflets,			7.0 },
	{ MTS_LeafRows,			2.0 },
};

//A dense round evergreen head of glossy leaves, with cream plumes at the tips.
static const SGeneratorValue gasGlossyPrivetShape[] =
{
	{ MTS_Growth,			1.8 },
	{ MTS_Trunk,			0.48 },
	{ MTS_Angle,			56.0 },
	{ MTS_Rise,				0.06 },
	{ MTS_Forks,			0.22 },
	{ MTS_Thickness,		1.0 },
	{ MTS_Wander,			0.12 },
	{ MTS_Leaves,			6.0 },
	{ MTS_LeafYears,		4.0 },
	{ MTS_LeafSize,			1.2 },
	{ MTS_LeafWidth,		0.5 },
	{ MTS_LeafWidest,		0.35 },
	{ MTS_LeafPoint,		1.1 },
	{ MTS_Flowers,			1.0 },
	{ MTS_FlowerSize,		0.6 },
	{ MTS_Petals,			8.0 },
	{ MTS_PetalRings,		6.0 },
	{ MTS_PetalsOpen,		60.0 },
	{ MTS_InnerOpen,		4.0 },
	{ MTS_InnerSize,		1.1 },
	{ MTS_Centre,			0.0 },
	{ MTS_PetalWidth,		0.45 },
	{ MTS_PetalPoint,		0.5 },
	{ MTS_PetalRows,		2.0 },
};

//A tall bush, leafy to the ground, of large glossy leaves that hang a little.
static const SGeneratorValue gasSweetViburnumShape[] =
{
	{ MTS_Growth,			1.5 },
	{ MTS_Trunk,			0.45 },
	{ MTS_Angle,			54.0 },
	{ MTS_Light,			0.12 },
	{ MTS_Rise,				0.1 },
	{ MTS_Forks,			0.35 },
	{ MTS_Thickness,		0.7 },
	{ MTS_Joint,			0.09 },
	{ MTS_Shade,			0.07 },
	{ MTS_Buds,				3.0 },
	{ MTS_Wander,			0.13 },
	{ MTS_Roots,			0.0 },
	{ MTS_Flare,			0.0 },
	{ MTS_Solid,			0.0 },
	{ MTS_Leaves,			5.0 },
	{ MTS_LeafYears,		4.0 },
	{ MTS_LeafSize,			1.5 },
	{ MTS_LeafDroop,		0.6 },
	{ MTS_LeafWidth,		0.45 },
	{ MTS_LeafWidest,		0.5 },
};

//A close dark column of small glossy leaves, coppery where they are new.
static const SGeneratorValue gasMagentaLillyPillyShape[] =
{
	{ MTS_Growth,			1.5 },
	{ MTS_Trunk,			0.56 },
	{ MTS_Angle,			52.0 },
	{ MTS_Light,			0.05 },
	{ MTS_Rise,				0.16 },
	{ MTS_Forks,			0.1 },
	{ MTS_Thickness,		0.7 },
	{ MTS_Joint,			0.09 },
	{ MTS_Shade,			0.05 },
	{ MTS_Buds,				3.0 },
	{ MTS_Wander,			0.1 },
	{ MTS_Roots,			0.0 },
	{ MTS_Flare,			0.0 },
	{ MTS_Solid,			0.0 },
	{ MTS_Leaves,			6.0 },
	{ MTS_LeafYears,		8.0 },
	{ MTS_LeafSize,			0.95 },
	{ MTS_LeafWidth,		0.38 },
	{ MTS_LeafWidest,		0.5 },
};

//A dense dark cone on many stems, of stiff leaves with wavy edges.
static const SGeneratorValue gasBayLaurelShape[] =
{
	{ MTS_Growth,			1.5 },
	{ MTS_Trunk,			0.55 },
	{ MTS_Angle,			58.0 },
	{ MTS_Light,			0.08 },
	{ MTS_Rise,				0.13 },
	{ MTS_Forks,			0.16 },
	{ MTS_Thickness,		0.7 },
	{ MTS_Joint,			0.09 },
	{ MTS_Shade,			0.05 },
	{ MTS_Buds,				2.0 },
	{ MTS_Wander,			0.12 },
	{ MTS_Roots,			0.0 },
	{ MTS_Flare,			0.0 },
	{ MTS_Solid,			0.0 },
	{ MTS_Leaves,			5.0 },
	{ MTS_LeafYears,		8.0 },
	{ MTS_LeafSize,			1.05 },
	{ MTS_LeafAngle,		50.0 },
	{ MTS_LeafWidth,		0.35 },
	{ MTS_LeafWidest,		0.5 },
	{ MTS_LeafPoint,		1.1 },
};


static const SGeneratorValue gasJapaneseBarberryShape[] =
{
	{ MTS_Growth,			1.3 },
	{ MTS_Trunk,			0.34 },
	{ MTS_Angle,			78.0 },
	{ MTS_Light,			0.1 },
	{ MTS_Rise,				0.0 },
	{ MTS_Forks,			0.4 },
	{ MTS_Thickness,		0.5 },
	{ MTS_Joint,			0.08 },
	{ MTS_Buds,				6.0 },
	{ MTS_Wander,			0.18 },
	{ MTS_Shade,			0.05 },
	{ MTS_Roots,			0.0 },
	{ MTS_Flare,			0.0 },
	{ MTS_Solid,			0.0 },
	{ MTS_Leaves,			8.0 },
	{ MTS_LeafYears,		6.0 },
	{ MTS_LeafSize,			0.4 },
	{ MTS_LeafWidth,		0.55 },
	{ MTS_LeafWidest,		0.72 },
	{ MTS_LeafPoint,		0.4 },
	{ MTS_LeafFold,			10.0 },
	{ MTS_LeafCurl,			15.0 },
	{ MTS_LeafRows,			4.0 },
};


static const SGeneratorValue gasNumNumShape[] =
{
	{ MTS_Growth,			1.35 },
	{ MTS_Trunk,			0.42 },
	{ MTS_Angle,			74.0 },
	{ MTS_Light,			0.12 },
	{ MTS_Rise,				0.05 },
	{ MTS_Forks,			0.45 },
	{ MTS_Thickness,		0.7 },
	{ MTS_Joint,			0.09 },
	{ MTS_Buds,				3.0 },
	{ MTS_Wander,			0.16 },
	{ MTS_Shade,			0.06 },
	{ MTS_Roots,			0.0 },
	{ MTS_Flare,			0.0 },
	{ MTS_Solid,			0.0 },
	{ MTS_Leaves,			6.0 },
	{ MTS_LeafYears,		4.0 },
	{ MTS_LeafSize,			0.75 },
	{ MTS_LeafWidth,		0.72 },
	{ MTS_LeafWidest,		0.42 },
	{ MTS_LeafPoint,		0.45 },
	{ MTS_LeafFold,			8.0 },
	{ MTS_LeafCurl,			12.0 },
	{ MTS_LeafRows,			4.0 },
	{ MTS_Flowers,			1.0 },
	{ MTS_FlowerSize,		0.6 },
	{ MTS_Petals,			5.0 },
	{ MTS_PetalsOpen,		82.0 },
	{ MTS_Centre,			0.06 },
	{ MTS_PetalWidth,		0.42 },
	{ MTS_PetalWidest,		0.55 },
	{ MTS_PetalPoint,		0.45 },
	{ MTS_PetalFold,		4.0 },
	{ MTS_PetalCurl,		8.0 },
	{ MTS_PetalRows,		3.0 },
};


static const SGeneratorValue gasCapePlumbagoShape[] =
{
	{ MTS_Growth,			1.6 },
	{ MTS_Trunk,			0.42 },
	{ MTS_Angle,			68.0 },
	{ MTS_Light,			0.1 },
	{ MTS_Rise,				-0.02 },
	{ MTS_Forks,			0.35 },
	{ MTS_Thickness,		0.5 },
	{ MTS_Joint,			0.09 },
	{ MTS_Buds,				3.0 },
	{ MTS_Wander,			0.18 },
	{ MTS_Shade,			0.07 },
	{ MTS_Roots,			0.0 },
	{ MTS_Flare,			0.0 },
	{ MTS_Solid,			0.0 },
	{ MTS_Leaves,			5.0 },
	{ MTS_LeafYears,		3.0 },
	{ MTS_LeafSize,			0.85 },
	{ MTS_LeafWidth,		0.38 },
	{ MTS_LeafWidest,		0.65 },
	{ MTS_LeafPoint,		0.6 },
	{ MTS_LeafFold,			12.0 },
	{ MTS_LeafCurl,			20.0 },
	{ MTS_LeafRows,			3.0 },
	{ MTS_Flowers,			6.0 },
	{ MTS_FlowerSize,		0.45 },
	{ MTS_Petals,			5.0 },
	{ MTS_PetalsOpen,		84.0 },
	{ MTS_Centre,			0.0 },
	{ MTS_PetalWidth,		0.8 },
	{ MTS_PetalWidest,		0.75 },
	{ MTS_PetalPoint,		0.4 },
	{ MTS_PetalFold,		4.0 },
	{ MTS_PetalCurl,		6.0 },
	{ MTS_PetalRows,		3.0 },
};


static const SPlantFlower gsCherryFlower = { { { 242, 200, 212 }, { 226, 150, 176 }, 0.2f }, { { 214, 170, 90 }, { 150, 70, 80 }, { 0.2f, 0.2f, 0.2f }, 0.04f, 0.0f, 0.03f, 0.0f } };
static const SPlantFlower gsJacarandaFlower = { { { 138, 108, 196 }, { 110, 80, 170 }, 0.3f }, { { 214, 170, 90 }, { 150, 70, 80 }, { 0.2f, 0.2f, 0.2f }, 0.04f, 0.0f, 0.03f, 0.0f } };
static const SPlantFlower gsHorseChestnutFlower = { { { 244, 238, 222 }, { 232, 196, 180 }, 0.15f }, { { 214, 170, 90 }, { 150, 70, 80 }, { 0.2f, 0.2f, 0.2f }, 0.04f, 0.0f, 0.03f, 0.0f } };
static const SPlantFlower gsFlameTreeFlower = { { { 222, 54, 24 }, { 240, 120, 50 }, 0.25f }, { { 214, 170, 90 }, { 150, 70, 80 }, { 0.2f, 0.2f, 0.2f }, 0.04f, 0.0f, 0.03f, 0.0f } };
static const SPlantFlower gsSaucerMagnoliaFlower = { { { 238, 196, 212 }, { 196, 92, 136 }, 0.45f }, { { 150, 160, 80 }, { 110, 70, 60 }, { 0.2f, 0.2f, 0.2f }, 0.04f, 0.0f, 0.03f, 0.0f } };
static const SPlantFlower gsRhododendronFlower = { { { 178, 104, 186 }, { 140, 64, 150 }, 0.3f }, { { 214, 170, 90 }, { 150, 70, 80 }, { 0.2f, 0.2f, 0.2f }, 0.04f, 0.0f, 0.03f, 0.0f } };
static const SPlantFlower gsBougainvilleaFlower = { { { 204, 34, 128 }, { 226, 96, 160 }, 0.3f }, { { 214, 170, 90 }, { 150, 70, 80 }, { 0.2f, 0.2f, 0.2f }, 0.04f, 0.0f, 0.03f, 0.0f } };
static const SPlantFlower gsLilacFlower = { { { 176, 148, 206 }, { 146, 108, 182 }, 0.3f }, { { 214, 170, 90 }, { 150, 70, 80 }, { 0.2f, 0.2f, 0.2f }, 0.04f, 0.0f, 0.03f, 0.0f } };
static const SPlantFlower gsGorseFlower = { { { 244, 196, 22 }, { 232, 164, 16 }, 0.2f }, { { 214, 170, 90 }, { 150, 70, 80 }, { 0.2f, 0.2f, 0.2f }, 0.04f, 0.0f, 0.03f, 0.0f } };
static const SPlantFlower gsHibiscusFlower = { { { 214, 28, 48 }, { 168, 14, 40 }, 0.35f }, { { 240, 200, 80 }, { 214, 60, 50 }, { 0.2f, 0.2f, 0.2f }, 0.04f, 0.0f, 0.03f, 0.0f } };
static const SPlantFlower gsPinkFlameTreeFlower = { { { 222, 120, 140 }, { 196, 84, 112 }, 0.25f }, { { 214, 170, 90 }, { 150, 70, 80 }, { 0.2f, 0.2f, 0.2f }, 0.04f, 0.0f, 0.03f, 0.0f } };
static const SPlantFlower gsSweetThornFlower = { { { 246, 204, 40 }, { 232, 172, 24 }, 0.25f }, { { 236, 186, 40 }, { 206, 150, 30 }, { 0.2f, 0.2f, 0.2f }, 0.04f, 0.0f, 0.03f, 0.0f } };
static const SPlantFlower gsGlossyPrivetFlower = { { { 238, 234, 206 }, { 214, 210, 170 }, 0.25f }, { { 214, 170, 90 }, { 150, 70, 80 }, { 0.2f, 0.2f, 0.2f }, 0.04f, 0.0f, 0.03f, 0.0f } };
static const SPlantFlower gsNumNumFlower = { { { 250, 250, 246 }, { 236, 236, 226 }, 0.1f }, { { 236, 226, 170 }, { 200, 190, 130 }, { 0.2f, 0.2f, 0.2f }, 0.04f, 0.0f, 0.03f, 0.0f } };
static const SPlantFlower gsCapePlumbagoFlower = { { { 172, 190, 230 }, { 204, 214, 240 }, 0.25f }, { { 214, 170, 90 }, { 150, 70, 80 }, { 0.2f, 0.2f, 0.2f }, 0.04f, 0.0f, 0.03f, 0.0f } };


static const SPlantHabitat gsOakHabitat = { "Most of Europe and western Asia", "Temperate", "Deep heavy lowland soil, seldom thin chalk" };
static const SPlantHabitat gsBirchHabitat = { "Europe and temperate Asia, and high ground in Morocco", "Cool, in full light", "Dry sandy or acid soil, often the first tree on bare or burnt land" };
static const SPlantHabitat gsFirHabitat = { "Mountains of central and southern Europe", "Cold and humid, with 1000 mm of rain or more", "Mountain slopes, mainly at 500 to 1700 m" };
static const SPlantHabitat gsWillowHabitat = { "Northern China, Korea, Mongolia, Japan and Siberia", "Temperate, and dry where it is wild", "Planted for thousands of years, most often beside water" };
static const SPlantHabitat gsBoxHabitat = { "Western and southern Europe, north-west Africa and south-west Asia", "Temperate to Mediterranean, in shade or sun", "Chalk and limestone slopes" };
static const SPlantHabitat gsCherryHabitat = { "China, Korea and Japan", "Temperate, in full sun", "Moist soil that drains well" };
static const SPlantHabitat gsPlaneHabitat = { "A hybrid of cities, of an American plane and an oriental one", "Temperate, in full sun", "Any deep soil, even one packed hard under a street" };
static const SPlantHabitat gsPoplarHabitat = { "Europe, south-west and central Asia and north-west Africa", "Temperate, in full light", "Wet ground on the flood plains of rivers" };
static const SPlantHabitat gsPineHabitat = { "Europe and northern Asia, from Scotland to eastern Siberia", "Cool to subarctic, in full light", "Poor sandy soil, rock and peat bogs" };
static const SPlantHabitat gsGinkgoHabitat = { "China", "Temperate, in full sun", "Moist soil that drains well, often by streams" };
static const SPlantHabitat gsBaobabHabitat = { "Africa south of the Sahara, and southern Arabia", "Hot and dry, with a rainy season", "Savanna and scrub" };
static const SPlantHabitat gsGiantSequoiaHabitat = { "Western slopes of the Sierra Nevada, California", "Dry summers and snowy winters, at about 1400 to 2150 m", "Deep moist soil that drains well, in groves" };
static const SPlantHabitat gsJapaneseMapleHabitat = { "Japan, Korea, China and the far east of Russia", "Temperate, in part shade under taller trees", "Soil that drains well" };
static const SPlantHabitat gsSugarMapleHabitat = { "Eastern Canada and the eastern United States", "Cool, with a hard frost each winter", "Hardwood forest, on any soil but sand, desert and swamp" };
static const SPlantHabitat gsUmbrellaThornHabitat = { "Most of Africa, and the Middle East", "0 to 50 C, with 100 to 1000 mm of rain", "Savanna and the Sahel, on sandy, stony or alkaline soil" };
static const SPlantHabitat gsDragonsBloodTreeHabitat = { "The Socotra archipelago, Yemen", "Arid, high on the islands", "Dry mountains where few other trees can live" };
static const SPlantHabitat gsJacarandaHabitat = { "Bolivia, southern Brazil, Paraguay, Uruguay and northern Argentina", "Subtropical, in full sun", "Dry woodland, savanna and Andean valleys, to 2600 m" };
static const SPlantHabitat gsItalianCypressHabitat = { "Eastern Mediterranean and Iran", "Hot dry summers and mild rainy winters", "Acid or alkaline soil, and it bears drought" };
static const SPlantHabitat gsStonePineHabitat = { "Spain and Portugal, and perhaps more of the Mediterranean", "Hot dry summers and mild wet winters", "Sandy soil, often near the coast" };
static const SPlantHabitat gsNorwaySpruceHabitat = { "Northern, central and eastern Europe", "Cool temperate to boreal", "Moist acid soil, to high in the mountains" };
static const SPlantHabitat gsEuropeanBeechHabitat = { "Most of Europe, from Sweden to Sicily", "Humid, and in the south only on mountains", "Soil that drains well, chalk or lightly acid" };
static const SPlantHabitat gsHorseChestnutHabitat = { "The Balkans", "Temperate", "Mixed forest on mountains, and parks and avenues everywhere else" };
static const SPlantHabitat gsOliveHabitat = { "The Mediterranean, and farmed there for thousands of years", "Hot dry summers and mild wet winters", "Poor stony soil, and limestone" };
static const SPlantHabitat gsFlameTreeHabitat = { "Madagascar", "Tropical, with a dry season", "Dry forest that loses its leaves" };
static const SPlantHabitat gsMonkeyPuzzleHabitat = { "The southern Andes of Chile and Argentina, and the coast range of Chile", "Cool and wet, with snow in winter", "Volcanic soil that drains well, mostly at 1000 to 1700 m" };
static const SPlantHabitat gsRiverRedGumHabitat = { "Australia", "Hot and often arid", "River banks and flood plains, where there is water under the ground" };
static const SPlantHabitat gsSaucerMagnoliaHabitat = { "A garden hybrid of two Chinese magnolias, first raised in France", "Temperate, sheltered from late frost", "Moist soil, even with some lime" };
static const SPlantHabitat gsCedarOfLebanonHabitat = { "Mountains of Lebanon, western Syria and southern Turkey", "Dry summers and snowy winters", "Rocky limestone slopes and ridges that drain well" };
static const SPlantHabitat gsQuakingAspenHabitat = { "North America, from Alaska to Mexico", "Cool, and high up in the south", "Soil that drains well, often in groves from one root" };
static const SPlantHabitat gsJoshuaTreeHabitat = { "South-western United States and north-western Mexico", "Desert", "Mostly the Mojave Desert, at 400 to 1800 m" };
static const SPlantHabitat gsQuiverTreeHabitat = { "The Northern Cape of South Africa, and southern Namibia", "Desert, with a little rain in winter", "Rocky ground and coarse sand" };
static const SPlantHabitat gsRhododendronHabitat = { "Spain, Portugal and the Caucasus", "Mild and moist, in shade", "Acid soil, in woods and on moors" };
static const SPlantHabitat gsBougainvilleaHabitat = { "Brazil", "Tropical to subtropical, without frost, in full sun", "Soil that drains well, and it bears drought" };
static const SPlantHabitat gsLilacHabitat = { "The southern Balkans", "Temperate, in full sun", "Rocky hills, on neutral or limy soil" };
static const SPlantHabitat gsGorseHabitat = { "Western Europe", "Mild and moist, in full sun", "Heath and coast, on poor sandy acid soil" };
static const SPlantHabitat gsHibiscusHabitat = { "Only gardens, a hybrid that Polynesians made in the Pacific", "Tropical to subtropical, without frost", "Moist soil that drains well" };
static const SPlantHabitat gsWhiteStinkwoodHabitat = { "Large parts of Africa south of the Sahara, and Yemen", "Wet forest to dry open country, leafless in winter where there is frost", "Forest, savanna and mountain gorges" };
static const SPlantHabitat gsChineseHackberryHabitat = { "Eastern China, Korea, Japan and Taiwan", "Warm temperate to subtropical", "Slopes at 100 to 1500 m" };
static const SPlantHabitat gsCommonHookThornHabitat = { "Southern Africa, from the Cape to Botswana, Zimbabwe and Mozambique", "Bears frost, fire and drought once it is grown", "Open woodland, grassland, rocky hillsides and by streams" };
static const SPlantHabitat gsKareeHabitat = { "South Africa, on the Highveld and in the Bushveld", "Bears frost and drought", "Open country and woodland, but not the Lowveld" };
static const SPlantHabitat gsCanaryIslandPineHabitat = { "The Canary Islands", "Subtropical, without hard frost, on much mist or little rain", "Mountain slopes, where it sprouts again after a fire" };
static const SPlantHabitat gsWildOliveHabitat = { "Africa south of the Sahara, western Asia, the Himalayas and southern China", "Mostly dry", "Dry woodland and forest" };
static const SPlantHabitat gsAnkleThornHabitat = { "Eastern and southern Africa, from Ethiopia to South Africa", "Warm and rather dry", "Woodland, and dry forest near the coast" };
static const SPlantHabitat gsRedIronbarkHabitat = { "Eastern Australia, from Queensland to Victoria", "Warm and rather dry", "Woodland" };
static const SPlantHabitat gsPinkFlameTreeHabitat = { "Eastern Australia", "Warm", "The drier rainforests" };
static const SPlantHabitat gsRiverBushwillowHabitat = { "Southern Africa, from Namibia to Mozambique", "Bears frost and drought", "River banks, and where there is water under the ground" };
static const SPlantHabitat gsRiverOakHabitat = { "Australia and New Guinea", "Warm", "The banks of freshwater rivers and streams" };
static const SPlantHabitat gsSweetThornHabitat = { "Southern Africa, from Angola to Mozambique and the Cape", "Largest with 800 to 900 mm of rain, but lives in the dry Karoo", "Open woodland and wooded grassland, on deep soil" };
static const SPlantHabitat gsPinOakHabitat = { "Eastern and central United States", "Temperate", "Wet acid soil on low ground, never limy or sandy" };
static const SPlantHabitat gsFeverTreeHabitat = { "Eastern and southern Africa, from Kenya to South Africa", "Warm", "Lake shores, swamps and river banks, where there is water under the ground" };
static const SPlantHabitat gsGlossyPrivetHabitat = { "The southern half of China", "Warm temperate", "Gardens and hedges, from which it has gone wild in many countries" };
static const SPlantHabitat gsSweetViburnumHabitat = { "China, Japan, the Himalayas and south-east Asia", "Warm, without frost", "Planted in gardens nearly everywhere it is seen" };
static const SPlantHabitat gsMagentaLillyPillyHabitat = { "New South Wales", "Warm and moist", "Rainforest" };
static const SPlantHabitat gsBayLaurelHabitat = { "The Mediterranean", "Mild, near the sea", "What is left of the old laurel forests, and gardens" };
static const SPlantHabitat gsJapaneseBarberryHabitat = { "Japan", "Temperate, and it bears hard frost", "Hillsides and open woods, on nearly any soil, and hedges" };
static const SPlantHabitat gsNumNumHabitat = { "The coast from the Eastern Cape to Mozambique", "Subtropical, and it bears wind with salt in it", "Dunes, and coastal bush and forest" };
static const SPlantHabitat gsCapePlumbagoHabitat = { "South Africa, from the southern Cape to KwaZulu-Natal", "Subtropical, with light frost at the most", "Thickets and scrub" };


static const SPlantSpecies gasTreeSpecies[] =
{
	{
		"Oak", GENERATOR_VALUES(gasOakShape), { 0.35f },
		{ { 118, 104, 86 }, { 48, 40, 32 }, { 0.05f, 0.22f, 0.05f }, 0.014f, 0.02f, 0.06f, 0.0f },
		{ { 62, 98, 34 }, { 128, 150, 82 }, 0.35f }, NULL, "Quercus robur", &gsOakHabitat, 20.0f,
	},
	{
		"Birch", GENERATOR_VALUES(gasBirchShape), { 0.3f },
		{ { 226, 222, 212 }, { 52, 48, 46 }, { 0.3f, 0.05f, 0.3f }, 0.0f, 0.003f, 0.04f, 0.2f, SBK_Marks },
		{ { 104, 142, 48 }, { 158, 180, 92 }, 0.3f }, NULL, "Betula pendula", &gsBirchHabitat, 20.0f,
	},
	{
		"Fir", GENERATOR_VALUES(gasFirShape), { 0.287f },
		{ { 122, 92, 72 }, { 70, 50, 40 }, { 0.05f, 0.07f, 0.05f }, 0.008f, 0.008f, 0.05f, 0.0f },
		{ { 32, 68, 40 }, { 86, 74, 46 }, 0.15f }, NULL, "Abies alba", &gsFirHabitat, 45.0f,
	},
	{
		"Willow", GENERATOR_VALUES(gasWillowShape), { 0.25f },
		{ { 132, 122, 104 }, { 66, 58, 48 }, { 0.06f, 0.3f, 0.06f }, 0.016f, 0.018f, 0.09f, 0.0f },
		{ { 118, 148, 72 }, { 172, 188, 122 }, 0.25f }, NULL, "Salix babylonica", &gsWillowHabitat, 17.0f,
	},
	{
		"Box", GENERATOR_VALUES(gasBoxShape), { 0.0f },
		{ { 138, 124, 98 }, { 92, 78, 60 }, { 0.04f, 0.1f, 0.04f }, 0.004f, 0.004f, 0.04f, 0.0f },
		{ { 54, 92, 38 }, { 112, 140, 78 }, 0.35f }, NULL, "Buxus sempervirens", &gsBoxHabitat, 5.0f,
	},
	{
		"Cherry", GENERATOR_VALUES(gasCherryShape), { 0.3f },
		{ { 108, 72, 62 }, { 66, 44, 40 }, { 0.14f, 0.03f, 0.14f }, 0.0f, 0.004f, 0.03f, 0.2f, SBK_Marks },
		{ { 104, 126, 62 }, { 150, 150, 96 }, 0.4f }, &gsCherryFlower, "Prunus serrulata", &gsCherryHabitat, 10.0f,
	},
	{
		"Plane", GENERATOR_VALUES(gasPlaneShape), { 0.35f },
		{ { 222, 212, 178 }, { 104, 96, 80 }, { 0.17f, 0.17f, 0.17f }, 0.0f, 0.004f, 0.1f, 0.0f, SBK_Flakes },
		{ { 92, 122, 52 }, { 158, 174, 96 }, 0.3f }, NULL, "Platanus x hispanica", &gsPlaneHabitat, 30.0f,
	},
	{
		"Poplar", GENERATOR_VALUES(gasPoplarShape), { 0.0f },
		{ { 116, 116, 104 }, { 54, 52, 46 }, { 0.05f, 0.26f, 0.05f }, 0.012f, 0.014f, 0.07f, 0.0f },
		{ { 88, 124, 50 }, { 160, 178, 104 }, 0.4f }, NULL, "Populus nigra", &gsPoplarHabitat, 25.0f,
	},
	{
		"Pine", GENERATOR_VALUES(gasPineShape), { 0.36f },
		{ { 146, 92, 62 }, { 62, 42, 34 }, { 0.07f, 0.13f, 0.07f }, 0.012f, 0.014f, 0.05f, 0.0f },
		{ { 52, 84, 48 }, { 94, 78, 50 }, 0.15f }, NULL, "Pinus sylvestris", &gsPineHabitat, 26.0f,
	},
	{
		"Ginkgo", GENERATOR_VALUES(gasGinkgoShape), { 0.35f },
		{ { 122, 114, 98 }, { 62, 56, 48 }, { 0.05f, 0.2f, 0.05f }, 0.012f, 0.014f, 0.06f, 0.0f },
		{ { 216, 174, 52 }, { 232, 204, 110 }, 0.3f }, NULL, "Ginkgo biloba", &gsGinkgoHabitat, 27.0f,
	},
	{
		"Baobab", GENERATOR_VALUES(gasBaobabShape), { 0.054f },
		{ { 150, 130, 118 }, { 110, 92, 84 }, { 0.3f, 0.3f, 0.3f }, 0.004f, 0.01f, 0.1f, 0.0f },
		{ { 78, 112, 48 }, { 134, 150, 86 }, 0.3f }, NULL, "Adansonia digitata", &gsBaobabHabitat, 15.0f,
	},
	{
		"Giant sequoia", GENERATOR_VALUES(gasGiantSequoiaShape), { 0.5f },
		{ { 160, 84, 54 }, { 82, 42, 30 }, { 0.09f, 0.6f, 0.09f }, 0.03f, 0.03f, 0.05f, 0.0f },
		{ { 52, 88, 48 }, { 98, 84, 50 }, 0.15f }, NULL, "Sequoiadendron giganteum", &gsGiantSequoiaHabitat, 67.0f,
	},
	{
		"Japanese maple", GENERATOR_VALUES(gasJapaneseMapleShape), { 0.18f },
		{ { 124, 112, 100 }, { 84, 74, 66 }, { 0.3f, 0.05f, 0.3f }, 0.0f, 0.003f, 0.04f, 0.1f, SBK_Marks },
		{ { 172, 38, 34 }, { 204, 92, 62 }, 0.3f }, NULL, "Acer palmatum", &gsJapaneseMapleHabitat, 8.0f,
	},
	{
		"Sugar maple", GENERATOR_VALUES(gasSugarMapleShape), { 0.28f },
		{ { 128, 120, 108 }, { 66, 60, 54 }, { 0.05f, 0.22f, 0.05f }, 0.014f, 0.02f, 0.06f, 0.0f },
		{ { 214, 102, 30 }, { 232, 160, 62 }, 0.3f }, NULL, "Acer saccharum", &gsSugarMapleHabitat, 30.0f,
	},
	{
		"Umbrella thorn", GENERATOR_VALUES(gasUmbrellaThornShape), { 0.393f },
		{ { 104, 86, 70 }, { 54, 44, 36 }, { 0.05f, 0.22f, 0.05f }, 0.014f, 0.02f, 0.06f, 0.0f },
		{ { 96, 122, 54 }, { 150, 160, 92 }, 0.2f }, NULL, "Vachellia tortilis", &gsUmbrellaThornHabitat, 16.0f,
	},
	{
		"Dragon's blood tree", GENERATOR_VALUES(gasDragonsBloodTreeShape), { 0.564f },
		{ { 158, 146, 130 }, { 118, 104, 90 }, { 0.3f, 0.05f, 0.3f }, 0.0f, 0.003f, 0.04f, 0.15f, SBK_Marks },
		{ { 66, 98, 58 }, { 112, 134, 92 }, 0.2f }, NULL, "Dracaena cinnabari", &gsDragonsBloodTreeHabitat, 7.0f,
	},
	{
		"Jacaranda", GENERATOR_VALUES(gasJacarandaShape), { 0.35f },
		{ { 122, 106, 90 }, { 74, 62, 52 }, { 0.05f, 0.22f, 0.05f }, 0.014f, 0.02f, 0.06f, 0.0f },
		{ { 92, 132, 64 }, { 150, 170, 100 }, 0.2f }, &gsJacarandaFlower, "Jacaranda mimosifolia", &gsJacarandaHabitat, 15.0f,
	},
	{
		"Italian cypress", GENERATOR_VALUES(gasItalianCypressShape), { 0.0f },
		{ { 122, 108, 92 }, { 72, 60, 50 }, { 0.04f, 0.3f, 0.04f }, 0.014f, 0.02f, 0.06f, 0.0f },
		{ { 44, 74, 44 }, { 70, 92, 58 }, 0.2f }, NULL, "Cupressus sempervirens", &gsItalianCypressHabitat, 26.0f,
	},
	{
		"Stone pine", GENERATOR_VALUES(gasStonePineShape), { 0.454f },
		{ { 156, 104, 74 }, { 70, 48, 38 }, { 0.14f, 0.24f, 0.14f }, 0.014f, 0.02f, 0.06f, 0.0f },
		{ { 66, 104, 54 }, { 110, 120, 70 }, 0.15f }, NULL, "Pinus pinea", &gsStonePineHabitat, 16.0f,
	},
	{
		"Norway spruce", GENERATOR_VALUES(gasNorwaySpruceShape), { 0.57f },
		{ { 124, 92, 76 }, { 76, 54, 44 }, { 0.05f, 0.06f, 0.05f }, 0.006f, 0.006f, 0.06f, 0.0f },
		{ { 34, 64, 38 }, { 84, 74, 48 }, 0.15f }, NULL, "Picea abies", &gsNorwaySpruceHabitat, 45.0f,
	},
	{
		"European beech", GENERATOR_VALUES(gasEuropeanBeechShape), { 0.16f },
		{ { 156, 154, 146 }, { 120, 118, 110 }, { 0.3f, 0.05f, 0.3f }, 0.0f, 0.003f, 0.04f, 0.08f, SBK_Marks },
		{ { 66, 106, 40 }, { 136, 158, 84 }, 0.35f }, NULL, "Fagus sylvatica", &gsEuropeanBeechHabitat, 30.0f,
	},
	{
		"Horse chestnut", GENERATOR_VALUES(gasHorseChestnutShape), { 0.25f },
		{ { 124, 108, 92 }, { 70, 58, 48 }, { 0.12f, 0.16f, 0.12f }, 0.014f, 0.02f, 0.06f, 0.0f },
		{ { 58, 100, 40 }, { 130, 152, 80 }, 0.35f }, &gsHorseChestnutFlower, "Aesculus hippocastanum", &gsHorseChestnutHabitat, 29.0f,
	},
	{
		"Olive", GENERATOR_VALUES(gasOliveShape), { 0.3f },
		{ { 136, 126, 110 }, { 66, 58, 50 }, { 0.07f, 0.2f, 0.07f }, 0.02f, 0.03f, 0.14f, 0.0f },
		{ { 112, 128, 92 }, { 158, 166, 136 }, 0.25f }, NULL, "Olea europaea", &gsOliveHabitat, 10.0f,
	},
	{
		"Flame tree", GENERATOR_VALUES(gasFlameTreeShape), { 0.474f },
		{ { 150, 136, 120 }, { 108, 94, 82 }, { 0.3f, 0.05f, 0.3f }, 0.0f, 0.003f, 0.04f, 0.1f, SBK_Marks },
		{ { 84, 130, 52 }, { 140, 164, 90 }, 0.2f }, &gsFlameTreeFlower, "Delonix regia", &gsFlameTreeHabitat, 10.0f,
	},
	{
		"Monkey puzzle", GENERATOR_VALUES(gasMonkeyPuzzleShape), { 0.268f },
		{ { 120, 112, 102 }, { 76, 70, 64 }, { 0.4f, 0.05f, 0.4f }, 0.006f, 0.01f, 0.06f, 0.0f },
		{ { 40, 78, 44 }, { 74, 104, 62 }, 0.2f }, NULL, "Araucaria araucana", &gsMonkeyPuzzleHabitat, 35.0f,
	},
	{
		"River red gum", GENERATOR_VALUES(gasRiverRedGumShape), { 0.28f },
		{ { 214, 202, 184 }, { 142, 122, 104 }, { 0.3f, 0.3f, 0.3f }, 0.0f, 0.004f, 0.1f, 0.0f, SBK_Flakes },
		{ { 92, 116, 76 }, { 140, 152, 112 }, 0.25f }, NULL, "Eucalyptus camaldulensis", &gsRiverRedGumHabitat, 20.0f,
	},
	{
		"Saucer magnolia", GENERATOR_VALUES(gasSaucerMagnoliaShape), { 0.2f },
		{ { 152, 146, 136 }, { 112, 104, 96 }, { 0.3f, 0.05f, 0.3f }, 0.0f, 0.003f, 0.04f, 0.1f, SBK_Marks },
		{ { 84, 122, 56 }, { 146, 164, 96 }, 0.3f }, &gsSaucerMagnoliaFlower, "Magnolia x soulangeana", &gsSaucerMagnoliaHabitat, 7.0f,
	},
	{
		"Cedar of Lebanon", GENERATOR_VALUES(gasCedarOfLebanonShape), { 0.4f },
		{ { 108, 96, 86 }, { 56, 48, 42 }, { 0.05f, 0.12f, 0.05f }, 0.014f, 0.02f, 0.06f, 0.0f },
		{ { 58, 88, 66 }, { 92, 100, 76 }, 0.15f }, NULL, "Cedrus libani", &gsCedarOfLebanonHabitat, 30.0f,
	},
	{
		"Quaking aspen", GENERATOR_VALUES(gasQuakingAspenShape), { 0.442f },
		{ { 222, 220, 200 }, { 58, 54, 48 }, { 0.3f, 0.05f, 0.3f }, 0.0f, 0.003f, 0.04f, 0.12f, SBK_Marks },
		{ { 232, 178, 40 }, { 244, 212, 104 }, 0.3f }, NULL, "Populus tremuloides", &gsQuakingAspenHabitat, 16.0f,
	},
	{
		"Joshua tree", GENERATOR_VALUES(gasJoshuaTreeShape), { 0.558f },
		{ { 116, 96, 76 }, { 66, 52, 42 }, { 0.04f, 0.06f, 0.04f }, 0.01f, 0.02f, 0.05f, 0.0f },
		{ { 98, 118, 70 }, { 130, 140, 92 }, 0.2f }, NULL, "Yucca brevifolia", &gsJoshuaTreeHabitat, 11.0f,
	},
	{
		"Quiver tree", GENERATOR_VALUES(gasQuiverTreeShape), { 0.223f },
		{ { 214, 186, 128 }, { 158, 126, 84 }, { 0.25f, 0.25f, 0.25f }, 0.0f, 0.004f, 0.1f, 0.0f, SBK_Flakes },
		{ { 112, 136, 118 }, { 142, 158, 136 }, 0.2f }, NULL, "Aloidendron dichotomum", &gsQuiverTreeHabitat, 7.0f,
	},
	{
		"Rhododendron", GENERATOR_VALUES(gasRhododendronShape), { 0.05f },
		{ { 112, 92, 74 }, { 74, 58, 46 }, { 0.04f, 0.1f, 0.04f }, 0.004f, 0.004f, 0.04f, 0.0f },
		{ { 44, 82, 40 }, { 110, 134, 78 }, 0.4f }, &gsRhododendronFlower, "Rhododendron ponticum", &gsRhododendronHabitat, 5.0f,
	},
	{
		"Bougainvillea", GENERATOR_VALUES(gasBougainvilleaShape), { 0.1f },
		{ { 118, 98, 78 }, { 78, 62, 48 }, { 0.04f, 0.1f, 0.04f }, 0.004f, 0.004f, 0.04f, 0.0f },
		{ { 62, 108, 48 }, { 128, 156, 88 }, 0.35f }, &gsBougainvilleaFlower, "Bougainvillea glabra", &gsBougainvilleaHabitat, 3.2f,
	},
	{
		"Lilac", GENERATOR_VALUES(gasLilacShape), { 0.08f },
		{ { 120, 106, 90 }, { 78, 66, 54 }, { 0.04f, 0.1f, 0.04f }, 0.004f, 0.004f, 0.04f, 0.0f },
		{ { 70, 112, 52 }, { 132, 156, 92 }, 0.35f }, &gsLilacFlower, "Syringa vulgaris", &gsLilacHabitat, 6.5f,
	},
	{
		"Gorse", GENERATOR_VALUES(gasGorseShape), { 0.05f },
		{ { 104, 96, 62 }, { 74, 64, 44 }, { 0.04f, 0.1f, 0.04f }, 0.004f, 0.004f, 0.04f, 0.0f },
		{ { 62, 92, 44 }, { 98, 118, 64 }, 0.2f }, &gsGorseFlower, "Ulex europaeus", &gsGorseHabitat, 3.4f,
	},
	{
		"Hibiscus", GENERATOR_VALUES(gasHibiscusShape), { 0.05f },
		{ { 122, 106, 86 }, { 80, 66, 52 }, { 0.04f, 0.1f, 0.04f }, 0.004f, 0.004f, 0.04f, 0.0f },
		{ { 44, 98, 40 }, { 112, 146, 80 }, 0.4f }, &gsHibiscusFlower, "Hibiscus rosa-sinensis", &gsHibiscusHabitat, 3.7f,
	},
	{
		"White stinkwood", GENERATOR_VALUES(gasWhiteStinkwoodShape), { 0.3f },
		{ { 172, 166, 154 }, { 136, 130, 118 }, { 0.3f, 0.05f, 0.3f }, 0.0f, 0.003f, 0.04f, 0.1f, SBK_Marks },
		{ { 92, 134, 52 }, { 150, 172, 96 }, 0.35f }, NULL, "Celtis africana", &gsWhiteStinkwoodHabitat, 12.0f,
	},
	{
		"Chinese hackberry", GENERATOR_VALUES(gasChineseHackberryShape), { 0.25f },
		{ { 146, 140, 130 }, { 104, 98, 90 }, { 0.3f, 0.05f, 0.3f }, 0.0f, 0.003f, 0.04f, 0.1f, SBK_Marks },
		{ { 58, 100, 44 }, { 124, 150, 82 }, 0.35f }, NULL, "Celtis sinensis", &gsChineseHackberryHabitat, 20.0f,
	},
	{
		"Common hook-thorn", GENERATOR_VALUES(gasCommonHookThornShape), { 0.36f },
		{ { 86, 74, 64 }, { 44, 38, 34 }, { 0.05f, 0.2f, 0.05f }, 0.014f, 0.02f, 0.06f, 0.0f },
		{ { 112, 142, 66 }, { 160, 176, 106 }, 0.2f }, NULL, "Senegalia caffra", &gsCommonHookThornHabitat, 7.5f,
	},
	{
		"Karee", GENERATOR_VALUES(gasKareeShape), { 0.2f },
		{ { 94, 80, 66 }, { 48, 40, 34 }, { 0.05f, 0.2f, 0.05f }, 0.014f, 0.02f, 0.06f, 0.0f },
		{ { 82, 108, 50 }, { 134, 150, 86 }, 0.25f }, NULL, "Searsia lancea", &gsKareeHabitat, 6.0f,
	},
	{
		"Canary Island pine", GENERATOR_VALUES(gasCanaryIslandPineShape), { 0.3f },
		{ { 166, 112, 80 }, { 92, 58, 44 }, { 0.08f, 0.16f, 0.08f }, 0.012f, 0.014f, 0.05f, 0.0f },
		{ { 72, 112, 58 }, { 118, 144, 88 }, 0.15f }, NULL, "Pinus canariensis", &gsCanaryIslandPineHabitat, 35.0f,
	},
	{
		"Wild olive", GENERATOR_VALUES(gasWildOliveShape), { 0.1f },
		{ { 112, 102, 90 }, { 56, 50, 44 }, { 0.05f, 0.2f, 0.05f }, 0.014f, 0.02f, 0.06f, 0.0f },
		{ { 66, 86, 52 }, { 132, 140, 102 }, 0.25f }, NULL, "Olea europaea subsp. cuspidata", &gsWildOliveHabitat, 8.5f,
	},
	{
		"Ankle thorn", GENERATOR_VALUES(gasAnkleThornShape), { 0.24f },
		{ { 92, 82, 72 }, { 46, 40, 36 }, { 0.05f, 0.2f, 0.05f }, 0.014f, 0.02f, 0.06f, 0.0f },
		{ { 62, 106, 46 }, { 122, 148, 82 }, 0.2f }, NULL, "Vachellia robusta", &gsAnkleThornHabitat, 15.0f,
	},
	{
		"Red ironbark", GENERATOR_VALUES(gasRedIronbarkShape), { 0.35f },
		{ { 74, 58, 52 }, { 34, 26, 24 }, { 0.06f, 0.4f, 0.06f }, 0.024f, 0.028f, 0.05f, 0.0f },
		{ { 98, 122, 100 }, { 142, 156, 128 }, 0.25f }, NULL, "Eucalyptus sideroxylon", &gsRedIronbarkHabitat, 30.0f,
	},
	{
		"Pink flame tree", GENERATOR_VALUES(gasPinkFlameTreeShape), { 0.3f },
		{ { 148, 146, 126 }, { 110, 108, 92 }, { 0.3f, 0.05f, 0.3f }, 0.0f, 0.003f, 0.04f, 0.1f, SBK_Marks },
		{ { 70, 112, 52 }, { 140, 158, 106 }, 0.3f }, &gsPinkFlameTreeFlower, "Brachychiton discolor", &gsPinkFlameTreeHabitat, 22.0f,
	},
	{
		"River bushwillow", GENERATOR_VALUES(gasRiverBushwillowShape), { 0.2f },
		{ { 180, 164, 138 }, { 128, 112, 92 }, { 0.2f, 0.2f, 0.2f }, 0.0f, 0.004f, 0.1f, 0.0f, SBK_Flakes },
		{ { 86, 126, 46 }, { 160, 158, 78 }, 0.35f }, NULL, "Combretum erythrophyllum", &gsRiverBushwillowHabitat, 9.5f,
	},
	{
		"River oak", GENERATOR_VALUES(gasRiverOakShape), { 0.25f },
		{ { 104, 92, 82 }, { 54, 46, 42 }, { 0.05f, 0.2f, 0.05f }, 0.014f, 0.02f, 0.06f, 0.0f },
		{ { 84, 110, 72 }, { 124, 142, 102 }, 0.15f }, NULL, "Casuarina cunninghamiana", &gsRiverOakHabitat, 25.0f,
	},
	{
		"Sweet thorn", GENERATOR_VALUES(gasSweetThornShape), { 0.33f },
		{ { 88, 70, 58 }, { 42, 34, 30 }, { 0.05f, 0.2f, 0.05f }, 0.014f, 0.02f, 0.06f, 0.0f },
		{ { 64, 100, 42 }, { 126, 148, 78 }, 0.25f }, &gsSweetThornFlower, "Vachellia karroo", &gsSweetThornHabitat, 9.0f,
	},
	{
		"Pin oak", GENERATOR_VALUES(gasPinOakShape), { 0.22f },
		{ { 126, 116, 104 }, { 78, 70, 62 }, { 0.3f, 0.05f, 0.3f }, 0.0f, 0.003f, 0.04f, 0.1f, SBK_Marks },
		{ { 70, 116, 42 }, { 136, 160, 86 }, 0.35f }, NULL, "Quercus palustris", &gsPinOakHabitat, 20.0f,
	},
	{
		"Fever tree", GENERATOR_VALUES(gasFeverTreeShape), { 0.32f },
		{ { 178, 180, 84 }, { 142, 146, 66 }, { 0.3f, 0.3f, 0.3f }, 0.0f, 0.004f, 0.1f, 0.0f, SBK_Flakes },
		{ { 104, 136, 60 }, { 154, 172, 100 }, 0.2f }, NULL, "Vachellia xanthophloea", &gsFeverTreeHabitat, 20.0f,
	},
	{
		"Glossy privet", GENERATOR_VALUES(gasGlossyPrivetShape), { 0.12f },
		{ { 142, 134, 122 }, { 104, 96, 86 }, { 0.3f, 0.05f, 0.3f }, 0.0f, 0.003f, 0.04f, 0.1f, SBK_Marks },
		{ { 48, 88, 36 }, { 118, 144, 78 }, 0.4f }, &gsGlossyPrivetFlower, "Ligustrum lucidum", &gsGlossyPrivetHabitat, 10.0f,
	},
	{
		"Sweet viburnum", GENERATOR_VALUES(gasSweetViburnumShape), { 0.0f },
		{ { 126, 108, 88 }, { 88, 74, 60 }, { 0.04f, 0.1f, 0.04f }, 0.004f, 0.004f, 0.04f, 0.0f },
		{ { 44, 84, 32 }, { 108, 136, 70 }, 0.4f }, NULL, "Viburnum odoratissimum", &gsSweetViburnumHabitat, 9.0f,
	},
	{
		"Magenta lilly pilly", GENERATOR_VALUES(gasMagentaLillyPillyShape), { 0.0f },
		{ { 134, 106, 86 }, { 92, 70, 58 }, { 0.04f, 0.1f, 0.04f }, 0.004f, 0.004f, 0.04f, 0.0f },
		{ { 58, 88, 38 }, { 130, 122, 74 }, 0.35f }, NULL, "Syzygium paniculatum", &gsMagentaLillyPillyHabitat, 15.0f,
	},
	{
		"Bay laurel", GENERATOR_VALUES(gasBayLaurelShape), { 0.0f },
		{ { 118, 110, 98 }, { 82, 76, 68 }, { 0.04f, 0.1f, 0.04f }, 0.004f, 0.004f, 0.04f, 0.0f },
		{ { 62, 92, 44 }, { 122, 140, 82 }, 0.3f }, NULL, "Laurus nobilis", &gsBayLaurelHabitat, 12.5f,
	},
	{
		"Japanese barberry", GENERATOR_VALUES(gasJapaneseBarberryShape), { 0.0f },
		{ { 112, 78, 66 }, { 74, 50, 44 }, { 0.04f, 0.1f, 0.04f }, 0.004f, 0.004f, 0.04f, 0.0f },
		{ { 88, 34, 46 }, { 138, 62, 64 }, 0.4f }, NULL, "Berberis thunbergii f. atropurpurea", &gsJapaneseBarberryHabitat, 1.4f,
	},
	{
		"Num-num", GENERATOR_VALUES(gasNumNumShape), { 0.0f },
		{ { 112, 116, 74 }, { 78, 80, 52 }, { 0.04f, 0.1f, 0.04f }, 0.004f, 0.004f, 0.04f, 0.0f },
		{ { 34, 80, 32 }, { 98, 134, 66 }, 0.4f }, &gsNumNumFlower, "Carissa macrocarpa", &gsNumNumHabitat, 3.0f,
	},
	{
		"Cape plumbago", GENERATOR_VALUES(gasCapePlumbagoShape), { 0.0f },
		{ { 118, 112, 78 }, { 80, 76, 54 }, { 0.04f, 0.1f, 0.04f }, 0.004f, 0.004f, 0.04f, 0.0f },
		{ { 74, 116, 48 }, { 138, 164, 86 }, 0.35f }, &gsCapePlumbagoFlower, "Plumbago auriculata", &gsCapePlumbagoHabitat, 3.0f,
	},
};


int32 NumTreeSpecies(void) { return (int32)(sizeof(gasTreeSpecies) / sizeof(SPlantSpecies)); }
const SPlantSpecies* GetTreeSpecies(int32 iSpecies) { return ((iSpecies >= 0) && (iSpecies < NumTreeSpecies())) ? &gasTreeSpecies[iSpecies] : NULL; }

