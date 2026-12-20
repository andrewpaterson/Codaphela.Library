#ifndef __DATA_TYPES_IO_H__
#define __DATA_TYPES_IO_H__
#include "Constructable.h"
#include "PrimitiveTypes.h"
#include "DataIO.h"


#define DATA_TYPE_IO_DEFINITION(CLASS_TYPE, C_PRIMITIVE, WRITE_FUNC, READ_FUNC) \
struct CLASS_TYPE \
{ \
NAMED_CLASS(CLASS_TYPE) \
 \
	C_PRIMITIVE	mVal; \
 \
	bool Save(CFileWriter* pcFileWriter) \
	{ \
		return pcFileWriter-> WRITE_FUNC (mVal); \
	} \
 \
	bool Load(CFileReader* pcFileReader) \
	{ \
		return pcFileReader-> READ_FUNC (&mVal); \
	} \
};


//An int8 that saves and loads itself, gcDataTypesIO's "Byte".
DATA_TYPE_IO_DEFINITION(SIOInt8, int8, WriteInt8, ReadInt8)
//An int16 that saves and loads itself, gcDataTypesIO's "Short".
DATA_TYPE_IO_DEFINITION(SIOInt16, int16, WriteInt16, ReadInt16)
//An int32 that saves and loads itself, gcDataTypesIO's "Int".
DATA_TYPE_IO_DEFINITION(SIOInt32, int32, WriteInt32, ReadInt32)
//An int64 that saves and loads itself, gcDataTypesIO's "Long".
DATA_TYPE_IO_DEFINITION(SIOInt64, int64, WriteInt64, ReadInt64)
//A uint8 that saves and loads itself, gcDataTypesIO's "UByte".
DATA_TYPE_IO_DEFINITION(SIOUInt8, uint8, WriteInt8, ReadInt8)
//A uint16 that saves and loads itself, gcDataTypesIO's "UShort".
DATA_TYPE_IO_DEFINITION(SIOUInt16, uint16, WriteInt16, ReadInt16)
//A uint32 that saves and loads itself, gcDataTypesIO's "UInt".
DATA_TYPE_IO_DEFINITION(SIOUInt32, uint32, WriteInt32, ReadInt32)
//A uint64 that saves and loads itself, gcDataTypesIO's "ULong".
DATA_TYPE_IO_DEFINITION(SIOUInt64, uint64, WriteInt64, ReadInt64)

//A bool that saves and loads itself, gcDataTypesIO's "Bool".
DATA_TYPE_IO_DEFINITION(SIOBool, bool, WriteBool, ReadBool)

//A char8 that saves and loads itself, gcDataTypesIO's "Char".
DATA_TYPE_IO_DEFINITION(SIOChar8, char8, WriteChar, ReadChar)
//A char16 that saves and loads itself, gcDataTypesIO's "Widechar".
DATA_TYPE_IO_DEFINITION(SIOChar16, char16, WriteWChar, ReadWChar)

//A float32 that saves and loads itself, gcDataTypesIO's "Float".
DATA_TYPE_IO_DEFINITION(SIOFloat32, float32, WriteFloat, ReadFloat)
//A float64 that saves and loads itself, gcDataTypesIO's "Double".
DATA_TYPE_IO_DEFINITION(SIOFloat64, float64, WriteFloat, ReadFloat)


//A void field's stand-in, which saves and loads nothing: gcDataTypesIO's "Void".
struct SIOVoid
{
NAMED_CLASS(SIOVoid);
	bool Save(CFileWriter* pcFileWriter)
	{
		return true;
	}

	bool Load(CFileReader* pcFileReader)
	{
		return true;
	}
};


//One byte of data that saves and loads itself, gcDataTypesIO's "Data".
struct SIOData
{
NAMED_CLASS(SIOData);
	bool Save(CFileWriter* pcFileWriter)
	{
		return pcFileWriter->WriteData(this, 1);
	}

	bool Load(CFileReader* pcFileReader)
	{
		return pcFileReader->ReadData(this, 1);
	}
};


#endif // __DATA_TYPES_IO_H__

