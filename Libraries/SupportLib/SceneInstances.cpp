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
#include "StandardLib/ClassDefines.h"
#include "SceneInstances.h"


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CSceneInstances::Init(Ptr<CScene> pScene, Ptr<CMeshEditor> pEditor)
{
	PreInit();

	mpScene = pScene;
	mpEditor = pEditor;
	mapShown.Init();
	muiPlaced = 0;

	PostInit();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CSceneInstances::Class(void)
{
	M_Pointer(mpScene);
	M_Pointer(mpEditor);
	M_Embedded(mapShown);
	U_Size(muiPlaced);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CSceneInstances::Free(void)
{
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CSceneInstances::Begin(void)
{
	muiPlaced = 0;
}


//////////////////////////////////////////////////////////////////////////
//
// The next instance, in the scene at psWorld.
//
//////////////////////////////////////////////////////////////////////////
void CSceneInstances::Place(SFloat4x4* psWorld)
{
	Ptr<CConnection>	pConnection;

	if (muiPlaced < mapShown.NumElements())
	{
		pConnection = mapShown.Get(muiPlaced)->mapConnections.Get(0);
		pConnection->msLocalMatrix = *psWorld;
		pConnection->msWorldMatrix = *psWorld;
	}
	else
	{
		mapShown.Add(mpScene->AddInstance(mpEditor, psWorld));
	}
	muiPlaced++;
}


//////////////////////////////////////////////////////////////////////////
//
// The next instance, at psPosition unturned.
//
//////////////////////////////////////////////////////////////////////////
void CSceneInstances::Place(SFloat32Vec3* psPosition)
{
	SFloat4x4	sWorld;

	sWorld.Identity();
	sWorld.pos.Init(psPosition->x, psPosition->y, psPosition->z, 1.0f);
	Place(&sWorld);
}


//////////////////////////////////////////////////////////////////////////
//
// Those not placed since Begin leave the scene, kept by it as spares.
//
//////////////////////////////////////////////////////////////////////////
void CSceneInstances::End(void)
{
	size	uiLast;

	while (mapShown.NumElements() > muiPlaced)
	{
		uiLast = mapShown.NumElements() - 1;
		mpScene->RemoveInstance(mapShown.Get(uiLast));
		mapShown.RemoveAt(uiLast);
	}
}


size CSceneInstances::NumShown(void) { return mapShown.NumElements(); }
Ptr<CInstance> CSceneInstances::GetShown(size uiIndex) { return mapShown.Get(uiIndex); }

