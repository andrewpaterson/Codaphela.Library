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

** ------------------------------------------------------------------------ **/
#include "BaseLib/Numbers.h"
#include "MeshEditor.h"
#include "MeshCapsuleEditor.h"


//CMeshCapsuleEditor's parameters, in the order its GetSetting takes them.
static const SMeshModifierParameter gasMeshCapsuleParameters[] =
{
	{ "Radius",				MMPK_Float,	MMPU_Length,	0.0,	MESH_SHAPE_LARGEST_LENGTH,	0.5,	NULL,	0 },
	{ "Height",				MMPK_Float,	MMPU_Length,	0.0,	MESH_SHAPE_LARGEST_LENGTH,	2.0,	NULL,	0 },
	{ "Height segments",	MMPK_Whole,	MMPU_None,		1.0,	MESH_SHAPE_MOST_SEGMENTS,	1.0,	NULL,	0 },
	{ "Sides",				MMPK_Whole,	MMPU_None,		3.0,	MESH_SHAPE_MOST_SEGMENTS,	24.0,	NULL,	0 },
};


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CMeshCapsuleEditor::Init(SFloat32Vec3* psZDirection, SFloat32Vec3* psStart, float32 fRadius, float32 fHeight, int iWedgeSegments, int iHeightSegments)
{
	PreInit();

	msZDirection.Init(psZDirection);
	msZDirection.Normalize();
	msStart.Init(psStart);
	mfRadius = fRadius;
	mfHeight = fHeight;
	miWedgeSegments = iWedgeSegments;
	miHeightSegments = iHeightSegments;

	PostInit();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CMeshCapsuleEditor::Class(void)
{
	CMeshSourceModifier::Class();
	//noinspection RepeatedExpression: each class lists its own fields.
	U_3Float32(msZDirection);
	U_3Float32(msStart);
	U_Float32(mfRadius);
	U_Float32(mfHeight);
	U_SInt(miWedgeSegments);
	U_SInt(miHeightSegments);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
const SMeshModifierParameter* CMeshCapsuleEditor::GetParameters(int32* piNumParameters)
{
	*piNumParameters = (int32)(sizeof(gasMeshCapsuleParameters) / sizeof(gasMeshCapsuleParameters[0]));
	return gasMeshCapsuleParameters;
}


SMeshSourceSetting CMeshCapsuleEditor::GetSetting(int32 iIndex)
{
	switch (iIndex)
	{
	case 0:		return LengthSetting(&mfRadius);
	case 1:		return LengthSetting(&mfHeight);
	case 2:		return SegmentsSetting(&miHeightSegments);
	default:	return SegmentsSetting(&miWedgeSegments);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The profile is a pole, the bottom end's rings, one more for each segment
// of the middle, the top end's but the one they share, and a pole.
//
//////////////////////////////////////////////////////////////////////////
bool CMeshCapsuleEditor::HasMiddle(void) { return mfHeight > 2.0f * mfRadius; }
int CMeshCapsuleEditor::NumEndBands(void) { return (miWedgeSegments < 8) ? 1 : (miWedgeSegments / 4); }
int CMeshCapsuleEditor::NumProfilePoints(void) { return (2 * NumEndBands()) + 1 + (HasMiddle() ? miHeightSegments : 0); }
int CMeshCapsuleEditor::ExpectedFaceChunkSize(void) { return miWedgeSegments * (NumProfilePoints() - 2) * 2; }
int CMeshCapsuleEditor::ExpectedCornerChunkSize(void) { return 2 + (miWedgeSegments * (NumProfilePoints() - 2)); }


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CMeshCapsuleEditor::Generate(CMeshEditor* pcMeshEditor)
{
	CMeshRoundProfile	cProfile;
	SFloat32Vec2*		psPoint;
	float32				fBandRad;
	float32				fTop;
	int					iNumPoints;
	int					iBands;
	int					k;

	iNumPoints = NumProfilePoints();
	iBands = NumEndBands();
	fBandRad = N_PI / (2 * iBands);
	fTop = HasMiddle() ? mfHeight : (2.0f * mfRadius);
	cProfile.Init();
	cProfile.Resize(iNumPoints);
	for (k = 0; k <= iBands; k++)
	{
		//Both ends at once: the k'th point from each pole.
		psPoint = cProfile.Get(k);
		psPoint->Init(mfRadius, mfRadius);
		if (k < iBands)
		{
			psPoint->Init(sinf(fBandRad * k) * mfRadius, (1.0f - cosf(fBandRad * k)) * mfRadius);
		}
		cProfile.Get(iNumPoints - 1 - k)->Init(psPoint->x, fTop - psPoint->y);
	}
	for (k = iBands + 1; k < iNumPoints - 1 - iBands; k++)
	{
		cProfile.Get(k)->Init(mfRadius, mfRadius + ((fTop - (2.0f * mfRadius)) * (k - iBands)) / miHeightSegments);
	}
	GenerateRound(pcMeshEditor, &msZDirection, &msStart, &cProfile, miWedgeSegments, 0, false);
	cProfile.Kill();
}

