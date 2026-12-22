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
#include "BaseLib/FloatHelper.h"
#include "BaseLib/Logger.h"
#include "BaseLib/LogString.h"
#include "MeshQuantise.h"
#include "StandardLib/Objects.h"


//CMeshQuantise's parameters, a bool and an exponent for each kind of value, in the order its ReadParameter and
//WriteParameter take them.  A kind left as it is (MESH_QUANTISE_NONE) shows its exponent's default, and an exponent set
//while its kind is left as it is isn't kept.  UVs to a quarter of a texel on a 1024 texture, positions and normals as OBJ.
static const SMeshModifierParameter gasMeshQuantiseParameters[] =
{
	{ "Round UVs",					MMPK_Bool,	MMPU_None,	0.0,	1.0,	1.0,	NULL,	0 },
	{ "UV step exponent",			MMPK_Whole,	MMPU_None,	-24.0,	0.0,	-12.0,	NULL,	0 },
	{ "Round positions",			MMPK_Bool,	MMPU_None,	0.0,	1.0,	0.0,	NULL,	0 },
	{ "Position step exponent",		MMPK_Whole,	MMPU_None,	-24.0,	8.0,	-16.0,	NULL,	0 },
	{ "Round normals",				MMPK_Bool,	MMPU_None,	0.0,	1.0,	0.0,	NULL,	0 },
	{ "Normal step exponent",		MMPK_Whole,	MMPU_None,	-24.0,	0.0,	-16.0,	NULL,	0 },
};


//////////////////////////////////////////////////////////////////////////
//
// An exponent RoundFloat can take, or MESH_QUANTISE_NONE.
//
//////////////////////////////////////////////////////////////////////////
static int32 MeshQuantiseExponent(int32 iExponent, const char* szSetting)
{
	if ((iExponent == MESH_QUANTISE_NONE) || ((iExponent >= MESH_QUANTISE_MIN_EXPONENT) && (iExponent <= MESH_QUANTISE_MAX_EXPONENT)))
	{
		return iExponent;
	}
	gcLogger.Error2(__METHOD__, " ", szSetting, " [", IntToString(iExponent), "] isn't an exponent RoundFloat takes.  It's MESH_QUANTISE_NONE.", NULL);
	return MESH_QUANTISE_NONE;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CMeshQuantise::Init(int32 iUVExponent, int32 iPositionExponent, int32 iNormalExponent)
{
	PreInit();

	miUVExponent = MeshQuantiseExponent(iUVExponent, "iUVExponent");
	miPositionExponent = MeshQuantiseExponent(iPositionExponent, "iPositionExponent");
	miNormalExponent = MeshQuantiseExponent(iNormalExponent, "iNormalExponent");

	PostInit();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CMeshQuantise::Class(void)
{
	CMeshModifier::Class();
	U_Int32(miUVExponent);
	U_Int32(miPositionExponent);
	U_Int32(miNormalExponent);
}


//////////////////////////////////////////////////////////////////////////
//
// A copy of the mesh with its values rounded.  The positions go first, as
// moving them can make corner normals again (smoothing groups).
//
//////////////////////////////////////////////////////////////////////////
Ptr<CMesh> CMeshQuantise::Modify(ELifetime eLifetime, Ptr<CMesh> pMesh)
{
	Ptr<CMesh>			pOutput;
	CArrayLargeFloat32Vec3	asPositions;
	CMeshUVLayer*		pcLayer;
	SFloat32Vec3*		psPosition;
	SFloat32Vec3*		psNormal;
	SFloat32Vec2*		psUV;
	int					i;
	size				uiLayer;
	lsize				u;

	if ((miUVExponent == MESH_QUANTISE_NONE) && (miPositionExponent == MESH_QUANTISE_NONE) && (miNormalExponent == MESH_QUANTISE_NONE))
	{
		return pMesh;
	}

	pOutput = OLMalloc<CMesh>(eLifetime);
	pOutput->CopyFrom(&pMesh);

	if (miPositionExponent != MESH_QUANTISE_NONE)
	{
		asPositions.Init();
		asPositions.Resize(pOutput->NumCorners());
		for (i = 0; i < pOutput->NumCorners(); i++)
		{
			psPosition = asPositions.Get(i);
			*psPosition = *pOutput->GetPosition(i);
			psPosition->x = RoundFloat(psPosition->x, miPositionExponent);
			psPosition->y = RoundFloat(psPosition->y, miPositionExponent);
			psPosition->z = RoundFloat(psPosition->z, miPositionExponent);
		}
		pOutput->SetAllPositions(asPositions.GetData());
		asPositions.Kill();
	}

	if ((miUVExponent != MESH_QUANTISE_NONE) && pOutput->mcUVs.InUse())
	{
		for (uiLayer = 0; uiLayer < pOutput->mcUVs.mcLayers.NumElements(); uiLayer++)
		{
			pcLayer = pOutput->mcUVs.mcLayers.Get(uiLayer);
			for (u = 0; u < pcLayer->mcUVs.NumElements(); u++)
			{
				psUV = pcLayer->mcUVs.Get(u);
				psUV->x = RoundFloat(psUV->x, miUVExponent);
				psUV->y = RoundFloat(psUV->y, miUVExponent);
			}
		}
	}

	if ((miNormalExponent != MESH_QUANTISE_NONE) && pOutput->mcNormals.InUse())
	{
		//The flat normals are the first, one for each face.
		for (u = (lsize)pOutput->NumFaces(); u < pOutput->mcNormals.mcNormals.NumElements(); u++)
		{
			psNormal = pOutput->mcNormals.mcNormals.Get(u);
			psNormal->x = RoundFloat(psNormal->x, miNormalExponent);
			psNormal->y = RoundFloat(psNormal->y, miNormalExponent);
			psNormal->z = RoundFloat(psNormal->z, miNormalExponent);
		}
	}
	return pOutput;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
int32 CMeshQuantise::GetUVExponent(void) const
{
	return miUVExponent;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
int32 CMeshQuantise::GetPositionExponent(void) const
{
	return miPositionExponent;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
int32 CMeshQuantise::GetNormalExponent(void) const
{
	return miNormalExponent;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
const SMeshModifierParameter* CMeshQuantise::GetParameters(int32* piNumParameters)
{
	*piNumParameters = (int32)(sizeof(gasMeshQuantiseParameters) / sizeof(gasMeshQuantiseParameters[0]));
	return gasMeshQuantiseParameters;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
float64 CMeshQuantise::ReadParameter(int32 iIndex)
{
	int32*	piExponent;

	piExponent = QuantiseExponentFor(iIndex);
	if ((iIndex % 2) == 0)
	{
		return (*piExponent != MESH_QUANTISE_NONE) ? 1 : 0;
	}
	if (*piExponent == MESH_QUANTISE_NONE)
	{
		return gasMeshQuantiseParameters[iIndex].fDefault;
	}
	return *piExponent;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CMeshQuantise::WriteParameter(int32 iIndex, float64 fValue)
{
	int32*	piExponent;
	int32	iExponent;

	piExponent = QuantiseExponentFor(iIndex);
	if ((iIndex % 2) == 0)
	{
		if (fValue == 0)
		{
			*piExponent = MESH_QUANTISE_NONE;
		}
		else if (*piExponent == MESH_QUANTISE_NONE)
		{
			*piExponent = (int32)gasMeshQuantiseParameters[iIndex + 1].fDefault;
		}
	}
	else if (*piExponent != MESH_QUANTISE_NONE)
	{
		iExponent = (int32)fValue;
		if (iExponent < MESH_QUANTISE_MIN_EXPONENT)
		{
			iExponent = MESH_QUANTISE_MIN_EXPONENT;
		}
		else if (iExponent > MESH_QUANTISE_MAX_EXPONENT)
		{
			iExponent = MESH_QUANTISE_MAX_EXPONENT;
		}
		*piExponent = iExponent;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The exponent of the kind of value a parameter is about: its bool's
// and its exponent's.
//
//////////////////////////////////////////////////////////////////////////
int32* CMeshQuantise::QuantiseExponentFor(int32 iParameter)
{
	switch (iParameter / 2)
	{
	case 0:
		return &miUVExponent;
	case 1:
		return &miPositionExponent;
	default:
		return &miNormalExponent;
	}
}
