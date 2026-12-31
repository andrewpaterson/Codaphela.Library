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
#ifndef __GROWTH_H__
#define __GROWTH_H__
#include "BaseLib/ArrayTemplate.h"
#include "BaseLib/Float32Vec3.h"
#include "GrowthShade.h"
#include "Surroundings.h"


#define GROWTH_MOST_BUDS	8		//The most buds a joint may have.
#define GROWTH_MOST_POINTS	200000	//It grows no more once it has as many.
#define GROWTH_SIDES		4


//How a climber holds on.  What it holds is its surroundings, and the ground.
struct SGrowthClimb
{
	bool	bClimbs;  //False for a plant that stands by itself, which has no use for the rest.
	float32	fCling;  //0 to 1: how many of its shoots hold on.  The others go off into the air.
	float32	fRise;  //How strongly those that hold go up what they hold, or down if it's below 0.
	float32	fHang;  //How strongly a shoot in the air bends down.
	float32	fReach;  //How far off a shoot turns to something to hold, in lengths of stem.
};


//The shape a plant is clipped to each year, as a hedge is: a block over the ground, round all that are planted.
struct SGrowthClip
{
	float32	fHigh;  //0 for a plant that isn't clipped, which has no use for the rest.
	float32	fOut;  //How far out from the outermost planted it goes, at the ground.
	float32	fTaper;  //0 to 1: how much of that is gone at the top.
	float32	fRound;  //0 to 1: how round its edges are, from none to as round as there's room for.

	bool	IsInside(SFloat32Vec3* psOut, float32 fBack) const;  //psOut is how far it is out from the outermost planted, x and z not below 0.  With fBack off each side.
};


//How a plant grows.  Angles are in radians.
struct SGrowth
{
	uint32	uiSeed;
	float32	fLength;  //A length of stem's, between joints: the unit it grows by.
	float32	fTwig;  //The radius of a stem with one leaf's worth above it.
	float32	fThicken;  //How a branch's thickness is had from those it carries: their radii to this power are added.  2 to 3; less is thicker.
	float32	fVigour;  //Lengths of stem a year for each bud in full light.
	float32	fTrunk;  //0 to 1: how much of what reaches a fork goes on along the stem and not to its side.  Over a half, one straight trunk.
	int32	iBuds;  //At each joint, evenly round it.
	float32	fTurn;  //Of each joint's buds from the last one's, round the stem.
	float32	fAngle;  //Of a side branch from its stem.
	float32	fLight;  //How strongly it bends to the light,
	float32	fRise;  //and side branches up, or down if it's below 0.
	float32	fWander;  //How far each length turns at random.
	float32	fForks;  //The chance that a stem's end dies each year, so its sides take over.
	float32	fShade;  //How much of the light each length of stem takes from what's under it.
	float32	fShed;  //A branch with less light than this for each of its lengths is shed.
	int32	iBudYears;  //How many years a bud waits to grow before it dies.

	SSurroundingsSun	sSun;  //Which matters only through what's in its way.
	SGrowthClimb		sClimb;
	SGrowthClip			sClip;

	void	Init(void);  //A broad tree of the temperate kind.
};


//A joint of the plant, and the length of stem that ends there.  One planted has no stem, and no parent.
struct SGrowthPoint
{
	SFloat32Vec3	sPosition;
	SFloat32Vec3	sDirection;  //The stem's, a unit, away from the root.
	SFloat32Vec3	sSide;  //A unit across it, on the side of its first bud, and leaf.
	float32			fRadius;
	int32			iParent;  //-1 for one planted.  Always before it.
	int32			iNext;  //Where its stem goes on, -1 at an end.
	int32			iYear;  //Which it grew in, the first being 1; 0 for one planted.
	int32			iOrder;  //0 on a trunk, 1 on a branch of it.
	int32			iNumber;  //Of all there have been, those shed too: what's random about it is by this.

	int32			iCarried;  //Lengths of stem there have been above it, and itself: its thickness.  Those shed still count.
	uint32			uiBuds;  //The buds at it still waiting, a bit each.
	bool			bEnd;  //Its stem may go on from it.

	SSurroundingsLight	sLight;  //What the surroundings leave of it.
	SFloat32Vec3		sOff;  //A climber's that holds something: a unit, away from what it holds.  None for any other.
};


typedef CArrayLargeTemplate<SGrowthPoint>	CArrayGrowthPoint;


//What a point's part of the plant has each year, while it's worked out.
struct SGrowthFlow
{
	float32	fLit;  //The light at it: 1 for full.
	float32	fLight;  //All the light the buds from it on have, by what it's worth to them,
	float32	fAll;  //and as it is.
	float32	fShare;  //The growth that comes to it.
	int32	iLengths;  //In it and all above.
	float32	fWeights;  //What fShare is shared by: its stem's, its branches' and its buds'.
	bool	bShed;
};


typedef CArrayLargeTemplate<SGrowthFlow>	CArrayGrowthFlow;


//A plant's stems grown from settings and a seed, a year at a time (Palubicki 2009, "Self-organizing tree models for image
//synthesis").  Each year:
//
//- every bud has the light at it, which the parts above it take from it (CGrowthShade);
//- the light is added up from the ends to the root, and comes back as growth, shared at each fork by the light each way and how
//  much is kept for the stem (fTrunk);
//- a bud that has enough grows a shoot of so many lengths, which bends to the light and up or down;
//- a branch that has too little light for its size is shed.
//
//One that's clipped (SGrowthClip) is first cut back to a little inside its shape, and the buds at each cut wake.  Its shoots go no farther out than the
//shape, so what's seen of it is that year's.
//
//So what shape it has comes of where there was light, and one beside another plant grows away from it.  Meshes about it (SetSurroundings) shade
//it too, and a shoot that would go into one turns along it, or stops.
//
//A shoot that would go under the ground, the lowest place planted, stops there.
//
//A climber (SGrowthClimb) holds on to what's about it.  A shoot of its that holds goes along the surface, as far off it as its thinnest stem is
//thick, over edges and round corners.  One that doesn't goes off it and hangs.  One planted on top of something has its ground at the lowest of
//what's about it.
//
//What comes out is points with a position, a direction, a thickness, a parent and the year each grew in: where the wood goes and where the leaves do.
//
//The same settings and seed make the same points, and one grown for more years passes through what one grown for fewer is.
//Design page: Docs/libraries/procedurallib/growth.md
class CGrowth
{
protected:
	SGrowth				msGrowth;
	CArrayGrowthPoint	masPoints;
	CArrayGrowthFlow	masFlows;  //One for each point.
	CGrowthShade		mcShade;
	CGrowthShade		macSides[GROWTH_SIDES];  //The same looked at from each side, for one that's clipped.  Its up is out of that side.
	int32				miYear;
	int32				miNumbers;  //Given so far.
	float32				mfGround;  //The height of the lowest planted: nothing grows under it.
	SFloat32Vec3		msLeast;  //The box round all that are planted.
	SFloat32Vec3		msMost;
	bool				mbCut;  //This year.
	CSurroundings*		mpcSurroundings;  //NULL for none.

public:
	void			Init(SGrowth* psGrowth);
	void			Kill(void);

	void			SetSurroundings(CSurroundings* pcSurroundings);  //Before anything's planted.  It outlives the growing.
	void			Plant(SFloat32Vec3* psPosition);
	void			AddShade(SFloat32Vec3* psPosition, int32 iTimes);  //Something else there takes as much of the light as so many lengths of stem.
	bool			Grow(int32 iYears, int32* piStop = NULL);  //That many more.  False if piStop, which another thread may set, stopped it.

	lsize			NumPoints(void) const;
	SGrowthPoint*	GetPoint(lsize uiPoint);
	int32			GetYear(void) const;
	SGrowth*		GetGrowth(void);
	void			BudDirection(SFloat32Vec3* psDest, SGrowthPoint* psPoint, int32 iBud);

protected:
	void			GrowYear(void);
	void			GatherLight(void);
	bool			Clip(void);  //False if there was nothing to cut.
	void			OutOfPlanted(SFloat32Vec3* psDest, SFloat32Vec3* psPosition);  //What SGrowthClip has.
	float32			GetSideLight(SFloat32Vec3* psPosition);
	void			Shade(SFloat32Vec3* psPosition, int32 iTimes);
	bool			IsClear(SFloat32Vec3* psPosition, float32 fBack);  //Of being clipped.
	bool			Shed(void);
	bool			Remove(void);  //What has bShed.
	void			ShareGrowth(void);
	void			GrowShoots(void);
	void			GrowShoot(int32 iFrom, int32 iBud, float32 fShare);
	bool			StepClear(SFloat32Vec3* psDirection, int32 iFrom, float32 fLength, SFloat32Vec3* psTo);  //False if there's nowhere for it to go.
	bool			StepHeld(SFloat32Vec3* psDirection, int32 iFrom, float32 fLength, SFloat32Vec3* psTo, SFloat32Vec3* psOff);
	void			LetGo(SFloat32Vec3* psDirection, SGrowthPoint* psFrom);
	void			TurnToHold(SFloat32Vec3* psDirection, SGrowthPoint* psFrom);
	void			TurnAlong(SFloat32Vec3* psDirection, SFloat32Vec3* psOff, int32 iFrom);
	bool			RestOn(SFloat32Vec3* psPosition, float32 fWithin, SFloat32Vec3* psOff);  //False if there's nothing so near.
	bool			NearestToHold(SFloat32Vec3* psPosition, float32 fWithin, SFloat32Vec3* psOn, SFloat32Vec3* psOff);
	void			StandOn(SGrowthPoint* psPlanted);
	void			CountCarried(int32 iFirstNew);
	bool			TurnAside(SFloat32Vec3* psDirection, int32 iFrom, float32 fLength);  //False if there's nowhere for it to go.
	void			FindLight(SGrowthPoint* psPoint);
	int32			AddPoint(int32 iFrom, int32 iOrder, SFloat32Vec3* psDirection, SFloat32Vec3* psPosition, SFloat32Vec3* psOff);
	void			SetRadii(void);
};


#endif // __GROWTH_H__

