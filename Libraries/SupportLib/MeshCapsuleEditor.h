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
#ifndef __MESH_CAPSULE_EDITOR_H__
#define __MESH_CAPSULE_EDITOR_H__
#include "BaseLib/GeometricTypes.h"
#include "MeshSourceModifier.h"


//A cylinder with round ends (CCapsule's mesh), from psStart, its lowest point, along psZDirection to fHeight from it, the ends included.
//It's a ball of fRadius if that isn't high enough for both ends.  Its ends have a band of faces for each four of iWedgeSegments, so
//they're about as fine one way as the other, and iHeightSegments are between them.
class CMeshCapsuleEditor : public CMeshSourceModifier
{
CONSTRUCTABLE(CMeshCapsuleEditor);
DESTRUCTABLE(CMeshCapsuleEditor);
public:
	SFloat32Vec3	msZDirection;
	SFloat32Vec3	msStart;
	float32			mfRadius;
	float32			mfHeight;
	int				miWedgeSegments;
	int				miHeightSegments;

	//noinspection DataClump: as its fields are, and as every shape's editor is made.
	void	Init(SFloat32Vec3* psZDirection, SFloat32Vec3* psStart, float32 fRadius, float32 fHeight, int iWedgeSegments, int iHeightSegments);
	void	Class(void) override;

	int		ExpectedFaceChunkSize(void) override;
	int		ExpectedCornerChunkSize(void) override;

	void	Generate(CMeshEditor* pcMeshEditor) override;

protected:
	const SMeshModifierParameter*	GetParameters(int32* piNumParameters) override;
	SMeshSourceSetting				GetSetting(int32 iIndex) override;

	int								NumEndBands(void);
	int								NumProfilePoints(void);
	bool							HasMiddle(void);
};


#endif // __MESH_CAPSULE_EDITOR_H__

