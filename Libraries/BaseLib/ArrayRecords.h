/** ---------------- COPYRIGHT NOTICE, DISCLAIMER, and LICENSE ------------- **

Copyright (c) 2026 Andrew Paterson

This file is part of The Codaphela Project: Codaphela BaseLib

Codaphela BaseLib is free software: you can redistribute it and/or modify
it under the terms of the GNU Lesser General Public License as published by
the Free Software Foundation, either version 3 of the License, or
(at your option) any later version.

Codaphela BaseLib is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU Lesser General Public License for more details.

You should have received a copy of the GNU Lesser General Public License
along with Codaphela BaseLib.  If not, see <http://www.gnu.org/licenses/>.

Microsoft Windows is Copyright Microsoft Corporation

** ------------------------------------------------------------------------ **/
#ifndef __ARRAY_RECORDS_H__
#define __ARRAY_RECORDS_H__
#include "ErrorTypes.h"
#include "ArrayTemplate.h"
#include "FileWriter.h"
#include "FileReader.h"


//An array of records (structs kept by value), each with its own Kill, and Write and Read to a file: emptied, killed,
//written and read with them.  ClearRecords empties a CQueueTemplate of them too.  ReadRecords reads into an array
//initialised and empty; what it read of a record that failed is in the array, to be killed with it.
template<class ARRAY>
void ClearRecords(ARRAY* pasRecords)
{
	size	i;

	for (i = 0; i < pasRecords->NumElements(); i++)
	{
		pasRecords->Get(i)->Kill();
	}
	pasRecords->ReInit();
}


template<class M>
void KillRecords(CArrayTemplate<M>* pasRecords)
{
	ClearRecords(pasRecords);
	pasRecords->Kill();
}


//noinspection NearDuplicate: an array's loop of WriteSize and each element's Write; CArrayChars::Write writes CChars by WriteString, and ReadRecords is its reverse.
template<class M>
bool WriteRecords(CFileWriter* pcFile, CArrayTemplate<M>* pasRecords)
{
	size	i;

	ReturnOnFalse(pcFile->WriteSize(pasRecords->NumElements()));
	for (i = 0; i < pasRecords->NumElements(); i++)
	{
		ReturnOnFalse(pasRecords->Get(i)->Write(pcFile));
	}
	return true;
}


//noinspection NearDuplicate: WriteRecords's reverse, which is bound to look like it.
template<class M>
bool ReadRecords(CFileReader* pcFile, CArrayTemplate<M>* pasRecords)
{
	size	i;
	size	uiNumRecords;
	M*		psRecord;

	ReturnOnFalse(pcFile->ReadSize(&uiNumRecords));
	for (i = 0; i < uiNumRecords; i++)
	{
		psRecord = pasRecords->Add();
		if (psRecord == NULL)
		{
			return false;
		}
		ReturnOnFalse(psRecord->Read(pcFile));
	}
	return true;
}


#endif // __ARRAY_RECORDS_H__

