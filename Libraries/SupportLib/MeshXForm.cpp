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
#include "BaseLib/ArrayBit.h"
#include "BaseLib/ArrayInt.h"
#include "StandardLib/Objects.h"
#include "MeshXForm.h"


#define MESH_XFORM_AXES	3	//Each of a move, a turn and a scale's.


//CMeshXForm's parameters: a move, a turn and a scale, each along x, y and z.
static const SMeshModifierParameter gasMeshXFormParameters[] =
{
	{ "Move X",		MMPK_Float,	MMPU_Length,	-1000000.0,	1000000.0,	0.0,	NULL,	0 },
	{ "Move Y",		MMPK_Float,	MMPU_Length,	-1000000.0,	1000000.0,	0.0,	NULL,	0 },
	{ "Move Z",		MMPK_Float,	MMPU_Length,	-1000000.0,	1000000.0,	0.0,	NULL,	0 },
	{ "Turn X",		MMPK_Float,	MMPU_Degrees,	-360.0,		360.0,		0.0,	NULL,	0 },
	{ "Turn Y",		MMPK_Float,	MMPU_Degrees,	-360.0,		360.0,		0.0,	NULL,	0 },
	{ "Turn Z",		MMPK_Float,	MMPU_Degrees,	-360.0,		360.0,		0.0,	NULL,	0 },
	{ "Scale X",	MMPK_Float,	MMPU_None,		-1000000.0,	1000000.0,	1.0,	NULL,	0 },
	{ "Scale Y",	MMPK_Float,	MMPU_None,		-1000000.0,	1000000.0,	1.0,	NULL,	0 },
	{ "Scale Z",	MMPK_Float,	MMPU_None,		-1000000.0,	1000000.0,	1.0,	NULL,	0 },
};


//////////////////////////////////////////////////////////////////////////
//
// How a matrix moves a normal: by its axes' cross products, which is its
// inverse the other way round times its determinant, so one that makes a
// surface flat has it too.  True if the matrix mirrors.
//
//////////////////////////////////////////////////////////////////////////
static bool MeshXFormNormals(SFloat32Vec3* asDest, SFloat4x4* psMatrix)
{
	SFloat32Vec3	sX;
	SFloat32Vec3	sY;
	SFloat32Vec3	sZ;

	sX.Init(psMatrix->x.x, psMatrix->x.y, psMatrix->x.z);
	sY.Init(psMatrix->y.x, psMatrix->y.y, psMatrix->y.z);
	sZ.Init(psMatrix->z.x, psMatrix->z.y, psMatrix->z.z);
	Float32Vec3Cross(&asDest[0], &sY, &sZ);
	Float32Vec3Cross(&asDest[1], &sZ, &sX);
	Float32Vec3Cross(&asDest[2], &sX, &sY);
	return Float32Vec3Dot(&asDest[0], &sX) < 0.0f;
}


//////////////////////////////////////////////////////////////////////////
//
// A normal moved, a unit still, and outward of a mirrored surface.  One
// that comes to nothing, of a surface made flat, stays as it was.
//
//////////////////////////////////////////////////////////////////////////
static void MeshXFormNormal(SFloat32Vec3* psNormal, SFloat32Vec3* asNormals, bool bMirrored)
{
	SFloat32Vec3	sMoved;
	float32			fLength;

	sMoved = (asNormals[0] * psNormal->x) + (asNormals[1] * psNormal->y) + (asNormals[2] * psNormal->z);
	fLength = (float32)sMoved.Magnitude();
	if (fLength > 0.0f)
	{
		*psNormal = sMoved * ((bMirrored ? -1.0f : 1.0f) / fLength);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The corners' normals of a mesh whose positions have been moved, which
// made its faces' own again.
//
//////////////////////////////////////////////////////////////////////////
static void MeshXFormMoveNormals(CMesh* pcMesh, SFloat32Vec3* asNormals)
{
	CArrayBit	abMoved;
	int*		piNormals;
	int			i;
	int			k;

	abMoved.Init();
	abMoved.GrowTo(pcMesh->mcNormals.mcNormals.NumElements());
	abMoved.Zero();
	for (i = 0; i < pcMesh->NumFaces(); i++)
	{
		piNormals = pcMesh->mcNormals.mcFaces.Get(i)->aiCornerNormals;
		for (k = 0; k < NUM_FACE_CORNERS; k++)
		{
			if ((piNormals[k] >= 0) && !abMoved.Get((lsize)piNormals[k]))
			{
				abMoved.Set((lsize)piNormals[k], true);
				MeshXFormNormal(pcMesh->mcNormals.mcNormals.Get(piNormals[k]), asNormals, false);
			}
		}
	}
	abMoved.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CMeshXForm::Init(void)
{
	SFloat32Vec3	sNone;
	SFloat32Vec3	sOne;

	sNone.Init(0.0f, 0.0f, 0.0f);
	sOne.Init(1.0f, 1.0f, 1.0f);
	Init(&sNone, &sNone, &sOne);
}


void CMeshXForm::Init(SFloat32Vec3* psMove, SFloat32Vec3* psTurn, SFloat32Vec3* psScale)
{
	PreInit();

	msMove = *psMove;
	msTurn = *psTurn;
	msScale = *psScale;

	PostInit();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CMeshXForm::Class(void)
{
	CMeshModifier::Class();
	U_3Float32(msMove);
	U_3Float32(msTurn);
	U_3Float32(msScale);
}


//////////////////////////////////////////////////////////////////////////
//
// Where it puts a point is the point times this.
//
//////////////////////////////////////////////////////////////////////////
void CMeshXForm::GetMatrix(SFloat4x4* psDest)
{
	SFloat4x4	asTurns[MESH_XFORM_AXES];
	SFloat4x4	sSoFar;
	float32*	pfTurn;
	int			i;

	pfTurn = &msTurn.x;
	Float4x4RotationX(&asTurns[0], pfTurn[0]);
	Float4x4RotationY(&asTurns[1], pfTurn[1]);
	Float4x4RotationZ(&asTurns[2], pfTurn[2]);
	psDest->Identity();
	psDest->x.x = msScale.x;
	psDest->y.y = msScale.y;
	psDest->z.z = msScale.z;
	for (i = 0; i < MESH_XFORM_AXES; i++)
	{
		if (pfTurn[i] != 0.0f)
		{
			sSoFar = *psDest;
			Float4x4Multiply(psDest, &sSoFar, &asTurns[i]);
		}
	}
	psDest->pos.x = msMove.x;
	psDest->pos.y = msMove.y;
	psDest->pos.z = msMove.z;
}


//////////////////////////////////////////////////////////////////////////
//
// With smoothing groups in use a mesh makes its corners' normals again as
// its positions are set, so they aren't moved as well.
//
//////////////////////////////////////////////////////////////////////////
Ptr<CMesh> CMeshXForm::Modify(ELifetime eLifetime, Ptr<CMesh> pMesh)
{
	Ptr<CMesh>				pOutput;
	CArrayLargeFloat32Vec3	asPositions;
	SFloat4x4				sMatrix;
	SFloat4x4				sIdentity;
	SFloat32Vec3			asNormals[MESH_XFORM_AXES];
	int						i;

	GetMatrix(&sMatrix);
	sIdentity.Identity();
	if ((pMesh->NumCorners() == 0) || Float4x4Equals(&sMatrix, &sIdentity))
	{
		return pMesh;
	}

	asPositions.Init();
	asPositions.Resize(pMesh->NumCorners());
	for (i = 0; i < pMesh->NumCorners(); i++)
	{
		Float32Vec3TransformCoord(asPositions.Get(i), pMesh->GetPosition(i), &sMatrix);
	}
	if (MeshXFormNormals(asNormals, &sMatrix))
	{
		pOutput = ModifyMirrored(eLifetime, &pMesh, asPositions.GetData(), asNormals);
	}
	else
	{
		pOutput = OLMalloc<CMesh>(eLifetime);
		pOutput->CopyFrom(&pMesh);
		pOutput->SetAllPositions(asPositions.GetData());
		if (pOutput->mcNormals.InUse() && !pOutput->mcSmoothing.InUse())
		{
			MeshXFormMoveNormals(&pOutput, asNormals);
		}
	}
	asPositions.Kill();
	return pOutput;
}


//////////////////////////////////////////////////////////////////////////
//
// Each face the other way round, with its details.
//
//////////////////////////////////////////////////////////////////////////
Ptr<CMesh> CMeshXForm::ModifyMirrored(ELifetime eLifetime, CMesh* pcMesh, SFloat32Vec3* pasPositions, SFloat32Vec3* asNormals)
{
	Ptr<CMesh>				pOutput;
	SMeshRebuild			sRebuild;
	CArrayLargeFloat32Vec3	asMovedNormals;
	CArrayInt				aiFaceCorners;
	CArrayInt				aiFaceOrder;
	int*					piCorners;
	int						i;
	lsize					u;

	aiFaceCorners.Init();
	aiFaceOrder.Init();
	for (i = 0; i < pcMesh->NumFaces(); i++)
	{
		piCorners = pcMesh->GetFaceCorners(i);
		aiFaceCorners.Add(piCorners[0]);
		aiFaceCorners.Add(piCorners[2]);
		aiFaceCorners.Add(piCorners[1]);
		aiFaceOrder.Add(0);
		aiFaceOrder.Add(2);
		aiFaceOrder.Add(1);
	}
	asMovedNormals.Init();
	for (u = 0; u < pcMesh->mcNormals.mcNormals.NumElements(); u++)
	{
		MeshXFormNormal(asMovedNormals.Add(pcMesh->mcNormals.mcNormals.Get(u)), asNormals, true);
	}

	sRebuild.Init(pasPositions, pcMesh->NumCorners(), aiFaceCorners.GetData());
	sRebuild.paiFaceOrder = aiFaceOrder.GetData();
	sRebuild.pasNormals = &asMovedNormals;
	pOutput = BuildFromFaces(eLifetime, pcMesh, &sRebuild);
	asMovedNormals.Kill();
	aiFaceOrder.Kill();
	aiFaceCorners.Kill();
	return pOutput;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
const SMeshModifierParameter* CMeshXForm::GetParameters(int32* piNumParameters)
{
	*piNumParameters = (int32)(sizeof(gasMeshXFormParameters) / sizeof(gasMeshXFormParameters[0]));
	return gasMeshXFormParameters;
}


//////////////////////////////////////////////////////////////////////////
//
// Where a parameter's value is kept, in the table's order.
//
//////////////////////////////////////////////////////////////////////////
float32* CMeshXForm::ParameterValue(int32 iIndex)
{
	SFloat32Vec3*	apsValues[] = { &msMove, &msTurn, &msScale };

	return &apsValues[iIndex / MESH_XFORM_AXES]->x + (iIndex % MESH_XFORM_AXES);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
float64 CMeshXForm::ReadParameter(int32 iIndex)
{
	return (gasMeshXFormParameters[iIndex].eUnits == MMPU_Degrees) ? *ParameterValue(iIndex) * MESH_MODIFIER_DEGREES : *ParameterValue(iIndex);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CMeshXForm::WriteParameter(int32 iIndex, float64 fValue)
{
	*ParameterValue(iIndex) = (float32)((gasMeshXFormParameters[iIndex].eUnits == MMPU_Degrees) ? fValue / MESH_MODIFIER_DEGREES : fValue);
}

