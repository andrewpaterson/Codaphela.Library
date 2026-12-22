#ifndef __FAT_FORMAT_H__
#define __FAT_FORMAT_H__
#include "FatCommon.h"


class CFileDrive;
EFatCode FatFormat(EFatFileSystemType e_type, const char* const sz_label, uint32 uiNoOfSectorsPerCluster, CFileDrive* device);
EFatCode FatFormatPartitioned(EFatFileSystemType e_type, const char* const sz_label, uint32 uiNoOfSectorsPerCluster, CFileDrive* device);


#endif // __FAT_FORMAT_H__

