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
#ifndef __SOLID_REPEATED_H__
#define __SOLID_REPEATED_H__
#include "SupportLib/SolidTexture.h"


//A texture that reads a lattice, a noise, made the same again a period on: it's sampled with its lattice's points wrapped
//(CSolidTexture::SampleWrapped), which it was asked for (Repeats).  It takes that one's place in a graph made for one bake, so the texture
//itself says nothing of it, and one read by two others whose spaces aren't alike has one of these for each.  Never saved.
//Design page: Docs/libraries/procedurallib/textures.md
class CSolidRepeated : public CSolidTexture
{
CONSTRUCTABLE(CSolidRepeated);
DESTRUCTABLE(CSolidRepeated);
protected:
	Ptr<CSolidTexture>	mpTexture;
	int32				maiWraps[3];

public:
	void	Init(Ptr<CSolidTexture> pTexture, const int32* paiWraps);
	void	Class(void) override;

protected:
	void	TextureSample(SFloat32Vec3* psPosition, SFloat32Vec3* psNormal, float32 fWidth, SSolidSample* psSample) override;
};


#endif // __SOLID_REPEATED_H__

