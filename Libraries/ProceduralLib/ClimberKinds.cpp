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
#include "MeshClimber.h"
#include "ClimberKinds.h"


//Close to what it's on, all its shoots holding, with dark leaves of a few lobes.
static const SGeneratorValue gasIvyShape[] =
{
	{ MCS_Cling,			0.95 },
	{ MCS_Climb,			0.25 },
	{ MCS_Hang,				0.35 },
	{ MCS_LeafLobes,		2.0 },
	{ MCS_LeafLobeDepth,	0.35 },
	{ MCS_LeafWidth,		0.95 },
	{ MCS_LeafWidest,		0.3 },
	{ MCS_LeafPoint,		1.2 },
};

//Faster and straighter up, with red leaves of leaflets.
static const SGeneratorValue gasCreeperShape[] =
{
	{ MCS_Growth,			4.0 },
	{ MCS_Cling,			0.85 },
	{ MCS_Climb,			0.45 },
	{ MCS_Hang,				0.6 },
	{ MCS_Joint,			0.1 },
	{ MCS_LeafSize,			1.5 },
	{ MCS_Leaflets,			2.0 },
	{ MCS_LeafWidth,		0.9 },
	{ MCS_LeafDroop,		0.9 },
};

//Thicker stems, a quarter of them off the wall and arching over, with a rose here and there.
static const SGeneratorValue gasClimbingRoseShape[] =
{
	{ MCS_Growth,			3.0 },
	{ MCS_Stems,			5.0 },
	{ MCS_Cling,			0.75 },
	{ MCS_Climb,			0.4 },
	{ MCS_Hang,				0.25 },
	{ MCS_Thickness,		1.5 },
	{ MCS_LeafSize,			0.9 },
	{ MCS_Leaflets,			2.0 },
	{ MCS_LeafWidth,		0.6 },
	{ MCS_LeafYears,		2.0 },
	{ MCS_Flowers,			1.0 },
	{ MCS_FlowerSize,		0.45 },
	{ MCS_Petals,			6.0 },
	{ MCS_PetalRings,		3.0 },
	{ MCS_PetalsOpen,		75.0 },
	{ MCS_InnerOpen,		18.0 },
	{ MCS_PetalWidth,		0.95 },
};


static const SSolidBarkForm	gsVineBark			= { { 0.03f, 0.08f, 0.03f }, 0.004f, 0.003f, 0.03f, 0.0f };
static const SSolidBarkForm	gsClimbingRoseBark	= { { 0.03f, 0.08f, 0.03f }, 0.003f, 0.002f, 0.03f, 0.0f };


//What the flowers' centres are of, and then the flowers.
static const SSolidBarkForm	gsCentre	= { { 0.2f, 0.2f, 0.2f }, 0.04f, 0.0f, 0.03f, 0.0f };

static const SSolidBark	gsClimbingRoseCentre	= { { 206, 176, 70 }, { 140, 100, 30 }, &gsCentre };

static const SPlantFlower	gsClimbingRoseFlower	= { { { 224, 120, 146 }, { 236, 170, 184 }, 0.25f }, &gsClimbingRoseCentre };


static const SPlantSpecies gasClimberKinds[] =
{
	{
		"Ivy", GENERATOR_VALUES(gasIvyShape), { 0.03f },
		{ { 104, 88, 70 }, { 60, 48, 38 }, &gsVineBark },
		{ { 40, 78, 38 }, { 128, 152, 104 }, 0.45f },
	},
	{
		"Creeper", GENERATOR_VALUES(gasCreeperShape), { 0.05f },
		{ { 112, 82, 64 }, { 66, 46, 36 }, &gsVineBark },
		{ { 150, 46, 34 }, { 200, 110, 70 }, 0.35f },
	},
	{
		"Climbing rose", GENERATOR_VALUES(gasClimbingRoseShape), { 0.05f },
		{ { 86, 104, 58 }, { 70, 70, 44 }, &gsClimbingRoseBark },
		{ { 58, 98, 48 }, { 120, 146, 88 }, 0.4f }, &gsClimbingRoseFlower,
	},
};


int32 NumClimberKinds(void) { return (int32)(sizeof(gasClimberKinds) / sizeof(SPlantSpecies)); }
const SPlantSpecies* GetClimberKind(int32 iKind) { return ((iKind >= 0) && (iKind < NumClimberKinds())) ? &gasClimberKinds[iKind] : NULL; }

