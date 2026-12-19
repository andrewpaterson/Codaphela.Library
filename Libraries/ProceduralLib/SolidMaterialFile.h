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
#ifndef __SOLID_MATERIAL_FILE_H__
#define __SOLID_MATERIAL_FILE_H__
#include "StandardLib/Object.h"
#include "StandardLib/Pointer.h"
#include "SupportLib/SolidTexture.h"


#define SOLID_MATERIAL_NAME		"Material"	//What the object a material's file holds is called.


//A material as a file holds it: the solid texture at the top of its graph, and so all the graph.  A file's objects are
//found by name, and a texture has none, so this is the named one.
class CSolidMaterial : public CObject
{
CONSTRUCTABLE(CSolidMaterial);
DESTRUCTABLE(CSolidMaterial);
public:
	Ptr<CSolidTexture>	mpSurface;

	void	Init(Ptr<CSolidTexture> pSurface);
	void	Class(void) override;
	void	Free(void) override;
};


//A material's file's object since files describe their fields: a CSolidMaterial and its displacement, how far the
//height moves the surface it's on (CShapeDisplaced's amount), 0 for its bump alone (Blender's "Bump Only").  It gains
//fields freely, as a file with descriptions still opens once its classes gain fields.  CSolidMaterial doesn't: a file
//written before y was up has no descriptions, and HCP65-Sculpt's SculptUpgrade reads it field by field as the class
//names them, so it stays as such files hold it (HCP65-Sculpt's EditorPlan.txt E32).
class CSolidDescribedMaterial : public CSolidMaterial
{
CONSTRUCTABLE(CSolidDescribedMaterial);
DESTRUCTABLE(CSolidDescribedMaterial);
public:
	float32	mfDisplacement;

	void	Init(Ptr<CSolidTexture> pSurface, float32 fDisplacement);
	void	Class(void) override;
};


//A material as a configuration (TexturePlan.txt, step 39): the graph of solid textures pSurface is the top of, written to
//a file and read back as other textures that sample as they did.  The file is a chunk file of the objects, szFilename
//with the object files' extension (DRG) whether it's given or not, written with field descriptions (StandardLib's objects.md,
//"Files that describe themselves"), so it still reads once a texture's class gains a field.  Read gives NULL if there's no
//such file or it isn't a material's, and refuses one without field descriptions: one written before y was up
//(HCP65-Sculpt's EditorPlan.txt F7), which *pbOld says, read again only by a tool that brings it over.  The material's
//displacement is written with it (a CSolidDescribedMaterial) and *pfDisplacement is what was read, 0 from a file without
//one.  AddSolidTextureConstructors tells the objects how to make each class of solid texture a file may hold; Read calls
//it.
bool				WriteSolidMaterial(Ptr<CSolidTexture> pSurface, const char* szFilename, float32 fDisplacement = 0.0f);
Ptr<CSolidTexture>	ReadSolidMaterial(const char* szFilename, bool* pbOld = NULL, float32* pfDisplacement = NULL);
void				AddSolidTextureConstructors(void);


#endif // __SOLID_MATERIAL_FILE_H__

