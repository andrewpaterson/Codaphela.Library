#ifndef __TEST_FILES_H__
#define __TEST_FILES_H__
#include "BaseLib/PrimitiveTypes.h"


//A test program's files: each one's entry point, its name, and whether it can be run in parts.  The program's main
//gives TestFilesArguments its arguments and, unless that says to stop, runs the files with TestFilesRun: every file,
//or -only Name[,Name]'s; -list prints each file's name and 1 if it can be run in parts (else 0), and runs nothing.
struct STestFile
{
	void		(*fTest)(void);
	const char*	szName;
	bool		bParts;
};


int		TestFilesArguments(int argc, char** argv, const char* szProgram, const STestFile* asFiles, size uiFiles);
void	TestFilesRun(const STestFile* asFiles, size uiFiles);


//A long test file can be run in parts, each in a process of its own (-part and -calls, CommonLibraries'
//Tests/RunParallel.py): its test functions are called through TEST_PART, counted from its entry point's
//TEST_PART_BEGIN.  A part runs the calls -calls lists (by their numbers, from 0) and with -rest n every call from n, or
//with -part p/n every n-th from the p-th; with neither, every call runs.  Only the files that can be run in parts run
//in a part.  With TEST_PART_TIMES in the environment each call's time and tests are printed ("TESTPART <file> <call>
//<seconds> <tests>"), which RunParallel.py keeps to share the calls out evenly next time; the calls a part leaves to
//the others are printed too ("TESTSKIP <file> <call>"), so it can check each call ran in one part.  TestPartLabel
//names the process's part, for what it writes beside the others: its log's name without Log.txt (TESTLIB_LOG), or ""
//for the whole run.
void		TestPartBegin(const char* szFile);
bool		TestPartStarts(void);
void		TestPartEnds(void);
const char*	TestPartLabel(void);


#define TEST_PART_BEGIN(szFile)		TestPartBegin(szFile)
#define TEST_PART(call)				do { if (TestPartStarts()) { call; TestPartEnds(); } } while (0)


#endif // __TEST_FILES_H__

