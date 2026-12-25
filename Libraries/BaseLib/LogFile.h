#ifndef __LOG_FILE_H__
#define __LOG_FILE_H__
#include "AbstractFile.h"
#include "LinkedListBlock.h"
#include "RedBlackTree.h"
#include "LogFileCommands.h"


//Where a logged write starts, which it is looked up by.
struct SLogFileWrite
{
	filePos					iPosition;
	CLogFileCommandWrite*	psWrite;
};


//A file whose changes wait in memory until Commit makes them to another file.
class CLogFile : public CAbstractFile
{
protected:
	CLinkedListBlock	mllcCommands;  //In the order Commit carries them out.
	CRedBlackTreeTemplate<SLogFileWrite>	mcWrites;  //The writes among them by position.  None overlaps another.
	filePos				miPosition;
	filePos				miLength;

	filePos				miBackingFileLength;
	CAbstractFile*		mpcBackingFile;
	EFileMode			meFileMode;

	bool				mbOpenedBackingFile;
	bool				mbBegun;
	bool				mbBackingFileExists;
	bool				mbSync;

public:
	void					Init(CAbstractFile* pcBackingFile);
	void					Kill(void) override;

	bool					Begin(void);
	bool					Commit(void);
	bool					End(void);
	void					Abort(void);

	bool					Open(EFileMode eFileMode) override;
	bool					Close(void) override;
	lsize					Write(const void* pvSource, lsize iSize, lsize iCount) override;
	lsize					Read(void* pvDest, lsize iSize, lsize iCount) override;
	filePos					Tell(void) override;
	filePos					Size(void) override;
	bool					Truncate(filePos iSize) override;
	bool					Seek(filePos iOffset, EFileSeekOrigin eOrigin) override;
	bool					IsOpen(void) override;
	bool					Flush(void) override;
	bool					Delete(void) override;
	const char*				GetFilename(void) const override;

	bool					Commit(CAbstractFile* pcFile);
	bool					WriteTo(CAbstractFile* pcFile);
	bool					ReleaseBackingFile(bool bKeepReading);
	bool					HasChanges(void);

	void					Print(CChars* psz);
	void					Dump(void);
	size					GetNumWrites(void);
	lsize					GetWriteSize(size iIndex);
	size					GetNumCommands(void);
	CLogFileCommandWrite*	GetWriteData(size iWrite);
	bool					TestFindHoles(filePos iPosition, lsize iLength, size* puiNumWrites);
	bool					IsValid(void);
	bool					IsBegun(void) const;
	void					SetSync(bool bSync);

protected:
	SLogFileWrite*			FindFirstWrite(filePos iStart, filePos iEnd);
	SLogFileWrite*			FindNextWrite(SLogFileWrite* psTouching, filePos iEnd);
	bool					OverwriteInPlace(SLogFileWrite* psTouching, const void* pvSource, filePos iPosition, lsize iLength);
	bool					AmalgamateTouchingWrites(SLogFileWrite* psTouching, const void* pvSource, filePos iPosition, lsize iLength);
	bool					HasHoles(SLogFileWrite* psTouching, filePos iStart, filePos iEnd);
	void					ClearCommands(void);
	void					UpdateLength(void);
	lsize					NumBackingFileBytes(lsize iByteSize) const;
	lsize					ReadFromBackingFile(void* pvDest, lsize iSize, lsize iCount);
	lsize					ReadTouchingWrites(void* pvDest, lsize iSize, lsize iCount);
	void					CopyWritesToRead(SLogFileWrite* psTouching, filePos iEnd, void* pvDest);

	bool					FailBegun(char* szMethod, const char* szTask, CAbstractFile* pcFile);
	bool					FailFlush(char* szMethod, CAbstractFile* pcFile);

	void					GetSafeFilename(CChars* pszDest, CAbstractFile* pcFile);
	void					CommandErrorString(CChars* pszDest, char* szMethod, const char* szCouldNot, const char* szOnFile, CLogFileCommand* psCommand, CAbstractFile* pcFile);
	void					ExecuteCommandErrorString(CChars* pszDest, char* szMethod, CLogFileCommand* psCommand, CAbstractFile* pcFile);
	void					AddCommandErrorString(CChars* pszDest, char* szMethod, CLogFileCommand* psCommand, CAbstractFile* pcFile);

	CLogFileCommandOpen*	AddOpenCommand(EFileMode eFileMode);
	CLogFileCommandWrite*	AddWriteCommand(filePos iPosition, lsize iByteLength);
	CLogFileCommandWrite*	LogWriteCommand(filePos iPosition, lsize iByteLength);
	CLogFileCommandClose*	AddCloseCommand(void);
	CLogFileCommandDelete*	AddDeleteCommand(void);
	CLogFileCommandTruncate*	AddTruncateCommand(filePos iSize);
};


CLogFile* LogFile(CAbstractFile* pcFile);


#endif // __LOG_FILE_H__

