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
#include "SolidOperator.h"


//////////////////////////////////////////////////////////////////////////
//
// Declares no field of its own: it is named as a base of the classes
// derived from it.
//
//////////////////////////////////////////////////////////////////////////
void CSolidOperator::Class(void)
{
	CSolidTexture::Class();
	M_Class();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CSolidOperator::Input(Ptr<CSolidTexture>& pInput, SFloat32Vec3* psPosition, SFloat32Vec3* psNormal, float32 fWidth, SSolidSample* psSample)
{
	if (pInput.IsNotNull())
	{
		pInput->Sample(psPosition, psNormal, fWidth, psSample);
	}
	else
	{
		psSample->Init();
	}
}


ESolidRepeats CSolidOperator::TextureRepeats(SSolidPeriod* psPeriod, int32* paiWraps) { return SRS_AsItIs; }

