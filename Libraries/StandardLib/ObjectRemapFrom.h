/** ---------------- COPYRIGHT NOTICE, DISCLAIMER, and LICENSE ------------- **

Copyright (c) 2026 Andrew Paterson

This file is part of The Codaphela Project: Codaphela StandardLib

Codaphela StandardLib is free software: you can redistribute it and/or modify
it under the terms of the GNU Lesser General Public License as published by
the Free Software Foundation, either version 3 of the License, or
(at your option) any later version.

Codaphela StandardLib is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU Lesser General Public License for more details.

You should have received a copy of the GNU Lesser General Public License
along with Codaphela StandardLib.  If not, see <http://www.gnu.org/licenses/>.

** ------------------------------------------------------------------------ **/
#ifndef __OBJECT_REMAP_FROM_H__
#define __OBJECT_REMAP_FROM_H__


class CEmbeddedObject;
class CObjectRemapFrom
{
public:
	size	Remap(CEmbeddedObject* pcOld, CEmbeddedObject* pcNew);
	//noinspection DataClump: what one remap is asked to do, passed down through its steps; nothing keeps the three together.
	size	RemapFroms(CEmbeddedObject* pcOld, CEmbeddedObject* pcNew, bool bPoint);
	void	PointFroms(CEmbeddedObject* pcOld, CEmbeddedObject* pcNew);

private:
	size	RemapEmbedded(CEmbeddedObject* pcNew, CEmbeddedObject* pcOld, bool bPoint);
	void	PointEmbedded(CEmbeddedObject* pcOld, CEmbeddedObject* pcNew);
	void	WarnDroppedEmbedded(CEmbeddedObject* pcOld, size uiNumRemapped);
	size	CalculateNumEmbedded(CEmbeddedObject* pcOld, CEmbeddedObject* pcNew);
};


#endif // __OBJECT_REMAP_FROM_H__

