#ifndef __FAT_IMAGE_FILE_H__
#define __FAT_IMAGE_FILE_H__
#include "PrimitiveTypes.h"
#include "ImageFileDrive.h"
#include "FatVolume.h"


//A disk image file (an SD card's) changed in memory: Open mounts its FAT volume, the Puts write files and folders on
//the volume, and Save writes the image to a file, the one it came from or another (a card a run starts from, copied to
//the card it runs on); Close drops what wasn't saved.  The image is never held whole: its sectors are read from the
//file, and only those written are kept, until Save (CImageFileDrive).  For many files at once: the image is opened
//and saved once, not once a file.  Paths on the volume are FAT's (\Games\modplay.exe); the folders a file is in are made if they
//aren't there.
//Design page: Docs/libraries/baselib/fat.md
class CFatImage
{
protected:
	CImageFileDrive	mcDrive;
	CFatVolume		mcVolume;
	bool			mbOpen;

public:
	void	Init(void);
	void	Kill(void);

	bool	Open(const char* szImage);
	bool	PutFile(const char* szName, void* pvData, size uiSize);
	bool	PutDiskFile(const char* szName, const char* szFile);
	bool	PutDiskFolder(const char* szName, const char* szFolder);
	bool	MakeFolder(const char* szName);
	bool	Save(const char* szImage);
	void	Close(void);

protected:
	bool	MakeFolders(const char* szName);
};


//Writes uiSize bytes as szName (a FAT path, \boot.exe or \Games\modplay.exe) on the FAT volume in the disk image file
//szImage (an SD card's, as an emulator uses it), replacing the file if it is there; the folders it is in are made if
//they aren't.  Only the sectors it changes are written back.
bool FatPutFileOnImage(const char* szImage, const char* szName, void* pvData, size uiSize);

//The same with the bytes of the file szFile (a program built on this computer, a song).
bool FatPutDiskFileOnImage(const char* szImage, const char* szName, const char* szFile);

//The bytes of the file szName on the FAT volume in the disk image file szImage, malloc'ed in *ppvData (free it), and
//how many.  Only the sectors it needs are read.  False (*ppvData NULL) if the image can't be read, has no FAT volume or
//hasn't the file.
bool FatGetFileFromImage(const char* szImage, const char* szName, void** ppvData, size* puiSize);

//The directory entry of szName, a file or a folder, on the FAT volume in the disk image file szImage, into *psEntry:
//its attributes, size and dates (its raw entry, as the card has it).  False if the image can't be read, has no FAT
//volume or hasn't the name.
bool FatGetEntryFromImage(const char* szImage, const char* szName, SFatDirectoryEntry* psEntry);

//The FAT volume in the disk image file szImage: how many clusters it has, how many are free (counted from the FAT, not
//taken from the volume's own count) and their size in bytes.  False if the image can't be read or has no FAT volume.
bool FatGetSpaceFromImage(const char* szImage, uint32* puiClusters, uint32* puiFreeClusters, uint32* puiClusterSize);


#endif // __FAT_IMAGE_FILE_H__

