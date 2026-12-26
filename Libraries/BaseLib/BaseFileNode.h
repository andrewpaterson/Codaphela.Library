#ifndef __BASE_FILE_NODE_H__
#define __BASE_FILE_NODE_H__
#include "Chars.h"


enum EFileNodeType
{
	FNT_Unknown,
	FNT_Directory,
	FNT_File,
};


//A file or directory in a tree of names: its name, its type and its parent.
class CBaseFileNode
{
protected:
	CChars			mszName;
	EFileNodeType	meType;
	CBaseFileNode*	mpcParent;

public:
	bool					Init(const char* szName, EFileNodeType eType, CBaseFileNode* pcParent);
	void					Kill(void);

	char*					GetName(void);
	char*					GetFullName(CChars* pszDest);
	bool					Is(const char* szName);
	bool					IsDirectory(void) const;
	bool					IsFile(void) const;
	CBaseFileNode*			GetParent(void) const;
};


#endif // __BASE_FILE_NODE_H__
