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
#ifndef __SOLID_VALUE_H__
#define __SOLID_VALUE_H__
#include "SupportLib/SolidTexture.h"


//One number everywhere, for a node editor's Value node (Blender's Add > Input > Value): a grey of that brightness, raised
//by it, as an input's own number is (SSolidSample::InitValue), so linked to a ramp's or a mask's factor it's that factor.
//It isn't a CSolidFlat: an editor takes every flat in a material for an input's own value.  Design page:
//Docs/libraries/procedurallib/textures.md
class CSolidValue : public CSolidTexture
{
CONSTRUCTABLE(CSolidValue);
DESTRUCTABLE(CSolidValue);
public:
	float32	mfValue;

	void	Init(float32 fValue);
	void	Class(void) override;

protected:
	void	TextureSample(SFloat32Vec3* psPosition, SFloat32Vec3* psNormal, float32 fWidth, SSolidSample* psSample) override;
	ESolidRepeats	TextureRepeats(SSolidPeriod* psPeriod, int32* paiWraps) override;
};


#endif // __SOLID_VALUE_H__
