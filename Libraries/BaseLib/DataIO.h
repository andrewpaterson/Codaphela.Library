#ifndef __DATA_IO_H__
#define __DATA_IO_H__
#include "FileIO.h"


//A stand-in type: any type's Save and Load are kept as pointers to these.
struct SDataTypeIO
{
	bool	Save(CFileWriter* pcFileWriter);
	bool	Load(CFileReader* pcFileReader);
};


typedef bool (SDataTypeIO::*DataIO_FileWriter)(CFileWriter*);
typedef bool (SDataTypeIO::*DataIO_FileReader)(CFileReader*);


//A type's Save and Load, which a CDatasIO keeps under the type's name.
struct SDataIO
{
	DataIO_FileWriter		fWriter;
	DataIO_FileReader		fReader;
};


//The writer and reader of a collection's elements, which its holder can replace.
class CDataIO
{
public:
	virtual bool	WriteData(CFileWriter* pcFileWriter, void* pvData) =0;
	virtual bool	ReadData(CFileReader* pcFileReader, void* pvData) =0;
};


#endif // __DATA_IO_H__

