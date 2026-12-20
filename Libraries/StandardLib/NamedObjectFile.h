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
#ifndef __NAMED_OBJECT_FILE_H__
#define __NAMED_OBJECT_FILE_H__
#include "BaseObject.h"


//A named object and everything it points to, written to a chunk file of its own and read back into the objects in
//memory, as other objects (CExternalObjectSerialiser and CExternalObjectDeserialiser, on a CChunkFileObjectWriter and a
//CChunkFileSystemObjectReader).  szFilename is the file, with the object files' extension (OBJECT_FILE_EXTENSION)
//whether it's given or not.
//
//Read gives NULL if there's no such file, or nothing of that name in it.  The classes the file holds must have their
//constructors added first (CObjects::AddConstructor).  An object in memory of the same name is replaced.
//
//Written with bDescribed, the file has field descriptions (objects.md, "Files that describe themselves"): it reads only
//while its classes are as they were written with, field for field and in order, and the version of each class's Save the
//same; one that isn't fails the whole read, which *pbMismatched says (HCP65-Sculpt's EditorPlan.txt E28).  *pbDescribed
//says whether a file read has them, for a program that refuses files written before it wrote them.  NamedObjectFileKind
//says which a file is without reading its objects, so such a program refuses one before anything is loaded.
enum ENamedObjectFile
{
	NOF_None,		//No such file, or not a chunk file of objects.
	NOF_Plain,		//Objects without field descriptions.
	NOF_Described,	//Objects with them.
};


//noinspection UnusedLibraryFunction: called by HCP65-Sculpt's page and ProceduralLib's material files, which the analysed solutions don't build.
bool				WriteNamedObjectFile(CBaseObject* pcObject, const char* szFilename, bool bDescribed = false);
//noinspection UnusedLibraryFunction: called by HCP65-Sculpt's page and ProceduralLib's material files, which the analysed solutions don't build.
CBaseObject*		ReadNamedObjectFile(const char* szFilename, const char* szObjectName, bool* pbDescribed = NULL, bool* pbMismatched = NULL);
//noinspection UnusedLibraryFunction: called by HCP65-Sculpt's page and ProceduralLib's material files, which the analysed solutions don't build.
ENamedObjectFile	NamedObjectFileKind(const char* szFilename);


#endif // __NAMED_OBJECT_FILE_H__

