#ifndef __IMAGE_FILE_DRIVE_H__
#define __IMAGE_FILE_DRIVE_H__
#include "PrimitiveTypes.h"
#include "Chars.h"
#include "DiskFile.h"
#include "HashMapPrimitiveTemplate.h"
#include "FileDrive.h"


//A disk image file as a drive, its written sectors kept in memory until saved.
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

