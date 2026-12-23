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
#ifndef __MESH_XFORM_H__
#define __MESH_XFORM_H__
#include "BaseLib/Float4x4.h"
#include "MeshModifier.h"


//Scales the mesh along its axes, turns it about them (x, then y, then z), then moves it: 3ds Max's XForm.  An object's scale and
//turn put into its mesh, so its own are plain, are one of these.
//
//The normals are turned with the surface, and a scale below 0 along one axis, or three, leaves the faces winding outward (built
//again: BuildFromFaces).  Everything else is kept, but for a mirrored mesh's polygons.  A skin's matrices aren't changed.
//Design page: Docs/libraries/supportlib/scenes.md
class CMeshXForm : public CMeshModifier
{
CONSTRUCTABLE(CMeshXForm);
DESTRUCTABLE(CMeshXForm);
protected:
	SFloat32Vec3	msMove;
	SFloat32Vec3	msTurn;  //Radians.
	SFloat32Vec3	msScale;

public:
	void		Init(void);  //It changes nothing.
	void		Init(SFloat32Vec3* psMove, SFloat32Vec3* psTurn, SFloat32Vec3* psScale);
	void		Class(void) override;

	void		GetMatrix(SFloat4x4* psDest);

	Ptr<CMesh>	Modify(ELifetime eLifetime, Ptr<CMesh> pMesh) override;

protected:
	Ptr<CMesh>						ModifyMirrored(ELifetime eLifetime, CMesh* pcMesh, SFloat32Vec3* pasPositions, SFloat32Vec3* asNormals);
	const SMeshModifierParameter*	GetParameters(int32* piNumParameters) override;
	float64							ReadParameter(int32 iIndex) override;
	void							WriteParameter(int32 iIndex, float64 fValue) override;
	float32*						ParameterValue(int32 iIndex);
};


#endif // __MESH_XFORM_H__

