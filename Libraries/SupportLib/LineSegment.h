/** ---------------- COPYRIGHT NOTICE, DISCLAIMER, and LICENSE ------------- **

Copyright (c) 2009 Andrew Paterson

This file is part of The Codaphela Project: Codaphela ShapeLib

Codaphela ShapeLib is free software: you can redistribute it and/or modify
it under the terms of the GNU Lesser General Public License as published by
the Free Software Foundation, either version 3 of the License, or
(at your option) any later version.

Codaphela ShapeLib is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU Lesser General Public License for more details.

You should have received a copy of the GNU Lesser General Public License
along with Codaphela ShapeLib.  If not, see <http://www.gnu.org/licenses/>.

** ------------------------------------------------------------------------ **/
#ifndef __LINE_SEGMENT_H__
#define __LINE_SEGMENT_H__
#include "BaseLib/ChunkFile.h"
#include "BaseLib/GeometricTypes.h"
#include "BaseLib/Float32Vec3.h"


class CLineSegment
{
public:
	SFloat32Vec3		msStart;		//starting point of line
	SFloat32Vec3		msDirection;	//unit direction from start to msEnd
	float32				mfLength;
	SFloat32Vec3		msEnd;		//msEnd of line

	void	Set(SFloat32Vec3* sStart, SFloat32Vec3* sEnd);
	void	Set(float32 x1, float32 y1, float32 z1, float32 x2, float32 y2, float32 z2);
	void	Set(void);
	void	Copy(CLineSegment* pcSource);

	bool	Save(CFileWriter* pcFile);
	bool	Load(CFileReader* pcFile);
};


#endif //__LINE_SEGMENT_H__

