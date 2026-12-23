#include "BaseLib/GlobalMemory.h"
#include "BaseLib/FileUtil.h"
#include "BaseLib/Logger.h"
#include "BaseLib/PackFilePacker.h"
#include "TestLib/Assert.h"
#include "TestLib/AssertFile.h"


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestPackFilesPackerSimple(void)
{
	CFileUtil			cFileUtil;
	CPackFilePacker		cPacker;
	
	cFileUtil.RemoveDir("Output" _FS_ "Packer");
	cFileUtil.MakeDir("Output" _FS_ "Packer");
	cFileUtil.MakeDir("Output" _FS_ "Packer" _FS_ "Sounds");

	//Textures.PAK packs an empty directory, which git can't hold, so it's made here.
	cFileUtil.MakeDir("Output" _FS_ "PackerEmpty");

	AssertTrue(cPacker.Pack("Output" _FS_ "Packer" _FS_ "Sounds" _FS_ "Cheese.PAK", "Input" _FS_ "Game1" _FS_ "PAK" _FS_ "Cheese"));
	AssertFile("Input" _FS_ "Game2" _FS_ "Sounds" _FS_ "Cheese.PAK", "Output" _FS_ "Packer" _FS_ "Sounds" _FS_ "Cheese.PAK");

	AssertTrue(cPacker.Pack("Output" _FS_ "Packer" _FS_ "Sounds" _FS_ "Santa.PAK", "Input" _FS_ "Game1" _FS_ "PAK" _FS_ "Santa"));
	AssertFile("Input" _FS_ "Game2" _FS_ "Sounds" _FS_ "Santa.PAK", "Output" _FS_ "Packer" _FS_ "Sounds" _FS_ "Santa.PAK");

	AssertTrue(cPacker.Pack("Output" _FS_ "Packer" _FS_ "Models.PAK", "Input" _FS_ "Game1" _FS_ "PAK" _FS_ "Models"));
	AssertFile("Input" _FS_ "Game2" _FS_ "Models.PAK", "Output" _FS_ "Packer" _FS_ "Models.PAK");

	AssertTrue(cPacker.Pack("Output" _FS_ "Packer" _FS_ "Sounds.PAK", "Input" _FS_ "Game1" _FS_ "PAK" _FS_ "Sounds"));
	AssertFile("Input" _FS_ "Game2" _FS_ "Sounds.PAK", "Output" _FS_ "Packer" _FS_ "Sounds.PAK");

	AssertTrue(cPacker.Pack("Output" _FS_ "Packer" _FS_ "Textures.PAK", "Output" _FS_ "PackerEmpty"));
	AssertFile("Input" _FS_ "Game2" _FS_ "Textures.PAK", "Output" _FS_ "Packer" _FS_ "Textures.PAK");

	AssertTrue(cPacker.Pack("Output" _FS_ "Packer" _FS_ "Videos.PAK", "Input" _FS_ "Game1" _FS_ "PAK" _FS_ "Videos"));
	AssertFile("Input" _FS_ "Game2" _FS_ "Videos.PAK", "Output" _FS_ "Packer" _FS_ "Videos.PAK");

	cPacker.Unpack("Output" _FS_ "Packer" _FS_ "Sounds" _FS_ "Cheese.PAK", "Output" _FS_ "Packer");
	AssertFile("Input" _FS_ "Game1" _FS_ "PAK" _FS_ "Cheese" _FS_ "Scream.txt", "Output" _FS_ "Packer" _FS_ "Scream.txt");
	AssertFile("Input" _FS_ "Game1" _FS_ "PAK" _FS_ "Cheese" _FS_ "Moose.txt", "Output" _FS_ "Packer" _FS_ "Moose.txt");

	cFileUtil.RemoveDir("Output" _FS_ "Packer");
	cFileUtil.RemoveDir("Output" _FS_ "PackerEmpty");
}


//////////////////////////////////////////////////////////////////////////
//
// A file that isn't a pack, or isn't there, is neither unpacked nor listed,
// and the folder it was to replace is kept; a pack that can't be written
// fails.
//
//////////////////////////////////////////////////////////////////////////
void TestPackFilesPackerFails(void)
{
	CFileUtil			cFileUtil;
	CPackFilePacker		cPacker;
	CChars				szList;
	SLogConfig			sLogConfig;
	char				szNotPack[] = "Input" _FS_ "Game1" _FS_ "PAK" _FS_ "Cheese" _FS_ "Scream.txt";
	char				szMissing[] = "Output" _FS_ "PackerFails" _FS_ "Missing.PAK";

	cFileUtil.RemoveDir("Output" _FS_ "PackerFails");
	cFileUtil.MakeDir("Output" _FS_ "PackerFails");
	cFileUtil.MakeDir("Output" _FS_ "PackerFails" _FS_ "Folder");

	sLogConfig = gcLogger.SetSilent();
	AssertFalse(cPacker.Unpack(szNotPack, "Output" _FS_ "PackerFails" _FS_ "Folder", true));
	AssertFalse(cPacker.Unpack(szMissing, "Output" _FS_ "PackerFails" _FS_ "Folder", true));
	AssertTrue(cFileUtil.Exists("Output" _FS_ "PackerFails" _FS_ "Folder"));

	szList.Init();
	AssertFalse(cPacker.List(szNotPack, &szList));
	AssertFalse(cPacker.List(szMissing, &szList));
	AssertTrue(szList.Empty());
	szList.Kill();

	//There is a folder where the pack is to go.
	AssertFalse(cPacker.Pack("Output" _FS_ "PackerFails" _FS_ "Folder", "Input" _FS_ "Game1" _FS_ "PAK" _FS_ "Cheese"));
	gcLogger.SetConfig(&sLogConfig);

	cFileUtil.RemoveDir("Output" _FS_ "PackerFails");
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestPackFilesPacker(void)
{
	BeginTests();
	MemoryInit();

	TestPackFilesPackerSimple();
	TestPackFilesPackerFails();

	MemoryKill();
	TestStatistics();
}

