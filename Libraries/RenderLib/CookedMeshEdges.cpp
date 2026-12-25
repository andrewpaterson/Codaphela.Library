/** ---------------- COPYRIGHT NOTICE, DISCLAIMER, and LICENSE ------------- **

Copyright (c) 2026 Andrew Paterson

This file is part of The Codaphela Project: Codaphela RenderLib

Codaphela RenderLib is free software: you can redistribute it and/or modify
it under the terms of the GNU Lesser General Public License as published by
the Free Software Foundation, either version 3 of the License, or
(at your option) any later version.

Codaphela RenderLib is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU Lesser General Public License for more details.

You should have received a copy of the GNU Lesser General Public License
along with Codaphela RenderLib.  If not, see <http://www.gnu.org/licenses/>.

** ------------------------------------------------------------------------ **/
#include "BaseLib/HashSetTemplate.h"
#include "CookedMesh.h"


//Two triangles are in one plane if their normals are no further apart than this, a part of a radian, and face the same way.
#define COOKED_EDGE_FLAT	0.001f

//The other corner of a side that's been taken with the rest of its edge.
#define COOKED_EDGE_TAKEN	0xFFFFFFFF


//One side of a triangle, kept with its corner whose number is the lower: the other corner, and which of the mesh's indices the side
//starts at, which says the triangle too.
struct SCookedHalfEdge
{
	uint32	uiOther;
	uint32	uiIndex;
};


typedef CArrayTemplate<SCookedHalfEdge>		CArrayCookedHalfEdge;
typedef CHashSetTemplate<SFloat32Vec3>		CHashSetCookedPosition;


//////////////////////////////////////////////////////////////////////////
//
// Each vertex's corner of the shape: those in one place have one number,
// from 0.
//
//////////////////////////////////////////////////////////////////////////
void CCookedMesh::WeldPositions(CArrayCookedUint* pauiCorners)
{
	CHashSetCookedPosition	cPositions;
	SFloat32Vec3			sPosition;
	size					i;

	cPositions.Init();
	cPositions.Reserve(NumVertices());
	pauiCorners->Resize(NumVertices());
	for (i = 0; i < NumVertices(); i++)
	{
		//Told apart by their bytes, and -0 has others than 0.
		sPosition = *masPositions.Get(i);
		sPosition.x = (sPosition.x == 0.0f) ? 0.0f : sPosition.x;
		sPosition.y = (sPosition.y == 0.0f) ? 0.0f : sPosition.y;
		sPosition.z = (sPosition.z == 0.0f) ? 0.0f : sPosition.z;
		pauiCorners->SetValue(i, (uint32)cPositions.FindOrAddIndex(&sPosition));
	}
	cPositions.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Each triangle's normal, a unit, or zero for one with no area.
//
//////////////////////////////////////////////////////////////////////////
void CCookedMesh::FindFaceNormals(CArrayCookedVec3* pasNormals)
{
	SFloat32Vec3	sAlong;
	SFloat32Vec3	sAcross;
	SFloat32Vec3*	psFirst;
	SFloat32Vec3*	psNormal;
	uint32*			puiIndices;
	float32			fLength;
	size			i;

	pasNormals->Resize(NumTriangles());
	for (i = 0; i < NumTriangles(); i++)
	{
		puiIndices = mauiIndices.GetData() + i * 3;
		psFirst = masPositions.Get(puiIndices[0]);
		Float32Vec3Subtract(&sAlong, masPositions.Get(puiIndices[1]), psFirst);
		Float32Vec3Subtract(&sAcross, masPositions.Get(puiIndices[2]), psFirst);
		psNormal = pasNormals->Get(i);
		Float32Vec3Cross(psNormal, &sAlong, &sAcross);
		fLength = psNormal->Magnitude();
		if (fLength > 0.0f)
		{
			Float32Vec3Scale(psNormal, psNormal, 1.0f / fLength);
		}
	}
}


static bool CookedInOnePlane(SFloat32Vec3* psNormal, SFloat32Vec3* psOther)
{
	SFloat32Vec3	sCross;

	Float32Vec3Cross(&sCross, psNormal, psOther);
	return (Float32Vec3Dot(psNormal, psOther) > 0.0f) && (sCross.Magnitude() <= COOKED_EDGE_FLAT);
}


static size CookedNextCorner(size uiIndex) { return ((uiIndex % 3) == 2) ? uiIndex - 2 : uiIndex + 1; }


//////////////////////////////////////////////////////////////////////////
//
// The sides of all the triangles are put by the lower of their corners,
// counted first, so that an edge's are found among the few that share it.
// A triangle with no area has none.
//
//////////////////////////////////////////////////////////////////////////
void CCookedMesh::FindEdges(void)
{
	CArrayCookedUint		auiCorners;
	CArrayCookedUint		auiFirst;  //Where each corner's sides start in asHalves, and after the last where they all end.
	CArrayCookedVec3		asNormals;
	CArrayCookedHalfEdge	asHalves;
	SCookedHalfEdge*		psHalf;
	SCookedHalfEdge*		psOther;
	SFloat32Vec3*			psNormal;
	uint32*					puiFirst;
	uint32					uiFrom;
	uint32					uiTo;
	uint32					uiPlace;
	uint32					uiEdge;
	uint32					uiSecond;
	uint32					uiSides;
	size					i;
	size					j;
	size					k;

	auiCorners.Init();
	auiFirst.Init();
	asNormals.Init();
	asHalves.Init();
	mauiEdges.ReInit();
	WeldPositions(&auiCorners);
	FindFaceNormals(&asNormals);

	//The first time round counts each corner's, and the second puts them in.
	auiFirst.Resize(NumVertices() + 2);
	auiFirst.SetArrayValues(0);
	puiFirst = auiFirst.GetData();
	for (k = 0; k < 2; k++)
	{
		for (i = 0; i < mauiIndices.NumElements(); i++)
		{
			psNormal = asNormals.Get(i / 3);
			if ((psNormal->x == 0.0f) && (psNormal->y == 0.0f) && (psNormal->z == 0.0f))
			{
				continue;
			}
			uiFrom = auiCorners.GetValue(mauiIndices.GetValue(i));
			uiTo = auiCorners.GetValue(mauiIndices.GetValue(CookedNextCorner(i)));
			uiPlace = (uiFrom < uiTo) ? uiFrom : uiTo;
			if (k == 0)
			{
				puiFirst[uiPlace + 2]++;
				continue;
			}
			psHalf = asHalves.Get(puiFirst[uiPlace + 1]++);
			psHalf->uiOther = (uiFrom < uiTo) ? uiTo : uiFrom;
			psHalf->uiIndex = (uint32)i;
		}
		if (k == 0)
		{
			for (i = 2; i < auiFirst.NumElements(); i++)
			{
				puiFirst[i] += puiFirst[i - 1];
			}
			asHalves.Resize(puiFirst[auiFirst.NumElements() - 1]);
		}
	}

	for (i = 0; i < NumVertices(); i++)
	{
		for (j = puiFirst[i]; j < puiFirst[i + 1]; j++)
		{
			psHalf = asHalves.Get(j);
			uiEdge = psHalf->uiOther;
			if (uiEdge == COOKED_EDGE_TAKEN)
			{
				continue;
			}
			uiSides = 1;
			uiSecond = 0;
			for (k = j + 1; k < puiFirst[i + 1]; k++)
			{
				psOther = asHalves.Get(k);
				if (psOther->uiOther == uiEdge)
				{
					psOther->uiOther = COOKED_EDGE_TAKEN;
					uiSecond = psOther->uiIndex;
					uiSides++;
				}
			}
			if ((uiSides != 2) || !CookedInOnePlane(asNormals.Get(psHalf->uiIndex / 3), asNormals.Get(uiSecond / 3)))
			{
				mauiEdges.Add(mauiIndices.GetValue(psHalf->uiIndex));
				mauiEdges.Add(mauiIndices.GetValue(CookedNextCorner(psHalf->uiIndex)));
			}
		}
	}
	mbEdges = true;
	asHalves.Kill();
	asNormals.Kill();
	auiFirst.Kill();
	auiCorners.Kill();
}

