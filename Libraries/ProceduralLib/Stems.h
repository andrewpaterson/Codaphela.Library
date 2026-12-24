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
#ifndef __STEMS_H__
#define __STEMS_H__
#include "Growth.h"


//A place along a stem.
struct SStemJoint
{
	SFloat32Vec3	sPosition;
	float32			fRadius;
	float32			fAlong;  //How far it is from its stem's foot, along it.
	int32			iPoint;  //The growth's, -1 for a root's.
};


//A stem from its foot to its end: a trunk, a root, or a branch, whose first joint is on its parent's axis.
struct SStem
{
	int32	iFirst;  //Of the joints.
	int32	iNum;
	int32	iParent;  //The stem it's from, always before it; -1 for a trunk.
	int32	iOrder;  //0 for a trunk, 1 for a branch of it or a root.
	int32	iNumber;  //What's random about it is by this.
};


//How a trunk meets the ground.
struct SStemRoots
{
	int32	iRoots;  //On each trunk, 0 for none.
	float32	fFlare;  //How much wider a trunk is at its foot: 0 no wider, 1 twice as wide.
	float32	fReach;  //How far a root goes out, in the trunk's radii.
	uint32	uiSeed;
};


typedef CArrayLargeTemplate<SStemJoint>	CArrayStemJoint;
typedef CArrayLargeTemplate<SStem>		CArrayStem;


//A grown skeleton's points strung into stems, for wood to be made round: each trunk with the points its stem goes on through, then
//the branches, a stem's parent always before it.  A trunk widens towards the ground and has roots, which its growth hasn't.
//Design page: Docs/libraries/procedurallib/wood.md
class CStems
{
protected:
	CArrayStem		masStems;
	CArrayStemJoint	masJoints;

public:
	void		Init(void);
	void		Kill(void);

	void		Make(CGrowth* pcGrowth, SStemRoots* psRoots);
	SStem*		AddStem(int32 iParent, int32 iOrder, int32 iNumber);  //Its joints are added before another stem is.
	void		AddJoint(SStem* psStem, SFloat32Vec3* psPosition, float32 fRadius, int32 iPoint);

	lsize		NumStems(void) const;
	SStem*		GetStem(lsize uiStem);
	lsize		NumJoints(void) const;
	SStemJoint*	GetJoint(lsize uiJoint);
	int32		NumThicker(SStem* psStem, float32 fRadius);  //How many of its joints, from its foot, are at least so thick.

protected:
	void		Flare(SStem* psTrunk, SStemRoots* psRoots);
	void		AddRoots(int32 iTrunk, SStemRoots* psRoots);
};


#endif // __STEMS_H__

