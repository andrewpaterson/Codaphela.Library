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
#ifndef __GENERATOR_RANDOM_H__
#define __GENERATOR_RANDOM_H__


//What a random number is for: GeneratorRandom's iFor.  Two things with the same seed that aren't to come out alike each need a number of their own,
//so they're all here.  A new one goes after the last of what it's of, or starts a new hundred: a number that's changed makes everything drawn from it
//something else.  A tree's place and a stem's texture have had the same since they were made, which only a tree of seed 0 could show.
enum EGeneratorRandom
{
	//A rock's planes (CShapeRock).
	SRR_Narrow = 0,
	SRR_Tilt,
	SRR_Cut,
	SRR_CutDepth,

	//What's scattered (CMeshScatter).
	MSR_Face = 1,
	MSR_Across,
	MSR_Clump,
	MSR_Texture,
	MSR_Which,
	MSR_Size,
	MSR_Turn,
	MSR_Lean,

	//A variant of a leaf (CLeaf).
	LRN_Width = 200,
	LRN_Depth,
	LRN_Fold,
	LRN_Curl,

	//A shoot (CGrowth).
	GRN_Side = 1000,
	GRN_Angle,
	GRN_Turn,
	GRN_WanderX,
	GRN_WanderY,
	GRN_WanderZ,
	GRN_Fork,
	GRN_Cling,

	//A root (CStems).
	SRN_RootAround = 1100,
	SRN_RootReach,
	SRN_RootBend,

	//Where a tree of a stand is (CMeshTree).
	MTR_PlaceAround = 1200,
	MTR_PlaceOut,

	//Where in its texture a stem is read (CSolidStems), whatever the seed.
	SSR_Apart = 1200,

	//A leaf or a flower on a growth (CMeshFoliage).
	ERN_Kept = 2000,
	ERN_Variant,
	ERN_Size,
	ERN_Angle,
	ERN_Turn,
	ERN_Droop,
	ERN_FaceX,
	ERN_FaceZ,
	ERN_Shoot,

	//A stem of a plant, and what's on it (CMeshPlant).
	MPR_Around = 3000,
	MPR_Out,
	MPR_Lean,
	MPR_Length,
	MPR_LeafStart,
	MPR_LeafTurn,
	MPR_LeafAngle,
	MPR_LeafSize,
	MPR_LeafDroop,
	MPR_LeafVariant,
	MPR_LeafKept,
	MPR_FlowerTurn,
	MPR_FlowerAngle,
	MPR_FlowerSize,
	MPR_FlowerVariant,
	MPR_FlowerKept,
};


#endif // __GENERATOR_RANDOM_H__

