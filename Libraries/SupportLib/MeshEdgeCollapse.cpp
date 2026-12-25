/** ---------------- COPYRIGHT NOTICE, DISCLAIMER, and LICENSE ------------- **

Copyright (c) 2026 Andrew Paterson

This file is part of The Codaphela Project: Codaphela SupportLib

Codaphela SupportLib is free software: you can redistribute it and/or modify
it under the terms of the GNU Lesser General Public License as published by
the Free Software Foundation, either version 3 of the License, or
(at your option) any later version.

Codaphela SupportLib is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU Lesser General Public License for more details.

You should have received a copy of the GNU Lesser General Public License
along with Codaphela SupportLib.  If not, see <http://www.gnu.org/licenses/>.

libpng is Copyright Glenn Randers-Pehrson
zlib is Copyright Jean-loup Gailly and Mark Adler

** ------------------------------------------------------------------------ **/
#include <math.h>
#include <stdlib.h>
#include "BaseLib/ArrayFloat64.h"
#include "BaseLib/ArrayTemplate.h"
#include "BaseLib/Float32Vec3.h"
#include "BaseLib/Float64Vec3.h"
#include "MeshEdgeCollapse.h"


//CMeshEdgeCollapse's parameters, in the order its ReadParameter and WriteParameter take them: the error 1% of the size,
//and the weights where the header says to start.
static const SMeshModifierParameter gasMeshEdgeCollapseParameters[] =
{
	{ "Max error",			MMPK_Float,	MMPU_Distance,	0.0,	0.5,	0.01,	NULL,	0 },
	{ "Max weight change",	MMPK_Float,	MMPU_None,		0.0,	2.0,	1.0,	NULL,	0 },
	{ "UV weight",			MMPK_Float,	MMPU_None,		0.0,	2.0,	0.3,	NULL,	0 },
	{ "Normal weight",		MMPK_Float,	MMPU_None,		0.0,	4.0,	1.0,	NULL,	0 },
};


//The same mesh must simplify to the same mesh in every build.  Which edge goes next depends on the last bits of what's worked
//out here, which /fp:fast lets an optimised build change.
#ifdef _MSC_VER
#pragma float_control(precise, on)
#endif // _MSC_VER


//How much a corner is held to where it started, as a part of how much it's held to a plane.  It is the standard deviation
//of the normal in a probabilistic quadric, and it's what makes A in Ax = b always solvable.  It is small so that it decides
//where a corner goes on a flat area, and doesn't count against the corner on a curved one.
#define MESH_EDGE_COLLAPSE_NORMAL_SPREAD	0.01

//How much more a corner on an open edge is held to the plane through that edge.  Faces that meet at an open edge with
//different corners (CAD's patches do) can't be more than fMaxError apart with this, so cracks can't be seen.
#define MESH_EDGE_COLLAPSE_BOUNDARY_WEIGHT	4.0

//A face can't turn further than this, about 78 degrees, in one collapse.
#define MESH_EDGE_COLLAPSE_MIN_COSINE		0.2

//What a corner is, from the seams in its UVs and normals at it, worked out once at the start; a join leaves the corner it
//keeps what it was.  A Free corner has no seam at it, so one UV in each layer and one normal, and can join another at a
//new place.  A Seam corner has two, a seam running through it, and can only go along one of them into a Seam or Fixed
//corner.  A Fixed corner, where seams meet or end or a seam meets an open edge, never goes.
#define MESH_EDGE_COLLAPSE_FREE		0
#define MESH_EDGE_COLLAPSE_SEAM		1
#define MESH_EDGE_COLLAPSE_FIXED	2

//A Free corner's attribute part of its quadric (Hoppe 1999): over its faces, for each attribute (a UV layer's U and V, a
//normal's X, Y and Z), the square of the distance of a value from what the face's values make of it at a place.  Of
//(v, s), a place and its attributes, it's v'Av + 2v'Ms + s'Ds - 2b'v - 2e's + c with D diagonal: first A, b and c, the
//shape's part (MESH_EDGE_COLLAPSE_ATTRIBUTE_SHAPE of them), then for each attribute its column of M, its D and its e.
#define MESH_EDGE_COLLAPSE_ATTRIBUTE_SHAPE	10
#define MESH_EDGE_COLLAPSE_ATTRIBUTE_SIZE	5


//The sum over a corner's planes of the square of the distance from them, x'Ax - 2b'x + c, and the sum over the points it
//started from of the square of the distance from them.  A corner's error comes from the planes alone, and they are summed
//with no regard to the size of their faces, so a tiny feature can't be lost in a large face.  As it's a sum it comes to
//more than the distance from any one of them, and what's measured on real boards is well under fMaxError.
struct SMeshEdgeCollapseQuadric
{
	float64	fA00;
	float64	fA01;
	float64	fA02;
	float64	fA11;
	float64	fA12;
	float64	fA22;
	float64	fB0;
	float64	fB1;
	float64	fB2;
	float64	fC;

	float64	fNumPoints;
	float64	fSumX;
	float64	fSumY;
	float64	fSumZ;
	float64	fSumSquares;
};


struct SMeshEdgeCollapseVertex
{
	SFloat64Vec3				sPosition;
	SMeshEdgeCollapseQuadric	sQuadric;
	int							iFirstFaceCorner;	//A list through aiNextFaceCorner, -1 at its end.
	int							iStamp;				//Changes when it does, so that candidates for what it was are ignored.
	int							iMark;
	int							iKind;				//MESH_EDGE_COLLAPSE_FREE, _SEAM or _FIXED.
};


//A face corner is the face's index * NUM_FACE_CORNERS + which corner of it.
struct SMeshEdgeCollapseFace
{
	int	aiVertex[NUM_FACE_CORNERS];  //The first is -1 if it has gone.
	int	aiNextFaceCorner[NUM_FACE_CORNERS];
};


//An edge between two faces is on both of them, and there is one of these for each.
struct SMeshEdgeCollapseEdge
{
	int	iVertex1;
	int	iVertex2;
	int	iFace;
};


//Where a corner at a new place is on the surface before its edge is joined: on a face at one of the edge's ends, as how much
//of each of the face's corners.  Its details are theirs, mixed so.
struct SMeshEdgeCollapsePlace
{
	int		iFace;
	float64	afWeights[NUM_FACE_CORNERS];
};


//The UV in one layer that a corner joined at a new place gets: none if its faces have none in that layer.  iIndex is one
//there already when every corner it's mixed from has that one, else -1 for a new one.
struct SMeshEdgeCollapseUV
{
	SFloat32Vec2	sUV;
	int				iIndex;
	bool			bUV;
};


struct SMeshEdgeCollapseCandidate
{
	float64	fCost;
	int		iVertex1;
	int		iVertex2;
	int		iStamp1;
	int		iStamp2;
};


//Large, as they grow with the mesh: a sphere of 500 corners passes 64KB with a 16 bit size.
typedef CArrayLargeTemplate<SMeshEdgeCollapseVertex>		CArrayMeshEdgeCollapseVertex;
typedef CArrayLargeTemplate<SMeshEdgeCollapseFace>		CArrayMeshEdgeCollapseFace;
typedef CArrayLargeTemplate<SMeshEdgeCollapseEdge>		CArrayMeshEdgeCollapseEdge;
typedef CArrayLargeTemplate<SMeshEdgeCollapseCandidate>	CArrayMeshEdgeCollapseCandidate;
typedef CArrayTemplate<SMeshEdgeCollapseUV>			CArrayMeshEdgeCollapseUV;


//What's known about a mesh as its edges collapse.
struct SMeshEdgeCollapse
{
	CMesh*							pcMesh;
	float64							fMaxErrorSquared;
	SFloat64Vec3					sCentre;

	CArrayMeshEdgeCollapseVertex	asVertices;
	CArrayMeshEdgeCollapseFace		asFaces;

	CArrayMeshEdgeCollapseCandidate	asHeap;
	lsize							uiHeapSize;

	CArrayMeshSkinVert				acSkinVerts;  //Each corner's weights, as they change, when the mesh has a skin.
	float64							fMaxWeightChange;
	bool							bSkin;
	bool							bMaterials;
	bool							bDetails;  //Whether which end of an edge stays matters, as its corner's details stay with it.

	CArrayMeshUVLayer				acUVLayers;  //The UV layers as they change, when the mesh has UVs.  A UV is added, never changed.
	CArrayLargeFloat32Vec3			asNormals;  //The normals as they change, when the mesh has corner normals, flat ones first.
	CArrayMeshFaceNormal			asNormalFaces;
	CArrayMeshEdgeCollapseUV		asNewUVs;  //For each layer, the UV of a corner about to be joined at a new place.
	SFloat32Vec3					sNewNormal;
	int								iNewNormal;  //One there already that's the same, as for a UV, or -1.
	bool							bNewNormal;  //false when its faces keep their flat normals there.
	bool							bUVs;
	bool							bNormals;
	bool							bKinds;  //Whether UVs or corner normals make seams, so that corners have kinds.

	CArrayLargeFloat64				afAttributes;  //Each corner's attribute part, iAttributeSize a corner, used by Free corners.
	CArrayLargeFloat64				afPushQuadric;  //Two corners' attribute parts summed, for a candidate being costed.
	CArrayLargeFloat64				afTryQuadric;  //And for one being tried.
	float32							fUVWeight;
	float32							fNormalWeight;
	int								iAttributeSize;
	int								iNumUVLayerAttributes;  //UV layers with attributes: every layer, or none.
	int								iNormalAttribute;  //The first of the normal's three attributes, or -1.
	int								iNumAttributes;
	bool							bAttributes;  //Whether Free into Free joins choose their attributes with their place.

	int								iMark;
	int								iNumCollapses;
};


//////////////////////////////////////////////////////////////////////////
//
// The plane through psPoint with the unit normal psNormal.
//
//////////////////////////////////////////////////////////////////////////
static void MeshEdgeCollapseQuadricAddPlane(SMeshEdgeCollapseQuadric* psQuadric, SFloat64Vec3* psPoint, SFloat64Vec3* psNormal, float64 fWeight)
{
	float64	fDistance;

	fDistance = Float64Vec3Dot(psNormal, psPoint);

	psQuadric->fA00 += fWeight * psNormal->x * psNormal->x;
	psQuadric->fA01 += fWeight * psNormal->x * psNormal->y;
	psQuadric->fA02 += fWeight * psNormal->x * psNormal->z;
	psQuadric->fA11 += fWeight * psNormal->y * psNormal->y;
	psQuadric->fA12 += fWeight * psNormal->y * psNormal->z;
	psQuadric->fA22 += fWeight * psNormal->z * psNormal->z;
	psQuadric->fB0 += fWeight * fDistance * psNormal->x;
	psQuadric->fB1 += fWeight * fDistance * psNormal->y;
	psQuadric->fB2 += fWeight * fDistance * psNormal->z;
	psQuadric->fC += fWeight * fDistance * fDistance;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MeshEdgeCollapseQuadricAddPoint(SMeshEdgeCollapseQuadric* psQuadric, SFloat64Vec3* psPoint)
{
	psQuadric->fNumPoints += 1.0;
	psQuadric->fSumX += psPoint->x;
	psQuadric->fSumY += psPoint->y;
	psQuadric->fSumZ += psPoint->z;
	psQuadric->fSumSquares += Float64Vec3Dot(psPoint, psPoint);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MeshEdgeCollapseQuadricSum(SMeshEdgeCollapseQuadric* psOut, SMeshEdgeCollapseQuadric* ps1, SMeshEdgeCollapseQuadric* ps2)
{
	psOut->fA00 = ps1->fA00 + ps2->fA00;
	psOut->fA01 = ps1->fA01 + ps2->fA01;
	psOut->fA02 = ps1->fA02 + ps2->fA02;
	psOut->fA11 = ps1->fA11 + ps2->fA11;
	psOut->fA12 = ps1->fA12 + ps2->fA12;
	psOut->fA22 = ps1->fA22 + ps2->fA22;
	psOut->fB0 = ps1->fB0 + ps2->fB0;
	psOut->fB1 = ps1->fB1 + ps2->fB1;
	psOut->fB2 = ps1->fB2 + ps2->fB2;
	psOut->fC = ps1->fC + ps2->fC;
	psOut->fNumPoints = ps1->fNumPoints + ps2->fNumPoints;
	psOut->fSumX = ps1->fSumX + ps2->fSumX;
	psOut->fSumY = ps1->fSumY + ps2->fSumY;
	psOut->fSumZ = ps1->fSumZ + ps2->fSumZ;
	psOut->fSumSquares = ps1->fSumSquares + ps2->fSumSquares;
}


//////////////////////////////////////////////////////////////////////////
//
// The sum of the squares of the distances from a quadric's planes, which can
// only be a little below zero and then only by rounding.
//
//////////////////////////////////////////////////////////////////////////
static float64 MeshEdgeCollapseQuadricPlaneError(SMeshEdgeCollapseQuadric* ps, SFloat64Vec3* psPoint)
{
	float64	fError;
	float64	x;
	float64	y;
	float64	z;

	x = psPoint->x;
	y = psPoint->y;
	z = psPoint->z;
	fError = ps->fA00 * x * x + ps->fA11 * y * y + ps->fA22 * z * z;
	fError += 2.0 * (ps->fA01 * x * y + ps->fA02 * x * z + ps->fA12 * y * z);
	fError -= 2.0 * (ps->fB0 * x + ps->fB1 * y + ps->fB2 * z);
	fError += ps->fC;
	return (fError > 0.0) ? fError : 0.0;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static float64 MeshEdgeCollapseQuadricPointError(SMeshEdgeCollapseQuadric* ps, SFloat64Vec3* psPoint)
{
	float64	fError;

	fError = ps->fNumPoints * Float64Vec3Dot(psPoint, psPoint);
	fError -= 2.0 * (ps->fSumX * psPoint->x + ps->fSumY * psPoint->y + ps->fSumZ * psPoint->z);
	fError += ps->fSumSquares;
	return (fError > 0.0) ? fError : 0.0;
}


//////////////////////////////////////////////////////////////////////////
//
// Solves Ax = b by Cholesky, A symmetric as its upper triangle row by row.
// False if A isn't positive definite.
//
//////////////////////////////////////////////////////////////////////////
static bool MeshEdgeCollapseSolve(float64* pafA, float64* pafB, SFloat64Vec3* psPoint)
{
	float64	fD0;
	float64	fD1;
	float64	fD2;
	float64	fL10;
	float64	fL20;
	float64	fL21;
	float64	fY1;
	float64	fY2;
	float64	fA12MinusL20A01;

	fD0 = pafA[0];
	if (fD0 <= 0.0)
	{
		return false;
	}
	fL10 = pafA[1] / fD0;
	fL20 = pafA[2] / fD0;
	fD1 = pafA[3] - fL10 * pafA[1];
	if (fD1 <= 0.0)
	{
		return false;
	}
	fA12MinusL20A01 = pafA[4] - fL20 * pafA[1];
	fL21 = fA12MinusL20A01 / fD1;
	fD2 = pafA[5] - fL20 * pafA[2] - fL21 * fA12MinusL20A01;
	if (fD2 <= 0.0)
	{
		return false;
	}

	fY1 = pafB[1] - fL10 * pafB[0];
	fY2 = pafB[2] - fL20 * pafB[0] - fL21 * fY1;
	psPoint->z = fY2 / fD2;
	psPoint->y = fY1 / fD1 - fL21 * psPoint->z;
	psPoint->x = pafB[0] / fD0 - fL10 * psPoint->y - fL20 * psPoint->z;
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// A and b of a quadric with its points: what's solved for its best position.
//
//////////////////////////////////////////////////////////////////////////
static void MeshEdgeCollapseQuadricMatrix(SMeshEdgeCollapseQuadric* ps, float64* pafA, float64* pafB)
{
	float64	fSpread;

	fSpread = MESH_EDGE_COLLAPSE_NORMAL_SPREAD * MESH_EDGE_COLLAPSE_NORMAL_SPREAD;
	pafA[0] = ps->fA00 + fSpread * ps->fNumPoints;
	pafA[1] = ps->fA01;
	pafA[2] = ps->fA02;
	pafA[3] = ps->fA11 + fSpread * ps->fNumPoints;
	pafA[4] = ps->fA12;
	pafA[5] = ps->fA22 + fSpread * ps->fNumPoints;
	pafB[0] = ps->fB0 + fSpread * ps->fSumX;
	pafB[1] = ps->fB1 + fSpread * ps->fSumY;
	pafB[2] = ps->fB2 + fSpread * ps->fSumZ;
}


//////////////////////////////////////////////////////////////////////////
//
// The best position.  It can't fail if there are any points to be held to,
// but a corner with only faces of no area has none.
//
//////////////////////////////////////////////////////////////////////////
static bool MeshEdgeCollapseQuadricMinimum(SMeshEdgeCollapseQuadric* ps, SFloat64Vec3* psPoint)
{
	float64	afA[6];
	float64	afB[3];

	if (ps->fNumPoints == 0.0)
	{
		return false;
	}
	MeshEdgeCollapseQuadricMatrix(ps, afA, afB);
	return MeshEdgeCollapseSolve(afA, afB, psPoint);
}


//////////////////////////////////////////////////////////////////////////
//
// An attribute's column of M, its D and its e.
//
//////////////////////////////////////////////////////////////////////////
static float64* MeshEdgeCollapseAttribute(float64* pafQuadric, int iAttribute)
{
	return &pafQuadric[MESH_EDGE_COLLAPSE_ATTRIBUTE_SHAPE + iAttribute * MESH_EDGE_COLLAPSE_ATTRIBUTE_SIZE];
}


//////////////////////////////////////////////////////////////////////////
//
// The best position with the attributes, from (v, s) where the quadric's
// gradient is 0.  D is diagonal, so s = (e - M'v) / D, which leaves a 3 by 3
// system for v: (A - M D^-1 M')v = b - M D^-1 e.  What M D^-1 M' takes away
// is never more than the attributes' A adds, so the shape's part keeps it
// solvable.  An attribute no face gave a value has a D of 0 and is left out.
//
//////////////////////////////////////////////////////////////////////////
static bool MeshEdgeCollapseAttributeMinimum(SMeshEdgeCollapse* ps, SMeshEdgeCollapseQuadric* psQuadric, float64* pafQuadric, SFloat64Vec3* psPoint)
{
	float64		afA[6];
	float64		afB[3];
	float64*	pafAttribute;
	float64		fM0;
	float64		fM1;
	float64		fM2;
	float64		fD;
	float64		fE;
	int			i;
	int			j;

	if (psQuadric->fNumPoints == 0.0)
	{
		return false;
	}
	MeshEdgeCollapseQuadricMatrix(psQuadric, afA, afB);
	for (i = 0; i < 6; i++)
	{
		afA[i] += pafQuadric[i];
	}
	for (i = 0; i < 3; i++)
	{
		afB[i] += pafQuadric[6 + i];
	}
	for (j = 0; j < ps->iNumAttributes; j++)
	{
		pafAttribute = MeshEdgeCollapseAttribute(pafQuadric, j);
		fD = pafAttribute[3];
		if (fD > 0.0)
		{
			fM0 = pafAttribute[0];
			fM1 = pafAttribute[1];
			fM2 = pafAttribute[2];
			fE = pafAttribute[4];
			afA[0] -= fM0 * fM0 / fD;
			afA[1] -= fM0 * fM1 / fD;
			afA[2] -= fM0 * fM2 / fD;
			afA[3] -= fM1 * fM1 / fD;
			afA[4] -= fM1 * fM2 / fD;
			afA[5] -= fM2 * fM2 / fD;
			afB[0] -= fM0 * fE / fD;
			afB[1] -= fM1 * fE / fD;
			afB[2] -= fM2 * fE / fD;
		}
	}
	return MeshEdgeCollapseSolve(afA, afB, psPoint);
}


//////////////////////////////////////////////////////////////////////////
//
// The value of an attribute that costs least at a place.  False if no face
// gave it a value.
//
//////////////////////////////////////////////////////////////////////////
static bool MeshEdgeCollapseAttributeValue(float64* pafQuadric, int iAttribute, SFloat64Vec3* psPoint, float64* pfValue)
{
	float64*	pafAttribute;

	pafAttribute = MeshEdgeCollapseAttribute(pafQuadric, iAttribute);
	if (pafAttribute[3] <= 0.0)
	{
		return false;
	}
	*pfValue = (pafAttribute[4] - (pafAttribute[0] * psPoint->x + pafAttribute[1] * psPoint->y + pafAttribute[2] * psPoint->z)) / pafAttribute[3];
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// The attributes' error at a place, with the values that cost least there.
//
//////////////////////////////////////////////////////////////////////////
static float64 MeshEdgeCollapseAttributeError(SMeshEdgeCollapse* ps, float64* pafQuadric, SFloat64Vec3* psPoint)
{
	float64*	pafAttribute;
	float64		fError;
	float64		fValue;
	float64		fMV;
	float64		x;
	float64		y;
	float64		z;
	int			j;

	x = psPoint->x;
	y = psPoint->y;
	z = psPoint->z;
	fError = pafQuadric[0] * x * x + pafQuadric[3] * y * y + pafQuadric[5] * z * z;
	fError += 2.0 * (pafQuadric[1] * x * y + pafQuadric[2] * x * z + pafQuadric[4] * y * z);
	fError -= 2.0 * (pafQuadric[6] * x + pafQuadric[7] * y + pafQuadric[8] * z);
	fError += pafQuadric[9];
	for (j = 0; j < ps->iNumAttributes; j++)
	{
		if (MeshEdgeCollapseAttributeValue(pafQuadric, j, psPoint, &fValue))
		{
			pafAttribute = MeshEdgeCollapseAttribute(pafQuadric, j);
			fMV = pafAttribute[0] * x + pafAttribute[1] * y + pafAttribute[2] * z;
			fError += 2.0 * fValue * fMV + pafAttribute[3] * fValue * fValue - 2.0 * pafAttribute[4] * fValue;
		}
	}
	return (fError > 0.0) ? fError : 0.0;
}


//////////////////////////////////////////////////////////////////////////
//
// A corner's attribute part.
//
//////////////////////////////////////////////////////////////////////////
static float64* MeshEdgeCollapseAttributeQuadric(SMeshEdgeCollapse* ps, int iVertex)
{
	return ps->afAttributes.GetData() + (lsize)iVertex * (lsize)ps->iAttributeSize;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MeshEdgeCollapseAttributeSum(SMeshEdgeCollapse* ps, float64* pafOut, int iVertex1, int iVertex2)
{
	float64*	paf1;
	float64*	paf2;
	int			i;

	paf1 = MeshEdgeCollapseAttributeQuadric(ps, iVertex1);
	paf2 = MeshEdgeCollapseAttributeQuadric(ps, iVertex2);
	for (i = 0; i < ps->iAttributeSize; i++)
	{
		pafOut[i] = paf1[i] + paf2[i];
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Where the two ends of an edge would go and what's left when they have.
//
//////////////////////////////////////////////////////////////////////////
static void MeshEdgeCollapseBestPosition(SMeshEdgeCollapse* ps, int iVertex1, int iVertex2, SMeshEdgeCollapseQuadric* psQuadric, SFloat64Vec3* psPoint)
{
	SMeshEdgeCollapseVertex*	psVertex1;
	SMeshEdgeCollapseVertex*	psVertex2;

	psVertex1 = ps->asVertices.Get(iVertex1);
	psVertex2 = ps->asVertices.Get(iVertex2);
	MeshEdgeCollapseQuadricSum(psQuadric, &psVertex1->sQuadric, &psVertex2->sQuadric);
	if (!MeshEdgeCollapseQuadricMinimum(psQuadric, psPoint))
	{
		psPoint->x = (psVertex1->sPosition.x + psVertex2->sPosition.x) * 0.5;
		psPoint->y = (psVertex1->sPosition.y + psVertex2->sPosition.y) * 0.5;
		psPoint->z = (psVertex1->sPosition.z + psVertex2->sPosition.z) * 0.5;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Which of a face's corners iVertex is, or -1.
//
//////////////////////////////////////////////////////////////////////////
static int MeshEdgeCollapseCornerOf(SMeshEdgeCollapseFace* psFace, int iVertex)
{
	int	k;

	for (k = 0; k < NUM_FACE_CORNERS; k++)
	{
		if (psFace->aiVertex[k] == iVertex)
		{
			return k;
		}
	}
	return -1;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether two face corners have the same UV in every layer and the same normal.
// They're compared by value, exactly, as equal values with different indices
// are the same.  No UVs and the flat normal are values of their own.
//
//////////////////////////////////////////////////////////////////////////
static bool MeshEdgeCollapseSameDetails(SMeshEdgeCollapse* ps, int iFace1, int iCorner1, int iFace2, int iCorner2)
{
	CMeshUVLayer*	pcLayer;
	SMeshUVFace*	psUVFace1;
	SMeshUVFace*	psUVFace2;
	SFloat32Vec2*	psUV1;
	SFloat32Vec2*	psUV2;
	SFloat32Vec3*	psNormal1;
	SFloat32Vec3*	psNormal2;
	int				iIndex1;
	int				iIndex2;
	size			uiLayer;

	if (ps->bUVs)
	{
		for (uiLayer = 0; uiLayer < ps->acUVLayers.NumElements(); uiLayer++)
		{
			pcLayer = ps->acUVLayers.Get(uiLayer);
			psUVFace1 = pcLayer->mcFaces.Get(iFace1);
			psUVFace2 = pcLayer->mcFaces.Get(iFace2);
			iIndex1 = (psUVFace1->aiUVs[0] >= 0) ? psUVFace1->aiUVs[iCorner1] : -1;
			iIndex2 = (psUVFace2->aiUVs[0] >= 0) ? psUVFace2->aiUVs[iCorner2] : -1;
			if (iIndex1 != iIndex2)
			{
				if ((iIndex1 < 0) || (iIndex2 < 0))
				{
					return false;
				}
				psUV1 = pcLayer->mcUVs.Get(iIndex1);
				psUV2 = pcLayer->mcUVs.Get(iIndex2);
				if ((psUV1->x != psUV2->x) || (psUV1->y != psUV2->y))
				{
					return false;
				}
			}
		}
	}

	if (ps->bNormals)
	{
		iIndex1 = ps->asNormalFaces.Get(iFace1)->aiCornerNormals[iCorner1];
		iIndex2 = ps->asNormalFaces.Get(iFace2)->aiCornerNormals[iCorner2];
		if (iIndex1 != iIndex2)
		{
			if ((iIndex1 < 0) || (iIndex2 < 0))
			{
				return false;
			}
			psNormal1 = ps->asNormals.Get(iIndex1);
			psNormal2 = ps->asNormals.Get(iIndex2);
			if ((psNormal1->x != psNormal2->x) || (psNormal1->y != psNormal2->y) || (psNormal1->z != psNormal2->z))
			{
				return false;
			}
		}
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether two faces with iVertex in them have the same details there.
//
//////////////////////////////////////////////////////////////////////////
static bool MeshEdgeCollapseSameAt(SMeshEdgeCollapse* ps, int iFace1, int iFace2, int iVertex)
{
	return MeshEdgeCollapseSameDetails(ps, iFace1, MeshEdgeCollapseCornerOf(ps->asFaces.Get(iFace1), iVertex), iFace2, MeshEdgeCollapseCornerOf(ps->asFaces.Get(iFace2), iVertex));
}


//////////////////////////////////////////////////////////////////////////
//
// The faces with both iVertex1 and iVertex2 in them, the first iMax of them,
// and how many there are.
//
//////////////////////////////////////////////////////////////////////////
static int MeshEdgeCollapseEdgeFaces(SMeshEdgeCollapse* ps, int iVertex1, int iVertex2, int* paiFaces, int iMax)
{
	SMeshEdgeCollapseFace*	psFace;
	int						iFaceCorner;
	int						iNumFaces;

	iNumFaces = 0;
	iFaceCorner = ps->asVertices.Get(iVertex1)->iFirstFaceCorner;
	while (iFaceCorner >= 0)
	{
		psFace = ps->asFaces.Get(iFaceCorner / NUM_FACE_CORNERS);
		if ((psFace->aiVertex[0] >= 0) && (MeshEdgeCollapseCornerOf(psFace, iVertex2) >= 0))
		{
			if (iNumFaces < iMax)
			{
				paiFaces[iNumFaces] = iFaceCorner / NUM_FACE_CORNERS;
			}
			iNumFaces++;
		}
		iFaceCorner = psFace->aiNextFaceCorner[iFaceCorner % NUM_FACE_CORNERS];
	}
	return iNumFaces;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether iGo can join iKeep where iKeep is.  A Free corner can go into any
// corner but across a seam that ends there; a Seam corner only along its seam,
// into a Seam or Fixed corner; and a Fixed corner never.
//
//////////////////////////////////////////////////////////////////////////
static bool MeshEdgeCollapseCanGo(SMeshEdgeCollapse* ps, int iGo, int iKeep)
{
	int	aiFaces[2];
	int	iKind;
	int	iKeepKind;
	int	iNumFaces;

	iKind = ps->asVertices.Get(iGo)->iKind;
	iKeepKind = ps->asVertices.Get(iKeep)->iKind;
	if (iKind == MESH_EDGE_COLLAPSE_FIXED)
	{
		return false;
	}

	iNumFaces = MeshEdgeCollapseEdgeFaces(ps, iGo, iKeep, aiFaces, 2);
	if (iKind == MESH_EDGE_COLLAPSE_FREE)
	{
		//A Free corner's faces are all on one side of iKeep's seams, so the edge mustn't be one of them.
		return (iKeepKind == MESH_EDGE_COLLAPSE_FREE) || (iNumFaces != 2) || MeshEdgeCollapseSameAt(ps, aiFaces[0], aiFaces[1], iKeep);
	}
	return (iKeepKind != MESH_EDGE_COLLAPSE_FREE) && (iNumFaces == 2) && !MeshEdgeCollapseSameAt(ps, aiFaces[0], aiFaces[1], iGo);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static bool MeshEdgeCollapseBothFree(SMeshEdgeCollapse* ps, int iVertex1, int iVertex2)
{
	return (ps->asVertices.Get(iVertex1)->iKind == MESH_EDGE_COLLAPSE_FREE) && (ps->asVertices.Get(iVertex2)->iKind == MESH_EDGE_COLLAPSE_FREE);
}


//////////////////////////////////////////////////////////////////////////
//
// Where an edge with an end that isn't Free can join: at whichever end the
// other can go into, the one that changes the shape least of those.  False if
// neither can.
//
//////////////////////////////////////////////////////////////////////////
static bool MeshEdgeCollapseCornerPoint(SMeshEdgeCollapse* ps, int iVertex1, int iVertex2, SMeshEdgeCollapseQuadric* psQuadric, SFloat64Vec3* psPoint)
{
	SFloat64Vec3*	psPosition;
	float64			fError;
	float64			fBest;
	bool			bFound;
	int				iKeep;
	int				iGo;
	int				i;

	bFound = false;
	fBest = 0.0;
	for (i = 0; i < 2; i++)
	{
		iKeep = (i == 0) ? iVertex1 : iVertex2;
		iGo = (i == 0) ? iVertex2 : iVertex1;
		if (MeshEdgeCollapseCanGo(ps, iGo, iKeep))
		{
			psPosition = &ps->asVertices.Get(iKeep)->sPosition;
			fError = MeshEdgeCollapseQuadricPlaneError(psQuadric, psPosition);
			if (!bFound || (fError < fBest))
			{
				bFound = true;
				fBest = fError;
				*psPoint = *psPosition;
			}
		}
	}
	return bFound;
}


//////////////////////////////////////////////////////////////////////////
//
// The cheapest first, and the lowest numbered first of those the same.
//
//////////////////////////////////////////////////////////////////////////
static bool MeshEdgeCollapseIsBefore(SMeshEdgeCollapseCandidate* ps1, SMeshEdgeCollapseCandidate* ps2)
{
	if (ps1->fCost != ps2->fCost)
	{
		return ps1->fCost < ps2->fCost;
	}
	if (ps1->iVertex1 != ps2->iVertex1)
	{
		return ps1->iVertex1 < ps2->iVertex1;
	}
	return ps1->iVertex2 < ps2->iVertex2;
}


//////////////////////////////////////////////////////////////////////////
//
// An edge that would move a corner too far isn't a candidate, until one of its
// ends changes.  It's costed where it will join: two Free corners with
// attributes where the shape and the attributes together cost least, unless
// the shape alone is then too far, and the attributes' error is added to the
// cost.  The heap's array isn't shrunk as it empties, as it fills again.
//
//////////////////////////////////////////////////////////////////////////
static void MeshEdgeCollapsePush(SMeshEdgeCollapse* ps, int iVertex1, int iVertex2)
{
	SMeshEdgeCollapseQuadric	sQuadric;
	SFloat64Vec3				sPoint;
	SFloat64Vec3				sJoint;
	SMeshEdgeCollapseCandidate	sCandidate;
	SMeshEdgeCollapseCandidate*	psParent;
	float64*					pafQuadric;
	float64						fPlaneError;
	lsize						uiIndex;
	lsize						uiParent;

	if (ps->bSkin && (ps->acSkinVerts.Get(iVertex1)->WeightChange(ps->acSkinVerts.Get(iVertex2)) > ps->fMaxWeightChange))
	{
		return;
	}

	MeshEdgeCollapseBestPosition(ps, iVertex1, iVertex2, &sQuadric, &sPoint);
	pafQuadric = NULL;
	if (ps->bAttributes && MeshEdgeCollapseBothFree(ps, iVertex1, iVertex2))
	{
		pafQuadric = ps->afPushQuadric.GetData();
		MeshEdgeCollapseAttributeSum(ps, pafQuadric, iVertex1, iVertex2);
		if (MeshEdgeCollapseAttributeMinimum(ps, &sQuadric, pafQuadric, &sJoint) && (MeshEdgeCollapseQuadricPlaneError(&sQuadric, &sJoint) <= ps->fMaxErrorSquared))
		{
			sPoint = sJoint;
		}
	}
	else if (ps->bKinds && !MeshEdgeCollapseBothFree(ps, iVertex1, iVertex2))
	{
		if (!MeshEdgeCollapseCornerPoint(ps, iVertex1, iVertex2, &sQuadric, &sPoint))
		{
			return;
		}
	}
	fPlaneError = MeshEdgeCollapseQuadricPlaneError(&sQuadric, &sPoint);
	if (fPlaneError > ps->fMaxErrorSquared)
	{
		return;
	}

	sCandidate.fCost = fPlaneError + MESH_EDGE_COLLAPSE_NORMAL_SPREAD * MESH_EDGE_COLLAPSE_NORMAL_SPREAD * MeshEdgeCollapseQuadricPointError(&sQuadric, &sPoint);
	if (pafQuadric != NULL)
	{
		sCandidate.fCost += MeshEdgeCollapseAttributeError(ps, pafQuadric, &sPoint);
	}
	sCandidate.iVertex1 = (iVertex1 < iVertex2) ? iVertex1 : iVertex2;
	sCandidate.iVertex2 = (iVertex1 < iVertex2) ? iVertex2 : iVertex1;
	sCandidate.iStamp1 = ps->asVertices.Get(sCandidate.iVertex1)->iStamp;
	sCandidate.iStamp2 = ps->asVertices.Get(sCandidate.iVertex2)->iStamp;

	if (ps->uiHeapSize == ps->asHeap.NumElements())
	{
		ps->asHeap.Add();
	}
	uiIndex = ps->uiHeapSize;
	ps->uiHeapSize++;
	while (uiIndex > 0)
	{
		uiParent = (uiIndex - 1) / 2;
		psParent = ps->asHeap.Get(uiParent);
		if (!MeshEdgeCollapseIsBefore(&sCandidate, psParent))
		{
			break;
		}
		*ps->asHeap.Get(uiIndex) = *psParent;
		uiIndex = uiParent;
	}
	*ps->asHeap.Get(uiIndex) = sCandidate;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MeshEdgeCollapsePop(SMeshEdgeCollapse* ps, SMeshEdgeCollapseCandidate* psCandidate)
{
	SMeshEdgeCollapseCandidate	sLast;
	SMeshEdgeCollapseCandidate*	psChild;
	lsize						uiIndex;
	lsize						uiChild;

	*psCandidate = *ps->asHeap.Get(0);
	ps->uiHeapSize--;
	sLast = *ps->asHeap.Get(ps->uiHeapSize);

	uiIndex = 0;
	for (;;)
	{
		uiChild = uiIndex * 2 + 1;
		if (uiChild >= ps->uiHeapSize)
		{
			break;
		}
		if ((uiChild + 1 < ps->uiHeapSize) && MeshEdgeCollapseIsBefore(ps->asHeap.Get(uiChild + 1), ps->asHeap.Get(uiChild)))
		{
			uiChild++;
		}
		psChild = ps->asHeap.Get(uiChild);
		if (!MeshEdgeCollapseIsBefore(psChild, &sLast))
		{
			break;
		}
		*ps->asHeap.Get(uiIndex) = *psChild;
		uiIndex = uiChild;
	}
	if (ps->uiHeapSize > 0)
	{
		*ps->asHeap.Get(uiIndex) = sLast;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// A face's unnormalised normal, with iVertex at psPoint rather than where it is.
//
//////////////////////////////////////////////////////////////////////////
static void MeshEdgeCollapseFaceNormal(SMeshEdgeCollapse* ps, SMeshEdgeCollapseFace* psFace, int iVertex, SFloat64Vec3* psPoint, SFloat64Vec3* psNormal)
{
	SFloat64Vec3*	apsCorners[NUM_FACE_CORNERS];
	SFloat64Vec3	sB;
	SFloat64Vec3	sC;
	int				i;

	for (i = 0; i < NUM_FACE_CORNERS; i++)
	{
		apsCorners[i] = (psFace->aiVertex[i] == iVertex) ? psPoint : &ps->asVertices.Get(psFace->aiVertex[i])->sPosition;
	}
	Float64Vec3Subtract(&sB, apsCorners[1], apsCorners[0]);
	Float64Vec3Subtract(&sC, apsCorners[2], apsCorners[0]);
	Float64Vec3Cross(psNormal, &sB, &sC);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static bool MeshEdgeCollapseFaceContains(SMeshEdgeCollapseFace* psFace, int iVertex)
{
	return (psFace->aiVertex[0] == iVertex) || (psFace->aiVertex[1] == iVertex) || (psFace->aiVertex[2] == iVertex);
}


//////////////////////////////////////////////////////////////////////////
//
// Whether a face that has iVertex in it still faces about the same way with
// iVertex at psPoint, and still has some area.  One with no area to start with
// faces no way.
//
//////////////////////////////////////////////////////////////////////////
static bool MeshEdgeCollapseKeepsFacing(SMeshEdgeCollapse* ps, SMeshEdgeCollapseFace* psFace, int iVertex, SFloat64Vec3* psPoint)
{
	SFloat64Vec3	sOld;
	SFloat64Vec3	sNew;
	float64			fOld;
	float64			fNew;
	float64			fDot;

	MeshEdgeCollapseFaceNormal(ps, psFace, -1, NULL, &sOld);
	MeshEdgeCollapseFaceNormal(ps, psFace, iVertex, psPoint, &sNew);
	fOld = Float64Vec3Dot(&sOld, &sOld);
	fNew = Float64Vec3Dot(&sNew, &sNew);
	if (fOld == 0.0)
	{
		return true;
	}
	if (fNew == 0.0)
	{
		return false;
	}
	fDot = Float64Vec3Dot(&sOld, &sNew);
	return (fDot > 0.0) && (fDot * fDot >= MESH_EDGE_COLLAPSE_MIN_COSINE * MESH_EDGE_COLLAPSE_MIN_COSINE * fOld * fNew);
}


//////////////////////////////////////////////////////////////////////////
//
// Whether every face at iVertex but those on the edge keeps facing the same way.
//
//////////////////////////////////////////////////////////////////////////
static bool MeshEdgeCollapseFacesKeepFacing(SMeshEdgeCollapse* ps, int iVertex, int iOtherVertex, SFloat64Vec3* psPoint)
{
	SMeshEdgeCollapseFace*	psFace;
	int						iFaceCorner;

	iFaceCorner = ps->asVertices.Get(iVertex)->iFirstFaceCorner;
	while (iFaceCorner >= 0)
	{
		psFace = ps->asFaces.Get(iFaceCorner / NUM_FACE_CORNERS);
		if ((psFace->aiVertex[0] >= 0) && !MeshEdgeCollapseFaceContains(psFace, iOtherVertex))
		{
			if (!MeshEdgeCollapseKeepsFacing(ps, psFace, iVertex, psPoint))
			{
				return false;
			}
		}
		iFaceCorner = psFace->aiNextFaceCorner[iFaceCorner % NUM_FACE_CORNERS];
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether joining an edge's ends leaves the surface connected as it was: the
// only corners both are next to must be those across the edge's own faces, or
// the surface would pinch there.  A face at one end that is across from the other
// would become a repeat of another, which is also what stops a closed part
// collapsing to nothing.  The joined corner must keep a face, so that an open
// part, a flap of two triangles, keeps one rather than going.
//
//////////////////////////////////////////////////////////////////////////
static bool MeshEdgeCollapseKeepsTopology(SMeshEdgeCollapse* ps, int iVertex1, int iVertex2)
{
	SMeshEdgeCollapseVertex*	psOther;
	SMeshEdgeCollapseFace*		psFace;
	int							iFaceCorner;
	int							iNearVertex1;
	int							iCountedBoth;
	int							iNumEdgeFaces;
	int							iNumShared;
	int							iNumOthersNear;
	int							iNumFaces1;
	int							iNumOtherFaces2;
	int							i;

	ps->iMark += 2;
	iNearVertex1 = ps->iMark;
	iCountedBoth = ps->iMark + 1;

	iNumFaces1 = 0;
	iFaceCorner = ps->asVertices.Get(iVertex1)->iFirstFaceCorner;
	while (iFaceCorner >= 0)
	{
		psFace = ps->asFaces.Get(iFaceCorner / NUM_FACE_CORNERS);
		if (psFace->aiVertex[0] >= 0)
		{
			iNumFaces1++;
			for (i = 0; i < NUM_FACE_CORNERS; i++)
			{
				ps->asVertices.Get(psFace->aiVertex[i])->iMark = iNearVertex1;
			}
		}
		iFaceCorner = psFace->aiNextFaceCorner[iFaceCorner % NUM_FACE_CORNERS];
	}

	iNumEdgeFaces = 0;
	iNumOtherFaces2 = 0;
	iNumShared = 0;
	iFaceCorner = ps->asVertices.Get(iVertex2)->iFirstFaceCorner;
	while (iFaceCorner >= 0)
	{
		psFace = ps->asFaces.Get(iFaceCorner / NUM_FACE_CORNERS);
		if (psFace->aiVertex[0] >= 0)
		{
			iNumOthersNear = 0;
			for (i = 0; i < NUM_FACE_CORNERS; i++)
			{
				if ((psFace->aiVertex[i] != iVertex1) && (psFace->aiVertex[i] != iVertex2))
				{
					psOther = ps->asVertices.Get(psFace->aiVertex[i]);
					if (psOther->iMark == iNearVertex1)
					{
						iNumShared++;
						psOther->iMark = iCountedBoth;
						iNumOthersNear++;
					}
					else if (psOther->iMark == iCountedBoth)
					{
						iNumOthersNear++;
					}
				}
			}

			if (MeshEdgeCollapseFaceContains(psFace, iVertex1))
			{
				iNumEdgeFaces++;
			}
			else if (iNumOthersNear == 2)
			{
				return false;
			}
			else
			{
				iNumOtherFaces2++;
			}
		}
		iFaceCorner = psFace->aiNextFaceCorner[iFaceCorner % NUM_FACE_CORNERS];
	}
	if ((iNumOtherFaces2 == 0) && (iNumFaces1 == iNumEdgeFaces))
	{
		return false;
	}
	return iNumShared == iNumEdgeFaces;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MeshEdgeCollapseSetWeights(float64* pafWeights, float64 fA, float64 fB, float64 fC)
{
	pafWeights[0] = fA;
	pafWeights[1] = fB;
	pafWeights[2] = fC;
}


//////////////////////////////////////////////////////////////////////////
//
// The point of a triangle nearest psPoint, as how much of each corner
// (Ericson, Real-Time Collision Detection, 5.1.5).  The triangle has area.
//
//////////////////////////////////////////////////////////////////////////
static void MeshEdgeCollapseNearestOnTriangle(SFloat64Vec3* psPoint, SFloat64Vec3* psA, SFloat64Vec3* psB, SFloat64Vec3* psC, float64* pafWeights)
{
	SFloat64Vec3	sAB;
	SFloat64Vec3	sAC;
	SFloat64Vec3	sAP;
	SFloat64Vec3	sBP;
	SFloat64Vec3	sCP;
	float64			d1;
	float64			d2;
	float64			d3;
	float64			d4;
	float64			d5;
	float64			d6;
	float64			va;
	float64			vb;
	float64			vc;
	float64			v;
	float64			w;

	Float64Vec3Subtract(&sAB, psB, psA);
	Float64Vec3Subtract(&sAC, psC, psA);
	Float64Vec3Subtract(&sAP, psPoint, psA);
	d1 = Float64Vec3Dot(&sAB, &sAP);
	d2 = Float64Vec3Dot(&sAC, &sAP);
	if ((d1 <= 0.0) && (d2 <= 0.0))
	{
		MeshEdgeCollapseSetWeights(pafWeights, 1.0, 0.0, 0.0);
		return;
	}

	Float64Vec3Subtract(&sBP, psPoint, psB);
	d3 = Float64Vec3Dot(&sAB, &sBP);
	d4 = Float64Vec3Dot(&sAC, &sBP);
	if ((d3 >= 0.0) && (d4 <= d3))
	{
		MeshEdgeCollapseSetWeights(pafWeights, 0.0, 1.0, 0.0);
		return;
	}

	vc = d1 * d4 - d3 * d2;
	if ((vc <= 0.0) && (d1 >= 0.0) && (d3 <= 0.0))
	{
		v = d1 / (d1 - d3);
		MeshEdgeCollapseSetWeights(pafWeights, 1.0 - v, v, 0.0);
		return;
	}

	Float64Vec3Subtract(&sCP, psPoint, psC);
	d5 = Float64Vec3Dot(&sAB, &sCP);
	d6 = Float64Vec3Dot(&sAC, &sCP);
	if ((d6 >= 0.0) && (d5 <= d6))
	{
		MeshEdgeCollapseSetWeights(pafWeights, 0.0, 0.0, 1.0);
		return;
	}

	vb = d5 * d2 - d1 * d6;
	if ((vb <= 0.0) && (d2 >= 0.0) && (d6 <= 0.0))
	{
		w = d2 / (d2 - d6);
		MeshEdgeCollapseSetWeights(pafWeights, 1.0 - w, 0.0, w);
		return;
	}

	va = d3 * d6 - d5 * d4;
	if ((va <= 0.0) && ((d4 - d3) >= 0.0) && ((d5 - d6) >= 0.0))
	{
		w = (d4 - d3) / ((d4 - d3) + (d5 - d6));
		MeshEdgeCollapseSetWeights(pafWeights, 0.0, 1.0 - w, w);
		return;
	}

	v = vb / (va + vb + vc);
	w = vc / (va + vb + vc);
	MeshEdgeCollapseSetWeights(pafWeights, 1.0 - v - w, v, w);
}


//////////////////////////////////////////////////////////////////////////
//
// The distance squared from psPoint to the nearest place on a triangle, and that
// place's weights of its corners.
//
//////////////////////////////////////////////////////////////////////////
static float64 MeshEdgeCollapseDistanceToTriangle(SFloat64Vec3* psPoint, SFloat64Vec3** apsCorners, float64* afWeights)
{
	SFloat64Vec3	sOn;
	SFloat64Vec3	sApart;
	int				k;

	MeshEdgeCollapseNearestOnTriangle(psPoint, apsCorners[0], apsCorners[1], apsCorners[2], afWeights);
	sOn.Init(0.0, 0.0, 0.0);
	for (k = 0; k < NUM_FACE_CORNERS; k++)
	{
		sOn.x += afWeights[k] * apsCorners[k]->x;
		sOn.y += afWeights[k] * apsCorners[k]->y;
		sOn.z += afWeights[k] * apsCorners[k]->z;
	}
	Float64Vec3Subtract(&sApart, psPoint, &sOn);
	return Float64Vec3Dot(&sApart, &sApart);
}


//////////////////////////////////////////////////////////////////////////
//
// The faces at one end of an edge: the nearest to psPoint so far in psPlace.
//
//////////////////////////////////////////////////////////////////////////
static void MeshEdgeCollapseNearestAt(SMeshEdgeCollapse* ps, int iVertex, SFloat64Vec3* psPoint, SMeshEdgeCollapsePlace* psPlace, float64* pfNearest)
{
	SMeshEdgeCollapseFace*	psFace;
	SFloat64Vec3*			apsCorners[NUM_FACE_CORNERS];
	SFloat64Vec3			sNormal;
	float64					afWeights[NUM_FACE_CORNERS];
	float64					fDistance;
	int						iFaceCorner;
	int						iFace;
	int						k;

	iFaceCorner = ps->asVertices.Get(iVertex)->iFirstFaceCorner;
	while (iFaceCorner >= 0)
	{
		iFace = iFaceCorner / NUM_FACE_CORNERS;
		psFace = ps->asFaces.Get(iFace);
		iFaceCorner = psFace->aiNextFaceCorner[iFaceCorner % NUM_FACE_CORNERS];
		if (psFace->aiVertex[0] < 0)
		{
			continue;
		}
		MeshEdgeCollapseFaceNormal(ps, psFace, -1, NULL, &sNormal);
		if (Float64Vec3Dot(&sNormal, &sNormal) == 0.0)
		{
			continue;
		}

		for (k = 0; k < NUM_FACE_CORNERS; k++)
		{
			apsCorners[k] = &ps->asVertices.Get(psFace->aiVertex[k])->sPosition;
		}
		fDistance = MeshEdgeCollapseDistanceToTriangle(psPoint, apsCorners, afWeights);
		if ((psPlace->iFace < 0) || (fDistance < *pfNearest))
		{
			*pfNearest = fDistance;
			psPlace->iFace = iFace;
			for (k = 0; k < NUM_FACE_CORNERS; k++)
			{
				psPlace->afWeights[k] = afWeights[k];
			}
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Where psPoint is on the faces at the ends of an edge, before it's joined.
// When they all have no area it's on the edge, as far along it as psPoint is,
// on one of the edge's own faces.
//
//////////////////////////////////////////////////////////////////////////
static void MeshEdgeCollapseFindPlace(SMeshEdgeCollapse* ps, int iVertex1, int iVertex2, SFloat64Vec3* psPoint, SMeshEdgeCollapsePlace* psPlace)
{
	SMeshEdgeCollapseFace*	psFace;
	SFloat64Vec3*			psPosition1;
	SFloat64Vec3			sAlong;
	SFloat64Vec3			sTo;
	float64					fNearest;
	float64					fLength;
	float64					t;
	int						iFaceCorner;
	int						k;

	psPlace->iFace = -1;
	fNearest = 0.0;
	MeshEdgeCollapseNearestAt(ps, iVertex1, psPoint, psPlace, &fNearest);
	MeshEdgeCollapseNearestAt(ps, iVertex2, psPoint, psPlace, &fNearest);
	if (psPlace->iFace >= 0)
	{
		return;
	}

	psPosition1 = &ps->asVertices.Get(iVertex1)->sPosition;
	Float64Vec3Subtract(&sAlong, &ps->asVertices.Get(iVertex2)->sPosition, psPosition1);
	Float64Vec3Subtract(&sTo, psPoint, psPosition1);
	fLength = Float64Vec3Dot(&sAlong, &sAlong);
	t = (fLength > 0.0) ? (Float64Vec3Dot(&sTo, &sAlong) / fLength) : 0.5;
	t = (t < 0.0) ? 0.0 : ((t > 1.0) ? 1.0 : t);

	iFaceCorner = ps->asVertices.Get(iVertex1)->iFirstFaceCorner;
	while (iFaceCorner >= 0)
	{
		psFace = ps->asFaces.Get(iFaceCorner / NUM_FACE_CORNERS);
		if ((psFace->aiVertex[0] >= 0) && MeshEdgeCollapseFaceContains(psFace, iVertex2))
		{
			psPlace->iFace = iFaceCorner / NUM_FACE_CORNERS;
			for (k = 0; k < NUM_FACE_CORNERS; k++)
			{
				psPlace->afWeights[k] = (psFace->aiVertex[k] == iVertex1) ? (1.0 - t) : ((psFace->aiVertex[k] == iVertex2) ? t : 0.0);
			}
			return;
		}
		iFaceCorner = psFace->aiNextFaceCorner[iFaceCorner % NUM_FACE_CORNERS];
	}
}


//////////////////////////////////////////////////////////////////////////
//
// How much the weights at psWhere, which were pcWas, change when the faces at
// an edge's ends are made again with its ends joined at psPoint with pcJoined's
// weights: the weights there of the nearest of those faces.  The edge's own
// faces go, so aren't counted.
//
//////////////////////////////////////////////////////////////////////////
static float64 MeshEdgeCollapseWeightChangeAt(SMeshEdgeCollapse* ps, int iVertex1, int iVertex2, SFloat64Vec3* psPoint, CMeshSkinVert* pcJoined, SFloat64Vec3* psWhere, CMeshSkinVert* pcWas)
{
	SMeshEdgeCollapseFace*	psFace;
	SFloat64Vec3*			apsCorners[NUM_FACE_CORNERS];
	CMeshSkinVert*			apcCorners[NUM_FACE_CORNERS];
	CMeshSkinVert*			apcNearest[NUM_FACE_CORNERS];
	SFloat64Vec3			sB;
	SFloat64Vec3			sC;
	SFloat64Vec3			sNormal;
	CMeshSkinVert			cMixed;
	float64					afWeights[NUM_FACE_CORNERS];
	float64					afNearest[NUM_FACE_CORNERS];
	float64					fDistance;
	float64					fNearest;
	float64					fChange;
	bool					bFound;
	int						iEnd;
	int						iVertex;
	int						iOther;
	int						iFaceCorner;
	int						iCorner;
	int						k;

	bFound = false;
	fNearest = 0.0;
	for (iEnd = 0; iEnd < 2; iEnd++)
	{
		iVertex = (iEnd == 0) ? iVertex1 : iVertex2;
		iOther = (iEnd == 0) ? iVertex2 : iVertex1;
		iFaceCorner = ps->asVertices.Get(iVertex)->iFirstFaceCorner;
		while (iFaceCorner >= 0)
		{
			psFace = ps->asFaces.Get(iFaceCorner / NUM_FACE_CORNERS);
			iFaceCorner = psFace->aiNextFaceCorner[iFaceCorner % NUM_FACE_CORNERS];
			if ((psFace->aiVertex[0] < 0) || MeshEdgeCollapseFaceContains(psFace, iOther))
			{
				continue;
			}

			for (k = 0; k < NUM_FACE_CORNERS; k++)
			{
				iCorner = psFace->aiVertex[k];
				if (iCorner == iVertex)
				{
					apsCorners[k] = psPoint;
					apcCorners[k] = pcJoined;
				}
				else
				{
					apsCorners[k] = &ps->asVertices.Get(iCorner)->sPosition;
					apcCorners[k] = ps->acSkinVerts.Get(iCorner);
				}
			}
			Float64Vec3Subtract(&sB, apsCorners[1], apsCorners[0]);
			Float64Vec3Subtract(&sC, apsCorners[2], apsCorners[0]);
			Float64Vec3Cross(&sNormal, &sB, &sC);
			if (Float64Vec3Dot(&sNormal, &sNormal) == 0.0)
			{
				continue;
			}

			fDistance = MeshEdgeCollapseDistanceToTriangle(psWhere, apsCorners, afWeights);
			if (!bFound || (fDistance < fNearest))
			{
				bFound = true;
				fNearest = fDistance;
				for (k = 0; k < NUM_FACE_CORNERS; k++)
				{
					apcNearest[k] = apcCorners[k];
					afNearest[k] = afWeights[k];
				}
			}
		}
	}

	if (!bFound)
	{
		return 0.0;
	}
	cMixed.Init();
	cMixed.Mix(apcNearest, afNearest, NUM_FACE_CORNERS);
	fChange = cMixed.WeightChange(pcWas);
	cMixed.Kill();
	return fChange;
}


//////////////////////////////////////////////////////////////////////////
//
// The weights a join at psPoint gives the corner: where psPoint is on the
// surface, psPlace, mixed; or with no place those of the end that stays where
// it is.  Whether the weights where either end was change by no more than the
// limit, so that corners on either side of a joint keep it where it was, not
// only those either side of it apart.
//
//////////////////////////////////////////////////////////////////////////
static bool MeshEdgeCollapseSkinKeeps(SMeshEdgeCollapse* ps, int iVertex1, int iVertex2, int iKeep, SFloat64Vec3* psPoint, SMeshEdgeCollapsePlace* psPlace, CMeshSkinVert* pcWeights)
{
	SMeshEdgeCollapseFace*	psFace;
	CMeshSkinVert*			apcCorners[NUM_FACE_CORNERS];
	int						k;

	if (!ps->bSkin)
	{
		return true;
	}

	if (psPlace != NULL)
	{
		psFace = ps->asFaces.Get(psPlace->iFace);
		for (k = 0; k < NUM_FACE_CORNERS; k++)
		{
			apcCorners[k] = ps->acSkinVerts.Get(psFace->aiVertex[k]);
		}
		pcWeights->Mix(apcCorners, psPlace->afWeights, NUM_FACE_CORNERS);
	}
	else
	{
		pcWeights->Copy(ps->acSkinVerts.Get(iKeep));
	}

	return (MeshEdgeCollapseWeightChangeAt(ps, iVertex1, iVertex2, psPoint, pcWeights, &ps->asVertices.Get(iVertex1)->sPosition, ps->acSkinVerts.Get(iVertex1)) <= ps->fMaxWeightChange) &&
		(MeshEdgeCollapseWeightChangeAt(ps, iVertex1, iVertex2, psPoint, pcWeights, &ps->asVertices.Get(iVertex2)->sPosition, ps->acSkinVerts.Get(iVertex2)) <= ps->fMaxWeightChange);
}


//////////////////////////////////////////////////////////////////////////
//
// The index that every corner of a face that psPlace mixes has, or -1 if they
// differ or have none.
//
//////////////////////////////////////////////////////////////////////////
static int MeshEdgeCollapseSharedIndex(int* paiIndices, SMeshEdgeCollapsePlace* psPlace)
{
	int	iIndex;
	int	k;

	iIndex = -1;
	for (k = 0; k < NUM_FACE_CORNERS; k++)
	{
		if (psPlace->afWeights[k] != 0.0)
		{
			if ((paiIndices[k] < 0) || ((iIndex >= 0) && (paiIndices[k] != iIndex)))
			{
				return -1;
			}
			iIndex = paiIndices[k];
		}
	}
	return iIndex;
}


//////////////////////////////////////////////////////////////////////////
//
// The UVs and normal of a corner about to be joined at a new place: those of
// the face it's on, psPlace, mixed as it says.  The normal is made a unit long.
// Where both corners' faces have their flat normals the joined corner's do.
// Mixed from one value, the value is the one there already.  With pafQuadric,
// the two corners' attribute parts summed, a value that isn't the one there
// already is the one that costs least at psPoint instead.
//
//////////////////////////////////////////////////////////////////////////
static void MeshEdgeCollapseNewDetails(SMeshEdgeCollapse* ps, int iVertex1, int iVertex2, SMeshEdgeCollapsePlace* psPlace, SFloat64Vec3* psPoint, float64* pafQuadric)
{
	CMeshUVLayer*			pcLayer;
	SMeshUVFace*			psUVFace;
	SMeshNormalFace*		psNormalFace;
	SMeshEdgeCollapseFace*	psFace;
	SMeshEdgeCollapseUV*	psNew;
	SFloat32Vec2*			psUV;
	SFloat32Vec3*			psNormal;
	SFloat64Vec3			sNormal;
	float64					fU;
	float64					fV;
	float64					fLength;
	float64					afSolved[3];
	int						aiFaces[1];
	int						iIndex;
	int						k;
	size					uiLayer;

	for (uiLayer = 0; uiLayer < ps->asNewUVs.NumElements(); uiLayer++)
	{
		pcLayer = ps->acUVLayers.Get(uiLayer);
		psUVFace = pcLayer->mcFaces.Get(psPlace->iFace);
		psNew = ps->asNewUVs.Get(uiLayer);
		psNew->bUV = (psUVFace->aiUVs[0] >= 0);
		psNew->iIndex = psNew->bUV ? MeshEdgeCollapseSharedIndex(psUVFace->aiUVs, psPlace) : -1;
		fU = 0.0;
		fV = 0.0;
		if (psNew->bUV)
		{
			for (k = 0; k < NUM_FACE_CORNERS; k++)
			{
				psUV = pcLayer->mcUVs.Get(psUVFace->aiUVs[k]);
				fU += psPlace->afWeights[k] * psUV->x;
				fV += psPlace->afWeights[k] * psUV->y;
			}
		}
		if (psNew->bUV && (psNew->iIndex < 0) && (pafQuadric != NULL) && ((int)uiLayer < ps->iNumUVLayerAttributes))
		{
			if (MeshEdgeCollapseAttributeValue(pafQuadric, (int)uiLayer * 2, psPoint, &afSolved[0]) &&
				MeshEdgeCollapseAttributeValue(pafQuadric, (int)uiLayer * 2 + 1, psPoint, &afSolved[1]))
			{
				fU = afSolved[0];
				fV = afSolved[1];
			}
		}
		psNew->sUV.x = (float32)fU;
		psNew->sUV.y = (float32)fV;
	}

	ps->bNewNormal = false;
	ps->iNewNormal = -1;
	if (!ps->bNormals)
	{
		return;
	}
	if (MeshEdgeCollapseEdgeFaces(ps, iVertex1, iVertex2, aiFaces, 1) > 0)
	{
		psFace = ps->asFaces.Get(aiFaces[0]);
		psNormalFace = ps->asNormalFaces.Get(aiFaces[0]);
		ps->bNewNormal = (psNormalFace->aiCornerNormals[MeshEdgeCollapseCornerOf(psFace, iVertex1)] >= 0) ||
			(psNormalFace->aiCornerNormals[MeshEdgeCollapseCornerOf(psFace, iVertex2)] >= 0);
	}
	if (!ps->bNewNormal)
	{
		return;
	}

	psNormalFace = ps->asNormalFaces.Get(psPlace->iFace);
	ps->iNewNormal = MeshEdgeCollapseSharedIndex(psNormalFace->aiCornerNormals, psPlace);
	sNormal.Init(0.0, 0.0, 0.0);
	for (k = 0; k < NUM_FACE_CORNERS; k++)
	{
		iIndex = psNormalFace->aiCornerNormals[k];
		psNormal = ps->asNormals.Get((iIndex >= 0) ? iIndex : psPlace->iFace);
		sNormal.x += psPlace->afWeights[k] * psNormal->x;
		sNormal.y += psPlace->afWeights[k] * psNormal->y;
		sNormal.z += psPlace->afWeights[k] * psNormal->z;
	}
	if ((ps->iNewNormal < 0) && (pafQuadric != NULL) && (ps->iNormalAttribute >= 0))
	{
		if (MeshEdgeCollapseAttributeValue(pafQuadric, ps->iNormalAttribute, psPoint, &afSolved[0]) &&
			MeshEdgeCollapseAttributeValue(pafQuadric, ps->iNormalAttribute + 1, psPoint, &afSolved[1]) &&
			MeshEdgeCollapseAttributeValue(pafQuadric, ps->iNormalAttribute + 2, psPoint, &afSolved[2]))
		{
			sNormal.Init(afSolved[0], afSolved[1], afSolved[2]);
		}
	}
	fLength = sqrt(Float64Vec3Dot(&sNormal, &sNormal));
	if (fLength > 0.0)
	{
		ps->sNewNormal.x = (float32)(sNormal.x / fLength);
		ps->sNewNormal.y = (float32)(sNormal.y / fLength);
		ps->sNewNormal.z = (float32)(sNormal.z / fLength);
	}
	else
	{
		ps->bNewNormal = false;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Which of the faces on the edge from iGo to iKeep is on the same side of any
// seam at iGo as iFace: the one with the same details there.  Its details at
// iKeep are what iFace gets there when iGo joins iKeep where iKeep is.
//
//////////////////////////////////////////////////////////////////////////
static int MeshEdgeCollapseSideFace(SMeshEdgeCollapse* ps, int iGo, int iKeep, int iFace)
{
	int	aiFaces[2];
	int	iNumFaces;
	int	i;

	iNumFaces = MeshEdgeCollapseEdgeFaces(ps, iGo, iKeep, aiFaces, 2);
	iNumFaces = (iNumFaces > 2) ? 2 : iNumFaces;
	for (i = 0; i < iNumFaces; i++)
	{
		if (MeshEdgeCollapseSameAt(ps, iFace, aiFaces[i], iGo))
		{
			return aiFaces[i];
		}
	}
	return (iNumFaces > 0) ? aiFaces[0] : -1;
}


//////////////////////////////////////////////////////////////////////////
//
// The next face at a corner, from *piFaceCorner on, that joining the corner
// to iOther changes: one still there that doesn't have iOther in it.  Gives
// its index and the corner's place in it, and moves *piFaceCorner past it.
// NULL past the last.
//
//////////////////////////////////////////////////////////////////////////
static SMeshEdgeCollapseFace* MeshEdgeCollapseNextChangedFace(SMeshEdgeCollapse* ps, int* piFaceCorner, int iOther, int* piFace, int* piCorner)
{
	SMeshEdgeCollapseFace*	psFace;

	while (*piFaceCorner >= 0)
	{
		*piFace = *piFaceCorner / NUM_FACE_CORNERS;
		*piCorner = *piFaceCorner % NUM_FACE_CORNERS;
		psFace = ps->asFaces.Get(*piFace);
		*piFaceCorner = psFace->aiNextFaceCorner[*piCorner];
		if ((psFace->aiVertex[0] >= 0) && (MeshEdgeCollapseCornerOf(psFace, iOther) < 0))
		{
			return psFace;
		}
	}
	return NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// Twice the signed area of a UV triangle.
//
//////////////////////////////////////////////////////////////////////////
static float64 MeshEdgeCollapseUVArea(SFloat32Vec2** apsUVs)
{
	return ((float64)apsUVs[1]->x - apsUVs[0]->x) * ((float64)apsUVs[2]->y - apsUVs[0]->y) - ((float64)apsUVs[2]->x - apsUVs[0]->x) * ((float64)apsUVs[1]->y - apsUVs[0]->y);
}


//////////////////////////////////////////////////////////////////////////
//
// Whether every face a join changes, but those on the edge, keeps the winding
// of its UV triangle in each layer and some area, so that the texture doesn't
// turn over where the face doesn't.  One with no area to start with has no
// winding to keep.  At a new place the faces at both ends change; otherwise
// only iGo's.
//
//////////////////////////////////////////////////////////////////////////
static bool MeshEdgeCollapseUVsKeepFacing(SMeshEdgeCollapse* ps, int iKeep, int iGo, bool bNewPlace)
{
	SMeshEdgeCollapseFace*	psFace;
	CMeshUVLayer*			pcLayer;
	SMeshUVFace*			psUVFace;
	SMeshUVFace*			psSideUVFace;
	SFloat32Vec2*			apsUVs[NUM_FACE_CORNERS];
	SFloat32Vec2*			psNew;
	float64					fOld;
	float64					fNew;
	size					uiLayer;
	int						iFaceCorner;
	int						iFace;
	int						iSide;
	int						iCorner;
	int						iEnd;
	int						iVertex;
	int						iOther;
	int						k;

	if (!ps->bUVs)
	{
		return true;
	}

	for (iEnd = 0; iEnd < (bNewPlace ? 2 : 1); iEnd++)
	{
		iVertex = (iEnd == 0) ? iGo : iKeep;
		iOther = (iEnd == 0) ? iKeep : iGo;
		iFaceCorner = ps->asVertices.Get(iVertex)->iFirstFaceCorner;
		for (psFace = MeshEdgeCollapseNextChangedFace(ps, &iFaceCorner, iOther, &iFace, &iCorner); psFace != NULL; psFace = MeshEdgeCollapseNextChangedFace(ps, &iFaceCorner, iOther, &iFace, &iCorner))
		{

			iSide = bNewPlace ? -1 : MeshEdgeCollapseSideFace(ps, iGo, iKeep, iFace);
			for (uiLayer = 0; uiLayer < ps->acUVLayers.NumElements(); uiLayer++)
			{
				pcLayer = ps->acUVLayers.Get(uiLayer);
				psUVFace = pcLayer->mcFaces.Get(iFace);
				if (psUVFace->aiUVs[0] < 0)
				{
					continue;
				}

				if (bNewPlace)
				{
					if (!ps->asNewUVs.Get(uiLayer)->bUV)
					{
						return false;
					}
					psNew = &ps->asNewUVs.Get(uiLayer)->sUV;
				}
				else
				{
					if (iSide < 0)
					{
						return false;
					}
					psSideUVFace = pcLayer->mcFaces.Get(iSide);
					if (psSideUVFace->aiUVs[0] < 0)
					{
						return false;
					}
					psNew = pcLayer->mcUVs.Get(psSideUVFace->aiUVs[MeshEdgeCollapseCornerOf(ps->asFaces.Get(iSide), iKeep)]);
				}

				for (k = 0; k < NUM_FACE_CORNERS; k++)
				{
					apsUVs[k] = pcLayer->mcUVs.Get(psUVFace->aiUVs[k]);
				}
				fOld = MeshEdgeCollapseUVArea(apsUVs);
				apsUVs[iCorner] = psNew;
				fNew = MeshEdgeCollapseUVArea(apsUVs);
				if ((fOld != 0.0) && !(fOld * fNew > 0.0))
				{
					return false;
				}
			}
		}
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether every face a join changes, but those on the edge, keeps each of its
// corner normals on its front, so that it isn't lit from behind: a corner's
// normal facing away from the face afterwards must have faced away before.
// The corner that moves gets the normal MeshEdgeCollapseJoinDetails gives it:
// at a new place the new normal, otherwise iKeep's on its side of any seam.
// A flat normal follows its face, so faces nothing else.  At a new place the
// faces at both ends change; otherwise only iGo's.
//
//////////////////////////////////////////////////////////////////////////
static bool MeshEdgeCollapseNormalsKeepFacing(SMeshEdgeCollapse* ps, int iKeep, int iGo, bool bNewPlace, SFloat64Vec3* psPoint)
{
	SMeshEdgeCollapseFace*	psFace;
	SMeshNormalFace*		psNormalFace;
	SFloat32Vec3*			psNormal;
	SFloat64Vec3			sOld;
	SFloat64Vec3			sNew;
	int						iFaceCorner;
	int						iFace;
	int						iCorner;
	int						iSide;
	int						iIndex;
	int						iNewIndex;
	int						iEnd;
	int						iVertex;
	int						iOther;
	int						k;

	if (!ps->bNormals)
	{
		return true;
	}

	for (iEnd = 0; iEnd < (bNewPlace ? 2 : 1); iEnd++)
	{
		iVertex = (iEnd == 0) ? iGo : iKeep;
		iOther = (iEnd == 0) ? iKeep : iGo;
		iFaceCorner = ps->asVertices.Get(iVertex)->iFirstFaceCorner;
		for (psFace = MeshEdgeCollapseNextChangedFace(ps, &iFaceCorner, iOther, &iFace, &iCorner); psFace != NULL; psFace = MeshEdgeCollapseNextChangedFace(ps, &iFaceCorner, iOther, &iFace, &iCorner))
		{

			MeshEdgeCollapseFaceNormal(ps, psFace, -1, NULL, &sOld);
			MeshEdgeCollapseFaceNormal(ps, psFace, iVertex, psPoint, &sNew);
			psNormalFace = ps->asNormalFaces.Get(iFace);
			for (k = 0; k < NUM_FACE_CORNERS; k++)
			{
				iIndex = psNormalFace->aiCornerNormals[k];
				iNewIndex = iIndex;
				psNormal = NULL;
				if (k == iCorner)
				{
					if (bNewPlace)
					{
						iNewIndex = -1;
						if (ps->bNewNormal)
						{
							psNormal = &ps->sNewNormal;
						}
					}
					else
					{
						iSide = MeshEdgeCollapseSideFace(ps, iGo, iKeep, iFace);
						if (iSide >= 0)
						{
							iNewIndex = ps->asNormalFaces.Get(iSide)->aiCornerNormals[MeshEdgeCollapseCornerOf(ps->asFaces.Get(iSide), iKeep)];
						}
					}
				}
				if ((psNormal == NULL) && (iNewIndex >= 0))
				{
					psNormal = ps->asNormals.Get(iNewIndex);
				}
				if ((psNormal == NULL) || (sNew.x * psNormal->x + sNew.y * psNormal->y + sNew.z * psNormal->z >= 0.0))
				{
					continue;
				}

				if (iIndex >= 0)
				{
					psNormal = ps->asNormals.Get(iIndex);
					if (sOld.x * psNormal->x + sOld.y * psNormal->y + sOld.z * psNormal->z < 0.0)
					{
						continue;
					}
				}
				return false;
			}
		}
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// Gives the faces that stay at a join their UVs and normals at the joined
// corner, before iGo's faces move to iKeep.  At a new place every face at
// either end gets the new ones, added as new values, as an imported mesh can
// share one between corners.  Otherwise iGo's faces get iKeep's on their side
// of any seam, and iKeep's keep theirs.
//
//////////////////////////////////////////////////////////////////////////
static void MeshEdgeCollapseJoinDetails(SMeshEdgeCollapse* ps, int iKeep, int iGo, bool bNewPlace)
{
	SMeshEdgeCollapseFace*	psFace;
	CMeshUVLayer*			pcLayer;
	SMeshUVFace*			psUVFace;
	SMeshUVFace*			psSideUVFace;
	SMeshEdgeCollapseUV*	psNew;
	size					uiLayer;
	int						iFaceCorner;
	int						iFace;
	int						iCorner;
	int						iSide;
	int						iSideCorner;
	int						iIndex;
	int						iEnd;

	if (bNewPlace)
	{
		for (uiLayer = 0; uiLayer < ps->asNewUVs.NumElements(); uiLayer++)
		{
			psNew = ps->asNewUVs.Get(uiLayer);
			if (!psNew->bUV)
			{
				continue;
			}
			pcLayer = ps->acUVLayers.Get(uiLayer);
			iIndex = psNew->iIndex;
			if (iIndex < 0)
			{
				iIndex = (int)pcLayer->mcUVs.NumElements();
				pcLayer->mcUVs.Add(&psNew->sUV);
			}
			for (iEnd = 0; iEnd < 2; iEnd++)
			{
				iFaceCorner = ps->asVertices.Get((iEnd == 0) ? iKeep : iGo)->iFirstFaceCorner;
				while (iFaceCorner >= 0)
				{
					iFace = iFaceCorner / NUM_FACE_CORNERS;
					psFace = ps->asFaces.Get(iFace);
					psUVFace = pcLayer->mcFaces.Get(iFace);
					if ((psFace->aiVertex[0] >= 0) && (psUVFace->aiUVs[0] >= 0))
					{
						psUVFace->aiUVs[iFaceCorner % NUM_FACE_CORNERS] = iIndex;
					}
					iFaceCorner = psFace->aiNextFaceCorner[iFaceCorner % NUM_FACE_CORNERS];
				}
			}
		}

		if (ps->bNormals)
		{
			iIndex = -1;
			if (ps->bNewNormal)
			{
				iIndex = ps->iNewNormal;
				if (iIndex < 0)
				{
					iIndex = (int)ps->asNormals.NumElements();
					ps->asNormals.Add(&ps->sNewNormal);
				}
			}
			for (iEnd = 0; iEnd < 2; iEnd++)
			{
				iFaceCorner = ps->asVertices.Get((iEnd == 0) ? iKeep : iGo)->iFirstFaceCorner;
				while (iFaceCorner >= 0)
				{
					iFace = iFaceCorner / NUM_FACE_CORNERS;
					psFace = ps->asFaces.Get(iFace);
					if (psFace->aiVertex[0] >= 0)
					{
						ps->asNormalFaces.Get(iFace)->aiCornerNormals[iFaceCorner % NUM_FACE_CORNERS] = iIndex;
					}
					iFaceCorner = psFace->aiNextFaceCorner[iFaceCorner % NUM_FACE_CORNERS];
				}
			}
		}
		return;
	}

	iFaceCorner = ps->asVertices.Get(iGo)->iFirstFaceCorner;
	for (psFace = MeshEdgeCollapseNextChangedFace(ps, &iFaceCorner, iKeep, &iFace, &iCorner); psFace != NULL; psFace = MeshEdgeCollapseNextChangedFace(ps, &iFaceCorner, iKeep, &iFace, &iCorner))
	{
		iSide = MeshEdgeCollapseSideFace(ps, iGo, iKeep, iFace);
		if (iSide < 0)
		{
			continue;
		}
		iSideCorner = MeshEdgeCollapseCornerOf(ps->asFaces.Get(iSide), iKeep);

		for (uiLayer = 0; uiLayer < ps->acUVLayers.NumElements(); uiLayer++)
		{
			pcLayer = ps->acUVLayers.Get(uiLayer);
			psUVFace = pcLayer->mcFaces.Get(iFace);
			psSideUVFace = pcLayer->mcFaces.Get(iSide);
			if ((psUVFace->aiUVs[0] >= 0) && (psSideUVFace->aiUVs[0] >= 0))
			{
				psUVFace->aiUVs[iCorner] = psSideUVFace->aiUVs[iSideCorner];
			}
		}
		if (ps->bNormals)
		{
			ps->asNormalFaces.Get(iFace)->aiCornerNormals[iCorner] = ps->asNormalFaces.Get(iSide)->aiCornerNormals[iSideCorner];
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Joins iVertex2 to iVertex1 at psPoint.  The faces on the edge go, and the
// list of the faces that stay is rebuilt without those that have gone.
// pcWeights, when the mesh has a skin, are the joined corner's.
//
//////////////////////////////////////////////////////////////////////////
static void MeshEdgeCollapseJoin(SMeshEdgeCollapse* ps, int iVertex1, int iVertex2, SFloat64Vec3* psPoint, SMeshEdgeCollapseQuadric* psQuadric, CMeshSkinVert* pcWeights, float64* pafQuadric)
{
	SMeshEdgeCollapseVertex*	psVertex1;
	SMeshEdgeCollapseVertex*	psVertex2;
	SMeshEdgeCollapseVertex*	psOther;
	SMeshEdgeCollapseFace*		psFace;
	int							iFaceCorner;
	int							iNext;
	int							iFirst;
	int							iCorner;
	int							i;

	if (pcWeights != NULL)
	{
		ps->acSkinVerts.Get(iVertex1)->Copy(pcWeights);
	}

	psVertex1 = ps->asVertices.Get(iVertex1);
	psVertex2 = ps->asVertices.Get(iVertex2);

	iFirst = -1;
	iFaceCorner = psVertex1->iFirstFaceCorner;
	while (iFaceCorner >= 0)
	{
		iCorner = iFaceCorner % NUM_FACE_CORNERS;
		psFace = ps->asFaces.Get(iFaceCorner / NUM_FACE_CORNERS);
		iNext = psFace->aiNextFaceCorner[iCorner];
		if ((psFace->aiVertex[0] >= 0) && MeshEdgeCollapseFaceContains(psFace, iVertex2))
		{
			psFace->aiVertex[0] = -1;
		}
		if (psFace->aiVertex[0] >= 0)
		{
			psFace->aiNextFaceCorner[iCorner] = iFirst;
			iFirst = iFaceCorner;
		}
		iFaceCorner = iNext;
	}

	iFaceCorner = psVertex2->iFirstFaceCorner;
	while (iFaceCorner >= 0)
	{
		iCorner = iFaceCorner % NUM_FACE_CORNERS;
		psFace = ps->asFaces.Get(iFaceCorner / NUM_FACE_CORNERS);
		iNext = psFace->aiNextFaceCorner[iCorner];
		if (psFace->aiVertex[0] >= 0)
		{
			psFace->aiVertex[iCorner] = iVertex1;
			psFace->aiNextFaceCorner[iCorner] = iFirst;
			iFirst = iFaceCorner;
		}
		iFaceCorner = iNext;
	}

	psVertex1->sPosition = *psPoint;
	psVertex1->sQuadric = *psQuadric;
	if ((pafQuadric != NULL) && (psVertex1->iKind == MESH_EDGE_COLLAPSE_FREE))
	{
		memcpy(MeshEdgeCollapseAttributeQuadric(ps, iVertex1), pafQuadric, (size_t)ps->iAttributeSize * sizeof(float64));
	}
	psVertex1->iFirstFaceCorner = iFirst;
	psVertex1->iStamp++;
	psVertex2->iFirstFaceCorner = -1;
	psVertex2->iStamp = -1;
	ps->iNumCollapses++;

	//Each of its edges is now a different one.
	ps->iMark++;
	psVertex1->iMark = ps->iMark;
	iFaceCorner = iFirst;
	while (iFaceCorner >= 0)
	{
		psFace = ps->asFaces.Get(iFaceCorner / NUM_FACE_CORNERS);
		for (i = 0; i < NUM_FACE_CORNERS; i++)
		{
			psOther = ps->asVertices.Get(psFace->aiVertex[i]);
			if (psOther->iMark != ps->iMark)
			{
				psOther->iMark = ps->iMark;
				MeshEdgeCollapsePush(ps, iVertex1, psFace->aiVertex[i]);
			}
		}
		iFaceCorner = psFace->aiNextFaceCorner[iFaceCorner % NUM_FACE_CORNERS];
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static bool MeshEdgeCollapseCanJoinAt(SMeshEdgeCollapse* ps, int iVertex1, int iVertex2, SFloat64Vec3* psPoint, SMeshEdgeCollapseQuadric* psQuadric)
{
	return (MeshEdgeCollapseQuadricPlaneError(psQuadric, psPoint) <= ps->fMaxErrorSquared) &&
		MeshEdgeCollapseFacesKeepFacing(ps, iVertex1, iVertex2, psPoint) &&
		MeshEdgeCollapseFacesKeepFacing(ps, iVertex2, iVertex1, psPoint);
}


//////////////////////////////////////////////////////////////////////////
//
// The best position first: with attributes, where the shape and they together
// cost least, then where the shape alone does.  When that would turn a face
// over one of the edge's ends may not, and on a flat area there's no cost to
// using it.  An end that stays where it is keeps its details; when they matter
// the other end goes.  With seams, only two Free corners join at a new place,
// and an end goes only into a corner it can (MeshEdgeCollapseCanGo).
//
//////////////////////////////////////////////////////////////////////////
static void MeshEdgeCollapseTryCandidate(SMeshEdgeCollapse* ps, SMeshEdgeCollapseCandidate* psCandidate)
{
	SMeshEdgeCollapseQuadric	sQuadric;
	SMeshEdgeCollapsePlace		sPlace;
	SMeshEdgeCollapsePlace*		psPlace;
	SFloat64Vec3				sPoint;
	SFloat64Vec3				sBest;
	SFloat64Vec3				sJoint;
	CMeshSkinVert				cWeights;
	float64*					pafQuadric;
	int							iVertex1;
	int							iVertex2;
	int							iKeep;
	int							iGo;
	int							iTry;
	bool						bNewPlace;
	bool						bJoint;

	iVertex1 = psCandidate->iVertex1;
	iVertex2 = psCandidate->iVertex2;
	if (!MeshEdgeCollapseKeepsTopology(ps, iVertex1, iVertex2))
	{
		return;
	}

	cWeights.Init();
	MeshEdgeCollapseBestPosition(ps, iVertex1, iVertex2, &sQuadric, &sBest);
	pafQuadric = NULL;
	bJoint = false;
	if (ps->bAttributes && MeshEdgeCollapseBothFree(ps, iVertex1, iVertex2))
	{
		pafQuadric = ps->afTryQuadric.GetData();
		MeshEdgeCollapseAttributeSum(ps, pafQuadric, iVertex1, iVertex2);
		bJoint = MeshEdgeCollapseAttributeMinimum(ps, &sQuadric, pafQuadric, &sJoint);
	}
	for (iTry = bJoint ? -1 : 0; iTry < 3; iTry++)
	{
		iKeep = iVertex1;
		iGo = iVertex2;
		bNewPlace = (iTry <= 0);
		if (iTry == -1)
		{
			sPoint = sJoint;
		}
		else if (iTry == 0)
		{
			sPoint = sBest;
		}
		else if (iTry == 1)
		{
			sPoint = ps->asVertices.Get(iVertex1)->sPosition;
		}
		else if (iTry == 2)
		{
			sPoint = ps->asVertices.Get(iVertex2)->sPosition;
			if (ps->bDetails)
			{
				iKeep = iVertex2;
				iGo = iVertex1;
			}
		}

		if (ps->bKinds && (bNewPlace ? !MeshEdgeCollapseBothFree(ps, iVertex1, iVertex2) : !MeshEdgeCollapseCanGo(ps, iGo, iKeep)))
		{
			continue;
		}
		if (!MeshEdgeCollapseCanJoinAt(ps, iVertex1, iVertex2, &sPoint, &sQuadric))
		{
			continue;
		}

		psPlace = NULL;
		if (bNewPlace && (ps->bSkin || ps->bKinds))
		{
			MeshEdgeCollapseFindPlace(ps, iVertex1, iVertex2, &sPoint, &sPlace);
			if (sPlace.iFace >= 0)
			{
				psPlace = &sPlace;
			}
		}
		if (ps->bKinds)
		{
			if (bNewPlace)
			{
				if (psPlace == NULL)
				{
					continue;
				}
				MeshEdgeCollapseNewDetails(ps, iVertex1, iVertex2, psPlace, &sPoint, pafQuadric);
			}
			if (!MeshEdgeCollapseUVsKeepFacing(ps, iKeep, iGo, bNewPlace) || !MeshEdgeCollapseNormalsKeepFacing(ps, iKeep, iGo, bNewPlace, &sPoint))
			{
				continue;
			}
		}

		if (MeshEdgeCollapseSkinKeeps(ps, iVertex1, iVertex2, iKeep, &sPoint, psPlace, &cWeights))
		{
			if (ps->bKinds)
			{
				MeshEdgeCollapseJoinDetails(ps, iKeep, iGo, bNewPlace);
			}
			MeshEdgeCollapseJoin(ps, iKeep, iGo, &sPoint, &sQuadric, ps->bSkin ? &cWeights : NULL, pafQuadric);
			break;
		}
	}
	cWeights.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Every edge of the mesh as it is.
//
//////////////////////////////////////////////////////////////////////////
static void MeshEdgeCollapsePushAll(SMeshEdgeCollapse* ps)
{
	SMeshEdgeCollapseVertex*	psOther;
	SMeshEdgeCollapseFace*		psFace;
	int							iVertex;
	int							iNumVertices;
	int							iFaceCorner;
	int							i;

	iNumVertices = (int)ps->asVertices.NumElements();
	for (iVertex = 0; iVertex < iNumVertices; iVertex++)
	{
		ps->iMark++;
		ps->asVertices.Get(iVertex)->iMark = ps->iMark;
		iFaceCorner = ps->asVertices.Get(iVertex)->iFirstFaceCorner;
		while (iFaceCorner >= 0)
		{
			psFace = ps->asFaces.Get(iFaceCorner / NUM_FACE_CORNERS);
			if (psFace->aiVertex[0] >= 0)
			{
				for (i = 0; i < NUM_FACE_CORNERS; i++)
				{
					psOther = ps->asVertices.Get(psFace->aiVertex[i]);
					if (psOther->iMark != ps->iMark)
					{
						psOther->iMark = ps->iMark;
						if (iVertex < psFace->aiVertex[i])
						{
							MeshEdgeCollapsePush(ps, iVertex, psFace->aiVertex[i]);
						}
					}
				}
			}
			iFaceCorner = psFace->aiNextFaceCorner[iFaceCorner % NUM_FACE_CORNERS];
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// An edge turned down isn't tried again when the faces around it change, so
// it goes round again until there's nothing more that can go.
//
//////////////////////////////////////////////////////////////////////////
static void MeshEdgeCollapseCollapse(SMeshEdgeCollapse* ps)
{
	SMeshEdgeCollapseCandidate	sCandidate;
	int							iLastNumCollapses;

	do
	{
		iLastNumCollapses = ps->iNumCollapses;
		MeshEdgeCollapsePushAll(ps);
		while (ps->uiHeapSize > 0)
		{
			MeshEdgeCollapsePop(ps, &sCandidate);
			if ((ps->asVertices.Get(sCandidate.iVertex1)->iStamp == sCandidate.iStamp1) && (ps->asVertices.Get(sCandidate.iVertex2)->iStamp == sCandidate.iStamp2))
			{
				MeshEdgeCollapseTryCandidate(ps, &sCandidate);
			}
		}
	}
	while (ps->iNumCollapses != iLastNumCollapses);
}


//////////////////////////////////////////////////////////////////////////
//
// The vertices about the middle of the mesh, as a quadric is more accurate near
// zero, and the faces with their lists.  A face that repeats a corner goes.
// The details that change as edges join are copied.
//
//////////////////////////////////////////////////////////////////////////
static void MeshEdgeCollapseLoad(SMeshEdgeCollapse* ps)
{
	SMeshEdgeCollapseVertex*	psVertex;
	SMeshEdgeCollapseFace*		psFace;
	SFloat32Vec3*				psPosition;
	CMeshSkinVert*				pcFrom;
	CMeshSkinVert*				pcTo;
	CMeshUVLayer*				pcFromLayer;
	CMeshUVLayer*				pcLayer;
	SMeshEdgeCollapseUV*		psNew;
	SFloat64Vec3				sMin;
	SFloat64Vec3				sMax;
	int*						piCorners;
	int							iNumCorners;
	int							iNumFaces;
	int							i;
	int							k;
	size						u;

	iNumCorners = ps->pcMesh->NumCorners();
	iNumFaces = ps->pcMesh->NumFaces();
	ps->asVertices.Resize(iNumCorners);
	ps->asFaces.Resize(iNumFaces);

	sMin.Init(0.0, 0.0, 0.0);
	sMax.Init(0.0, 0.0, 0.0);
	for (i = 0; i < iNumCorners; i++)
	{
		psPosition = ps->pcMesh->GetPosition(i);
		if (i == 0)
		{
			sMin.Init(psPosition->x, psPosition->y, psPosition->z);
			sMax = sMin;
		}
		sMin.x = (psPosition->x < sMin.x) ? psPosition->x : sMin.x;
		sMin.y = (psPosition->y < sMin.y) ? psPosition->y : sMin.y;
		sMin.z = (psPosition->z < sMin.z) ? psPosition->z : sMin.z;
		sMax.x = (psPosition->x > sMax.x) ? psPosition->x : sMax.x;
		sMax.y = (psPosition->y > sMax.y) ? psPosition->y : sMax.y;
		sMax.z = (psPosition->z > sMax.z) ? psPosition->z : sMax.z;
	}
	ps->sCentre.Init((sMin.x + sMax.x) * 0.5, (sMin.y + sMax.y) * 0.5, (sMin.z + sMax.z) * 0.5);

	for (i = 0; i < iNumCorners; i++)
	{
		psPosition = ps->pcMesh->GetPosition(i);
		psVertex = ps->asVertices.Get(i);
		psVertex->sPosition.Init(psPosition->x - ps->sCentre.x, psPosition->y - ps->sCentre.y, psPosition->z - ps->sCentre.z);
		memset(&psVertex->sQuadric, 0, sizeof(SMeshEdgeCollapseQuadric));
		psVertex->iFirstFaceCorner = -1;
		psVertex->iStamp = 0;
		psVertex->iMark = 0;
		psVertex->iKind = MESH_EDGE_COLLAPSE_FREE;
	}

	if (ps->bSkin)
	{
		for (i = 0; i < iNumCorners; i++)
		{
			pcFrom = ps->pcMesh->mcSkin.mcSkinVerts.Get(i);
			pcTo = ps->acSkinVerts.Add();
			pcTo->Init();
			pcTo->Copy(pcFrom);
		}
	}

	if (ps->bUVs)
	{
		for (u = 0; u < ps->pcMesh->mcUVs.mcLayers.NumElements(); u++)
		{
			pcFromLayer = ps->pcMesh->mcUVs.mcLayers.Get(u);
			pcLayer = ps->acUVLayers.Add();
			pcLayer->Init();
			pcLayer->mcUVs.Copy(&pcFromLayer->mcUVs);
			pcLayer->mcFaces.Copy(&pcFromLayer->mcFaces);
			pcLayer->miLayoutWidth = pcFromLayer->miLayoutWidth;
			pcLayer->miLayoutHeight = pcFromLayer->miLayoutHeight;
			psNew = ps->asNewUVs.Add();
			psNew->sUV.x = 0.0f;
			psNew->sUV.y = 0.0f;
			psNew->iIndex = -1;
			psNew->bUV = false;
		}
	}
	if (ps->bNormals)
	{
		ps->asNormals.Copy(&ps->pcMesh->mcNormals.mcNormals);
		ps->asNormalFaces.Copy(&ps->pcMesh->mcNormals.mcFaces);
	}

	for (i = 0; i < iNumFaces; i++)
	{
		piCorners = ps->pcMesh->GetFaceCorners(i);
		psFace = ps->asFaces.Get(i);
		if ((piCorners[0] == piCorners[1]) || (piCorners[1] == piCorners[2]) || (piCorners[2] == piCorners[0]))
		{
			psFace->aiVertex[0] = -1;
			psFace->aiVertex[1] = -1;
			psFace->aiVertex[2] = -1;
		}
		else
		{
			for (k = 0; k < NUM_FACE_CORNERS; k++)
			{
				psFace->aiVertex[k] = piCorners[k];
				psVertex = ps->asVertices.Get(piCorners[k]);
				psFace->aiNextFaceCorner[k] = psVertex->iFirstFaceCorner;
				psVertex->iFirstFaceCorner = i * NUM_FACE_CORNERS + k;
			}
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Each corner of a face is held to the face's plane and to where it started.
//
//////////////////////////////////////////////////////////////////////////
static void MeshEdgeCollapseAddFaces(SMeshEdgeCollapse* ps)
{
	SMeshEdgeCollapseVertex*	psVertex;
	SMeshEdgeCollapseFace*		psFace;
	SFloat64Vec3				sNormal;
	float64						fLength;
	lsize						u;
	lsize						uiNumElements;
	int							k;

	uiNumElements = ps->asFaces.NumElements();
	for (u = 0; u < uiNumElements; u++)
	{
		psFace = ps->asFaces.Get(u);
		if (psFace->aiVertex[0] >= 0)
		{
			MeshEdgeCollapseFaceNormal(ps, psFace, -1, NULL, &sNormal);
			fLength = sqrt(Float64Vec3Dot(&sNormal, &sNormal));
			if (fLength > 0.0)
			{
				sNormal.x /= fLength;
				sNormal.y /= fLength;
				sNormal.z /= fLength;
				for (k = 0; k < NUM_FACE_CORNERS; k++)
				{
					psVertex = ps->asVertices.Get(psFace->aiVertex[k]);
					MeshEdgeCollapseQuadricAddPlane(&psVertex->sQuadric, &psVertex->sPosition, &sNormal, 1.0);
					MeshEdgeCollapseQuadricAddPoint(&psVertex->sQuadric, &psVertex->sPosition);
				}
			}
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The attribute's linear function over a face: g'p + d at a place p on the
// face's plane is what its values make of that place, and g is in the plane.
// fWeight of the square of the distance of a value from it is added to each
// Free corner of the face.  psCross1 and psCross2 are e2 x n and n x e1, from
// the face's edges from its first corner, and fNormalSquared n.n.
//
//////////////////////////////////////////////////////////////////////////
static void MeshEdgeCollapseAddAttribute(SMeshEdgeCollapse* ps, SMeshEdgeCollapseFace* psFace, int iAttribute, float64* pafValues, SFloat64Vec3* psCross1, SFloat64Vec3* psCross2, float64 fNormalSquared, float64 fWeight)
{
	SMeshEdgeCollapseVertex*	psVertex;
	SFloat64Vec3				sGradient;
	float64*					pafQuadric;
	float64*					pafAttribute;
	float64						fDelta1;
	float64						fDelta2;
	float64						fOffset;
	int							k;

	fDelta1 = (pafValues[1] - pafValues[0]) / fNormalSquared;
	fDelta2 = (pafValues[2] - pafValues[0]) / fNormalSquared;
	sGradient.x = fDelta1 * psCross1->x + fDelta2 * psCross2->x;
	sGradient.y = fDelta1 * psCross1->y + fDelta2 * psCross2->y;
	sGradient.z = fDelta1 * psCross1->z + fDelta2 * psCross2->z;
	fOffset = pafValues[0] - Float64Vec3Dot(&sGradient, &ps->asVertices.Get(psFace->aiVertex[0])->sPosition);

	for (k = 0; k < NUM_FACE_CORNERS; k++)
	{
		psVertex = ps->asVertices.Get(psFace->aiVertex[k]);
		if (psVertex->iKind == MESH_EDGE_COLLAPSE_FREE)
		{
			pafQuadric = MeshEdgeCollapseAttributeQuadric(ps, psFace->aiVertex[k]);
			pafQuadric[0] += fWeight * sGradient.x * sGradient.x;
			pafQuadric[1] += fWeight * sGradient.x * sGradient.y;
			pafQuadric[2] += fWeight * sGradient.x * sGradient.z;
			pafQuadric[3] += fWeight * sGradient.y * sGradient.y;
			pafQuadric[4] += fWeight * sGradient.y * sGradient.z;
			pafQuadric[5] += fWeight * sGradient.z * sGradient.z;
			pafQuadric[6] -= fWeight * fOffset * sGradient.x;
			pafQuadric[7] -= fWeight * fOffset * sGradient.y;
			pafQuadric[8] -= fWeight * fOffset * sGradient.z;
			pafQuadric[9] += fWeight * fOffset * fOffset;
			pafAttribute = MeshEdgeCollapseAttribute(pafQuadric, iAttribute);
			pafAttribute[0] -= fWeight * sGradient.x;
			pafAttribute[1] -= fWeight * sGradient.y;
			pafAttribute[2] -= fWeight * sGradient.z;
			pafAttribute[3] += fWeight;
			pafAttribute[4] += fWeight * fOffset;
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// How far round a face is, and how far round its UVs in a layer are.
//
//////////////////////////////////////////////////////////////////////////
static float64 MeshEdgeCollapsePerimeter(SMeshEdgeCollapse* ps, SMeshEdgeCollapseFace* psFace)
{
	SFloat64Vec3	sEdge;
	float64			fLength;
	int				k;

	fLength = 0.0;
	for (k = 0; k < NUM_FACE_CORNERS; k++)
	{
		Float64Vec3Subtract(&sEdge, &ps->asVertices.Get(psFace->aiVertex[(k + 1) % NUM_FACE_CORNERS])->sPosition, &ps->asVertices.Get(psFace->aiVertex[k])->sPosition);
		fLength += sqrt(Float64Vec3Dot(&sEdge, &sEdge));
	}
	return fLength;
}


static float64 MeshEdgeCollapseUVPerimeter(CMeshUVLayer* pcLayer, SMeshUVFace* psUVFace)
{
	SFloat32Vec2*	psUV1;
	SFloat32Vec2*	psUV2;
	float64			fU;
	float64			fV;
	float64			fLength;
	int				k;

	fLength = 0.0;
	for (k = 0; k < NUM_FACE_CORNERS; k++)
	{
		psUV1 = pcLayer->mcUVs.Get(psUVFace->aiUVs[k]);
		psUV2 = pcLayer->mcUVs.Get(psUVFace->aiUVs[(k + 1) % NUM_FACE_CORNERS]);
		fU = (float64)psUV2->x - psUV1->x;
		fV = (float64)psUV2->y - psUV1->y;
		fLength += sqrt(fU * fU + fV * fV);
	}
	return fLength;
}


//////////////////////////////////////////////////////////////////////////
//
// Each Free corner's attribute part, from its faces, when fUVWeight or
// fNormalWeight isn't 0.  Each attribute's error is first put in the mesh's
// units, so that a weight means the same on any mesh: a UV's by how long the
// layer's edges are against how long they are in UV, a normal's by how long an
// edge is on average.  A face gives a layer's attributes if it has UVs in it,
// and the normal's if all its corners have corner normals.  The corners' kinds
// are known.
//
//////////////////////////////////////////////////////////////////////////
static void MeshEdgeCollapseAddAttributes(SMeshEdgeCollapse* ps)
{
	CArrayLargeFloat64		afLengths;
	CArrayLargeFloat64		afUVLengths;
	CMeshUVLayer*			pcLayer;
	SMeshUVFace*			psUVFace;
	SMeshNormalFace*		psNormalFace;
	SMeshEdgeCollapseFace*	psFace;
	SFloat32Vec3*			psNormal;
	SFloat64Vec3			sEdge1;
	SFloat64Vec3			sEdge2;
	SFloat64Vec3			sNormal;
	SFloat64Vec3			sCross1;
	SFloat64Vec3			sCross2;
	float64					afValues[NUM_FACE_CORNERS];
	float64					fNormalSquared;
	float64					fLength;
	float64					fNumFaces;
	float64					fUVLength;
	float64					fWeight;
	float64					fNormalWeight;
	lsize					uiNumFaces;
	lsize					u;
	int						iLayer;
	int						iAxis;
	int						k;

	ps->iNumUVLayerAttributes = ((ps->fUVWeight > 0.0f) && ps->bUVs) ? (int)ps->acUVLayers.NumElements() : 0;
	ps->iNormalAttribute = ((ps->fNormalWeight > 0.0f) && ps->bNormals) ? ps->iNumUVLayerAttributes * 2 : -1;
	ps->iNumAttributes = ps->iNumUVLayerAttributes * 2 + ((ps->iNormalAttribute >= 0) ? 3 : 0);
	ps->bAttributes = (ps->iNumAttributes > 0);
	if (!ps->bAttributes)
	{
		return;
	}

	ps->iAttributeSize = MESH_EDGE_COLLAPSE_ATTRIBUTE_SHAPE + ps->iNumAttributes * MESH_EDGE_COLLAPSE_ATTRIBUTE_SIZE;
	ps->afAttributes.Resize(ps->asVertices.NumElements() * (lsize)ps->iAttributeSize);
	ps->afAttributes.Zero();  //Not memset with a size_t: on the W65C816 it is 16 bits, and the block passes 64KB.
	ps->afPushQuadric.Resize((lsize)ps->iAttributeSize);
	ps->afTryQuadric.Resize((lsize)ps->iAttributeSize);

	afLengths.Init();
	afUVLengths.Init();
	afLengths.Resize((lsize)ps->iNumUVLayerAttributes);
	afUVLengths.Resize((lsize)ps->iNumUVLayerAttributes);
	for (iLayer = 0; iLayer < ps->iNumUVLayerAttributes; iLayer++)
	{
		*afLengths.Get(iLayer) = 0.0;
		*afUVLengths.Get(iLayer) = 0.0;
	}
	fLength = 0.0;
	fNumFaces = 0.0;
	uiNumFaces = ps->asFaces.NumElements();
	for (u = 0; u < uiNumFaces; u++)
	{
		psFace = ps->asFaces.Get(u);
		if (psFace->aiVertex[0] >= 0)
		{
			fUVLength = MeshEdgeCollapsePerimeter(ps, psFace);
			fLength += fUVLength;
			fNumFaces += 1.0;
			for (iLayer = 0; iLayer < ps->iNumUVLayerAttributes; iLayer++)
			{
				pcLayer = ps->acUVLayers.Get((size)iLayer);
				psUVFace = pcLayer->mcFaces.Get(u);
				if (psUVFace->aiUVs[0] >= 0)
				{
					*afLengths.Get(iLayer) += fUVLength;
					*afUVLengths.Get(iLayer) += MeshEdgeCollapseUVPerimeter(pcLayer, psUVFace);
				}
			}
		}
	}
	fNormalWeight = 0.0;
	if (fNumFaces > 0.0)
	{
		fLength /= fNumFaces * NUM_FACE_CORNERS;
		fNormalWeight = (float64)ps->fNormalWeight * fLength * fLength;
	}

	for (u = 0; u < uiNumFaces; u++)
	{
		psFace = ps->asFaces.Get(u);
		if (psFace->aiVertex[0] < 0)
		{
			continue;
		}
		Float64Vec3Subtract(&sEdge1, &ps->asVertices.Get(psFace->aiVertex[1])->sPosition, &ps->asVertices.Get(psFace->aiVertex[0])->sPosition);
		Float64Vec3Subtract(&sEdge2, &ps->asVertices.Get(psFace->aiVertex[2])->sPosition, &ps->asVertices.Get(psFace->aiVertex[0])->sPosition);
		Float64Vec3Cross(&sNormal, &sEdge1, &sEdge2);
		fNormalSquared = Float64Vec3Dot(&sNormal, &sNormal);
		if (fNormalSquared <= 0.0)
		{
			continue;
		}
		Float64Vec3Cross(&sCross1, &sEdge2, &sNormal);
		Float64Vec3Cross(&sCross2, &sNormal, &sEdge1);

		for (iLayer = 0; iLayer < ps->iNumUVLayerAttributes; iLayer++)
		{
			pcLayer = ps->acUVLayers.Get((size)iLayer);
			psUVFace = pcLayer->mcFaces.Get(u);
			if ((psUVFace->aiUVs[0] >= 0) && (*afUVLengths.Get(iLayer) > 0.0))
			{
				fUVLength = *afLengths.Get(iLayer) / *afUVLengths.Get(iLayer);
				fWeight = (float64)ps->fUVWeight * fUVLength * fUVLength;
				for (k = 0; k < NUM_FACE_CORNERS; k++)
				{
					afValues[k] = pcLayer->mcUVs.Get(psUVFace->aiUVs[k])->x;
				}
				MeshEdgeCollapseAddAttribute(ps, psFace, iLayer * 2, afValues, &sCross1, &sCross2, fNormalSquared, fWeight);
				for (k = 0; k < NUM_FACE_CORNERS; k++)
				{
					afValues[k] = pcLayer->mcUVs.Get(psUVFace->aiUVs[k])->y;
				}
				MeshEdgeCollapseAddAttribute(ps, psFace, iLayer * 2 + 1, afValues, &sCross1, &sCross2, fNormalSquared, fWeight);
			}
		}

		if (ps->iNormalAttribute >= 0)
		{
			psNormalFace = ps->asNormalFaces.Get(u);
			if ((psNormalFace->aiCornerNormals[0] >= 0) && (psNormalFace->aiCornerNormals[1] >= 0) && (psNormalFace->aiCornerNormals[2] >= 0))
			{
				for (iAxis = 0; iAxis < 3; iAxis++)
				{
					for (k = 0; k < NUM_FACE_CORNERS; k++)
					{
						psNormal = ps->asNormals.Get(psNormalFace->aiCornerNormals[k]);
						afValues[k] = (iAxis == 0) ? psNormal->x : ((iAxis == 1) ? psNormal->y : psNormal->z);
					}
					MeshEdgeCollapseAddAttribute(ps, psFace, ps->iNormalAttribute + iAxis, afValues, &sCross1, &sCross2, fNormalSquared, fNormalWeight);
				}
			}
		}
	}
	afUVLengths.Kill();
	afLengths.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static int __cdecl MeshEdgeCollapseCompareEdges(const void* pv1, const void* pv2)
{
	SMeshEdgeCollapseEdge*	ps1;
	SMeshEdgeCollapseEdge*	ps2;

	ps1 = (SMeshEdgeCollapseEdge*)pv1;
	ps2 = (SMeshEdgeCollapseEdge*)pv2;
	if (ps1->iVertex1 != ps2->iVertex1)
	{
		return (ps1->iVertex1 < ps2->iVertex1) ? -1 : 1;
	}
	if (ps1->iVertex2 != ps2->iVertex2)
	{
		return (ps1->iVertex2 < ps2->iVertex2) ? -1 : 1;
	}
	return (ps1->iFace < ps2->iFace) ? -1 : ((ps1->iFace > ps2->iFace) ? 1 : 0);
}


//////////////////////////////////////////////////////////////////////////
//
// Every edge of every face, with those the same together.
//
//////////////////////////////////////////////////////////////////////////
static void MeshEdgeCollapseSortEdges(SMeshEdgeCollapse* ps, CArrayMeshEdgeCollapseEdge* pasEdges)
{
	SMeshEdgeCollapseFace*	psFace;
	SMeshEdgeCollapseEdge*	psEdge;
	lsize					u;
	lsize					uiNumElements;
	int						k;
	int						iVertex1;
	int						iVertex2;

	uiNumElements = ps->asFaces.NumElements();
	for (u = 0; u < uiNumElements; u++)
	{
		psFace = ps->asFaces.Get(u);
		if (psFace->aiVertex[0] >= 0)
		{
			for (k = 0; k < NUM_FACE_CORNERS; k++)
			{
				iVertex1 = psFace->aiVertex[k];
				iVertex2 = psFace->aiVertex[(k + 1) % NUM_FACE_CORNERS];
				psEdge = pasEdges->Add();
				psEdge->iVertex1 = (iVertex1 < iVertex2) ? iVertex1 : iVertex2;
				psEdge->iVertex2 = (iVertex1 < iVertex2) ? iVertex2 : iVertex1;
				psEdge->iFace = (int)u;
			}
		}
	}
	if (pasEdges->NumElements() > 0)
	{
		qsort(pasEdges->GetData(), pasEdges->NumElements(), sizeof(SMeshEdgeCollapseEdge), MeshEdgeCollapseCompareEdges);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// A face with no colour isn't the colour of any value.
//
//////////////////////////////////////////////////////////////////////////
static int64 MeshEdgeCollapseFaceColour(SMeshEdgeCollapse* ps, int iFace)
{
	int	iColour;

	if (!ps->pcMesh->mcColours.InUse())
	{
		return -1;
	}
	iColour = ps->pcMesh->mcColours.mcFaces.Get(iFace)->aiCornerColours[0];
	if (iColour < 0)
	{
		return -1;
	}
	return (int64)(uint32)ps->pcMesh->mcColours.mcColours.GetValue(iColour);
}


//////////////////////////////////////////////////////////////////////////
//
// A face with no material isn't of any slot.
//
//////////////////////////////////////////////////////////////////////////
static int MeshEdgeCollapseFaceMaterial(SMeshEdgeCollapse* ps, int iFace)
{
	if (!ps->bMaterials)
	{
		return -1;
	}
	return ps->pcMesh->mcMaterials.mcFaces.GetValue(iFace);
}


//////////////////////////////////////////////////////////////////////////
//
// Whether the two faces of an edge are different surfaces, so the edge between
// them stays where it is.
//
//////////////////////////////////////////////////////////////////////////
static bool MeshEdgeCollapseIsSeam(SMeshEdgeCollapse* ps, SMeshEdgeCollapseEdge* psEdge1, SMeshEdgeCollapseEdge* psEdge2)
{
	return (MeshEdgeCollapseFaceColour(ps, psEdge1->iFace) != MeshEdgeCollapseFaceColour(ps, psEdge2->iFace)) ||
		(MeshEdgeCollapseFaceMaterial(ps, psEdge1->iFace) != MeshEdgeCollapseFaceMaterial(ps, psEdge2->iFace));
}


//////////////////////////////////////////////////////////////////////////
//
// The ends of an edge are held to the plane through it at a right angle to
// the face, so the edge can't move across that plane and only corners along
// the edge can go.
//
//////////////////////////////////////////////////////////////////////////
static void MeshEdgeCollapseHoldEdge(SMeshEdgeCollapse* ps, SMeshEdgeCollapseEdge* psEdge)
{
	SMeshEdgeCollapseVertex*	psVertex1;
	SMeshEdgeCollapseVertex*	psVertex2;
	SFloat64Vec3				sNormal;
	SFloat64Vec3				sAlong;
	SFloat64Vec3				sPlane;
	float64						fLength;

	MeshEdgeCollapseFaceNormal(ps, ps->asFaces.Get(psEdge->iFace), -1, NULL, &sNormal);
	psVertex1 = ps->asVertices.Get(psEdge->iVertex1);
	psVertex2 = ps->asVertices.Get(psEdge->iVertex2);
	Float64Vec3Subtract(&sAlong, &psVertex2->sPosition, &psVertex1->sPosition);
	Float64Vec3Cross(&sPlane, &sAlong, &sNormal);
	fLength = sqrt(Float64Vec3Dot(&sPlane, &sPlane));
	if (fLength > 0.0)
	{
		sPlane.x /= fLength;
		sPlane.y /= fLength;
		sPlane.z /= fLength;
		MeshEdgeCollapseQuadricAddPlane(&psVertex1->sQuadric, &psVertex1->sPosition, &sPlane, MESH_EDGE_COLLAPSE_BOUNDARY_WEIGHT);
		MeshEdgeCollapseQuadricAddPlane(&psVertex2->sQuadric, &psVertex2->sPosition, &sPlane, MESH_EDGE_COLLAPSE_BOUNDARY_WEIGHT);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Holds the edges that aren't the join of two faces of one surface: open
// edges, and seams in colour, material, UVs or normals.  A corner's kind comes
// from the seams in its UVs and normals at it, and whether it's on an open edge.
//
//////////////////////////////////////////////////////////////////////////
static void MeshEdgeCollapseAddEdges(SMeshEdgeCollapse* ps)
{
	CArrayMeshEdgeCollapseEdge	asEdges;
	CArrayLargeInt				aiNumSeams;
	CArrayLargeInt				aiOpen;
	SMeshEdgeCollapseEdge*		psEdge;
	SMeshEdgeCollapseEdge*		psNext;
	SMeshEdgeCollapseEdge*		psOther;
	SMeshEdgeCollapseVertex*	psVertex;
	lsize						u;
	lsize						v;
	lsize						uiNumElements;
	bool						bHold;
	int							iNumSeams;

	asEdges.Init();
	MeshEdgeCollapseSortEdges(ps, &asEdges);

	aiNumSeams.Init();
	aiOpen.Init();
	if (ps->bKinds)
	{
		aiNumSeams.Resize(ps->asVertices.NumElements());
		aiNumSeams.SetArrayValues(0);
		aiOpen.Resize(ps->asVertices.NumElements());
		aiOpen.SetArrayValues(0);
	}

	uiNumElements = asEdges.NumElements();
	for (u = 0; u < uiNumElements; u = v)
	{
		psEdge = asEdges.Get(u);
		for (v = u + 1; v < uiNumElements; v++)
		{
			psNext = asEdges.Get(v);
			if ((psNext->iVertex1 != psEdge->iVertex1) || (psNext->iVertex2 != psEdge->iVertex2))
			{
				break;
			}
		}

		if (v - u == 2)
		{
			psOther = asEdges.Get(u + 1);
			bHold = MeshEdgeCollapseIsSeam(ps, psEdge, psOther);
			if (ps->bKinds)
			{
				if (!MeshEdgeCollapseSameAt(ps, psEdge->iFace, psOther->iFace, psEdge->iVertex1))
				{
					bHold = true;
					aiNumSeams.SetValue(psEdge->iVertex1, aiNumSeams.GetValue(psEdge->iVertex1) + 1);
				}
				if (!MeshEdgeCollapseSameAt(ps, psEdge->iFace, psOther->iFace, psEdge->iVertex2))
				{
					bHold = true;
					aiNumSeams.SetValue(psEdge->iVertex2, aiNumSeams.GetValue(psEdge->iVertex2) + 1);
				}
			}
		}
		else
		{
			bHold = true;
			if (ps->bKinds)
			{
				aiOpen.SetValue(psEdge->iVertex1, 1);
				aiOpen.SetValue(psEdge->iVertex2, 1);
			}
		}

		if (bHold)
		{
			for (; u < v; u++)
			{
				MeshEdgeCollapseHoldEdge(ps, asEdges.Get(u));
			}
		}
	}

	if (ps->bKinds)
	{
		for (u = 0; u < ps->asVertices.NumElements(); u++)
		{
			psVertex = ps->asVertices.Get(u);
			iNumSeams = aiNumSeams.GetValue(u);
			if (iNumSeams == 0)
			{
				psVertex->iKind = MESH_EDGE_COLLAPSE_FREE;
			}
			else if ((iNumSeams == 2) && (aiOpen.GetValue(u) == 0))
			{
				psVertex->iKind = MESH_EDGE_COLLAPSE_SEAM;
			}
			else
			{
				psVertex->iKind = MESH_EDGE_COLLAPSE_FIXED;
			}
		}
	}

	aiOpen.Kill();
	aiNumSeams.Kill();
	asEdges.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The corners back where the mesh has them, and the corners of each face.
//
//////////////////////////////////////////////////////////////////////////
static void MeshEdgeCollapseResults(SMeshEdgeCollapse* ps, CArrayLargeFloat32Vec3* pasCorners, CArrayLargeInt* paiFaceCorners)
{
	SMeshEdgeCollapseVertex*	psVertex;
	SMeshEdgeCollapseFace*		psFace;
	SFloat32Vec3*				psCorner;
	lsize						u;
	lsize						uiNumElements;
	int							k;

	uiNumElements = ps->asVertices.NumElements();
	pasCorners->Resize(uiNumElements);
	for (u = 0; u < uiNumElements; u++)
	{
		psVertex = ps->asVertices.Get(u);
		psCorner = pasCorners->Get(u);
		psCorner->x = (float32)(psVertex->sPosition.x + ps->sCentre.x);
		psCorner->y = (float32)(psVertex->sPosition.y + ps->sCentre.y);
		psCorner->z = (float32)(psVertex->sPosition.z + ps->sCentre.z);
	}

	uiNumElements = ps->asFaces.NumElements();
	paiFaceCorners->Resize(uiNumElements * NUM_FACE_CORNERS);
	for (u = 0; u < uiNumElements; u++)
	{
		psFace = ps->asFaces.Get(u);
		for (k = 0; k < NUM_FACE_CORNERS; k++)
		{
			paiFaceCorners->SetValue(u * NUM_FACE_CORNERS + k, psFace->aiVertex[k]);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Whether any face corner has a normal of its own.  With none, every face is
// flat and the normals make no seams.
//
//////////////////////////////////////////////////////////////////////////
static bool MeshEdgeCollapseHasCornerNormals(CMesh* pcMesh)
{
	SMeshNormalFace*	psNormalFace;
	int					iFace;
	int					k;

	if (!pcMesh->mcNormals.InUse())
	{
		return false;
	}
	for (iFace = 0; iFace < pcMesh->NumFaces(); iFace++)
	{
		psNormalFace = pcMesh->mcNormals.mcFaces.Get(iFace);
		for (k = 0; k < NUM_FACE_CORNERS; k++)
		{
			if (psNormalFace->aiCornerNormals[k] >= 0)
			{
				return true;
			}
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CMeshEdgeCollapse::Init(float32 fMaxError, float32 fMaxWeightChange, float32 fUVWeight, float32 fNormalWeight)
{
	PreInit();

	mfMaxError = fMaxError;
	mfMaxWeightChange = fMaxWeightChange;
	mfUVWeight = fUVWeight;
	mfNormalWeight = fNormalWeight;

	PostInit();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CMeshEdgeCollapse::Class(void)
{
	CMeshModifier::Class();
	U_Float32(mfMaxError);
	U_Float32(mfMaxWeightChange);
	U_Float32(mfUVWeight);
	U_Float32(mfNormalWeight);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
Ptr<CMesh> CMeshEdgeCollapse::Modify(ELifetime eLifetime, Ptr<CMesh> pMesh)
{
	SMeshEdgeCollapse		sCollapse;
	CArrayLargeFloat32Vec3	asCorners;
	CArrayLargeInt			aiFaceCorners;
	SMeshRebuild			sRebuild;
	Ptr<CMesh>				pOutput;
	lsize					u;

	if ((pMesh->NumFaces() == 0) || (mfMaxError <= 0.0f))
	{
		return pMesh;
	}

	sCollapse.pcMesh = &pMesh;
	sCollapse.fMaxErrorSquared = (float64)mfMaxError * mfMaxError;
	sCollapse.fMaxWeightChange = mfMaxWeightChange;
	sCollapse.bSkin = pMesh->mcSkin.InUse();
	sCollapse.bMaterials = pMesh->mcMaterials.InUse();
	sCollapse.bUVs = pMesh->mcUVs.InUse() && (pMesh->mcUVs.mcLayers.NumElements() > 0);
	sCollapse.bNormals = MeshEdgeCollapseHasCornerNormals(&pMesh);
	sCollapse.bKinds = sCollapse.bUVs || sCollapse.bNormals;
	sCollapse.bDetails = sCollapse.bSkin || sCollapse.bKinds;
	sCollapse.fUVWeight = mfUVWeight;
	sCollapse.fNormalWeight = mfNormalWeight;
	sCollapse.afAttributes.Init();
	sCollapse.afPushQuadric.Init();
	sCollapse.afTryQuadric.Init();
	sCollapse.iAttributeSize = 0;
	sCollapse.iNumUVLayerAttributes = 0;
	sCollapse.iNormalAttribute = -1;
	sCollapse.iNumAttributes = 0;
	sCollapse.bAttributes = false;
	sCollapse.bNewNormal = false;
	sCollapse.iNewNormal = -1;
	sCollapse.sNewNormal.Init(0.0f, 0.0f, 0.0f);
	sCollapse.acUVLayers.Init();
	sCollapse.asNormals.Init();
	sCollapse.asNormalFaces.Init();
	sCollapse.asNewUVs.Init();
	sCollapse.acSkinVerts.Init();
	sCollapse.asVertices.Init();
	sCollapse.asFaces.Init();
	sCollapse.asHeap.Init();
	sCollapse.uiHeapSize = 0;
	sCollapse.iMark = 0;
	sCollapse.iNumCollapses = 0;

	MeshEdgeCollapseLoad(&sCollapse);
	MeshEdgeCollapseAddFaces(&sCollapse);
	MeshEdgeCollapseAddEdges(&sCollapse);
	MeshEdgeCollapseAddAttributes(&sCollapse);
	MeshEdgeCollapseCollapse(&sCollapse);

	pOutput = pMesh;
	if (sCollapse.iNumCollapses > 0)
	{
		asCorners.Init();
		aiFaceCorners.Init();
		MeshEdgeCollapseResults(&sCollapse, &asCorners, &aiFaceCorners);
		sRebuild.Init(asCorners.GetData(), (int)asCorners.NumElements(), aiFaceCorners.GetData());
		if (sCollapse.bSkin)
		{
			sRebuild.pacSkinVerts = &sCollapse.acSkinVerts;
		}
		if (sCollapse.bUVs)
		{
			sRebuild.pacUVLayers = &sCollapse.acUVLayers;
		}
		if (sCollapse.bNormals)
		{
			sRebuild.pasNormals = &sCollapse.asNormals;
			sRebuild.pasNormalFaces = &sCollapse.asNormalFaces;
		}
		pOutput = BuildFromFaces(eLifetime, &pMesh, &sRebuild);
		aiFaceCorners.Kill();
		asCorners.Kill();
	}

	KillMeshSkinVerts(&sCollapse.acSkinVerts);
	for (u = 0; u < sCollapse.acUVLayers.NumElements(); u++)
	{
		sCollapse.acUVLayers.Get(u)->Kill();
	}
	sCollapse.acUVLayers.Kill();
	sCollapse.asNewUVs.Kill();
	sCollapse.asNormalFaces.Kill();
	sCollapse.asNormals.Kill();
	sCollapse.afTryQuadric.Kill();
	sCollapse.afPushQuadric.Kill();
	sCollapse.afAttributes.Kill();
	sCollapse.asHeap.Kill();
	sCollapse.asFaces.Kill();
	sCollapse.asVertices.Kill();
	return pOutput;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
float32 CMeshEdgeCollapse::GetMaxError(void) const
{
	return mfMaxError;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
float32 CMeshEdgeCollapse::GetMaxWeightChange(void) const
{
	return mfMaxWeightChange;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
float32 CMeshEdgeCollapse::GetUVWeight(void) const
{
	return mfUVWeight;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
float32 CMeshEdgeCollapse::GetNormalWeight(void) const
{
	return mfNormalWeight;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
const SMeshModifierParameter* CMeshEdgeCollapse::GetParameters(int32* piNumParameters)
{
	*piNumParameters = (int32)(sizeof(gasMeshEdgeCollapseParameters) / sizeof(gasMeshEdgeCollapseParameters[0]));
	return gasMeshEdgeCollapseParameters;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
float64 CMeshEdgeCollapse::ReadParameter(int32 iIndex)
{
	switch (iIndex)
	{
	case 0:
		return mfMaxError;
	case 1:
		return mfMaxWeightChange;
	case 2:
		return mfUVWeight;
	default:
		return mfNormalWeight;
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CMeshEdgeCollapse::WriteParameter(int32 iIndex, float64 fValue)
{
	switch (iIndex)
	{
	case 0:
		mfMaxError = (float32)fValue;
		break;
	case 1:
		mfMaxWeightChange = (float32)fValue;
		break;
	case 2:
		mfUVWeight = (float32)fValue;
		break;
	default:
		mfNormalWeight = (float32)fValue;
		break;
	}
}
