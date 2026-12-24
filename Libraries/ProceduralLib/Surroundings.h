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
#ifndef __SURROUNDINGS_H__
#define __SURROUNDINGS_H__
#include "BaseLib/ArrayTemplate.h"
#include "StandardLib/Array.h"
#include "SupportLib/MeshFaceTree.h"


typedef CArrayLargeTemplate<SFloat32Vec3>	CArraySurroundingPositions;


//One of the meshes about something: its corners where it is, and a tree of its faces there.
class CSurrounding : public CObject
{
CONSTRUCTABLE(CSurrounding);
DESTRUCTABLE(CSurrounding);
public:
	CMesh*						mpcMesh;  //Which outlives this.
	CArraySurroundingPositions	masPositions;
	CMeshFaceTree				mcTree;

	void	Init(CMesh* pcMesh, SFloat4x4* psPlace);
	void	Class(void) override;
	void	Free(void) override;
};


//Where the sun is, and how much of the light of an open place is its, the rest being the sky's.
struct SSurroundingsSun
{
	SFloat32Vec3	sTowards;  //A unit.
	float32			fShare;

	void	Point(float32 fAround, float32 fHeight, float32 fItsShare);  //Angles in radians, fHeight up from level.
};


//How much light reaches a place.
struct SSurroundingsLight
{
	float32			fOpen;  //1 with nothing in the way, 0 for none.
	SFloat32Vec3	sPull;  //Level, away from what's in the way: none in the open or where it's dark all round, up to about 1.
};


//The meshes about something that grows: what they leave of the light at a place, and what of them is in the way.  Each is placed in the
//space of what grows, where up is y.
//
//The light is found by rays, spread over the sky as an overcast one is bright, and one to the sun.  A face shades from both sides.
//
//It's made for one growth and never saved.  It holds the meshes by plain pointers, as it's made on a thread that may not own them, so they
//have to outlive it.
//Design page: Docs/libraries/procedurallib/growth.md
class CSurroundings : public CObject
{
CONSTRUCTABLE(CSurroundings);
DESTRUCTABLE(CSurroundings);
protected:
	CArray<CSurrounding>	mapMeshes;

public:
	void	Init(void);
	void	Class(void) override;
	void	Free(void) override;

	void	Add(CMesh* pcMesh, SFloat4x4* psPlace);
	size	NumMeshes(void);
	void	GetLight(SFloat32Vec3* psPosition, float32 fFrom, SSurroundingsSun* psSun, SSurroundingsLight* psLight);  //What's nearer than fFrom isn't in the way.
	bool	Meets(SFloat32Vec3* psFrom, SFloat32Vec3* psTo, bool bBackFaces, SFloat32Vec3* psNormal, float32* pfDistance = NULL);  //psNormal is on psFrom's side of the first face between them.
	bool	Nearest(SFloat32Vec3* psPosition, float32 fWithin, SFloat32Vec3* psOn);
	float32	GetLowest(void);  //The height of the lowest corner there is, 0 for none.

protected:
	bool	IsBlocked(SFloat32Vec3* psPosition, float32 fFrom, SFloat32Vec3* psDirection);
};


#endif // __SURROUNDINGS_H__

