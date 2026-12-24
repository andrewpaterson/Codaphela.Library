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
#ifndef __MESH_PLANT_H__
#define __MESH_PLANT_H__
#include "MeshGenerator.h"
#include "MeshFlowers.h"
#include "MeshLeaves.h"
#include "MeshWood.h"


//A plant's settings, in its table's order.  A holder keeps them by number: a new one goes at the end.
enum EMeshPlantSetting
{
	MPS_Size,
	MPS_Stems,
	MPS_Spread,
	MPS_Height,
	MPS_Thickness,
	MPS_Lean,
	MPS_Bend,
	MPS_Seed,
	MPS_Taper,
	MPS_Steps,
	MPS_Sides,

	MPS_Leaves,
	MPS_LeafSize,
	MPS_LeafAngle,
	MPS_TopAngle,
	MPS_TopSize,
	MPS_LeavesFrom,
	MPS_Together,
	MPS_LeafTurn,
	MPS_LeafDroop,
	MPS_LeafWidth,  //The first of MESH_LEAF_PARAMETERS.
	MPS_LeafWidest,
	MPS_LeafPoint,
	//noinspection UnusedEnumerator: read by their places after MPS_LeafWidth (GetMeshLeafSettings).
	MPS_LeafLobes,
	MPS_LeafLobeDepth,
	MPS_Leaflets,
	MPS_LeafFold,
	MPS_LeafCurl,
	MPS_LeafRows,
	MPS_LeafFaces,

	MPS_LeavesTo,
	MPS_Flowers,
	MPS_FlowersFrom,
	MPS_FlowerStalk,
	MPS_FlowerAngle,
	MPS_FlowerSize,  //The first of MESH_FLOWER_PARAMETERS.
	MPS_Petals,
	MPS_PetalRings,
	MPS_PetalsOpen,
	MPS_InnerOpen,
	MPS_InnerSize,
	MPS_Centre,
	MPS_PetalWidth,
	MPS_PetalWidest,
	MPS_PetalPoint,
	MPS_PetalFold,
	MPS_PetalCurl,
	MPS_PetalRows,
	MPS_FlowerFaces,

	MPS_NumSettings,
};


enum EMeshPlantSlot
{
	MPL_Stem,
	MPL_Leaf,
	MPL_Petal,
	MPL_Centre,

	MPL_NumSlots,
};


enum EMeshPlantSheet
{
	MPH_Stems,
	MPH_Leaves,
	MPH_Petals,
	MPH_Centres,

	MPH_NumSheets,
};


//One of a plant's stems.  It's part of a circle, in the upright plane it leans out in.  Angles are in radians from upright.
struct SMeshPlantStem
{
	SFloat32Vec3	sFoot;
	SFloat32Vec3	sOut;  //A unit, along the ground: the way it leans.
	float32			fLean;  //At its foot.
	float32			fBend;  //How much more it leans by its end.
	float32			fLength;  //0 for leaves straight from the ground.
	int32			iNumber;

	void	GetPlace(float32 fAlong, SFloat32Vec3* psPosition, SFloat32Vec3* psDirection);  //fAlong is 0 at its foot and 1 at its end.
};


//A plant that isn't a tree: some stems from the ground, each with leaves up it.  A stem of no height is leaves from one point, a fern's fronds
//or, with a leaf each, a tuft of grass's blades.  A palm is one thick stem with leaves of leaflets at its top.  A stem may have a flower at
//its end, or many up it, each on a stalk.
//
//Nothing's grown: a stem is a curve and a leaf's place on it a formula, so it's quick to make and has no age.  It's all measured in its
//size, so a larger one is the same plant.  Its stems are tubes (CMeshWood), its leaves CMeshLeaves' and its flowers CMeshFlowers'.
//Design page: Docs/libraries/procedurallib/plants.md
class CMeshPlant : public CMeshGenerator
{
CONSTRUCTABLE(CMeshPlant);
DESTRUCTABLE(CMeshPlant);
public:
	void				Init(void);
	void				Class(void) override;
	void				Free(void) override;

	void				Generate(CMeshEditor* pcMeshEditor) override;
	int32				NumSlots(void) override;
	const char*			GetSlotName(int32 iSlot) override;
	const char*			GetPresetsName(void) override;
	int32				NumPresets(void) override;
	const char*			GetPresetName(int32 iPreset) override;
	Ptr<CSolidTexture>	MakePresetMaterial(ELifetime eLifetime, int32 iPreset, int32 iSlot) override;
	int32				NumSheets(void) override;
	int32				GetSheetSlot(int32 iSheet) override;
	bool				IsSheetTwoSided(int32 iSheet) override;
	Ptr<CMeshSheet>		MakeSheet(ELifetime eLifetime, int32 iSheet) override;

	void				GetStem(SMeshPlantStem* psStem, int32 iStem);

protected:
	bool				KeepsSetting(int32 iSetting) override;
	void				GivePreset(int32 iPreset) override;
	const SMeshModifierParameter*	GetParameters(int32* piNumParameters) override;
	float32				StemRadius(float32 fAlong);
	float32				ThinnestStrip(void);
	void				AddStems(CMeshPart* pcPart);
	void				AddLeaves(CMeshPart* pcPart);
	void				PlaceLeaf(SMeshLeaf* psDest, SMeshPlantStem* psStem, int32 iLeaf);
	void				AddFlowers(CMeshPart* pcPart);
	float32				PlaceFlower(SMeshLeaf* psDest, SFloat32Vec3* psFrom, SMeshPlantStem* psStem, int32 iFlower);
	void				AddStalks(CStems* pcStems, SMeshPlantStem* psStem);
};


#endif // __MESH_PLANT_H__

