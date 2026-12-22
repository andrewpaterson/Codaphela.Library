#ifndef __FAT_FORMAT_H__
#define __FAT_FORMAT_H__
#include "FatCommon.h"


class CFileDrive;
EFatCode FatFormat(EFatFileSystemType e_type, const char* const sz_label, uint32 uiSectorsPerCluster, CFileDrive* device);
//noinspection UnusedLibraryFunction: library API: a computer's kernal formats a card with it, which the analysed solutions don't build.
EFatCode FatFormatPartitioned(EFatFileSystemType e_type, const char* const sz_label, uint32 uiSectorsPerCluster, CFileDrive* device);


#endif // __FAT_FORMAT_H__

