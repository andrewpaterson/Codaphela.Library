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
#ifndef __MESH_DISC_EDITOR_H__
#define __MESH_DISC_EDITOR_H__
#include "BaseLib/GeometricTypes.h"
#include "MeshSourceModifier.h"


class CMeshDiscEditor : public CMeshSourceModifier
{
CONSTRUCTABLE(CMeshDiscEditor);
DESTRUCTABLE(CMeshDiscEditor);
public:
	SFloat32Vec3	msZDirection;
	SFloat32Vec3	msStart;
	float32		mfInnerRadius;
	float32		mfOuterRadius;
	int			miWedgeSegments;
	int			miCircleSegments;
	bool		mbFlipFaces;
	int			miFaceName;

	void	Init(SFloat32Vec3* psZDirection, SFloat32Vec3* psStart, float32 fInnerRadius, float32 fOuterRadius, int iWedgeSegments, int iCircleSegments);
	void	SetFlipFaces(bool bFlipFaces);
	void	SetFaceName(int iFaceName);
	void	Class(void) override;

	int		ExpectedFaceChunkSize(void) override;
	int		ExpectedCornerChunkSize(void) override;

	void	Generate(CMeshEditor* pcMeshEditor) override;

protected:
	const SMeshModifierParameter*	GetParameters(int32* piNumParameters) override;
	SMeshSourceSetting				GetSetting(int32 iIndex) override;
};


#endif // __MESH_DISC_EDITOR_H__

