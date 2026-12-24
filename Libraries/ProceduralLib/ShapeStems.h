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
#ifndef __SHAPE_STEMS_H__
#define __SHAPE_STEMS_H__
#include "SupportLib/Shape.h"
#include "Stems.h"


#define SHAPE_STEMS_LEAF	2	//The most lengths in a leaf of its tree of boxes.
#define SHAPE_STEMS_NEAR	64	//The most lengths near one point that are blended.


//A length of a stem between two of its joints: a round one, tapering, with a ball at each end.
struct SShapeStemLength
{
	SFloat32Vec3	sFrom;
	float32			fFrom;  //Its radius there,
	SFloat32Vec3	sAxis;  //the way it goes, a unit,
	float32			fLength;
	float32			fSlope;  //and how much its radius loses for each unit of it.
	SFloat32Vec3	sFromWay;  //The way its stem goes at its start and its end, turning evenly between.
	SFloat32Vec3	sToWay;
	float32			fAlong;  //From its stem's foot, to its start.
	float32			fBlend;  //How near its stem and those before it are blended from.
	int32			iStem;
};


//A box round lengths: a leaf's are iCount of them from iFirst, and another's two children are iFirst and the one after it.
struct SShapeStemBox
{
	SFloat32Bounds	sBounds;
	float32			fBlend;  //The most of its lengths'.
	int32			iFirst;
	int32			iCount;
};


//Where on a stem a point is nearest to.
struct SShapeStemPlace
{
	int32			iStem;
	float32			fAlong;  //From the stem's foot.
	float32			fRadius;  //The stem's there.
	SFloat32Vec3	sWay;  //The way it goes there, a unit.
	SFloat32Vec3	sCentre;  //On its axis.
	float32			fShare;  //How much of it there is over the places before it: the first has all.
};


typedef CArrayLargeTemplate<SShapeStemLength>	CArrayShapeStemLength;
typedef CArrayLargeTemplate<SShapeStemBox>		CArrayShapeStemBox;


//The thick part of a plant's stems as one solid, each branch blended into the one it's from.
//
//A stem is the nearest of its lengths, and stems are blended one after another in their order, each by a share of its own thickness at
//its foot (SMin's parabola).  Blending two distances so gives one that changes no faster than they do, so what comes out
//is a bound, as a mesher needs, whatever the number blended.
//
//Only the lengths near a point are asked: they're in a tree of boxes, and one further than the nearest by more than either's blend
//reaches can't matter.
//
//It's made for one mesh and never saved.
//Design page: Docs/libraries/procedurallib/wood.md
class CShapeStems : public CShape
{
CONSTRUCTABLE(CShapeStems);
DESTRUCTABLE(CShapeStems);
protected:
	CArrayShapeStemLength	masLengths;  //In the boxes' order.
	CArrayShapeStemBox		masBoxes;
	SFloat32Bounds			msBounds;

public:
	void	Init(CStems* pcStems, float32 fLeast, float32 fBlend);  //Of the stems as far as they're at least fLeast thick.  fBlend is a share of a branch's radius.
	void	Class(void) override;
	void	Free(void) override;

	float32	Distance(SFloat32Vec3* psPosition) override;
	void	Gradient(SFloat32Vec3* psDest, SFloat32Vec3* psPosition) override;
	void	GetBounds(SFloat32Bounds* psDest) override;
	int32	FindPlaces(SFloat32Vec3* psPosition, SShapeStemPlace* asPlaces, int32 iMost);  //On each stem blended there, in their order; how many.
	lsize	NumLengths(void) const;

protected:
	void	AddLengths(CStems* pcStems, int32 iStem, int32 iNum);
	void	MakeBoxes(void);
	void	SplitBox(int32 iBox);
	int32	FindNear(SFloat32Vec3* psPosition, int32* aiNear, float32* afNear);
	float32	Find(SFloat32Vec3* psPosition, SFloat32Vec3* psGradient);
	void	TurnEvenly(int32 iFirst);
};


#endif // __SHAPE_STEMS_H__

