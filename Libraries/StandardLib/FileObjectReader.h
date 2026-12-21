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
#ifndef __FILE_OBJECT_READER_H__
#define __FILE_OBJECT_READER_H__
#include "ObjectIO.h"
#include "ExternalObjectReader.h"


class CFileObjectReader : public CExternalObjectReader, public CObjectIO
{
CONSTRUCTABLE(CFileObjectReader)
protected:
	CFileBasic*		mpcFile;

public:
	void				Init(CFileBasic* pcFile);
	void				Kill(void) override;

	CSerialisedObject*	Read(const char* szObjectName) override;
	CSerialisedObject*	Read(OIndex oi) override;
	bool				HoldsSchema(void) override;
	bool				ReadSchema(CObjectSchema* pcSchema) override;

protected:
	CSerialisedObject*	ReadOpenedFile(CFileBasic* pcFile);
	bool				ReadSchemaFile(const char* szFolder, CObjectSchema* pcSchema);
};


#endif // __FILE_OBJECT_READER_H__

