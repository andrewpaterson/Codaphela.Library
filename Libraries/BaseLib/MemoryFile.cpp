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
#include <stdio.h>
#include <string.h>
#include "IntegerHelper.h"
#include "ConstructorCall.h"
#include "MemoryFile.h"


#define MEMORY_FILE_READ_FLAG         0x0001
#define MEMORY_FILE_WRITE_FLAG        0x0002
#define MEMORY_FILE_EOF_FLAG          0x0010


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
void CMemoryFile::Init(void)
{
	Init(NULL, 0);
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
void CMemoryFile::Init(void* pvInitialMem, lsize iInitialLength)
{
	CAbstractFile::Init();
	mcArray.Init();
	mbOpen = false;
	miFlags = 0;  //Not open: Read and Write do nothing.
	miPos = 0;
	mpvInitialMem = pvInitialMem;
	miInitialLength = iInitialLength;
	mbFakeArray = false;
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
void CMemoryFile::Kill(void)
{
	mbOpen = false;
	if (!mbFakeArray)
	{
		mcArray.Kill();
	}
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
bool CMemoryFile::Open(EFileMode eFileMode)
{
	if (IsFileModeWritable(eFileMode))
	{
		if (mbFakeArray)
		{
			//An Open to read pointed the array at the caller's block, which isn't the file's to write in.
			mcArray.Init();
			mbFakeArray = false;
		}
		miFlags = MEMORY_FILE_READ_FLAG | MEMORY_FILE_WRITE_FLAG;
		if (IsFileModeReplace(eFileMode))
		{
			//What it held, and what it was made with, go.
			mcArray.SetUsedElements(0);
			miInitialLength = 0;
		}
		if (miInitialLength != 0)
		{
			mcArray.InsertBlockAt((char*)mpvInitialMem, miInitialLength, 0);
		}
		mpvInitialMem = NULL;
		miInitialLength = 0;
		miPos = 0;
	}
	else if (IsFileModeReadOnly(eFileMode))
	{
		miFlags = MEMORY_FILE_READ_FLAG;
		if (miInitialLength != 0)
		{
			mbFakeArray = true;
			mcArray.ReInit();
			mcArray.Fake((char*)mpvInitialMem, miInitialLength);
		}
		miPos = 0;
	}
	else
	{
		return false;
	}
	mbOpen = true;
	return true;
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
bool CMemoryFile::Close(void)
{
	if (mbOpen)
	{
		mbOpen = false;
		miFlags = 0;  //Not open: Read and Write do nothing.
		return true;
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
lsize CMemoryFile::Read(void* pvBuffer, lsize iSize, lsize iCount)
{
	lsize	uiAmountToCopy;
	lsize	iAmountToRead;
	lsize	iNumCopied;
	lsize	iOldPos;

	if (miFlags & MEMORY_FILE_READ_FLAG)
	{
		if (miPos > mcArray.NumElements())
		{
			//The buffer was made smaller (SetBufferSize).
			miPos = mcArray.NumElements();
		}
		iOldPos = miPos;
		iAmountToRead = iSize * iCount;
		uiAmountToCopy = (mcArray.NumElements() - miPos);

		if (iAmountToRead > uiAmountToCopy)
		{
			iNumCopied = uiAmountToCopy / iSize;
			uiAmountToCopy = iNumCopied * iSize;
			miFlags |= MEMORY_FILE_EOF_FLAG;
			miPos = mcArray.NumElements();
		}
		else
		{
			uiAmountToCopy = iSize * iCount;
			iNumCopied = iCount;
			miPos += uiAmountToCopy;

			if (miPos == mcArray.NumElements())
			{
				miFlags |= MEMORY_FILE_EOF_FLAG;
			}
			else
			{
				miFlags &= ~MEMORY_FILE_EOF_FLAG;
			}
		}
		memcpy(pvBuffer, mcArray.Get(iOldPos), uiAmountToCopy);
		return iNumCopied;
	}
	return 0;
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
bool CMemoryFile::Seek(filePos iOffset, EFileSeekOrigin eSeekOrigin)
{
	lsize		uiNumElements;
	filePos		iTemp;

	uiNumElements = mcArray.NumElements();

	if (eSeekOrigin == EFSO_SET)
	{
		if (iOffset < 0)
		{
			miPos = 0;
		}
		else if ((lsize)iOffset > uiNumElements)
		{
			miPos = uiNumElements;  //This is not the same behavior as file...
		}
		else
		{
			miPos = (lsize)iOffset;
		}
	}
	else if (eSeekOrigin == EFSO_END)
	{
		if (iOffset < 0)
		{
			if ((lsize)(-iOffset) > uiNumElements)
			{
				miPos = 0;
			}
			else
			{
				miPos = uiNumElements + (lsize)iOffset;
			}
		}
		else
		{
			miPos = uiNumElements;
		}
	}
	else if (eSeekOrigin == EFSO_CURRENT)
	{
		iTemp = miPos + iOffset;
		if (iTemp < 0)
		{
			miPos = 0;
		}
		else if (iTemp > (filePos)uiNumElements)
		{
			miPos = uiNumElements;
		}
		else
		{
			miPos = (lsize)iTemp;
		}
	}


	if (miPos == uiNumElements)
	{
		miFlags |= MEMORY_FILE_EOF_FLAG;
	}
	else
	{
		miFlags &= ~MEMORY_FILE_EOF_FLAG;
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
lsize CMemoryFile::Write(const void* pvBuffer, lsize iSize, lsize iCount)
{
	lsize	uiAmountToCopy;
	lsize	uiAmountToAdd;
	lsize	uiEndRemaining;
	lsize	uiNumElements;

	if (miFlags & MEMORY_FILE_WRITE_FLAG)
	{
		uiAmountToCopy = iSize * iCount;
		uiNumElements = mcArray.NumElements();
		if (miPos > uiNumElements)
		{
			//The buffer was made smaller (SetBufferSize).
			miPos = uiNumElements;
		}
		uiEndRemaining = uiNumElements - miPos;

		if (uiAmountToCopy > uiEndRemaining)
		{
			uiAmountToAdd = uiAmountToCopy - uiEndRemaining;
			mcArray.AddNum(uiAmountToAdd);
			if (mcArray.NumElements() != uiNumElements + uiAmountToAdd)
			{
				return 0;
			}
		}

		memcpy(mcArray.Get(miPos), pvBuffer, uiAmountToCopy);
		miPos += uiAmountToCopy;

		if (miPos == mcArray.NumElements())
		{
			miFlags |= MEMORY_FILE_EOF_FLAG;
		}
		else
		{
			miFlags &= ~MEMORY_FILE_EOF_FLAG;
		}
		return iCount;
	}
	return 0;
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
filePos CMemoryFile::Tell(void)
{
	return miPos;
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
bool CMemoryFile::IsOpen(void)
{
	return mbOpen;
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
filePos CMemoryFile::Size(void)
{
	return mcArray.NumElements();
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
bool CMemoryFile::Truncate(filePos iSize)
{
	lsize	uiOldSize;

	if (iSize < 0)
	{
		return false;
	}

	uiOldSize = mcArray.NumElements();
	mcArray.Resize((lsize)iSize);
	if (mcArray.NumElements() != (lsize)iSize)
	{
		return false;
	}
	if ((lsize)iSize > uiOldSize)
	{
		memset(mcArray.Get(uiOldSize), 0, (lsize)iSize - uiOldSize);
	}

	//At the new end, as a disk file's.
	miPos = (lsize)iSize;
	miFlags |= MEMORY_FILE_EOF_FLAG;
	return true;
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
bool CMemoryFile::Flush(void)
{
	return true;
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
bool CMemoryFile::Delete(void)
{
	if (IsOpen())
	{
		return false;
	}

	if (mbFakeArray)
	{
		//An Open to read pointed the array at the caller's block, which isn't the file's to free.
		mcArray.Init();
		mbFakeArray = false;
	}
	else
	{
		mcArray.ReInit();
	}
	mpvInitialMem = NULL;
	miInitialLength = 0;
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
const char* CMemoryFile::GetFilename(void) const
{
	return NULL;
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
void* CMemoryFile::GetBufferPointer(void) const
{
	return mcArray.GetData();
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
lsize CMemoryFile::GetBufferSize(void) const
{
	return mcArray.NumElements();
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
void CMemoryFile::SetBufferSize(lsize iBufferSize)
{
	mcArray.Fake(mcArray.GetData(), iBufferSize);
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
CMemoryFile* MemoryFile(void)
{
	CMemoryFile* pcMemoryFile;

	pcMemoryFile = NewMalloc<CMemoryFile>();
	if (pcMemoryFile == NULL)
	{
		return NULL;
	}
	pcMemoryFile->Init();
	pcMemoryFile->mbBasicFileMustFree = true;
	return pcMemoryFile;
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
CMemoryFile* MemoryFile(void* pvInitialMem, lsize iInitialLength)
{
	CMemoryFile*	pcMemoryFile;

	pcMemoryFile = NewMalloc<CMemoryFile>();
	if (pcMemoryFile == NULL)
	{
		return NULL;
	}
	pcMemoryFile->Init(pvInitialMem, iInitialLength);
	pcMemoryFile->mbBasicFileMustFree = true;
	return pcMemoryFile;
}

