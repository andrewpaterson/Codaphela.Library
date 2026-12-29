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
#ifndef __PLANT_PLACES_H__
#define __PLANT_PLACES_H__
#include "PlantSpecies.h"


//What a tree stands in, as a survey sorts them.
enum EPlantGround
{
	PGR_Street,  //A pavement, or beside a road.
	PGR_Park,
	PGR_Garden,
	PGR_Reserve,  //Ground that's left as it was, or nearly.

	PGR_NumGrounds,
};


//How wide a place is, from the widest to the last that's chosen.
enum EPlantPlaceKind
{
	PPK_Region,  //Several countries.
	PPK_Country,
	PPK_Province,
	PPK_City,
};


//A species found in a place today, wherever it came from.
struct SPlacePlant
{
	const char*	szLatin;  //As in SPlantSpecies, if the library has it.
	int32		aiCounted[PGR_NumGrounds];
};


//Somewhere trees are found.  Each is within a wider one, and those a survey counted have what it found.
struct SPlantPlace
{
	const char*			szName;
	EPlantPlaceKind		eKind;
	int32				iWithin;  //The place it's part of, before it in the list.  -1 for the widest.
	const SPlacePlant*	pasPlants;  //NULL for one with no survey of its own.
	int32				iNumPlants;
	const char*			szSource;  //Who counted them.  NULL if nobody did.
};


//One of the library's trees that a place has, and how many of it were counted there.
struct SPlaceTree
{
	int32	iSpecies;  //GetTreeSpecies.
	int32	iCounted;
};


//Design page: Docs/libraries/procedurallib/wood.md
int32				NumPlantPlaces(void);
const SPlantPlace*	GetPlantPlace(int32 iPlace);  //NULL past the last.
int32				FindPlantPlace(const char* szName);  //-1 for none.
bool				IsPlaceWithin(int32 iPlace, int32 iWider);  //True for the place itself.
bool				CanChoosePlace(int32 iPlace);  //Whether it's no wider than a province and something was counted in it.

//Those of a ground of the place, and of every place within it.
int32				CountPlaceTrees(int32 iPlace, EPlantGround eGround);  //Every one, whether the library has its species or not.
int32				CountPlaceSpecies(int32 iPlace, EPlantGround eGround, const char* szLatin);  //By its Latin name.  Every one for NULL.
int32				GetPlaceTrees(int32 iPlace, EPlantGround eGround, SPlaceTree* pasTrees, int32 iMost);  //The library's.  Returns how many species.
int32				PickPlaceTree(const SPlaceTree* pasTrees, int32 iNumTrees, uint32 uiChance);  //A species, each as likely as it was counted.  -1 for none.


#endif // __PLANT_PLACES_H__

