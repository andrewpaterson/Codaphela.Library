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
#include "Mesh.h"
#include "MeshDetail.h"
#include "MeshPlaneEditor.h"
#include "MeshBoxEditor.h"
#include "MeshEditor.h"


//CMeshBoxEditor's parameters, in the order its ReadParameter and WriteParameter take them: three lengths then their segments.
static const SMeshModifierParameter gasMeshBoxParameters[] =
{
	{ "Length",				MMPK_Float,	MMPU_Length,	0.0,	MESH_SHAPE_LARGEST_LENGTH,	1.0,	NULL,	0 },
	{ "Width",				MMPK_Float,	MMPU_Length,	0.0,	MESH_SHAPE_LARGEST_LENGTH,	1.0,	NULL,	0 },
	{ "Height",				MMPK_Float,	MMPU_Length,	0.0,	MESH_SHAPE_LARGEST_LENGTH,	1.0,	NULL,	0 },
	{ "Length segments",	MMPK_Whole,	MMPU_None,		1.0,	MESH_SHAPE_MOST_SEGMENTS,	1.0,	NULL,	0 },
	{ "Width segments",		MMPK_Whole,	MMPU_None,		1.0,	MESH_SHAPE_MOST_SEGMENTS,	1.0,	NULL,	0 },
	{ "Height segments",	MMPK_Whole,	MMPU_None,		1.0,	MESH_SHAPE_MOST_SEGMENTS,	1.0,	NULL,	0 },
};


#define MESH_BOX_LENGTHS	3	//The parameters before the segments.
#define MESH_BOX_HEIGHT		2	//The one set from the base and not about its middle.


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CMeshBoxEditor::Init(SFloat32Vec3* psXDirection, SFloat32Vec3* psYDirection, SFloat32Vec3* psZDirection, SFloat32Vec3* psStart, int iXSegments, int iYSegments, int iZSegments)
{
	PreInit();

	msXDirection.Init(psXDirection->x, psXDirection->y, psXDirection->z);
	msYDirection.Init(psYDirection->x, psYDirection->y, psYDirection->z);
	msZDirection.Init(psZDirection->x, psZDirection->y, psZDirection->z);
	msStart.Init(psStart->x, psStart->y, psStart->z);
	miXSegments = iXSegments;
	miYSegments = iYSegments;
	miZSegments = iZSegments;

	PostInit();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CMeshBoxEditor::Class(void)
{
	CMeshSourceModifier::Class();
	U_3Float32(msXDirection);
	U_3Float32(msYDirection);
	U_3Float32(msZDirection);
	U_3Float32(msStart);
	U_SInt(miXSegments);
	U_SInt(miYSegments);
	U_SInt(miZSegments);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
const SMeshModifierParameter* CMeshBoxEditor::GetParameters(int32* piNumParameters)
{
	*piNumParameters = (int32)(sizeof(gasMeshBoxParameters) / sizeof(gasMeshBoxParameters[0]));
	return gasMeshBoxParameters;
}


//////////////////////////////////////////////////////////////////////////
//
// Which direction a length is along, and which segments go with it.
//
//////////////////////////////////////////////////////////////////////////
SFloat32Vec3* CMeshBoxEditor::GetDirection(int32 iIndex)
{
	switch (iIndex % MESH_BOX_LENGTHS)
	{
	case 0:		return &msYDirection;
	case 1:		return &msXDirection;
	default:	return &msZDirection;
	}
}


int* CMeshBoxEditor::GetSegments(int32 iIndex)
{
	switch (iIndex % MESH_BOX_LENGTHS)
	{
	case 0:		return &miYSegments;
	case 1:		return &miXSegments;
	default:	return &miZSegments;
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
float64 CMeshBoxEditor::ReadParameter(int32 iIndex)
{
	if (iIndex >= MESH_BOX_LENGTHS)
	{
		return *GetSegments(iIndex);
	}
	return GetDirection(iIndex)->Magnitude();
}


//////////////////////////////////////////////////////////////////////////
//
// A length or width grows both ways from the base's middle.  Scaled as a
// float64, a direction along an axis has the length it's given to the
// last bit, so what's read is what was written.
//
//////////////////////////////////////////////////////////////////////////
void CMeshBoxEditor::WriteParameter(int32 iIndex, float64 fValue)
{
	SFloat32Vec3*	psDirection;
	SFloat32Vec3	sHalf;
	float64			fScale;

	if (iIndex >= MESH_BOX_LENGTHS)
	{
		*GetSegments(iIndex) = (fValue < 1) ? 1 : (int)fValue;
		return;
	}

	psDirection = GetDirection(iIndex);
	sHalf = *psDirection;
	fScale = ((fValue < MESH_SHAPE_SMALLEST_LENGTH) ? MESH_SHAPE_SMALLEST_LENGTH : fValue) / psDirection->Magnitude();
	psDirection->Init((float32)(psDirection->x * fScale), (float32)(psDirection->y * fScale), (float32)(psDirection->z * fScale));
	if (iIndex != MESH_BOX_HEIGHT)
	{
		Float32Vec3Subtract(&sHalf, &sHalf, psDirection);
		Float32Vec3Scale(&sHalf, &sHalf, 0.5f);
		msStart.Add(&sHalf);
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
int CMeshBoxEditor::ExpectedFaceChunkSize(void)
{
	int iNumFaces;

	//Top
	iNumFaces = miXSegments * miYSegments * 2;

	//Bottom
	iNumFaces *= 2;

	//Left
	iNumFaces += miXSegments * miZSegments * 2;

	//Right
	iNumFaces += miXSegments * miZSegments * 2;

	//Front
	iNumFaces += miYSegments * miZSegments * 2;

	//Back
	iNumFaces += miYSegments * miZSegments * 2;

	return iNumFaces;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
int CMeshBoxEditor::ExpectedCornerChunkSize(void)
{
	int	iNumVerticies;

	//Top
	iNumVerticies = (miXSegments + 1) * (miYSegments + 1);

	//Bottom
	iNumVerticies *= 2;

	//Left
	iNumVerticies += (miXSegments + 1) * (miZSegments - 1);

	//Right
	iNumVerticies += (miXSegments + 1) * (miZSegments - 1);

	//Front
	iNumVerticies += (miYSegments - 1) * (miZSegments - 1);

	//Back
	iNumVerticies += (miYSegments - 1) * (miZSegments - 1);

	return iNumVerticies;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CMeshBoxEditor::Generate(CMeshEditor* pcMeshEditor)
{
	CMeshPlaneEditor			cPlaneEditor;
	SFloat32Vec3				sBottom;
	SFloat32Vec3				sRight;
	SFloat32Vec3				sBack;

	int					iFirstTop;
	int					iFirstBottom;
	int					iFirstLeft;
	int					iFirstRight;
	int					iFirstFront;
	int					iFirstBack;

	int					iIndex1;
	int					iIndex2;
	int					iIndex3;
	int					iIndex4;
	int					iIndex5;
	int					iIndex6;
	int					iIndex7;
	int					iIndex8;
	int					iIndex9;
	int					iIndex10;
	int					iIndex11;
	int					iIndex12;

	int					iNameTop = 1;
	int					iNameBottom = 2;
	int					iNameLeft = 3;
	int					iNameRight = 4;
	int					iNameFront = 5;
	int					iNameBack = 6;

	bool				bLeftRight;
	bool				bFrontBack;

	//Worked out once: the corners a side starts at are only set, and only used, when it has its own plane.  They start at 0 all the
	//same, as Release builds can't always see that.
	bLeftRight = (miZSegments > 1);
	bFrontBack = (miYSegments > 1) && (miZSegments > 1);
	iFirstLeft = 0;
	iFirstRight = 0;
	iFirstFront = 0;
	iFirstBack = 0;

	//Top
	iFirstTop = pcMeshEditor->NumCorners();
	cPlaneEditor.Init(&msXDirection, &msYDirection, &msStart, miXSegments, miYSegments);
	cPlaneEditor.SetFlipFaces(true);
	cPlaneEditor.SetFaceName(iNameTop);
	cPlaneEditor.Generate(pcMeshEditor);
	cPlaneEditor.Kill();

	//Bottom
	iFirstBottom = pcMeshEditor->NumCorners();
	sBottom = msStart;
	sBottom.Add(&msZDirection);

	cPlaneEditor.Init(&msXDirection, &msYDirection, &sBottom, miXSegments, miYSegments);
	cPlaneEditor.SetFaceName(iNameBottom);
	cPlaneEditor.Generate(pcMeshEditor);
	cPlaneEditor.Kill();

	if (bLeftRight)
	{
		//Left
		iFirstLeft = pcMeshEditor->NumCorners();
		cPlaneEditor.Init(&msXDirection, &msZDirection, &msStart, miXSegments, miZSegments);
		cPlaneEditor.SetFaceName(iNameLeft);
		cPlaneEditor.SetYOffsets(1, 1);
		cPlaneEditor.Generate(pcMeshEditor);
		cPlaneEditor.Kill();

		//Right
		iFirstRight = pcMeshEditor->NumCorners();
		sRight = msStart;
		sRight.Add(&msYDirection);

		cPlaneEditor.Init(&msXDirection, &msZDirection, &sRight, miXSegments, miZSegments);
		cPlaneEditor.SetFaceName(iNameRight);
		cPlaneEditor.SetYOffsets(1, 1);
		cPlaneEditor.SetFlipFaces(true);
		cPlaneEditor.Generate(pcMeshEditor);
		cPlaneEditor.Kill();
	}
	if (bFrontBack)
	{
		//Front
		iFirstFront = pcMeshEditor->NumCorners();
		cPlaneEditor.Init(&msYDirection, &msZDirection, &msStart, miYSegments, miZSegments);
		cPlaneEditor.SetFaceName(iNameFront);
		cPlaneEditor.SetFlipFaces(true);
		cPlaneEditor.SetYOffsets(1, 1);
		cPlaneEditor.SetXOffsets(1, 1);
		cPlaneEditor.Generate(pcMeshEditor);
		cPlaneEditor.Kill();

		//Back
		iFirstBack = pcMeshEditor->NumCorners();
		sBack = msStart;
		sBack.Add(&msXDirection);

		cPlaneEditor.Init(&msYDirection, &msZDirection, &sBack, miYSegments, miZSegments);
		cPlaneEditor.SetFaceName(iNameBack);
		cPlaneEditor.SetYOffsets(1, 1);
		cPlaneEditor.SetXOffsets(1, 1);
		cPlaneEditor.Generate(pcMeshEditor);
		cPlaneEditor.Kill();
	}
	iIndex1 = iFirstTop + ((miXSegments + 1) * (miYSegments));
	iIndex2 = iFirstBottom + ((miXSegments + 1) * (miYSegments));
	if (bLeftRight)
	{
		iIndex7 = iFirstLeft + ((miXSegments + 1) * (miZSegments - 2));
		iIndex10 = iFirstRight + ((miXSegments + 1) * (miZSegments - 2));

		AddXStrip(pcMeshEditor, iFirstTop, iFirstLeft, iFirstBottom, iIndex7, false, iNameLeft);
		AddXStrip(pcMeshEditor, iIndex1, iFirstRight, iIndex2, iIndex10, true, iNameRight);
	}
	iIndex3 = iFirstTop + miXSegments;
	iIndex4 = iFirstBottom + miXSegments;
	if (bFrontBack)
	{
		iIndex5 = iFirstLeft + miXSegments;
		iIndex6 = iFirstRight + miXSegments;
		iIndex8 = iFirstFront + ((miYSegments - 1) * (miZSegments - 2));
		iIndex11 = iFirstBack + ((miYSegments - 1) * (miZSegments - 2));

		AddYStrip(pcMeshEditor, iFirstTop, iFirstFront, iFirstBottom, iIndex8, false, iNameFront);
		AddYStrip(pcMeshEditor, iIndex3, iFirstBack, iIndex4, iIndex11, true, iNameBack);

		iIndex9 = iFirstFront + miYSegments - 2;
		iIndex12 = iFirstBack + miYSegments - 2;

		AddZStrip(pcMeshEditor, iFirstLeft, iFirstFront, iFirstRight, iIndex9, false, iNameFront);
		AddZStrip(pcMeshEditor, iIndex5, iFirstBack, iIndex6, iIndex12, true, iNameBack);

		pcMeshEditor->AddQuad(iFirstTop, iFirstLeft, iFirstFront, iFirstTop + miXSegments + 1, iNameFront);
		pcMeshEditor->AddQuad(iFirstRight, iIndex1, iFirstTop + (miXSegments + 1) * (miYSegments - 1), iFirstFront + miYSegments - 2, iNameFront);
		pcMeshEditor->AddQuad(iIndex7, iFirstBottom, iFirstBottom + miXSegments + 1, iIndex8, iNameFront);
		pcMeshEditor->AddQuad(iIndex2, iIndex10, iFirstFront + ((miYSegments - 1) * (miZSegments - 1))-1, iFirstBottom + ((miXSegments + 1) * (miYSegments - 1)), iNameFront);

		pcMeshEditor->AddQuad(iFirstTop + miXSegments, iFirstLeft + miXSegments, iFirstBack, iFirstTop + miXSegments + 1 + miXSegments, iNameBack, true);
		pcMeshEditor->AddQuad(iFirstRight + miXSegments, iIndex1 + miXSegments, iFirstTop + (miXSegments + 1) * (miYSegments - 1) + miXSegments, iFirstBack + miYSegments - 2, iNameBack, true);
		pcMeshEditor->AddQuad(iIndex7 + miXSegments, iFirstBottom + miXSegments, iFirstBottom + miXSegments + 1 + miXSegments, iIndex11, iNameBack, true);
		pcMeshEditor->AddQuad(iIndex2 + miXSegments, iIndex10 + miXSegments, iFirstBack + ((miYSegments - 1) * (miZSegments - 1))-1, iFirstBottom + ((miXSegments + 1) * (miYSegments - 1)) + miXSegments, iNameBack, true);
	}
	if (bLeftRight && (miYSegments == 1))
	{
		iIndex5 = iFirstLeft + miXSegments;
		iIndex6 = iFirstRight + miXSegments;

		AddZStrip(pcMeshEditor, iFirstLeft, iFirstRight, false, iNameFront);
		AddZStrip(pcMeshEditor, iIndex5, iIndex6, true, iNameBack);

		iIndex7 = iFirstLeft + ((miXSegments + 1) * (miZSegments - 2));
		iIndex10 = iFirstRight + ((miXSegments + 1) * (miZSegments - 2));

		pcMeshEditor->AddQuad(iFirstLeft, iFirstRight, iFirstTop + miXSegments + 1, iFirstTop, iNameFront);
		pcMeshEditor->AddQuad(iFirstBottom, iFirstBottom + miXSegments + 1, iIndex10, iIndex7, iNameFront);

		pcMeshEditor->AddQuad(iFirstLeft + miXSegments, iFirstRight + miXSegments, iFirstTop + miXSegments + 1 + miXSegments, iFirstTop + miXSegments, iNameBack, true);
		pcMeshEditor->AddQuad(iFirstBottom + miXSegments, iFirstBottom + miXSegments + 1 + miXSegments, iIndex10 + miXSegments, iIndex7 + miXSegments, iNameBack, true);
	}
	if (miZSegments == 1)
	{
		AddYStrip(pcMeshEditor, iFirstTop, iFirstBottom, true, iNameFront);
		AddYStrip(pcMeshEditor, iIndex3, iIndex4, false, iNameBack);

		AddXStrip(pcMeshEditor, iFirstTop, iFirstBottom, false, iNameLeft);
		AddXStrip(pcMeshEditor, iIndex1, iIndex2, true, iNameRight);
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CMeshBoxEditor::AddXStrip(CMeshEditor* pcMeshEditor, int iIndex1, int iIndex2, int iIndex3, int iIndex4, bool bFlipFaces, int iName)
{
	uint	i;

	for (i = 0; i < (uint)miXSegments; i++)
	{
		pcMeshEditor->AddQuad(iIndex1 + i, iIndex1 + 1 + i, iIndex2 + 1 + i, iIndex2 + i, iName, bFlipFaces);
	}

	for (i = 0; i < (uint)miXSegments; i++)
	{
		pcMeshEditor->AddQuad(iIndex4 + i, iIndex4 + 1 + i, iIndex3 + 1 + i, iIndex3 + i, iName, bFlipFaces);
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CMeshBoxEditor::AddXStrip(CMeshEditor* pcMeshEditor, int iIndex1, int iIndex3, bool bFlipFaces, int iName)
{
	uint	i;

	for (i = 0; i < (uint)miXSegments; i++)
	{
		pcMeshEditor->AddQuad(iIndex1 + i, iIndex1 + 1 + i, iIndex3 + 1 + i, iIndex3 + i, iName, bFlipFaces);
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CMeshBoxEditor::AddYStrip(CMeshEditor* pcMeshEditor, int iIndex1, int iIndex2, int iIndex3, int iIndex4, bool bFlipFaces, int iName)
{
	uint	i;

	for (i = 1; i < (uint)(miYSegments - 1); i++)
	{
		pcMeshEditor->AddQuad(iIndex1 + (i) * (miXSegments + 1), iIndex2 + i - 1, iIndex2 + i, iIndex1 + (i + 1) * (miXSegments + 1), iName, bFlipFaces);
	}

	for (i = 1; i < (uint)(miYSegments - 1); i++)
	{
		pcMeshEditor->AddQuad(iIndex4 + i - 1, iIndex3 + (i) * (miXSegments + 1), iIndex3 + (i + 1) * (miXSegments + 1), iIndex4 + i, iName, bFlipFaces);
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CMeshBoxEditor::AddYStrip(CMeshEditor* pcMeshEditor, int iIndex1, int iIndex3, bool bFlipFaces, int iName)
{
	uint	i;

	for (i = 0; i < (uint)miYSegments; i++)
	{
		pcMeshEditor->AddQuad(iIndex1 + (i) * (miXSegments + 1), iIndex1 + (i + 1) * (miXSegments + 1), iIndex3 + (i + 1) * (miXSegments + 1), iIndex3 + (i) * (miXSegments + 1), iName, bFlipFaces);
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CMeshBoxEditor::AddZStrip(CMeshEditor* pcMeshEditor, int iIndex1, int iIndex2, int iIndex3, int iIndex4, bool bFlipFaces, int iName)
{
	uint	i;

	for (i = 1; i < (uint)(miZSegments - 1); i++)
	{
		pcMeshEditor->AddQuad(iIndex1 + (i - 1) * (miXSegments + 1), iIndex1 + (i) * (miXSegments + 1), iIndex2 + (i) * (miYSegments - 1), iIndex2 + (i - 1) * (miYSegments - 1), iName, bFlipFaces);
	}

	for (i = 1; i < (uint)(miZSegments - 1); i++)
	{
		pcMeshEditor->AddQuad(iIndex3 + (i) * (miXSegments + 1), iIndex3 + (i - 1) * (miXSegments + 1), iIndex4 + (i - 1) * (miYSegments - 1), iIndex4 + i * (miYSegments - 1), iName, bFlipFaces);
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CMeshBoxEditor::AddZStrip(CMeshEditor* pcMeshEditor, int iIndex1, int iIndex3, bool bFlipFaces, int iName)
{
	uint	i;

	for (i = 1; i < (uint)(miZSegments - 1); i++)
	{
		pcMeshEditor->AddQuad(iIndex1 + (i - 1) * (miXSegments + 1), iIndex1 + (i) * (miXSegments + 1), iIndex3 + (i) * (miXSegments + 1), iIndex3 + (i - 1) * (miXSegments + 1), iName, bFlipFaces);
	}
}
