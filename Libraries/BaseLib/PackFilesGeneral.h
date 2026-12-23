#ifndef __PACK_FILES_GENERAL_H__
#define __PACK_FILES_GENERAL_H__
#include "FileNames.h"
#include "PackFileNode.h"
#include "ArrayTemplatePtr.h"


enum EPackFileMode
{
	PFM_Read,
	PFM_Write,
	PFM_Closed,		//Its file is closed, but not yet killed.
	PFM_None,		//Killed, or its Init failed: it holds nothing.
};


typedef CFileNode<CPackFileNode>				CFileNodePackFileNode;
typedef CFilenames<CPackFileNode>				CFilenamesPackFileNode;
typedef CArrayTemplatePtr<CFileNodePackFileNode>	CArrayPackFileNodePtrs;


#endif // __PACK_FILES_GENERAL_H__

