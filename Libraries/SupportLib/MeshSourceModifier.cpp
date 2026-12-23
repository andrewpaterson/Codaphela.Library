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
#include "BaseLib/Numbers.h"
#include "StandardLib/Objects.h"
#include "MeshEditor.h"
#include "MeshSourceModifier.h"


//////////////////////////////////////////////////////////////////////////
//
// Declares no field of its own: it is named as a base of the classes
// derived from it.
//
//////////////////////////////////////////////////////////////////////////
void CMeshSourceModifier::Class(void)
{
	CMeshModifier::Class();
	M_Class();
}


//////////////////////////////////////////////////////////////////////////
//
// A new mesh of pMesh and the shape.  The shape's faces come after pMesh's,
// and flat normals come before corner normals, so pMesh's corner normals go
// on after the shape's flat ones and are numbered that much higher.  pMesh's
// polygons, smoothing, UVs, materials and skin stay on its own faces.
//
//////////////////////////////////////////////////////////////////////////
Ptr<CMesh> CMeshSourceModifier::Modify(ELifetime eLifetime, Ptr<CMesh> pMesh)
{
	Ptr<CMesh>			pOutput;
	CMeshEditor			cEditor;
	SMeshNormalFace*	psNormalFace;
	SMeshNormalFace*	psOutputNormalFace;
	SFloat32Vec3*		psNormal;
	int*				piCorners;
	int					iNumFaces;
	int					iNumNormals;
	int					iNumCorners;
	int					iNewFaces;
	int					iFace;
	int					i;
	size				u;
	bool				abEdges[NUM_FACE_EDGES];

	pOutput = OLMalloc<CMesh>(eLifetime);
	pOutput->mcNormals.mbInUse = pMesh->mcNormals.InUse();
	pOutput->mcColours.mbInUse = pMesh->mcColours.InUse();
	pOutput->mcSmoothing.mbInUse = pMesh->mcSmoothing.InUse();
	for (u = 0; u < pMesh->mcColours.mcColours.NumElements(); u++)
	{
		pOutput->mcColours.mcColours.Add(pMesh->mcColours.mcColours.GetValue(u));
	}

	cEditor.Init(pOutput);

	iNumCorners = pMesh->NumCorners();
	for (i = 0; i < iNumCorners; i++)
	{
		cEditor.AddCorner(pMesh->GetPosition(i));
	}

	iNumFaces = pMesh->NumFaces();
	for (iFace = 0; iFace < iNumFaces; iFace++)
	{
		piCorners = pMesh->GetFaceCorners(iFace);
		pMesh->mcPolygons.GetFaceEdges(pMesh->GetConnectivity(), iFace, abEdges);
		cEditor.AddFace(piCorners[0], piCorners[1], piCorners[2], pMesh->GetFaceName(iFace), abEdges[0], abEdges[1], abEdges[2]);
		if (pMesh->mcSmoothing.InUse())
		{
			pOutput->mcSmoothing.mauiGroups.SetValue(iFace, pMesh->mcSmoothing.mauiGroups.GetValue(iFace));
		}
		if (pMesh->mcColours.InUse())
		{
			for (i = 0; i < NUM_FACE_CORNERS; i++)
			{
				pOutput->mcColours.mcFaces.Get(iFace)->aiCornerColours[i] = pMesh->mcColours.mcFaces.Get(iFace)->aiCornerColours[i];
			}
		}
	}

	Generate(&cEditor);
	cEditor.Kill();

	pOutput->CopyUVsFrom(&pMesh);
	pOutput->CopyMaterialsFrom(&pMesh);
	pOutput->CopySkinFrom(&pMesh);

	if (pMesh->mcNormals.InUse())
	{
		iNewFaces = pOutput->NumFaces() - iNumFaces;
		for (iFace = 0; iFace < iNumFaces; iFace++)
		{
			psNormalFace = pMesh->mcNormals.mcFaces.Get(iFace);
			psOutputNormalFace = pOutput->mcNormals.mcFaces.Get(iFace);
			for (i = 0; i < NUM_FACE_CORNERS; i++)
			{
				psOutputNormalFace->aiCornerNormals[i] = (psNormalFace->aiCornerNormals[i] < 0) ? -1 : psNormalFace->aiCornerNormals[i] + iNewFaces;
			}
		}

		iNumNormals = (int)pMesh->mcNormals.mcNormals.NumElements();
		for (i = iNumFaces; i < iNumNormals; i++)
		{
			psNormal = pMesh->mcNormals.mcNormals.Get(i);
			pOutput->AddNormal(psNormal->x, psNormal->y, psNormal->z);
		}
	}
	return pOutput;
}


//////////////////////////////////////////////////////////////////////////
//
// The direction across psZDirection (which is normalised) that a shape's
// first wedge points in: Y with what is along psZDirection taken out, or X
// if psZDirection is along Y.  Every shape around an axis starts from it.
//
//////////////////////////////////////////////////////////////////////////
void CMeshSourceModifier::WedgeDirection(SFloat32Vec3* psDest, SFloat32Vec3* psZDirection)
{
	SFloat32Vec3	sAcross;
	SFloat32Vec3	sAlong;
	float32			fDot;

	sAcross.Init(0, 1, 0);
	fDot = Float32Vec3Dot(&sAcross, psZDirection);
	if (fabsf(fDot) > 0.99f)
	{
		sAcross.Init(1, 0, 0);
		fDot = Float32Vec3Dot(&sAcross, psZDirection);
	}
	sAlong.Init(psZDirection);
	sAlong *= fDot;
	*psDest = sAcross - sAlong;
	psDest->Normalize();
}


//////////////////////////////////////////////////////////////////////////
//
// Turns a closed loop of iNumPoints (each a radius out from psZDirection and
// a distance along it from psStart) once around psZDirection, in
// iWedgeSegments wedges.  The quad between point p and the next is named
// paiFaceNames[p].  Its faces face out where the loop goes along
// psZDirection on the outside, as CMeshRingEditor's do.
//
//////////////////////////////////////////////////////////////////////////
void CMeshSourceModifier::GenerateRevolved(CMeshEditor* pcMeshEditor, SFloat32Vec3* psZDirection, SFloat32Vec3* psStart, float32* pafRadii, float32* pafZs, int* paiFaceNames, int iNumPoints, int iWedgeSegments, bool bFlipFaces)
{
	SFloat32Vec3	sAcross;
	SFloat32Vec3	sWedge;
	SFloat32Vec3	sAlong;
	float32			fWedgeRad;
	int				iStartPosition;
	int				iThis;
	int				iNext;
	int				p;
	int				i;

	iStartPosition = pcMeshEditor->NumCorners();
	fWedgeRad = (N_PI*2.0f) / iWedgeSegments;
	WedgeDirection(&sAcross, psZDirection);

	for (p = 0; p < iNumPoints; p++)
	{
		sAlong.Init(psZDirection);
		sAlong *= pafZs[p];
		sAlong.Add(psStart);
		for (i = 0; i < iWedgeSegments; i++)
		{
			Float32Vec3RotateAboutNormalisedAxis(&sWedge, sAcross, fWedgeRad * i, *psZDirection);
			sWedge *= pafRadii[p];
			sWedge.Add(&sAlong);
			pcMeshEditor->AddCorner(&sWedge);
		}
	}

	for (p = 0; p < iNumPoints; p++)
	{
		iThis = iStartPosition + (p * iWedgeSegments);
		iNext = iStartPosition + (((p + 1) % iNumPoints) * iWedgeSegments);
		for (i = 0; i + 1 < iWedgeSegments; i++)
		{
			pcMeshEditor->AddQuad(iThis + i + 1, iThis + i, iNext + i, iNext + i + 1, paiFaceNames[p], !bFlipFaces);
		}
		pcMeshEditor->AddQuad(iThis, iThis + i, iNext + i, iNext, paiFaceNames[p], !bFlipFaces);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// A profile from pole to pole turned round psZDirection: a point on it
// against it, then a ring of corners at each point but the last, then the
// point on it along it.  The poles' faces are triangles and the rest
// quads.  The bottom pole's turn the way CMeshConeEditor's bottom disc's
// do, the top's the way its top disc's do and the rest the way its ring's
// do.  The first and the last radius aren't used.
//
//////////////////////////////////////////////////////////////////////////
void CMeshSourceModifier::GenerateRound(CMeshEditor* pcMeshEditor, SFloat32Vec3* psZDirection, SFloat32Vec3* psStart, CMeshRoundProfile* pcProfile, int iWedgeSegments, int iFaceName, bool bFlipFaces)
{
	SFloat32Vec3	sAcross;
	SFloat32Vec3	sPosition;
	SFloat32Vec3	sAlong;
	SFloat32Vec2*	psPoint;
	float32			fWedgeRad;
	int				iNumPoints;
	int				iBottom;
	int				iFirstRing;
	int				iTop;
	int				iLower;
	int				iUpper;
	int				iNext;
	int				k;
	int				i;

	iNumPoints = (int)pcProfile->NumElements();
	fWedgeRad = (N_PI*2.0f) / iWedgeSegments;
	WedgeDirection(&sAcross, psZDirection);
	iBottom = pcMeshEditor->NumCorners();
	iFirstRing = iBottom + 1;
	iTop = iFirstRing + ((iNumPoints - 2) * iWedgeSegments);

	for (k = 0; k < iNumPoints; k++)
	{
		psPoint = pcProfile->Get(k);
		sAlong.Init(psZDirection);
		sAlong *= psPoint->y;
		sAlong.Add(psStart);
		if ((k == 0) || (k == iNumPoints - 1))
		{
			pcMeshEditor->AddCorner(&sAlong);
			continue;
		}
		for (i = 0; i < iWedgeSegments; i++)
		{
			Float32Vec3RotateAboutNormalisedAxis(&sPosition, sAcross, fWedgeRad * i, *psZDirection);
			sPosition *= psPoint->x;
			sPosition.Add(&sAlong);
			pcMeshEditor->AddCorner(&sPosition);
		}
	}

	for (i = 0; i < iWedgeSegments; i++)
	{
		iNext = (i + 1) % iWedgeSegments;
		pcMeshEditor->AddFace(iBottom, iFirstRing + i, iFirstRing + iNext, iFaceName, true, true, true, !bFlipFaces);
	}
	for (k = 0; k + 3 < iNumPoints; k++)
	{
		iLower = iFirstRing + (k * iWedgeSegments);
		iUpper = iLower + iWedgeSegments;
		for (i = 0; i < iWedgeSegments; i++)
		{
			iNext = (i + 1) % iWedgeSegments;
			pcMeshEditor->AddQuad(iLower + iNext, iLower + i, iUpper + i, iUpper + iNext, iFaceName, !bFlipFaces);
		}
	}
	iUpper = iTop - iWedgeSegments;
	for (i = 0; i < iWedgeSegments; i++)
	{
		iNext = (i + 1) % iWedgeSegments;
		pcMeshEditor->AddFace(iTop, iUpper + i, iUpper + iNext, iFaceName, true, true, true, bFlipFaces);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Where parameter iIndex is kept.  Only asked of one with parameters.
//
//////////////////////////////////////////////////////////////////////////
SMeshSourceSetting CMeshSourceModifier::GetSetting(int32 iIndex)
{
	return LengthSetting(NULL);
}


SMeshSourceSetting CMeshSourceModifier::LengthSetting(float32* pfLength)
{
	SMeshSourceSetting	sSetting;

	sSetting.pfLength = pfLength;
	sSetting.piSegments = NULL;
	sSetting.iMore = 0;
	return sSetting;
}


SMeshSourceSetting CMeshSourceModifier::SegmentsSetting(int* piSegments, int iMore)
{
	SMeshSourceSetting	sSetting;

	sSetting.pfLength = NULL;
	sSetting.piSegments = piSegments;
	sSetting.iMore = iMore;
	return sSetting;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
float64 CMeshSourceModifier::ReadParameter(int32 iIndex)
{
	SMeshSourceSetting	sSetting;

	sSetting = GetSetting(iIndex);
	return (sSetting.pfLength != NULL) ? (float64)*sSetting.pfLength : (float64)(*sSetting.piSegments - sSetting.iMore);
}


void CMeshSourceModifier::WriteParameter(int32 iIndex, float64 fValue)
{
	SMeshSourceSetting	sSetting;
	float64				fLeast;

	sSetting = GetSetting(iIndex);
	if (sSetting.pfLength != NULL)
	{
		*sSetting.pfLength = (float32)KeptLength(fValue);
		return;
	}
	fLeast = GetParameter(iIndex)->fMinimum;
	*sSetting.piSegments = (int)((fValue < fLeast) ? fLeast : fValue) + sSetting.iMore;
}


float64 CMeshSourceModifier::KeptLength(float64 fLength) { return (fLength < MESH_SHAPE_SMALLEST_LENGTH) ? MESH_SHAPE_SMALLEST_LENGTH : fLength; }


//////////////////////////////////////////////////////////////////////////
//
// A side's direction is given a length.  With psStart, the corner it's
// from, it grows both ways from its middle.  Scaled as a float64, a
// direction along an axis has the length it's given to the last bit, so
// what's read is what was written.
//
//////////////////////////////////////////////////////////////////////////
void CMeshSourceModifier::SetDirectionLength(SFloat32Vec3* psDirection, float64 fLength, SFloat32Vec3* psStart)
{
	SFloat32Vec3	sHalf;
	float64			fScale;

	sHalf = *psDirection;
	fScale = KeptLength(fLength) / psDirection->Magnitude();
	psDirection->Init((float32)(psDirection->x * fScale), (float32)(psDirection->y * fScale), (float32)(psDirection->z * fScale));
	if (psStart != NULL)
	{
		Float32Vec3Subtract(&sHalf, &sHalf, psDirection);
		Float32Vec3Scale(&sHalf, &sHalf, 0.5f);
		psStart->Add(&sHalf);
	}
}

