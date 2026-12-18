/** ---------------- COPYRIGHT NOTICE, DISCLAIMER, and LICENSE ------------- **

Copyright (c) 2009 Andrew Paterson

This file is part of The Codaphela Project: Codaphela SceneLib

Codaphela SceneLib is free software: you can redistribute it and/or modify
it under the terms of the GNU Lesser General Public License as published by
the Free Software Foundation, either version 3 of the License, or
(at your option) any later version.

Codaphela SceneLib is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU Lesser General Public License for more details.

You should have received a copy of the GNU Lesser General Public License
along with Codaphela SceneLib.  If not, see <http://www.gnu.org/licenses/>.

** ------------------------------------------------------------------------ **/
#ifndef __SCENE_H__
#define __SCENE_H__
#include "BaseLib/WorkProgress.h"
#include "StandardLib/Array.h"
#include "StandardLib/Object.h"
#include "Camera.h"
#include "ConnectionAnimation.h"
#include "Instance.h"
#include "Light.h"
#include "SceneParticles.h"
#include "VirtualTexture.h"


//The instances of one mesh that CScene::RemoveInstance hid, kept in the scene for AddInstance to show again.
class CSceneSpares : public CObject
{
CONSTRUCTABLE(CSceneSpares);
DESTRUCTABLE(CSceneSpares);
public:
	Ptr<CMeshEditor>		mpEditor;
	CArray<CInstance>		mapInstances;

	void	Init(Ptr<CMeshEditor> pEditor);
	void	Free(void) override;
	void	Class(void) override;
};


//What's in a world.  Meshes, materials, images and connections are reached through what uses them, so one nothing uses isn't here, and isn't
//kept from a file that has it.  ReadFile adds to what's here.  WriteFile fails, leaving no file, if a scene file can't hold what's here.
//UpdateConnections makes every connection's world matrix from its local one and its parents'.
//
//Things that come and go, a game's bullets say, are AddInstance's: an instance of one mesh where psWorld puts it, one connection
//of its own and no skeleton.  RemoveInstance hides one of those and keeps it as a spare of its mesh, still in mapInstances, and
//AddInstance shows a spare of the mesh again before it makes another, so once there have been as many as there are at once no
//objects are made, and a renderer keeps the mesh's render mesh while none are shown.  RemoveInstance takes any other instance
//out of the scene.
//Design page: Docs/libraries/supportlib/scenes.md
class CScene : public CObject
{
CONSTRUCTABLE(CScene);
DESTRUCTABLE(CScene);
public:
	CArray<CInstance>		mapInstances;
	CArray<CLight>			mapLights;
	CArray<CCamera>			mapCameras;
	CArray<CSceneAnimation>	mapAnimations;
	CArray<CSceneParticles>	mapParticles;
	float32					mfTexelsPerUnit;  //What its meshes are unwrapped at (ApplyTexelDensity), SCENE_TEXEL_DENSITY unless set.
	Ptr<CVirtualTexture>	mpVirtualTexture;  //Its meshes' editors that are textured by it (CVirtualTexture), NULL for none.  Not in scene files.

protected:
	size					muiUpdates;
	CArray<CSceneSpares>	mapSpares;  //Of each mesh that has had some.

public:
	void	Init(void);
	void	Free(void) override;
	void	Class(void) override;

	bool	ReadFile(const char* szFilename, CWorkProgress* pcProgress = NULL);
	bool	WriteFile(const char* szFilename);

	void	UpdateConnections(void);
	void	ApplyTexelDensity(void);

	Ptr<CInstance>	AddInstance(Ptr<CMeshEditor> pEditor, SFloat4x4* psWorld);
	void			RemoveInstance(Ptr<CInstance> pInstance);
	size			NumSpares(Ptr<CMeshEditor> pEditor);
	//noinspection UnusedLibraryFunction: used by SceneViewLib's CModifierStackPanel, which the analysed solutions don't build.
	void			GetMeshEditors(CArray<CMeshEditor>* papDest);

protected:
	Ptr<CSceneSpares>	FindSpares(Ptr<CMeshEditor> pEditor);
};


#endif // __SCENE_H__

