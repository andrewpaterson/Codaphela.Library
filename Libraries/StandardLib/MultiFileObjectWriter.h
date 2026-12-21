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
#ifndef __MULTI_FILE_OBJECT_WRITER_SIMPLE_H__
#define __MULTI_FILE_OBJECT_WRITER_SIMPLE_H__
#include "BaseLib/Chars.h"
#include "BaseLib/ArrayChars.h"
#include "ObjectIO.h"
#include "ExternalObjectWriter.h"


//Writes each object to a file of its own, and their schema to OBJECT_SCHEMA_FILE in the directory and in each folder an
//object is written into.
class CMultiFileObjectWriter : public CExternalObjectWriter, public CObjectIO
{
CONSTRUCTABLE(CMultiFileObjectWriter)
protected:
	CArrayChars	maszFolders;  //The directory and each folder an object has been written into.

public:
	void	Init(const char* szDirectory, const char* szBaseName);
	void	Kill(void) override;

	bool	Begin(void) override;
	bool	Write(CSerialisedObject* pcSerialised) override;
	bool	HoldsSchema(void) override;
	bool	WriteSchema(CObjectSchema* pcSchema) override;
	bool	End(void) override;
};


#endif // __MULTI_FILE_OBJECT_WRITER_SIMPLE_H__

