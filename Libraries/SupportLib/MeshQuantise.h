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
#ifndef __MESH_QUANTISE_H__
#define __MESH_QUANTISE_H__
#include "MeshModifier.h"


//A setting that leaves its kind of value as it is.
#define MESH_QUANTISE_NONE			0x7FFFFFFF

//The exponents BaseLib's RoundFloat takes for a float32: half a step must be a normal float32.
#define MESH_QUANTISE_MIN_EXPONENT	-125
#define MESH_QUANTISE_MAX_EXPONENT	127


//Puts a mesh's UVs, positions and corner normals on grids: each value goes to the nearest multiple of two to the power of
//its setting, a half away from 0 (BaseLib's RoundFloat, as the OBJ writer's SFloat32Vec2::Fix rounds with
//BINARY_PRECISION, -16).  Values meant to be the same that differ only by rounding become equal, so that they can be
//compared exactly: CMeshEdgeCollapse makes a seam of UVs or corner normals that differ at all, so it goes after this.
//
//iUVExponent is in UV units, the same for every layer: -16 as OBJ, or -12 for a quarter of a texel on a 1024 texture.
//iPositionExponent is in the mesh's units; with CMeshWeldCorners after it, corners that were only near each other join.
//iNormalExponent is for corner normals, which are then no longer exactly a unit long, by up to about half a step; flat
//normals are made from the positions, so aren't rounded.  MESH_QUANTISE_NONE leaves that kind of value as it is, and Init
//takes an exponent RoundFloat can't as that.
//
//Only values change, so it keeps every detail.  A face whose corners land on one point, or on one line, has no area:
//CMeshRemoveDegenerate after it takes it out.  A value close to halfway between two grid lines can still land on either
//side, so two copies of a UV a rounding error apart can stay different: the step is to be much larger than the noise.
class CMeshQuantise : public CMeshModifier
{
CONSTRUCTABLE(CMeshQuantise);
DESTRUCTABLE(CMeshQuantise);
protected:
	int32		miUVExponent;
	int32		miPositionExponent;
	int32		miNormalExponent;

public:
	void		Init(int32 iUVExponent, int32 iPositionExponent, int32 iNormalExponent);
	void		Class(void) override;

	Ptr<CMesh>	Modify(ELifetime eLifetime, Ptr<CMesh> pMesh) override;

	int32		GetUVExponent(void) const;
	int32		GetPositionExponent(void) const;
	int32		GetNormalExponent(void) const;

protected:
	const SMeshModifierParameter*	GetParameters(int32* piNumParameters) override;
	float64							ReadParameter(int32 iIndex) override;
	void							WriteParameter(int32 iIndex, float64 fValue) override;
	int32*							QuantiseExponentFor(int32 iParameter);
};


#endif // __MESH_QUANTISE_H__
