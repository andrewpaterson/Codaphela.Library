#include "FileUtil.h"
#include "FilePathBuilder.h"


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
char* CFilePathBuilder::Build(const char* szElements, ...)
{
	va_list		vaMarker;
	char*		szValue;
	CFileUtil	cFileUtil;
	bool		bWhole;

	bWhole = true;
	szPath.Init();
	if (szElements != NULL)
	{
		bWhole = cFileUtil.AppendToPath(&szPath, szElements);

		va_start(vaMarker, szElements);
		szValue = va_arg(vaMarker, char*);
		while (szValue != NULL)
		{
			bWhole = cFileUtil.AppendToPath(&szPath, szValue) && bWhole;
			szValue = va_arg(vaMarker, char*);
		}
		va_end(vaMarker);
	}
	return bWhole ? szPath.Text() : NULL;
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
void CFilePathBuilder::Kill(void)
{
	szPath.Kill();
}

