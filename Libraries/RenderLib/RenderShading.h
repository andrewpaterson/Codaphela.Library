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
#ifndef __RENDER_SHADING_H__
#define __RENDER_SHADING_H__
#include "BaseLib/PrimitiveTypes.h"


class CInstanceMesh;


//What a view draws of its meshes: their faces lit; their faces with every pixel its material's own colour, whatever the lights; or
//no faces and all of their edges.
enum ERenderShading
{
	RSH_Shaded,
	RSH_Unlit,
	RSH_Wireframe,
	RSH_NumShadings,
};


#define RENDER_EDGE_COLOUR	0xFFC8C8C8	//0xAARRGGBB, of edges nobody says a colour for.
#define RENDER_EDGE_PIXELS	1			//Edges over faces are drawn as if they were nearer by as far as this many pixels are wide there.


//The colour of an instance's mesh's edges, 0xAARRGGBB, its alpha not used.  pvData is whoever gave the function's own.
typedef uint32 (*RenderEdgeColourFunc)(CInstanceMesh* pcInstanceMesh, void* pvData);


//Design page: Docs/libraries/supportlib/scenes.md
//
//How a frame of a scene is drawn (CVulkanFrame, CRasterFrame).  With bEdges the edges are drawn over the faces, those behind
//something hidden by it (3D Studio Max's Edged Faces); in a wireframe the edges are all there is, and none is hidden.  Which edges
//a mesh has is CCookedMesh::FindEdges'.  They're a pixel wide, in one colour a mesh, whatever the lights.
struct SRenderShading
{
	ERenderShading			eShading;
	bool					bEdges;
	RenderEdgeColourFunc	fEdgeColour;  //NULL for RENDER_EDGE_COLOUR.
	void*					pvEdgeColour;

	void	Init(void);
	bool	HasFaces(void) const;
	bool	HasEdges(void) const;
	uint32	EdgeColour(CInstanceMesh* pcInstanceMesh) const;
};


#endif // __RENDER_SHADING_H__

