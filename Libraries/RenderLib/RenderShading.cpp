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
#include "RenderShading.h"


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void SRenderShading::Init(void)
{
	eShading = RSH_Shaded;
	bEdges = false;
	fEdgeColour = NULL;
	pvEdgeColour = NULL;
}


bool SRenderShading::HasFaces(void) const { return eShading != RSH_Wireframe; }
bool SRenderShading::HasEdges(void) const { return bEdges || (eShading == RSH_Wireframe); }


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
uint32 SRenderShading::EdgeColour(CInstanceMesh* pcInstanceMesh) const
{
	return ((fEdgeColour != NULL) ? fEdgeColour(pcInstanceMesh, pvEdgeColour) : RENDER_EDGE_COLOUR) | 0xFF000000;
}

