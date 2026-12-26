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
#ifndef __SCENE_INSTANCES_H__
#define __SCENE_INSTANCES_H__
#include "StandardLib/Array.h"
#include "StandardLib/Object.h"
#include "StandardLib/Pointer.h"
#include "Scene.h"


//Instances of one mesh that come and go, a game's bullets say.  Between Begin and End each Place moves the next of those shown to
//where it's told, or adds one to the scene (CScene::AddInstance) if all are placed; End removes those that weren't placed this time
//(CScene::RemoveInstance), which the scene keeps hidden as spares for the next.
class CSceneInstances : public CObject
{
CONSTRUCTABLE(CSceneInstances);
DESTRUCTABLE(CSceneInstances);
protected:
	Ptr<CScene>			mpScene;
	Ptr<CMeshEditor>	mpEditor;
	CArray<CInstance>	mapShown;
	size				muiPlaced;  //How many have been placed since Begin.

public:
	void			Init(Ptr<CScene> pScene, Ptr<CMeshEditor> pEditor);
	void			Free(void) override;
	void			Class(void) override;

	void			Begin(void);
	void			Place(SFloat4x4* psWorld);
	void			Place(SFloat32Vec3* psPosition);
	void			End(void);

	size			NumShown(void);
	Ptr<CInstance>	GetShown(size uiIndex);
};


#endif // __SCENE_INSTANCES_H__

