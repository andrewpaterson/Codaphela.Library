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
#include "StandardLib/ClassDefines.h"
#include "StandardLib/Objects.h"
#include "SolidRepeated.h"


void CSolidRepeated::Init(Ptr<CSolidTexture> pTexture, const int32* paiWraps)
{
	int32	i;

	PreInit();
	CSolidTexture::Init();
	mpTexture = pTexture;
	for (i = 0; i < 3; i++)
	{
		maiWraps[i] = paiWraps[i];
	}
	PostInit();
}


//noinspection RepeatedExpression: the fields described, as each class describes its own.
void CSolidRepeated::Class(void)
{
	Transient();
	CSolidTexture::Class();
	M_Pointer(mpTexture);
	U_Int32Array(maiWraps, 3);
}


void CSolidRepeated::TextureSample(SFloat32Vec3* psPosition, SFloat32Vec3* psNormal, float32 fWidth, SSolidSample* psSample)
{
	mpTexture->SampleWrapped(psPosition, psNormal, fWidth, maiWraps, psSample);
}

