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
#ifndef __SOLID_COLOUR_H__
#define __SOLID_COLOUR_H__
#include "BaseLib/Float32Vec3.h"
#include "SupportLib/SolidTexture.h"


//One colour everywhere, opaque and flat, for a node editor's RGB node (Blender's Add > Input > RGB), its red, green and
//blue 0 to 1.  Its own class beside CSolidValue, as an editor shows a node by its texture's class; not a CSolidFlat,
//which an editor takes for an input's own value.
//Design page: Docs/libraries/procedurallib/textures.md
class CSolidColour : public CSolidTexture
{
CONSTRUCTABLE(CSolidColour);
DESTRUCTABLE(CSolidColour);
public:
	SFloat32Vec3	msColour;  //Red, green and blue (x, y, z).

	void	Init(float32 fRed, float32 fGreen, float32 fBlue);
	void	Class(void) override;

protected:
	void	TextureSample(SFloat32Vec3* psPosition, SFloat32Vec3* psNormal, float32 fWidth, SSolidSample* psSample) override;
	ESolidRepeats	TextureRepeats(SSolidPeriod* psPeriod, int32* paiWraps) override;
};


#endif // __SOLID_COLOUR_H__
