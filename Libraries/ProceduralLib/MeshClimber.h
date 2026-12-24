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
#ifndef __MESH_CLIMBER_H__
#define __MESH_CLIMBER_H__
#include "MeshGrown.h"


//A climber's settings, in its table's order.  A holder keeps them by number: a new one goes at the end.
enum EMeshClimberSetting
{
	//noinspection UnusedEnumerator: those after MCS_Leaves are read by their places after it (CMeshGrown).
	MCS_Age,
	MCS_Growth,
	MCS_Cling,
	MCS_Climb,
	MCS_Spread,
	MCS_Hang,
	MCS_Thickness,
	MCS_Seed,

	MCS_Joint,
	MCS_Stems,
	MCS_Reach,
	MCS_Stem,
	MCS_Light,
	MCS_Wander,
	MCS_Shade,
	MCS_Shed,
	MCS_BudYears,
	MCS_Thicken,
	MCS_Sides,
	MCS_Sun,
	MCS_SunAround,
	MCS_SunHeight,

	MCS_Leaves,  //The first of EMeshGrownSetting's.
	MCS_LeafYears,
	MCS_LeafSize,
	MCS_LeafAngle,
	MCS_LeafDroop,
	MCS_LeafWidth,
	MCS_LeafWidest,
	MCS_LeafPoint,
	MCS_LeafLobes,
	MCS_LeafLobeDepth,
	MCS_Leaflets,
	MCS_LeafFold,
	MCS_LeafCurl,
	MCS_LeafRows,
	MCS_LeafFaces,

	MCS_Flowers,
	MCS_FlowerSize,
	MCS_Petals,
	MCS_PetalRings,
	MCS_PetalsOpen,
	MCS_InnerOpen,
	MCS_InnerSize,
	MCS_Centre,
	MCS_PetalWidth,
	MCS_PetalWidest,
	MCS_PetalPoint,
	MCS_PetalFold,
	MCS_PetalCurl,
	MCS_PetalRows,
	MCS_FlowerFaces,

	MCS_NumSettings,
};


//A plant that holds on to what's about it: ivy.  It starts where it is and grows along the ground to what's near, and up that
//(SGrowthClimb).  With nothing about it, it's along the ground alone.  Its wood is tubes all through.
//Design page: Docs/libraries/procedurallib/climbers.md
class CMeshClimber : public CMeshGrown
{
CONSTRUCTABLE(CMeshClimber);
DESTRUCTABLE(CMeshClimber);
public:
	void				Init(void);
	void				Class(void) override;

	const char*			GetSlotName(int32 iSlot) override;
	const char*			GetPresetsName(void) override;
	int32				NumPresets(void) override;
	const char*			GetPresetName(int32 iPreset) override;
	Ptr<CSolidTexture>	MakePresetMaterial(ELifetime eLifetime, int32 iPreset, int32 iSlot) override;

protected:
	bool				KeepsSetting(int32 iSetting) override;
	void				GivePreset(int32 iPreset) override;
	const SMeshModifierParameter*	GetParameters(int32* piNumParameters) override;
	const SMeshGrown*	GetGrown(void) override;
	void				GetGrowthSettings(SGrowth* psGrowth) override;
	void				PlantAll(void) override;
};


#endif // __MESH_CLIMBER_H__

