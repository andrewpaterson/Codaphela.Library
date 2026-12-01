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
#ifndef __RENDERER_H__
#define __RENDERER_H__
#include "StandardLib/Object.h"


//How a material's bump image (normals in the mesh's space, as a bake makes them) lights its triangles: not at all (the fastest),
//by the ambient light and the lights far away at each pixel with point and spot lights at the vertices, or by every light at
//each pixel.
enum ERenderBumps
{
	REB_None,
	REB_FarLights,
	REB_AllLights,
};


//One device that draws, and what its meshes share.  Each kind of device has its own, made by its CRenderFactory.  A render mesh
//holds a Nes pointer to its renderer, so every mesh is freed before the renderer is.
//
//SetBumps says how bump images light, for every frame it draws after: each kind of renderer starts with what suits it (the
//rasteriser REB_FarLights, Vulkan REB_AllLights).
class CRenderer : public CObject
{
CONSTRUCTABLE(CRenderer);
DESTRUCTABLE(CRenderer);
protected:
	ERenderBumps	meBumps;

public:
	void			Init(ERenderBumps eBumps = REB_FarLights);
	void			Class(void) override;
	void			Free(void) override;

	void			SetBumps(ERenderBumps eBumps);
	ERenderBumps	GetBumps(void) const;
};


#endif // __RENDERER_H__

