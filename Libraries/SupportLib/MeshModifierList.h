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
#ifndef __MESH_MODIFIER_LIST_H__
#define __MESH_MODIFIER_LIST_H__
#include "MeshModifier.h"


typedef Ptr<CMeshModifier> (*MeshModifierMaker)(ELifetime eLifetime);


//A modifier a panel's list can add to a stack: its name in the list, its class's name and what makes it.
struct SMeshModifierListItem
{
	const char*			szName;
	const char*			szClassName;
	MeshModifierMaker	fMake;
};


//The modifiers that change the mesh they're given, in their names' order, as 3ds Max's Modifier List: SupportLib's own,
//not the source modifiers (box, sphere and the others, which add a shape) or CMeshBake (which needs something to bake).
//MakeListedMeshModifier makes one with its parameters at their defaults, a distance's a share of fSize (the size of what
//it will modify: a scene's radius).  GetMeshModifierName is a modifier's name in the list, or its class's name if it
//isn't in it.  CopyListedMeshModifier makes another of a modifier's class from the list, its parameters set to the
//modifier's (every listed modifier's settings are its parameters), or NULL if its class isn't listed: a copy that another
//thread can run while the first is changed (HCP65-Sculpt's bakes).
int32							NumListedMeshModifiers(void);
const SMeshModifierListItem*	GetListedMeshModifier(int32 iIndex);  //NULL past the last.
//noinspection UnusedLibraryFunction: used by SceneViewLib's CModifierStackPanel, which the analysed solutions don't build.
Ptr<CMeshModifier>				MakeListedMeshModifier(ELifetime eLifetime, int32 iIndex, float64 fSize);
//noinspection UnusedLibraryFunction: used by SceneViewLib's CModifierStackPanel, which the analysed solutions don't build.
const char*						GetMeshModifierName(CMeshModifier* pcModifier);
//noinspection UnusedLibraryFunction: used by HCP65-Sculpt's CSculptBake, which the analysed solutions don't build.
Ptr<CMeshModifier>				CopyListedMeshModifier(ELifetime eLifetime, CMeshModifier* pcModifier);


#endif // __MESH_MODIFIER_LIST_H__
