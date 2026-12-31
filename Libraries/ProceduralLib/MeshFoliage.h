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
#ifndef __MESH_FOLIAGE_H__
#define __MESH_FOLIAGE_H__
#include "Growth.h"
#include "MeshPart.h"


//Where a leaf is and which way it lies, or a flower.
struct SMeshLeaf
{
	SFloat32Vec3	sFoot;
	SFloat32Vec3	sAlong;  //A unit, from its foot.
	SFloat32Vec3	sFace;  //Roughly the way its face is, not along it.
	float32			fSize;  //Its length.
	int32			iVariant;  //0 to LEAF_VARIANTS - 1.
};


//How leaves are put on a growth's stems.  Angles are in radians.
struct SMeshFoliage
{
	int32	iPerJoint;  //Evenly round each joint of the stems that have leaves.  An end has one more, going on from it.
	int32	iYears;  //The stems that have them are those of so many last years.
	float32	fShoots;  //The share of those stems' shoots that have them: 1 for all.  A shoot is what a stem grew in a year.
	float32	fSize;  //A leaf's length, about.
	float32	fAngle;  //From its stem.
	float32	fDroop;  //How far it's turned down: 1 is as much down as along.
	int32	iMostFaces;  //About how many faces all of them have at most.  With more there are fewer leaves, and larger.
	uint32	uiSeed;
};


//What a plant has many of on its stems: leaves (CMeshLeaves) and flowers (CMeshFlowers).  It's where they go, and how many are kept
//when there'd be too many faces; what one is made of is the class's.
//Design page: Docs/libraries/procedurallib/leaves.md
class CMeshFoliage
{
protected:
	CMeshPart*	mpcPart;

public:
	virtual void	AddLeaf(SMeshLeaf* psPlace) =0;
	virtual int32	NumLeafFaces(void) =0;  //What one adds.

	void			AddFoliage(CGrowth* pcGrowth, SMeshFoliage* psFoliage, int32* piStop);
	float32			ShareKept(int64 iAll, int32 iMostFaces, float32* pfLarger);
	static float32	ShareFaces(int64 iAll, int32 iFaces, int32 iMostFaces, float32* pfLarger);  //The same of any that have iFaces each.

protected:
	bool			HasLeaves(CGrowth* pcGrowth, SGrowthPoint* psPoint, SMeshFoliage* psFoliage);
	void			PlaceLeaf(SMeshLeaf* psDest, SGrowthPoint* psPoint, SMeshFoliage* psFoliage, int32 iLeaf);
};


#endif // __MESH_FOLIAGE_H__

