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
#ifdef LINUX_GNU
#include <sys/mman.h>
#include <stdio.h>
#include <string.h>
#include "SystemMemory.h"


//////////////////////////////////////////////////////////////////////////
//
// More than is wanted is mapped, so that a boundary falls inside it, and what is before the boundary and after the
// end is given back.
//
//////////////////////////////////////////////////////////////////////////
void* SystemMemoryMap(lsize uiBytes, lsize uiAlignment)
{
	void*	pvMapped;
	lsize	uiMapped;
	lsize	uiStart;
	lsize	uiEnd;

	pvMapped = mmap(NULL, uiBytes + uiAlignment, PROT_READ | PROT_WRITE, MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);
	if (pvMapped == MAP_FAILED)
	{
		return NULL;
	}

	uiMapped = (lsize)pvMapped;
	uiStart = (uiMapped + uiAlignment - 1) & ~(uiAlignment - 1);
	uiEnd = uiStart + uiBytes;
	if (uiStart > uiMapped)
	{
		munmap(pvMapped, uiStart - uiMapped);
	}
	if (uiMapped + uiBytes + uiAlignment > uiEnd)
	{
		munmap((void*)uiEnd, uiMapped + uiBytes + uiAlignment - uiEnd);
	}
	return (void*)uiStart;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void SystemMemoryUnmap(void* pvMemory, lsize uiBytes)
{
	munmap(pvMemory, uiBytes);
}


//////////////////////////////////////////////////////////////////////////
//
// A number of bytes alone on a cgroup file's first line ("max" for none),
// false if there is none.
//
//////////////////////////////////////////////////////////////////////////
static bool ReadCgroupBytes(const char* szFolder, const char* szFile, uint64* puiBytes)
{
	char				szPath[1024];
	FILE*				pfFile;
	unsigned long long	ullBytes;
	int					iRead;

	if (snprintf(szPath, sizeof(szPath), "/sys/fs/cgroup%s/%s", szFolder, szFile) >= (int)sizeof(szPath))
	{
		return false;
	}
	pfFile = fopen(szPath, "r");
	if (pfFile == NULL)
	{
		return false;
	}
	iRead = fscanf(pfFile, "%llu", &ullBytes);
	fclose(pfFile);
	if (iRead != 1)
	{
		return false;
	}
	*puiBytes = (uint64)ullBytes;
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// MemAvailable from /proc/meminfo, lowered to what the tightest limit on
// the process's cgroup and its parents leaves (cgroup v2: memory.max less
// memory.current, each folder up from the process's own).
//
//////////////////////////////////////////////////////////////////////////
uint64 SystemMemoryAvailable(void)
{
	FILE*				pfFile;
	char				szLine[1024];
	unsigned long long	ullKilobytes;
	uint64				uiAvailable;
	uint64				uiMax;
	uint64				uiCurrent;
	char*				szFolder;
	char*				szSlash;
	size_t				uiLength;

	uiAvailable = 0;
	pfFile = fopen("/proc/meminfo", "r");
	if (pfFile)
	{
		while (fgets(szLine, sizeof(szLine), pfFile))
		{
			if (sscanf(szLine, "MemAvailable: %llu kB", &ullKilobytes) == 1)
			{
				uiAvailable = (uint64)ullKilobytes * 1024;
				break;
			}
		}
		fclose(pfFile);
	}

	//"0::/user.slice/.../run-r1234.scope" is the process's cgroup in the v2 hierarchy.
	pfFile = fopen("/proc/self/cgroup", "r");
	if (pfFile == NULL)
	{
		return uiAvailable;
	}
	szFolder = NULL;
	while (fgets(szLine, sizeof(szLine), pfFile))
	{
		if (strncmp(szLine, "0::", 3) == 0)
		{
			szFolder = &szLine[3];
			uiLength = strlen(szFolder);
			while ((uiLength > 0) && ((szFolder[uiLength - 1] == '\n') || (szFolder[uiLength - 1] == '\r')))
			{
				szFolder[--uiLength] = '\0';
			}
			break;
		}
	}
	fclose(pfFile);

	while (szFolder && (szFolder[0] == '/') && (szFolder[1] != '\0'))
	{
		if (ReadCgroupBytes(szFolder, "memory.max", &uiMax) && ReadCgroupBytes(szFolder, "memory.current", &uiCurrent))
		{
			uiMax = (uiMax > uiCurrent) ? (uiMax - uiCurrent) : 0;
			if ((uiAvailable == 0) || (uiMax < uiAvailable))
			{
				uiAvailable = uiMax;
			}
		}
		szSlash = strrchr(szFolder, '/');
		if (szSlash == szFolder)
		{
			break;
		}
		*szSlash = '\0';
	}
	return uiAvailable;
}


#endif // LINUX_GNU

