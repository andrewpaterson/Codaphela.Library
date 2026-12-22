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


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
template<class M>
bool SaveMultiple(M* psThis, CFileWriter* pcFileWriter, size uiCount)
{
	size	i;
	bool	bResult;

	for (i = 0; i < uiCount; i++)
	{
		bResult = psThis->Save(pcFileWriter);
		if (!bResult)
		{
			return false;
		}
		psThis++;
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
template<class M>
bool LoadMultiple(M* psThis, CFileReader* pcFileReader, size uiCount)
{
	size	i;
	bool	bResult;

	for (i = 0; i < uiCount; i++)
	{
		bResult = psThis->Load(pcFileReader);
		if (!bResult)
		{
			return false;
		}
		psThis++;
	}
	return true;
}


#endif // __DATA_IO_H__

