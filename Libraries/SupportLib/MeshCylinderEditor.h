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
#ifndef __MESH_CYLINDER_EDITOR_H__
#define __MESH_CYLINDER_EDITOR_H__
#include "MeshConeEditor.h"


//A cone whose radii are the same.
class CMeshCylinderEditor : public CMeshConeEditor
{
CONSTRUCTABLE(CMeshCylinderEditor);
DESTRUCTABLE(CMeshCylinderEditor);
public:
	void	Init(SFloat32Vec3* psZDirection, SFloat32Vec3* psStart, float32 fRadius, float32 fLength, int iWedgeSegments, int iCircleSegments, int iRingSegments);

protected:
	const SMeshModifierParameter*	GetParameters(int32* piNumParameters) override;
	SMeshSourceSetting				GetSetting(int32 iIndex) override;
	void							WriteParameter(int32 iIndex, float64 fValue) override;
};


#endif // __MESH_CYLINDER_EDITOR_H__

