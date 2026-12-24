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
#ifndef __LEAF_H__
#define __LEAF_H__
#include "BaseLib/ArrayInt.h"
#include "BaseLib/ArrayTemplate.h"
#include "BaseLib/Float32Vec3.h"


#define LEAF_VARIANTS	4	//How many of a kind there are, a little unlike.


//A leaf's outline and how it's bent.  A leaf is 1 long, from its foot at the origin along y, and faces z.  Angles are in radians.
struct SLeaf
{
	float32	fWidth;  //Across its widest place, before its lobes.
	float32	fWidest;  //How far along that is, 0 to 1.
	float32	fPoint;  //How pointed its ends are: 0.5 blunt, 1 round, 2 and more drawn out.
	int32	iLobes;  //On each side: a few for an oak's, many shallow ones for teeth.
	float32	fLobeDepth;  //How far in it goes between them, a share of its width.
	int32	iLeaflets;  //Pairs of blades along a stalk, as a rowan's, a fern's or a fir's sprig, which reach where the edge would be; 0 for one blade.
	float32	fFold;  //How far each half turns up from the middle.
	float32	fCurl;  //How far it's bent back by its tip.
	int32	iRows;  //Of faces along a blade, 2 at least.  Lobes need two each and have them.

	void	Init(void);
};


//A corner of a leaf's: where it is, and in sFlat where it would be if the leaf were pressed flat, across and along, which is its place
//in the leaf's image.
struct SLeafCorner
{
	SFloat32Vec3	sPosition;
	SFloat32Vec3	sNormal;
	float32			fAcross;
	float32			fAlong;
};


typedef CArrayTemplate<SLeafCorner>	CArrayLeafCorner;


//One leaf's mesh, facing one way: a real shape and not a picture of one, as no renderer here cuts a shape out of a picture.
//
//Its edge is as far from the middle at each place along it as a formula says, so it never crosses itself, whatever the settings.
//Design page: Docs/libraries/procedurallib/leaves.md
class CLeaf
{
protected:
	SLeaf				msLeaf;
	CArrayLeafCorner	masCorners;
	CArrayInt			maiFaces;  //Three corners each, anticlockwise seen from z.

public:
	void			Init(SLeaf* psLeaf, uint32 uiSeed, int32 iVariant);
	void			Kill(void);

	size			NumCorners(void) const;
	SLeafCorner*	GetCorner(size uiCorner);
	size			NumFaces(void) const;
	int*			GetFace(size uiFace);  //Its three corners.
	void			GetExtent(float32* pfReach, float32* pfFrom, float32* pfTo);  //Pressed flat: how far across from its middle, and from where to where along.
	float32			Edge(float32 fAlong);  //How far the edge is from the middle there.

protected:
	int32			AddCorner(float32 fAcross, float32 fAlong);
	void			AddFace(int32 iCorner1, int32 iCorner2, int32 iCorner3);
	void			MakeBlade(void);
	void			MakeLeaflets(void);
	void			MakeStalk(float32 fTo);
	void			MakeLeaflet(float32 fFrom, float32 fAcross, float32 fAlong, float32 fHalf);
};


#endif // __LEAF_H__

