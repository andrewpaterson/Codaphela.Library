/** ---------------- COPYRIGHT NOTICE, DISCLAIMER, and LICENSE ------------- **

Copyright (c) 2026 Andrew Paterson

This file is part of The Codaphela Project: Codaphela ProceduralLib

Codaphela ProceduralLib is free software: you can redistribute it and/or modify
it under the terms of the GNU Lesser General Public License as published by
the Free Software Foundation, either version 3 of the License, or
(at your option) any later version.

Codaphela ProceduralLib is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU Lesser General Public License for more details.

You should have received a copy of the GNU Lesser General Public License
along with Codaphela ProceduralLib.  If not, see <http://www.gnu.org/licenses/>.

** ------------------------------------------------------------------------ **/
#ifndef __MESH_TREE_H__
#define __MESH_TREE_H__
#include "Growth.h"
#include "MeshGenerator.h"
#include "MeshFlowers.h"
#include "MeshLeaves.h"
#include "MeshWood.h"
#include "ShapeStems.h"


//A tree's settings, in its table's order.  A holder keeps them by number: a new one goes at the end.
enum EMeshTreeSetting
{
	MTS_Age,
	MTS_Growth,
	MTS_Trunk,
	MTS_Angle,
	MTS_Light,
	MTS_Rise,
	MTS_Shed,
	MTS_Forks,
	MTS_Thickness,
	MTS_Seed,

	MTS_Joint,
	MTS_Buds,
	MTS_Turn,
	MTS_Wander,
	MTS_Shade,
	MTS_BudYears,
	MTS_Thicken,
	MTS_Roots,
	MTS_Flare,
	MTS_Solid,
	MTS_Sides,

	MTS_Trees,
	MTS_Spread,
	MTS_Sun,
	MTS_SunAround,
	MTS_SunHeight,

	MTS_Leaves,
	MTS_LeafYears,
	MTS_LeafSize,
	MTS_LeafAngle,
	MTS_LeafDroop,
	MTS_LeafWidth,  //The first of MESH_LEAF_PARAMETERS.
	MTS_LeafWidest,
	MTS_LeafPoint,
	MTS_LeafLobes,
	MTS_LeafLobeDepth,
	MTS_Leaflets,
	MTS_LeafFold,
	MTS_LeafCurl,
	MTS_LeafRows,
	MTS_LeafFaces,

	MTS_Flowers,
	MTS_FlowerSize,  //The first of MESH_FLOWER_PARAMETERS.
	MTS_Petals,
	MTS_PetalRings,
	MTS_PetalsOpen,
	MTS_InnerOpen,
	MTS_InnerSize,
	MTS_Centre,
	MTS_PetalWidth,
	MTS_PetalWidest,
	MTS_PetalPoint,
	MTS_PetalFold,
	MTS_PetalCurl,
	MTS_PetalRows,
	MTS_FlowerFaces,

	MTS_NumSettings,
};


enum EMeshTreeSlot
{
	MTL_Bark,
	MTL_Leaf,
	MTL_Petal,
	MTL_Centre,

	MTL_NumSlots,
};


enum EMeshTreeSheet
{
	MTH_Twigs,
	MTH_Leaves,
	MTH_Petals,
	MTH_Centres,

	MTH_NumSheets,
};


//A tree, grown from its settings and a seed (CGrowth) and made into wood (CMeshWood) with leaves on it (CMeshLeaves), and blossom (CMeshFlowers).  Or a stand of
//several, grown together, so each has what light the others leave.
//
//What's grown is kept until a setting it's of changes, so its texture's place, and another kind of leaf, don't grow it again.  Coarse, it's grown
//the same and is tubes all through, with fewer sides, and has fewer leaves.
//Design page: Docs/libraries/procedurallib/wood.md
class CMeshTree : public CMeshGenerator
{
CONSTRUCTABLE(CMeshTree);
DESTRUCTABLE(CMeshTree);
protected:
	CGrowth				mcGrowth;
	CStems				mcStems;
	Ptr<CShapeStems>	mpSolid;  //NULL for nothing thick enough, or not grown.
	bool				mbGrown;  //For mafGrown.  Neither is saved, nor what's grown.
	float64				mafGrown[MTS_Leaves];  //The settings before the leaves'.

public:
	void				Init(void);
	void				Class(void) override;
	void				Free(void) override;

	void				Generate(CMeshEditor* pcMeshEditor) override;
	bool				UsesSurroundings(void) override;
	int32				NumSlots(void) override;
	const char*			GetSlotName(int32 iSlot) override;
	const char*			GetPresetsName(void) override;
	int32				NumPresets(void) override;
	const char*			GetPresetName(int32 iPreset) override;
	Ptr<CSolidTexture>	MakePresetMaterial(ELifetime eLifetime, int32 iPreset, int32 iSlot) override;
	int32				NumSheets(void) override;
	int32				GetSheetSlot(int32 iSheet) override;
	Ptr<CMeshSheet>		MakeSheet(ELifetime eLifetime, int32 iSheet) override;
	Ptr<CSolidTexture>	PlaceTexture(ELifetime eLifetime, int32 iSlot, Ptr<CSolidTexture> pTexture) override;

	bool				Grow(void);  //If it isn't.  False if it was stopped.
	CGrowth*			GetGrowth(void);
	CStems*				GetStems(void);

protected:
	bool				KeepsSetting(int32 iSetting) override;
	void				GivePreset(int32 iPreset) override;
	const SMeshModifierParameter*	GetParameters(int32* piNumParameters) override;
	void				GetGrowthSettings(SGrowth* psGrowth);
	void				PlantAll(void);
	bool				CanPlant(SFloat32Vec3* psPosition);
	bool				FindPlace(int32 iTree, SFloat32Vec3* psPosition);
	void				AddLeaves(CMeshPart* pcPart);
	void				AddFlowers(CMeshPart* pcPart);
	float32				LeastSolid(void);  //How thick a stem of the solid is at least.
};


#endif // __MESH_TREE_H__

