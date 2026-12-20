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
#ifndef __EMBEDDED_FIELD_H__
#define __EMBEDDED_FIELD_H__
#include "Field.h"


class CBaseObject;
class CEmbeddedObjectField : public CField
{
CONSTRUCTABLE(CEmbeddedObjectField)
protected:
	bool			mbTransient;  //Declared M_TransientEmbedded: a collection whose members may be transient, saved as NULL.

public:
	void			Init(CClass* pcFieldClass, size uiOffset, CClass* pcContainingClass, const char* szName);
	void			Kill(void) override;

	bool			IsEmbeddedObject(void) const override;
	size			GetSizeOf(void) const override;
	size			GetNameOffset(void) const override;

	CBaseObject*	GetEmbeddedObject(CBaseObject* pcFieldContainer);
	void			Transient(void);
	bool			IsTransient(void) const;
};


#endif // __EMBEDDED_FIELD_H__

