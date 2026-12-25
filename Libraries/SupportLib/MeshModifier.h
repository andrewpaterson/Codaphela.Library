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
#ifndef __MESH_MODIFIER_H__
#define __MESH_MODIFIER_H__
#include "BaseLib/GeometricTypes.h"
#include "StandardLib/Object.h"
#include "Mesh.h"


//What CMeshModifier::BuildFromFaces makes a mesh of: corners, and the corners of each of the old mesh's faces.  A detail left
//NULL is the old mesh's own.  A face's details are by its index in the old mesh, and a corner's skin by its index in
//pasCorners, so the old mesh's own skin is only right when pasCorners are its corners.
struct SMeshRebuild
{
	SFloat32Vec3*			pasCorners;
	int						iNumCorners;
	int*					paiFaceCorners;  //NUM_FACE_CORNERS for each old face, indices in pasCorners, the first -1 if it goes.
	CArrayMeshSkinVert*		pacSkinVerts;  //One for each of pasCorners.
	CArrayMeshUVLayer*		pacUVLayers;  //Each layer's UVs and, for each old face, its corners' UVs.
	CArrayLargeFloat32Vec3*	pasNormals;  //What pasNormalFaces' corner normals are indices in.
	CArrayMeshFaceNormal*	pasNormalFaces;  //For each old face, its corner normals; -1 for its flat one.  Given, the new mesh has normals though the old hadn't.
	int*					paiFaceOrder;  //NUM_FACE_CORNERS for each old face: the old face's corner each of paiFaceCorners' is, its details read through it.  NULL for 0, 1, 2.

	void	Init(SFloat32Vec3* pasCorners, int iNumCorners, int* paiFaceCorners);
};


//The next old face's paiFaceCorners and paiFaceOrder, whose corners are piCorners: as it is, or the other way round.
void	AddMeshRebuildFace(CArrayInt* paiFaceCorners, CArrayInt* paiFaceOrder, int* piCorners, bool bTurned);


#define MESH_MODIFIER_DEGREES	(180.0 / 3.14159265358979323846)	//Radians to degrees, for a parameter that is an angle a modifier keeps in radians.


//What kind of value a modifier's parameter is (SMeshModifierParameter).  Every kind's value is a float64.
enum EMeshModifierParameterKind
{
	MMPK_Float,
	MMPK_Whole,
	MMPK_Bool,		//0 or 1.
	MMPK_Choice,	//An index in its paszChoices.
};


//What a parameter's value measures, for whoever shows it.
enum EMeshModifierParameterUnits
{
	MMPU_None,
	MMPU_Distance,			//In the mesh's own units: its range and default are shares of a size (SMeshModifierParameter).
	MMPU_Length,			//In the mesh's own units, as are its range and default: a primitive's dimension.
	MMPU_Degrees,
	MMPU_TexelsPerUnit,		//Texels to a unit of the mesh.
	MMPU_Seed,				//Nothing: what's random is had from it, and any other is as good, so whoever shows it has a button that takes the next.
};


//One of a modifier's settings, described for a panel to show and change (CMeshModifier::GetParameter): its name, its kind,
//what it measures, the range it is shown over and its default.  A distance's range and default are shares of a size (the
//scene's, a mesh's), as a distance that suits one mesh is far too small or too large for another: 0.01 is a hundredth of
//it.  A length's (a primitive's dimension) aren't shares of anything.  The range is a panel's limit: CModifierStackPanel's number fields keep what's typed within it, so it's to cover
//every useful value.  The modifier takes any value set in code (SetParameterValue).  One few will want to change is advanced: a panel
//shows it apart from the others.  A table that doesn't say has none.
//noinspection UnusedField: read by SceneViewLib's CModifierStackPanel, which the analysed solutions don't build.
struct SMeshModifierParameter
{
	const char*					szName;
	EMeshModifierParameterKind	eKind;
	EMeshModifierParameterUnits	eUnits;
	float64						fMinimum;
	float64						fMaximum;
	float64						fDefault;
	const char* const*			paszChoices;  //For MMPK_Choice, NULL otherwise.
	int32						iNumChoices;
	bool						bAdvanced = false;
};


//A modifier leaves the mesh it is given as it was and returns the result (see CMeshModifierStack::GetOutput).
//
//Its parameters are its settings described for a panel (SMeshModifierParameter), each set and read as a float64 whatever
//its kind, an angle in degrees whatever the modifier keeps.  A modifier with settings to show gives its table of them
//(GetParameters) and reads and writes each (ReadParameter, WriteParameter); one without has none.  SetParameterValue
//rounds a whole number, a bool and a choice, and keeps a bool and a choice to what they can be, so a modifier is only
//ever given values its kind allows; the stack is touched by whoever sets them (CMeshModifierStack::Touch).
class CMeshEditor;
class CMeshModifier : public CObject
{
CONSTRUCTABLE(CMeshModifier);
DESTRUCTABLE(CMeshModifier);
public:
	void							Init(void);
	void							Class(void) override;
	void							Free(void) override;

	virtual Ptr<CMesh>				Modify(ELifetime eLifetime, Ptr<CMesh> pMesh) = 0;  //Returns pMesh itself if there is nothing to change.

	int32							NumParameters(void);
	const SMeshModifierParameter*	GetParameter(int32 iIndex);  //NULL past the last.
	//noinspection UnusedLibraryFunction: called by SceneViewLib's CModifierStackPanel, which the analysed solutions don't build.
	float64							GetParameterValue(int32 iIndex);
	void							SetParameterValue(int32 iIndex, float64 fValue);
	//noinspection UnusedLibraryFunction: called by SceneViewLib's CModifierStackPanel, which the analysed solutions don't build.
	void							SetParameterDefaults(float64 fSize);  //A distance's default is a share of fSize.

protected:
	virtual const SMeshModifierParameter*	GetParameters(int32* piNumParameters);  //None unless overridden.
	virtual float64							ReadParameter(int32 iIndex);
	virtual void							WriteParameter(int32 iIndex, float64 fValue);

	//For a Modify that builds a mesh of other faces.
	Ptr<CMesh>		CopyWithNormals(ELifetime eLifetime, CMesh* pcMesh);
	Ptr<CMesh>		BuildFromFaces(ELifetime eLifetime, CMesh* pcMesh, SFloat32Vec3* pasCorners, int iNumCorners, int* paiFaceCorners);
	Ptr<CMesh>		BuildFromFaces(ELifetime eLifetime, CMesh* pcMesh, SMeshRebuild* psRebuild);
	static void		CopyMeshDetails(CMesh* pcOutput, CMesh* pcMesh);  //What no face or corner has of its own, into a mesh with the same details in use.
};


#endif // __MESH_MODIFIER_H__

