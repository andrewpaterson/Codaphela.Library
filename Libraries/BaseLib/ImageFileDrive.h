#ifndef __IMAGE_FILE_DRIVE_H__
#define __IMAGE_FILE_DRIVE_H__
#include "PrimitiveTypes.h"
#include "Chars.h"
#include "DiskFile.h"
#include "HashMapPrimitiveTemplate.h"
#include "FileDrive.h"


//A disk image file (an SD card's) as a drive, never held whole: a sector is read from the file unless it was written,
//and the sectors written are kept in memory, a block each, until Save writes them into the image file or into a copy
//of it.  An erased sector is kept as none (all zeros).  So a 512 MB card costs what was written to it, not 512 MB in
//one piece, which a 32-bit process, its address space broken up by threads, often hasn't.
//Design page: Docs/libraries/baselib/fat.md
class CImageFileDrive : public CFileDrive
{
protected:
	CDiskFile						mcImage;
	CChars							mszImage;
	CHashMapLongTemplate<uint8*>	mmChanged;	//A written sector's bytes, malloc'ed; NULL for an erased one.
	bool							mbOpen;

public:
	bool	Init(const char* szImage, uint32 uiSectorSize = 512);
	void	Kill(void) override;

	bool	Read(uint64 uiSector, void* pvData) override;
	bool	Read(uint64 uiSector, uint32 uiNumSectors, void* pvData) override;
	bool	Write(uint64 uiSector, void* pvData) override;
	bool	Write(uint64 uiSector, uint32 uiNumSectors, void* pvData) override;
	bool	Erase(uint64 uiStartSector, uint64 uiStopSectorInclusive) override;

	bool	Save(const char* szImage);
	size	NumChanged(void);

protected:
	bool	WriteChanges(const char* szImage);
	void	FreeChanged(void);
};


#endif // __IMAGE_FILE_DRIVE_H__

