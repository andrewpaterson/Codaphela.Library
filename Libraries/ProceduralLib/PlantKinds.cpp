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

//Thin upright stems with a few long leaves close to them, and a brown plume on each.
static const SGeneratorValue gasReedsShape[] =
{
	{ MPS_Size,				1.6 },
	{ MPS_Stems,			24.0 },
	{ MPS_Spread,			0.18 },
	{ MPS_Height,			1.0 },
	{ MPS_Thickness,		0.005 },
	{ MPS_Lean,				9.0 },
	{ MPS_Bend,				6.0 },
	{ MPS_LeafSize,			0.45 },
	{ MPS_LeafAngle,		42.0 },
	{ MPS_TopAngle,			14.0 },
	{ MPS_TopSize,			0.7 },
	{ MPS_LeavesFrom,		0.2 },
	{ MPS_LeafTurn,			175.0 },
	{ MPS_LeafWidth,		0.05 },
	{ MPS_LeafWidest,		0.3 },
	{ MPS_LeafCurl,			40.0 },
	{ MPS_LeafRows,			4.0 },
	{ MPS_Flowers,			30.0 },
	{ MPS_FlowersFrom,		0.84 },
	{ MPS_FlowerStalk,		0.0 },
	{ MPS_FlowerAngle,		30.0 },
	{ MPS_FlowerSize,		0.075 },
	{ MPS_Petals,			4.0 },
	{ MPS_PetalsOpen,		24.0 },
	{ MPS_Centre,			0.0 },
	{ MPS_PetalWidth,		0.1 },
	{ MPS_PetalRows,		2.0 },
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
	{ MPS_PetalsOpen,		12.0 },
	{ MPS_Centre,			0.18 },
	{ MPS_PetalWidth,		0.62 },
	{ MPS_PetalFold,		25.0 },
	{ MPS_PetalCurl,		45.0 },
};

//Few stems, and a flower of many rings on each, its inner petals closed.
static const SGeneratorValue gasRoseShape[] =
{
	{ MPS_Size,				0.9 },
	{ MPS_Stems,			22.0 },
	{ MPS_Spread,			0.16 },
	{ MPS_Height,			0.9 },
	{ MPS_Thickness,		0.01 },
	{ MPS_Lean,				50.0 },
	{ MPS_Leaves,			30.0 },
	{ MPS_LeafSize,			0.24 },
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

//A tall thin trunk that leans out and turns up again, with a round head of long feathers.
static const SGeneratorValue gasCoconutPalmShape[] =
{
	{ MPS_Size,				5.0 },
	{ MPS_Stems,			1.0 },
	{ MPS_Height,			1.0 },
	{ MPS_Thickness,		0.02 },
	{ MPS_Lean,				16.0 },
	{ MPS_Bend,				-12.0 },
	{ MPS_Taper,			0.7 },
	{ MPS_Steps,			14.0 },
	{ MPS_Sides,			12.0 },
	{ MPS_Leaves,			26.0 },
	{ MPS_LeafSize,			0.42 },
	{ MPS_LeafAngle,		120.0 },
	{ MPS_TopAngle,			12.0 },
	{ MPS_TopSize,			0.75 },
	{ MPS_LeavesFrom,		0.975 },
	{ MPS_LeafWidth,		0.42 },
	{ MPS_LeafPoint,		0.6 },
	{ MPS_Leaflets,			24.0 },
	{ MPS_LeafFold,			30.0 },
	{ MPS_LeafCurl,			70.0 },
};

//A thick rough trunk, and stiff grey feathers all round its top.
static const SGeneratorValue gasDatePalmShape[] =
{
	{ MPS_Size,				4.0 },
	{ MPS_Stems,			1.0 },
	{ MPS_Height,			1.0 },
	{ MPS_Thickness,		0.045 },
	{ MPS_Lean,				2.0 },
	{ MPS_Bend,				2.0 },
	{ MPS_Taper,			0.9 },
	{ MPS_Steps,			12.0 },
	{ MPS_Sides,			12.0 },
	{ MPS_Leaves,			56.0 },
	{ MPS_LeafSize,			0.48 },
	{ MPS_LeafAngle,		125.0 },
	{ MPS_TopAngle,			6.0 },
	{ MPS_TopSize,			0.8 },
	{ MPS_LeavesFrom,		0.95 },
	{ MPS_LeafWidth,		0.3 },
	{ MPS_LeafWidest,		0.5 },
	{ MPS_LeafPoint,		0.6 },
	{ MPS_Leaflets,			24.0 },
	{ MPS_LeafFold,			35.0 },
	{ MPS_LeafCurl,			45.0 },
};

//A round grey tuft, and a violet spike at the end of each of its many thin stalks.
static const SGeneratorValue gasLavenderShape[] =
{
	{ MPS_Stems,			110.0 },
	{ MPS_Spread,			0.22 },
	{ MPS_Height,			1.0 },
	{ MPS_Thickness,		0.004 },
	{ MPS_Lean,				48.0 },
	{ MPS_Bend,				-8.0 },
	{ MPS_Steps,			4.0 },
	{ MPS_Leaves,			12.0 },
	{ MPS_LeafSize,			0.16 },
	{ MPS_LeafAngle,		45.0 },
	{ MPS_TopAngle,			20.0 },
	{ MPS_LeavesFrom,		0.0 },
	{ MPS_LeavesTo,			0.5 },
	{ MPS_LeafWidth,		0.1 },
	{ MPS_LeafRows,			2.0 },
	{ MPS_Flowers,			12.0 },
	{ MPS_FlowersFrom,		0.82 },
	{ MPS_FlowerStalk,		0.004 },
	{ MPS_FlowerAngle,		50.0 },
	{ MPS_FlowerSize,		0.035 },
	{ MPS_PetalsOpen,		40.0 },
	{ MPS_Centre,			0.0 },
	{ MPS_PetalRows,		2.0 },
};

//Broad toothed leaves, and a ball of blue flowers on every stem.
static const SGeneratorValue gasHydrangeaShape[] =
{
	{ MPS_Size,				0.9 },
	{ MPS_Stems,			26.0 },
	{ MPS_Spread,			0.24 },
	{ MPS_Height,			0.85 },
	{ MPS_Thickness,		0.008 },
	{ MPS_Lean,				52.0 },
	{ MPS_Bend,				-14.0 },
	{ MPS_Steps,			5.0 },
	{ MPS_LeafSize,			0.26 },
	{ MPS_TopAngle,			60.0 },
	{ MPS_TopSize,			0.9 },
	{ MPS_LeavesFrom,		0.3 },
	{ MPS_LeavesTo,			0.95 },
	{ MPS_LeafWidth,		0.7 },
	{ MPS_LeafLobes,		7.0 },
	{ MPS_LeafLobeDepth,	0.1 },
	{ MPS_LeafCurl,			40.0 },
	{ MPS_Flowers,			80.0 },
	{ MPS_FlowerSize,		0.066 },
	{ MPS_Petals,			4.0 },
	{ MPS_PetalsOpen,		80.0 },
	{ MPS_Centre,			0.0 },
	{ MPS_PetalWidth,		0.95 },
	{ MPS_PetalPoint,		0.5 },
	{ MPS_PetalRows,		2.0 },
	{ MPS_FlowersFrom,		0.84 },
	{ MPS_FlowerAngle,		40.0 },
};

//Stiff upright stems with leathery leaves, each with one great pink crown.
static const SGeneratorValue gasKingProteaShape[] =
{
	{ MPS_Size,				1.1 },
	{ MPS_Stems,			11.0 },
	{ MPS_Spread,			0.16 },
	{ MPS_Height,			0.85 },
	{ MPS_Thickness,		0.014 },
	{ MPS_Lean,				34.0 },
	{ MPS_Bend,				-10.0 },
	{ MPS_Steps,			5.0 },
	{ MPS_Leaves,			16.0 },
	{ MPS_LeafSize,			0.2 },
	{ MPS_LeafAngle,		60.0 },
	{ MPS_TopAngle,			40.0 },
	{ MPS_TopSize,			0.9 },
	{ MPS_LeavesTo,			0.96 },
	{ MPS_LeafWidth,		0.5 },
	{ MPS_LeafWidest,		0.6 },
	{ MPS_LeafPoint,		0.7 },
	{ MPS_LeafCurl,			10.0 },
	{ MPS_Flowers,			1.0 },
	{ MPS_FlowerStalk,		0.02 },
	{ MPS_FlowerSize,		0.2 },
	{ MPS_Petals,			16.0 },
	{ MPS_PetalRings,		4.0 },
	{ MPS_PetalsOpen,		48.0 },
	{ MPS_InnerOpen,		16.0 },
	{ MPS_InnerSize,		0.75 },
	{ MPS_Centre,			0.6 },
	{ MPS_PetalWidth,		0.24 },
	{ MPS_PetalWidest,		0.45 },
	{ MPS_PetalPoint,		1.0 },
	{ MPS_PetalCurl,		-15.0 },
};

//A fountain of thin arching blades, with tall silver plumes standing out of it.
static const SGeneratorValue gasPampasGrassShape[] =
{
	{ MPS_Size,				2.6 },
	{ MPS_Stems,			26.0 },
	{ MPS_Spread,			0.1 },
	{ MPS_Height,			1.0 },
	{ MPS_Thickness,		0.0045 },
	{ MPS_Lean,				22.0 },
	{ MPS_Bend,				6.0 },
	{ MPS_Leaves,			80.0 },
	{ MPS_LeafSize,			0.55 },
	{ MPS_LeafAngle,		66.0 },
	{ MPS_TopAngle,			10.0 },
	{ MPS_TopSize,			1.1 },
	{ MPS_LeavesFrom,		0.0 },
	{ MPS_LeavesTo,			0.05 },
	{ MPS_LeafWidth,		0.02 },
	{ MPS_LeafWidest,		0.3 },
	{ MPS_LeafFold,			25.0 },
	{ MPS_LeafCurl,			115.0 },
	{ MPS_LeafRows,			7.0 },
	{ MPS_Flowers,			70.0 },
	{ MPS_FlowersFrom,		0.72 },
	{ MPS_FlowerStalk,		0.0 },
	{ MPS_FlowerAngle,		24.0 },
	{ MPS_FlowerSize,		0.12 },
	{ MPS_Petals,			4.0 },
	{ MPS_PetalsOpen,		14.0 },
	{ MPS_Centre,			0.0 },
	{ MPS_PetalWidth,		0.09 },
	{ MPS_PetalWidest,		0.5 },
};

//A grove of tall bare jointed canes, leafy and nodding at their tops.
static const SGeneratorValue gasMosoBambooShape[] =
{
	{ MPS_Size,				5.0 },
	{ MPS_Stems,			30.0 },
	{ MPS_Spread,			0.32 },
	{ MPS_Height,			1.0 },
	{ MPS_Thickness,		0.0085 },
	{ MPS_Lean,				5.0 },
	{ MPS_Bend,				24.0 },
	{ MPS_Taper,			0.3 },
	{ MPS_Steps,			14.0 },
	{ MPS_Sides,			8.0 },
	{ MPS_Leaves,			80.0 },
	{ MPS_LeafSize,			0.11 },
	{ MPS_LeafAngle,		80.0 },
	{ MPS_TopAngle,			60.0 },
	{ MPS_TopSize,			0.8 },
	{ MPS_LeavesFrom,		0.42 },
	{ MPS_LeafDroop,		0.8 },
	{ MPS_LeafWidth,		0.45 },
	{ MPS_Leaflets,			6.0 },
	{ MPS_LeafRows,			2.0 },
};

//Ripe straw, close together, each stalk with a bearded ear.
static const SGeneratorValue gasWheatShape[] =
{
	{ MPS_Size,				0.9 },
	{ MPS_Stems,			70.0 },
	{ MPS_Spread,			0.22 },
	{ MPS_Height,			1.0 },
	{ MPS_Thickness,		0.003 },
	{ MPS_Lean,				9.0 },
	{ MPS_Bend,				16.0 },
	{ MPS_Steps,			5.0 },
	{ MPS_Leaves,			3.0 },
	{ MPS_LeafSize,			0.24 },
	{ MPS_LeafAngle,		50.0 },
	{ MPS_TopAngle,			30.0 },
	{ MPS_LeavesFrom,		0.2 },
	{ MPS_LeavesTo,			0.7 },
	{ MPS_LeafWidth,		0.05 },
	{ MPS_LeafCurl,			110.0 },
	{ MPS_LeafRows,			5.0 },
	{ MPS_Flowers,			22.0 },
	{ MPS_FlowersFrom,		0.9 },
	{ MPS_FlowerStalk,		0.0 },
	{ MPS_FlowerAngle,		26.0 },
	{ MPS_FlowerSize,		0.05 },
	{ MPS_Petals,			3.0 },
	{ MPS_PetalsOpen,		18.0 },
	{ MPS_Centre,			0.0 },
	{ MPS_PetalWidth,		0.2 },
	{ MPS_PetalWidest,		0.25 },
	{ MPS_PetalPoint,		2.0 },
};

//Fine blades that arch to the ground all round, and soft foxtails over them.
static const SGeneratorValue gasFountainGrassShape[] =
{
	{ MPS_Size,				0.9 },
	{ MPS_Stems,			46.0 },
	{ MPS_Spread,			0.1 },
	{ MPS_Height,			0.95 },
	{ MPS_Thickness,		0.0035 },
	{ MPS_Lean,				46.0 },
	{ MPS_Bend,				40.0 },
	{ MPS_Leaves,			20.0 },
	{ MPS_LeafSize,			0.85 },
	{ MPS_LeafAngle,		58.0 },
	{ MPS_TopAngle,			12.0 },
	{ MPS_TopSize,			1.0 },
	{ MPS_LeavesFrom,		0.0 },
	{ MPS_LeavesTo,			0.05 },
	{ MPS_LeafWidth,		0.02 },
	{ MPS_LeafWidest,		0.3 },
	{ MPS_LeafFold,			25.0 },
	{ MPS_LeafCurl,			100.0 },
	{ MPS_LeafRows,			6.0 },
	{ MPS_Flowers,			60.0 },
	{ MPS_FlowersFrom,		0.8 },
	{ MPS_FlowerStalk,		0.0 },
	{ MPS_FlowerAngle,		52.0 },
	{ MPS_FlowerSize,		0.055 },
	{ MPS_PetalsOpen,		26.0 },
	{ MPS_Centre,			0.0 },
	{ MPS_PetalWidth,		0.06 },
	{ MPS_PetalWidest,		0.4 },
	{ MPS_PetalRows,		2.0 },
};

//Bare three-sided stems, each with a round mop of green threads.
static const SGeneratorValue gasPapyrusShape[] =
{
	{ MPS_Size,				2.2 },
	{ MPS_Stems,			40.0 },
	{ MPS_Spread,			0.24 },
	{ MPS_Height,			0.9 },
	{ MPS_Thickness,		0.007 },
	{ MPS_Lean,				15.0 },
	{ MPS_Bend,				8.0 },
	{ MPS_Taper,			0.6 },
	{ MPS_Steps,			5.0 },
	{ MPS_Sides,			3.0 },
	{ MPS_Leaves,			70.0 },
	{ MPS_LeafSize,			0.17 },
	{ MPS_LeafAngle,		115.0 },
	{ MPS_TopAngle,			8.0 },
	{ MPS_TopSize,			1.0 },
	{ MPS_LeavesFrom,		0.992 },
	{ MPS_LeafWidth,		0.02 },
	{ MPS_LeafCurl,			50.0 },
	{ MPS_LeafRows,			4.0 },
};

//A tight round tuft of needle blades, blue all over.
static const SGeneratorValue gasBlueFescueShape[] =
{
	{ MPS_Size,				0.3 },
	{ MPS_Stems,			400.0 },
	{ MPS_Spread,			0.14 },
	{ MPS_Height,			0.0 },
	{ MPS_Lean,				62.0 },
	{ MPS_Leaves,			1.0 },
	{ MPS_LeafSize,			1.0 },
	{ MPS_TopAngle,			0.0 },
	{ MPS_LeafWidth,		0.02 },
	{ MPS_LeafWidest,		0.3 },
	{ MPS_LeafFold,			30.0 },
	{ MPS_LeafCurl,			80.0 },
	{ MPS_LeafRows,			4.0 },
};

//One thick stalk with long broad arching leaves by turns on two sides, and a tassel.
static const SGeneratorValue gasMaizeShape[] =
{
	{ MPS_Size,				2.2 },
	{ MPS_Stems,			1.0 },
	{ MPS_Height,			1.0 },
	{ MPS_Thickness,		0.012 },
	{ MPS_Lean,				1.0 },
	{ MPS_Bend,				1.0 },
	{ MPS_Taper,			0.45 },
	{ MPS_Steps,			10.0 },
	{ MPS_Sides,			10.0 },
	{ MPS_Leaves,			13.0 },
	{ MPS_LeafSize,			0.4 },
	{ MPS_LeafAngle,		42.0 },
	{ MPS_TopAngle,			22.0 },
	{ MPS_TopSize,			0.6 },
	{ MPS_LeavesFrom,		0.06 },
	{ MPS_LeavesTo,			0.9 },
	{ MPS_LeafTurn,			175.0 },
	{ MPS_LeafWidth,		0.12 },
	{ MPS_LeafWidest,		0.35 },
	{ MPS_LeafFold,			22.0 },
	{ MPS_LeafCurl,			105.0 },
	{ MPS_LeafRows,			10.0 },
	{ MPS_Flowers,			14.0 },
	{ MPS_FlowersFrom,		0.9 },
	{ MPS_FlowerStalk,		0.0 },
	{ MPS_FlowerAngle,		34.0 },
	{ MPS_FlowerSize,		0.12 },
	{ MPS_Petals,			2.0 },
	{ MPS_PetalsOpen,		6.0 },
	{ MPS_Centre,			0.0 },
	{ MPS_PetalWidth,		0.07 },
	{ MPS_PetalWidest,		0.5 },
	{ MPS_PetalRows,		4.0 },
};

//A tuft of blades that turn from green to rust, and stems with wedges of rusty spikelets hanging from them.
static const SGeneratorValue gasRedGrassShape[] =
{
	{ MPS_Size,				1.0 },
	{ MPS_Stems,			46.0 },
	{ MPS_Spread,			0.09 },
	{ MPS_Height,			1.0 },
	{ MPS_Thickness,		0.0035 },
	{ MPS_Lean,				13.0 },
	{ MPS_Bend,				24.0 },
	{ MPS_Steps,			8.0 },
	{ MPS_Leaves,			24.0 },
	{ MPS_LeafSize,			0.62 },
	{ MPS_LeafAngle,		46.0 },
	{ MPS_TopAngle,			10.0 },
	{ MPS_TopSize,			1.0 },
	{ MPS_LeavesFrom,		0.0 },
	{ MPS_LeavesTo,			0.06 },
	{ MPS_LeafWidth,		0.025 },
	{ MPS_LeafWidest,		0.3 },
	{ MPS_LeafFold,			30.0 },
	{ MPS_LeafCurl,			60.0 },
	{ MPS_LeafRows,			6.0 },
	{ MPS_Flowers,			4.0 },
	{ MPS_FlowersFrom,		0.74 },
	{ MPS_FlowerStalk,		0.06 },
	{ MPS_FlowerAngle,		95.0 },
	{ MPS_FlowerSize,		0.1 },
	{ MPS_Petals,			7.0 },
	{ MPS_PetalsOpen,		26.0 },
	{ MPS_Centre,			0.0 },
	{ MPS_PetalWidth,		0.13 },
	{ MPS_PetalWidest,		0.35 },
	{ MPS_PetalPoint,		2.0 },
};

//A dome of stiff straight spines all ways, with thin straw heads above it.
static const SGeneratorValue gasSpinifexShape[] =
{
	{ MPS_Size,				1.0 },
	{ MPS_Stems,			60.0 },
	{ MPS_Spread,			0.3 },
	{ MPS_Height,			1.0 },
	{ MPS_Thickness,		0.002 },
	{ MPS_Lean,				26.0 },
	{ MPS_Bend,				6.0 },
	{ MPS_Steps,			4.0 },
	{ MPS_Leaves,			60.0 },
	{ MPS_LeafSize,			0.46 },
	{ MPS_LeafAngle,		88.0 },
	{ MPS_TopAngle,			2.0 },
	{ MPS_TopSize,			1.1 },
	{ MPS_LeavesFrom,		0.0 },
	{ MPS_LeavesTo,			0.04 },
	{ MPS_LeafDroop,		0.0 },
	{ MPS_LeafWidth,		0.02 },  //A real one's are 0.014.  At this, the least a leaf may be, they show better.
	{ MPS_LeafWidest,		0.2 },
	{ MPS_LeafPoint,		1.5 },
	{ MPS_LeafFold,			70.0 },
	{ MPS_LeafCurl,			6.0 },
	{ MPS_LeafRows,			2.0 },
	{ MPS_Flowers,			9.0 },
	{ MPS_FlowersFrom,		0.75 },
	{ MPS_FlowerStalk,		0.02 },
	{ MPS_FlowerAngle,		34.0 },
	{ MPS_FlowerSize,		0.045 },
	{ MPS_Petals,			3.0 },
	{ MPS_PetalsOpen,		16.0 },
	{ MPS_Centre,			0.0 },
	{ MPS_PetalWidth,		0.16 },
	{ MPS_PetalRows,		2.0 },
};

//Thin upright blades under long white plumes that stream over from the tops of the stems.
static const SGeneratorValue gasFeatherGrassShape[] =
{
	{ MPS_Size,				0.8 },
	{ MPS_Stems,			70.0 },
	{ MPS_Spread,			0.1 },
	{ MPS_Height,			1.0 },
	{ MPS_Thickness,		0.003 },
	{ MPS_Lean,				9.0 },
	{ MPS_Bend,				14.0 },
	{ MPS_Leaves,			26.0 },
	{ MPS_LeafSize,			0.55 },
	{ MPS_LeafAngle,		40.0 },
	{ MPS_TopAngle,			8.0 },
	{ MPS_TopSize,			1.0 },
	{ MPS_LeavesFrom,		0.0 },
	{ MPS_LeavesTo,			0.05 },
	{ MPS_LeafWidth,		0.02 },  //A real one's are 0.012.  At this, the least a leaf may be, they show better.
	{ MPS_LeafWidest,		0.3 },
	{ MPS_LeafFold,			40.0 },
	{ MPS_LeafCurl,			30.0 },
	{ MPS_LeafRows,			5.0 },
	{ MPS_Flowers,			3.0 },
	{ MPS_FlowersFrom,		0.9 },
	{ MPS_FlowerStalk,		0.0 },
	{ MPS_FlowerAngle,		32.0 },
	{ MPS_FlowerSize,		0.5 },
	{ MPS_Petals,			1.0 },
	{ MPS_PetalsOpen,		24.0 },
	{ MPS_Centre,			0.0 },
	{ MPS_PetalWidth,		0.02 },
	{ MPS_PetalCurl,		60.0 },
	{ MPS_PetalRows,		8.0 },
};

//A mown lawn: a thick mat of fine dark blades, all cut to one height.
static const SGeneratorValue gasKentuckyBluegrassShape[] =
{
	{ MPS_Size,				0.075 },
	{ MPS_Stems,			400.0 },
	{ MPS_Spread,			3.3 },
	{ MPS_Height,			0.2 },
	{ MPS_Thickness,		0.01 },
	{ MPS_Lean,				12.0 },
	{ MPS_Steps,			1.0 },
	{ MPS_Leaves,			30.0 },
	{ MPS_LeafSize,			0.8 },
	{ MPS_LeafAngle,		48.0 },
	{ MPS_TopAngle,			6.0 },
	{ MPS_TopSize,			0.9 },
	{ MPS_LeavesFrom,		0.0 },
	{ MPS_LeafDroop,		0.0 },
	{ MPS_LeafWidth,		0.05 },
	{ MPS_LeafWidest,		0.6 },
	{ MPS_LeafPoint,		0.5 },
	{ MPS_LeafFold,			35.0 },
	{ MPS_LeafCurl,			22.0 },
	{ MPS_LeafRows,			2.0 },
};

//Thin wiry stems with short fine blades, and a hand of four or five thin fingers at the top of each.
static const SGeneratorValue gasBermudaGrassShape[] =
{
	{ MPS_Size,				0.22 },
	{ MPS_Stems,			260.0 },
	{ MPS_Spread,			1.0 },
	{ MPS_Thickness,		0.006 },
	{ MPS_Lean,				24.0 },
	{ MPS_Bend,				-14.0 },
	{ MPS_Steps,			5.0 },
	{ MPS_Leaves,			14.0 },
	{ MPS_LeafSize,			0.42 },
	{ MPS_LeafAngle,		58.0 },
	{ MPS_TopAngle,			24.0 },
	{ MPS_TopSize,			0.6 },
	{ MPS_LeavesFrom,		0.0 },
	{ MPS_LeavesTo,			0.5 },
	{ MPS_LeafTurn,			176.0 },
	{ MPS_LeafWidth,		0.065 },
	{ MPS_LeafWidest,		0.2 },
	{ MPS_LeafPoint,		1.6 },
	{ MPS_LeafFold,			25.0 },
	{ MPS_LeafCurl,			20.0 },
	{ MPS_Flowers,			1.0 },
	{ MPS_FlowerStalk,		0.0 },
	{ MPS_FlowerSize,		0.26 },
	{ MPS_PetalsOpen,		58.0 },
	{ MPS_Centre,			0.0 },
	{ MPS_PetalWidth,		0.06 },
	{ MPS_PetalWidest,		0.5 },
	{ MPS_PetalCurl,		24.0 },
	{ MPS_PetalRows,		4.0 },
};

//A lawn of broad flat blades with blunt ends, in fans along low thick runners.
static const SGeneratorValue gasStAugustineGrassShape[] =
{
	{ MPS_Size,				0.17 },
	{ MPS_Stems,			150.0 },
	{ MPS_Spread,			1.4 },
	{ MPS_Height,			0.4 },
	{ MPS_Thickness,		0.016 },
	{ MPS_Lean,				34.0 },
	{ MPS_Bend,				-20.0 },
	{ MPS_Steps,			3.0 },
	{ MPS_Leaves,			6.0 },
	{ MPS_LeafSize,			0.72 },
	{ MPS_LeafAngle,		62.0 },
	{ MPS_TopAngle,			26.0 },
	{ MPS_TopSize,			0.8 },
	{ MPS_LeavesFrom,		0.0 },
	{ MPS_LeafTurn,			172.0 },
	{ MPS_LeafWidth,		0.11 },
	{ MPS_LeafWidest,		0.6 },
	{ MPS_LeafPoint,		0.45 },
	{ MPS_LeafFold,			30.0 },
	{ MPS_LeafCurl,			38.0 },
	{ MPS_LeafRows,			5.0 },
};

//One upright stem that's never branched, as one in a pot is, with large oval leaves all the way up it.
static const SGeneratorValue gasRubberPlantShape[] =
{
	{ MPS_Size,				1.6 },
	{ MPS_Stems,			1.0 },
	{ MPS_Height,			0.85 },
	{ MPS_Thickness,		0.014 },
	{ MPS_Lean,				3.0 },
	{ MPS_Bend,				5.0 },
	{ MPS_Steps,			8.0 },
	{ MPS_Sides,			6.0 },
	{ MPS_Leaves,			15.0 },
	{ MPS_LeafSize,			0.3 },
	{ MPS_LeafAngle,		80.0 },
	{ MPS_TopAngle,			18.0 },
	{ MPS_TopSize,			0.75 },
	{ MPS_LeavesFrom,		0.14 },
	{ MPS_LeafDroop,		0.15 },
	{ MPS_LeafWidth,		0.48 },
	{ MPS_LeafWidest,		0.48 },
	{ MPS_LeafPoint,		0.9 },
	{ MPS_LeafFold,			18.0 },
	{ MPS_LeafCurl,			28.0 },
	{ MPS_LeafRows,			5.0 },
};

//Many long narrow fronds from one point, which arch over until their ends hang.
static const SGeneratorValue gasBostonFernShape[] =
{
	{ MPS_Size,				0.9 },
	{ MPS_Stems,			1.0 },
	{ MPS_Height,			0.0 },
	{ MPS_Lean,				0.0 },
	{ MPS_Leaves,			44.0 },
	{ MPS_LeafSize,			0.9 },
	{ MPS_LeafAngle,		66.0 },
	{ MPS_TopAngle,			8.0 },
	{ MPS_TopSize,			0.8 },
	{ MPS_LeafDroop,		0.0 },
	{ MPS_LeafWidth,		0.2 },
	{ MPS_LeafWidest,		0.4 },
	{ MPS_LeafPoint,		0.7 },
	{ MPS_Leaflets,			24.0 },
	{ MPS_LeafFold,			8.0 },
	{ MPS_LeafCurl,			95.0 },
};


//What the barks are like that several have, and then those that only one has.
static const SSolidBarkForm	gsStalk				= { { 0.02f, 0.25f, 0.02f }, 0.0f, 0.0f, 0.02f, 0.0f };  //Plain, a little lighter and darker along it.
static const SSolidBarkForm	gsShortStalk		= { { 0.02f, 0.2f, 0.02f }, 0.0f, 0.0f, 0.02f, 0.0f };
static const SSolidBarkForm	gsLongStalk			= { { 0.02f, 0.3f, 0.02f }, 0.0f, 0.0f, 0.02f, 0.0f };
static const SSolidBarkForm	gsMosoBambooStem	= { { 0.6f, 0.32f, 0.6f }, 0.012f, 0.0f, 0.0f, 0.0f };  //A ring at each joint, all the way round.
static const SSolidBarkForm	gsMaizeStem			= { { 0.5f, 0.16f, 0.5f }, 0.01f, 0.0f, 0.0f, 0.0f };
static const SSolidBarkForm	gsPalmTrunk			= { { 0.6f, 0.09f, 0.2f }, 0.012f, 0.014f, 0.03f, 0.0f };
static const SSolidBarkForm	gsCoconutPalmTrunk	= { { 0.6f, 0.07f, 0.2f }, 0.01f, 0.01f, 0.03f, 0.0f };
static const SSolidBarkForm	gsDatePalmTrunk		= { { 0.12f, 0.1f, 0.12f }, 0.02f, 0.03f, 0.03f, 0.0f };


//What the flowers' centres are of, and then the flowers.
static const SSolidBarkForm	gsDaisyFloret		= { { 0.16f, 0.16f, 0.16f }, 0.03f, 0.02f, 0.03f, 0.0f };
static const SSolidBarkForm	gsFoxgloveFloret	= { { 0.3f, 0.3f, 0.3f }, 0.06f, 0.0f, 0.05f, 0.0f };
static const SSolidBarkForm	gsRoseFloret		= { { 0.2f, 0.2f, 0.2f }, 0.04f, 0.02f, 0.03f, 0.0f };
static const SSolidBarkForm	gsCentre			= { { 0.2f, 0.2f, 0.2f }, 0.04f, 0.0f, 0.03f, 0.0f };

static const SSolidBark	gsDaisyCentre		= { { 226, 176, 40 }, { 168, 116, 22 }, &gsDaisyFloret };
static const SSolidBark	gsFoxgloveCentre	= { { 224, 206, 214 }, { 128, 40, 96 }, &gsFoxgloveFloret };
static const SSolidBark	gsRoseCentre		= { { 210, 168, 70 }, { 150, 104, 34 }, &gsRoseFloret };
static const SSolidBark	gsKingProteaCentre	= { { 240, 224, 206 }, { 206, 140, 140 }, &gsCentre };

static const SPlantFlower	gsDaisyFlower			= { { { 236, 236, 228 }, { 214, 214, 206 }, 0.2f }, &gsDaisyCentre };
static const SPlantFlower	gsFoxgloveFlower		= { { { 172, 74, 148 }, { 206, 130, 188 }, 0.25f }, &gsFoxgloveCentre };
static const SPlantFlower	gsReedsFlower			= { { { 142, 112, 92 }, { 112, 84, 72 }, 0.2f } };
static const SPlantFlower	gsRoseFlower			= { { { 168, 30, 42 }, { 142, 22, 36 }, 0.3f }, &gsRoseCentre };
static const SPlantFlower	gsLavenderFlower		= { { { 122, 90, 184 }, { 92, 62, 152 }, 0.2f } };
static const SPlantFlower	gsHydrangeaFlower		= { { { 108, 138, 212 }, { 150, 168, 226 }, 0.25f } };
static const SPlantFlower	gsKingProteaFlower		= { { { 222, 128, 140 }, { 240, 196, 190 }, 0.35f }, &gsKingProteaCentre };
static const SPlantFlower	gsPampasGrassFlower		= { { { 238, 230, 208 }, { 222, 208, 178 }, 0.15f } };
static const SPlantFlower	gsWheatFlower			= { { { 216, 178, 88 }, { 188, 146, 62 }, 0.2f } };
static const SPlantFlower	gsFountainGrassFlower	= { { { 206, 170, 160 }, { 178, 136, 130 }, 0.2f } };
static const SPlantFlower	gsMaizeFlower			= { { { 206, 184, 112 }, { 178, 150, 84 }, 0.2f } };
static const SPlantFlower	gsRedGrassFlower		= { { { 146, 78, 58 }, { 114, 58, 46 }, 0.2f } };
static const SPlantFlower	gsSpinifexFlower		= { { { 216, 190, 124 }, { 186, 156, 96 }, 0.2f } };
static const SPlantFlower	gsFeatherGrassFlower	= { { { 240, 238, 228 }, { 224, 220, 204 }, 0.2f } };
static const SPlantFlower	gsBermudaGrassFlower	= { { { 128, 104, 104 }, { 98, 76, 82 }, 0.2f } };


static const SPlantHabitat gsReedsHabitat = { "Most of the world", "Temperate to tropical, in full sun", "Wetland, in water as deep as a metre" };
static const SPlantHabitat gsDaisyHabitat = { "Europe and western Asia", "Temperate, in full sun", "Meadows and roadsides, on most soils" };
static const SPlantHabitat gsFoxgloveHabitat = { "Western Europe and north Africa", "Temperate, in part sun to deep shade", "Acid soil, in open woods, heaths and rocky slopes" };
static const SPlantHabitat gsRoseHabitat = { "South-western China", "Warm temperate, in full sun", "Thickets, on soil that drains well" };
static const SPlantHabitat gsCoconutPalmHabitat = { "South-east Asia, New Guinea and the south-west Pacific", "Tropical, humid and sunny", "Sandy shores, and it bears salt" };
static const SPlantHabitat gsDatePalmHabitat = { "The Gulf States and Iraq to Pakistan and India", "Hot desert, with little rain", "Deep sandy alkaline soil with water under it, as in an oasis" };
static const SPlantHabitat gsLavenderHabitat = { "The Mediterranean", "Wet winters and hot dry summers, in full sun", "Dry soil that drains well, neutral to limy" };
static const SPlantHabitat gsHydrangeaHabitat = { "Japan", "Mild and moist, by the sea or in part shade", "Moist soil, and its flowers are blue where that is acid" };
static const SPlantHabitat gsKingProteaHabitat = { "The Cape of South Africa", "Dry summers and wet winters, with fires it grows again after", "Fynbos, on poor acid sandy soil" };
static const SPlantHabitat gsPampasGrassHabitat = { "Southern South America, with the Pampas", "Temperate to subtropical, in full sun", "Moist ground, mostly along rivers" };
static const SPlantHabitat gsMosoBambooHabitat = { "China and Taiwan", "Warm temperate to subtropical, with plenty of rain", "Hill slopes, on deep moist soil" };
static const SPlantHabitat gsWheatHabitat = { "Only farms, and first south of the Caucasus", "Temperate, with a dry end to its summer", "Ploughed loam that drains well" };
static const SPlantHabitat gsFountainGrassHabitat = { "East and tropical Africa and south-west Asia", "Hot and dry, in full sun", "Open scrub" };
static const SPlantHabitat gsPapyrusHabitat = { "Africa", "Tropical to subtropical, in full sun", "Swamps, and the shallow edges of lakes and rivers" };
static const SPlantHabitat gsBlueFescueHabitat = { "France, Italy, Spain and Switzerland", "Dry and sunny", "Poor soil that drains well" };
static const SPlantHabitat gsMaizeHabitat = { "Only farms, and first in southern Mexico", "Warm, without frost, in full sun", "Rich moist soil that drains well" };
static const SPlantHabitat gsRedGrassHabitat = { "Africa, Asia and Australia", "Temperate to tropical, and it bears drought", "Grassland and open woodland, on sand to heavy clay" };
static const SPlantHabitat gsSpinifexHabitat = { "Mainland Australia", "Dry, with 200 to 400 mm of rain a year", "Sandy soil, under mallee or in open hummock grassland" };
static const SPlantHabitat gsFeatherGrassHabitat = { "Hungary and Slovakia to Mongolia", "Dry", "Steppe, on sandy ground" };
static const SPlantHabitat gsKentuckyBluegrassHabitat = { "Europe, north Asia and the mountains of north-west Africa", "Cool and moist", "Meadows and lawns, on fertile soil that drains well" };
static const SPlantHabitat gsBermudaGrassHabitat = { "Europe, Africa, Asia and Australia", "Warm to tropical, in full sun, and brown in a cold or dry season", "Lawns and bare ground, with roots to 2 m for a drought" };
static const SPlantHabitat gsStAugustineGrassHabitat = { "Both sides of the Atlantic Ocean", "Tropical to subtropical", "Most soils, from acid to limy, and warm lawns" };
static const SPlantHabitat gsRubberPlantHabitat = { "Nepal to south-west China, Java and Sumatra", "Wet tropical, and it bears shade while it's young", "Rainforest, often in the fork of another tree at first" };
static const SPlantHabitat gsBostonFernHabitat = { "Florida, the West Indies and Mexico to South America", "Tropical to subtropical and humid, in part shade", "Damp forests and swamps, on the ground or on a trunk" };


static const SPlantSpecies gasPlantKinds[] =
{
	{
		"Grass", GENERATOR_VALUES(gasGrassShape), { 0.5f },
		{ { 104, 134, 58 }, { 88, 116, 50 }, &gsLongStalk },
		{ { 92, 132, 48 }, { 106, 146, 58 }, 0.3f },
	},
	{
		"Reeds", GENERATOR_VALUES(gasReedsShape), { 0.6f },
		{ { 142, 146, 82 }, { 116, 116, 66 }, &gsStalk },
		{ { 118, 136, 66 }, { 130, 148, 78 }, 0.25f }, &gsReedsFlower, "Phragmites australis", &gsReedsHabitat, 4.0f,
	},
	{
		"Fern", GENERATOR_VALUES(gasFernShape), { 0.08f },
		{ { 86, 92, 46 }, { 66, 60, 34 }, &gsShortStalk },
		{ { 66, 118, 42 }, { 112, 120, 62 }, 0.3f },
	},
	{
		"Leafy", GENERATOR_VALUES(gasLeafyShape), { 0.2f },
		{ { 92, 124, 58 }, { 74, 98, 48 }, &gsShortStalk },
		{ { 54, 112, 44 }, { 134, 170, 96 }, 0.5f },
	},
	{
		"Palm", GENERATOR_VALUES(gasPalmShape), { 0.5f },
		{ { 138, 120, 96 }, { 78, 64, 50 }, &gsPalmTrunk },
		{ { 74, 116, 48 }, { 146, 156, 84 }, 0.45f },
	},
	{
		"Daisy", GENERATOR_VALUES(gasDaisyShape), { 0.5f },
		{ { 96, 128, 62 }, { 78, 104, 52 }, &gsShortStalk },
		{ { 66, 112, 46 }, { 104, 142, 72 }, 0.35f }, &gsDaisyFlower, "Leucanthemum vulgare", &gsDaisyHabitat, 0.6f,
	},
	{
		"Foxglove", GENERATOR_VALUES(gasFoxgloveShape), { 0.25f },
		{ { 104, 132, 74 }, { 86, 108, 62 }, &gsShortStalk },
		{ { 76, 116, 58 }, { 132, 160, 104 }, 0.2f }, &gsFoxgloveFlower, "Digitalis purpurea", &gsFoxgloveHabitat, 1.5f,
	},
	{
		"Rose", GENERATOR_VALUES(gasRoseShape), { 0.4f },
		{ { 84, 106, 52 }, { 92, 66, 44 }, &gsShortStalk },
		{ { 44, 88, 40 }, { 96, 128, 76 }, 0.4f }, &gsRoseFlower, "Rosa chinensis", &gsRoseHabitat, 1.5f,
	},
	{
		"Coconut palm", GENERATOR_VALUES(gasCoconutPalmShape), { 0.5f },
		{ { 156, 142, 122 }, { 104, 90, 76 }, &gsCoconutPalmTrunk },
		{ { 88, 128, 46 }, { 168, 168, 84 }, 0.45f }, NULL, "Cocos nucifera", &gsCoconutPalmHabitat, 22.0f,
	},
	{
		"Date palm", GENERATOR_VALUES(gasDatePalmShape), { 0.6f },
		{ { 132, 108, 84 }, { 70, 54, 42 }, &gsDatePalmTrunk },
		{ { 104, 126, 88 }, { 158, 156, 104 }, 0.4f }, NULL, "Phoenix dactylifera", &gsDatePalmHabitat, 22.0f,
	},
	{
		"Lavender", GENERATOR_VALUES(gasLavenderShape), { 0.5f },
		{ { 112, 128, 92 }, { 90, 104, 74 }, &gsStalk },
		{ { 122, 140, 108 }, { 150, 162, 132 }, 0.2f }, &gsLavenderFlower, "Lavandula angustifolia", &gsLavenderHabitat, 1.5f,
	},
	{
		"Hydrangea", GENERATOR_VALUES(gasHydrangeaShape), { 0.2f },
		{ { 104, 116, 66 }, { 92, 84, 56 }, &gsStalk },
		{ { 62, 112, 48 }, { 124, 156, 86 }, 0.35f }, &gsHydrangeaFlower, "Hydrangea macrophylla", &gsHydrangeaHabitat, 3.0f,
	},
	{
		"King protea", GENERATOR_VALUES(gasKingProteaShape), { 0.6f },
		{ { 150, 86, 66 }, { 112, 66, 50 }, &gsStalk },
		{ { 84, 118, 66 }, { 160, 140, 90 }, 0.4f }, &gsKingProteaFlower, "Protea cynaroides", &gsKingProteaHabitat, 1.0f,
	},
	{
		"Pampas grass", GENERATOR_VALUES(gasPampasGrassShape), { 0.6f },
		{ { 176, 168, 112 }, { 150, 140, 92 }, &gsStalk },
		{ { 122, 142, 84 }, { 140, 156, 100 }, 0.25f }, &gsPampasGrassFlower, "Cortaderia selloana", &gsPampasGrassHabitat, 3.0f,
	},
	{
		"Moso bamboo", GENERATOR_VALUES(gasMosoBambooShape), { 0.4f },
		{ { 126, 154, 72 }, { 196, 200, 150 }, &gsMosoBambooStem },
		{ { 98, 142, 52 }, { 140, 170, 84 }, 0.2f }, NULL, "Phyllostachys edulis", &gsMosoBambooHabitat, 21.0f,
	},
	{
		"Wheat", GENERATOR_VALUES(gasWheatShape), { 0.6f },
		{ { 206, 176, 98 }, { 176, 144, 74 }, &gsStalk },
		{ { 198, 172, 96 }, { 210, 186, 116 }, 0.2f }, &gsWheatFlower, "Triticum aestivum", &gsWheatHabitat, 1.2f,
	},
	{
		"Fountain grass", GENERATOR_VALUES(gasFountainGrassShape), { 0.5f },
		{ { 164, 150, 96 }, { 134, 120, 76 }, &gsStalk },
		{ { 104, 136, 62 }, { 126, 152, 80 }, 0.25f }, &gsFountainGrassFlower, "Cenchrus setaceus", &gsFountainGrassHabitat, 0.9f,
	},
	{
		"Papyrus", GENERATOR_VALUES(gasPapyrusShape), { 0.5f },
		{ { 92, 136, 58 }, { 72, 112, 48 }, &gsStalk },
		{ { 112, 150, 62 }, { 130, 164, 80 }, 0.2f }, NULL, "Cyperus papyrus", &gsPapyrusHabitat, 4.5f,
	},
	{
		"Blue fescue", GENERATOR_VALUES(gasBlueFescueShape), { 0.5f },
		{ { 120, 146, 140 }, { 96, 122, 118 }, &gsStalk },
		{ { 122, 154, 158 }, { 146, 174, 176 }, 0.2f }, NULL, "Festuca glauca", &gsBlueFescueHabitat, 0.22f,
	},
	{
		"Maize", GENERATOR_VALUES(gasMaizeShape), { 0.6f },
		{ { 120, 150, 66 }, { 150, 170, 96 }, &gsMaizeStem },
		{ { 74, 124, 44 }, { 148, 176, 98 }, 0.4f }, &gsMaizeFlower, "Zea mays", &gsMaizeHabitat, 2.6f,
	},
	{
		"Red grass", GENERATOR_VALUES(gasRedGrassShape), { 0.6f },
		{ { 176, 120, 74 }, { 146, 92, 58 }, &gsStalk },
		{ { 104, 128, 82 }, { 142, 138, 84 }, 0.3f }, &gsRedGrassFlower, "Themeda triandra", &gsRedGrassHabitat, 1.1f,
	},
	{
		"Spinifex", GENERATOR_VALUES(gasSpinifexShape), { 0.6f },
		{ { 206, 184, 124 }, { 176, 152, 96 }, &gsStalk },
		{ { 104, 126, 82 }, { 142, 150, 104 }, 0.25f }, &gsSpinifexFlower, "Triodia scariosa", &gsSpinifexHabitat, 1.5f,
	},
	{
		"Feather grass", GENERATOR_VALUES(gasFeatherGrassShape), { 0.6f },
		{ { 158, 160, 104 }, { 132, 134, 84 }, &gsStalk },
		{ { 104, 126, 72 }, { 138, 150, 98 }, 0.3f }, &gsFeatherGrassFlower, "Stipa pennata", &gsFeatherGrassHabitat, 0.75f,
	},
	{
		"Kentucky bluegrass", GENERATOR_VALUES(gasKentuckyBluegrassShape), { 0.5f },
		{ { 84, 124, 58 }, { 66, 102, 46 }, &gsStalk },
		{ { 48, 96, 42 }, { 84, 128, 64 }, 0.3f }, NULL, "Poa pratensis", &gsKentuckyBluegrassHabitat, 0.09f,
	},
	{
		"Bermuda grass", GENERATOR_VALUES(gasBermudaGrassShape), { 0.6f },
		{ { 138, 146, 92 }, { 112, 118, 74 }, &gsStalk },
		{ { 92, 130, 74 }, { 132, 156, 104 }, 0.3f }, &gsBermudaGrassFlower, "Cynodon dactylon", &gsBermudaGrassHabitat, 0.15f,
	},
	{
		"St Augustine grass", GENERATOR_VALUES(gasStAugustineGrassShape), { 0.35f },
		{ { 142, 160, 88 }, { 116, 132, 70 }, &gsStalk },
		{ { 66, 118, 50 }, { 112, 152, 80 }, 0.35f }, NULL, "Stenotaphrum secundatum", &gsStAugustineGrassHabitat, 0.15f,
	},
	{
		"Rubber plant", GENERATOR_VALUES(gasRubberPlantShape), { 0.15f },
		{ { 124, 108, 82 }, { 92, 78, 60 }, &gsStalk },
		{ { 36, 84, 44 }, { 120, 148, 84 }, 0.4f }, NULL, "Ficus elastica", &gsRubberPlantHabitat, 30.0f,
	},
	{
		"Boston fern", GENERATOR_VALUES(gasBostonFernShape), { 0.15f },
		{ { 104, 112, 56 }, { 80, 76, 42 }, &gsShortStalk },
		{ { 84, 142, 52 }, { 128, 152, 78 }, 0.3f }, NULL, "Nephrolepis exaltata", &gsBostonFernHabitat, 0.9f,
	},
};


int32 NumPlantKinds(void) { return (int32)(sizeof(gasPlantKinds) / sizeof(SPlantSpecies)); }
const SPlantSpecies* GetPlantKind(int32 iKind) { return ((iKind >= 0) && (iKind < NumPlantKinds())) ? &gasPlantKinds[iKind] : NULL; }

