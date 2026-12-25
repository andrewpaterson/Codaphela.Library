#include "Logger.h"
#include "LogString.h"
#include "IndexTreeHelper.h"
#include "IndexedFiles.h"
#include "IndexTreeWriter.h"
#include "IndexTreeChildNode.h"
#include "IndexTreeFile.h"
#include "IndexTreeNodeFile.h"


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CIndexTreeWriter::Write(CIndexTreeMemory* pcIndexTreeMemory, char* szDirectory)
{
	CDurableFileController	cController;
	CIndexTreeFile			cIndexTreeFile;
	CIndexTreeHelper		cHelper;
	bool					bResult;
	bool					bPaths;

	bPaths = cHelper.Init(szDirectory, NULL, NULL, false);
	if (!cController.Init(cHelper.GetPrimaryDirectory(), cHelper.GetBackupDirectory()) || !bPaths || !cController.Begin())
	{
		//Nothing is begun: the controller, initialised even when its Init fails, and the helper are all there is.
		cController.Kill();
		cHelper.Kill(false);
		return false;
	}

	bResult = cIndexTreeFile.Init(&cController, NULL, pcIndexTreeMemory->ReverseKeys());
	if (bResult)
	{
		bResult = RecurseAllocate(pcIndexTreeMemory->GetRoot(), &cIndexTreeFile, cIndexTreeFile.GetRoot());
	}
	if (bResult)
	{
		bResult = RecurseWrite(&cIndexTreeFile, cIndexTreeFile.GetRoot());
	}

	if (bResult)
	{
		bResult = cController.End();
	}
	if (bResult)
	{
		cIndexTreeFile.Kill();
	}
	else
	{
		//If End failed part way its marks are left in the directory, for the next controller there to recover from.
		cController.Abort();
		cIndexTreeFile.Discard();
	}
	cController.Kill();
	cHelper.Kill(false);
	//noinspection KillPaths: Discard kills cIndexTreeFile when the write failed.
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CIndexTreeWriter::RecurseAllocate(CIndexTreeNodeMemory* pcMemoryNode, CIndexTreeFile* pcFileTree, CIndexTreeNodeFile* pcFileNode)
{
	size						i;
	CIndexTreeNodeMemory*		pcMemoryChild;
	CIndexTreeNodeFile*			pcFileChild;
	void*						pvObject;
	size						iChildFirstIndex;
	size						iChildLastIndex;
	size						iChildDataSize;
	size						iFirstIndex;
	size						iLastIndex;

	pvObject = pcMemoryNode->GetDataPtr();
	if (pvObject != NULL)
	{
		pcFileNode->SetData(pvObject, pcMemoryNode->GetDataSize());
	}

	if (pcMemoryNode->HasNodes())
	{
		iFirstIndex = pcMemoryNode->GetFirstIndex();
		iLastIndex = pcMemoryNode->GetLastIndex();
		for (i = iFirstIndex; i <= iLastIndex; i++)
		{
			pcMemoryChild = pcMemoryNode->GetNode(i - iFirstIndex);
			if (pcMemoryChild != NULL)
			{
				iChildDataSize = pcMemoryChild->GetDataSize();

				if (pcMemoryChild->HasNodes())
				{
					iChildFirstIndex = pcMemoryChild->GetFirstIndex();
					iChildLastIndex = pcMemoryChild->GetLastIndex();

					pcFileChild = pcFileTree->ParentPut(pcFileNode, i, iChildDataSize, (uint8)iChildFirstIndex, (uint8)iChildLastIndex);
				}
				else
				{
					pcFileChild = pcFileTree->ParentPut(pcFileNode, i, iChildDataSize);
				}

				if (pcFileChild == NULL)
				{
					//The directory had a tree with a key that starts the same.
					return false;
				}
				if (!RecurseAllocate(pcMemoryChild, pcFileTree, pcFileChild))
				{
					return false;
				}
			}
		}
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CIndexTreeWriter::RecurseWrite(CIndexTreeFile* pcFileTree, CIndexTreeNodeFile* pcFileNode)
{
	size						i;
	CIndexTreeChildNode*		pcFileChild;
	CIndexTreeNodeFile*			pcMemoryChild;
	bool						bResult;
	CIndexTreeChildNode*		apcChildren;
	size						iNumNodes;

	if (pcFileNode->HasNodes())
	{
		iNumNodes = pcFileNode->NumIndexes();
		apcChildren = pcFileNode->GetNodes();
		for (i = 0; i < iNumNodes; i++)
		{
			pcFileChild = &apcChildren[i];
			if (pcFileChild != NULL)
			{
				if (pcFileChild->IsMemory())
				{
					pcMemoryChild = pcFileChild->u.mpcMemory;

					bResult = RecurseWrite(pcFileTree, pcMemoryChild);
					if (!bResult)
					{
						return false;
					}
				}
				else if (pcFileChild->IsFile())
				{
					return gcLogger.Error2(__METHOD__, " Should not be file bases nodes during memory tree write.", NULL);
				}
			}
		}
	}

	bResult = pcFileTree->Write(pcFileNode);
	if (!bResult)
	{
		return false;
	}
	pcFileNode->SetDirtyNode(false);
	return true;
}

