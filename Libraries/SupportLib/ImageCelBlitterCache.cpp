#include "StandardLib/ClassDefines.h"
#include "ImageCelBlitterCache.h"


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CImageCelBlitterCache::Init(Ptr<CImage> pDestImage)
{
	PreInit();

	maBlitters.Init();
	mpDestImage = pDestImage;
	mpcDestination = NULL;

	PostInit();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CImageCelBlitterCache::Class(void)
{
	Transient();  //Made again, with its blitters, when it is needed: never saved, and a pointer to it is saved as NULL.
	M_Embedded(maBlitters);
	M_Pointer(mpDestImage);
	U_Pointer(mpcDestination);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CImageCelBlitterCache::Free(void)
{
}


//////////////////////////////////////////////////////////////////////////
//
// Never called: a cache is transient (Class).
//
//////////////////////////////////////////////////////////////////////////
bool CImageCelBlitterCache::Save(CObjectWriter* pcFile)
{
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CImageCelBlitterCache::Load(CObjectReader* pcFile)
{
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
Ptr<CImageBlitter> CImageCelBlitterCache::CreateImageBlitter(Ptr<CImageCel> pCel)
{
	return CreateImageBlitter(pCel, false);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
Ptr<CImageBlitter> CImageCelBlitterCache::CreateSizingImageBlitter(Ptr<CImageCel> pCel)
{
	return CreateImageBlitter(pCel, true);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
Ptr<CImageBlitter> CImageCelBlitterCache::CreateImageBlitter(Ptr<CImageCel> pCel, bool bAllowSizing)
{
	Ptr<CImageBlitter>	pImageBlitter;
	bool				bValid;

	ValidatePtr(pCel);

	pImageBlitter = GetImageBlitter(pCel);
	if (pImageBlitter.IsNotNull())
	{
		if (!pImageBlitter->AllowsSizing())
		{
			pImageBlitter->EnableSizing(&gcImageRowBlitterFactory);
		}
		return pImageBlitter;
	}

	pImageBlitter = OTMalloc<CImageBlitter>(pCel, mpDestImage);
	if (!pImageBlitter)
	{
		return NULL;
	}
	if (mpcDestination)
	{
		pImageBlitter->SetDestination(mpcDestination);
	}

	bValid = pImageBlitter->Configure(&gcImageRowBlitterFactory, bAllowSizing);
	if (!bValid)
	{
		return NULL;
	}

	maBlitters.Add(pImageBlitter);

	return pImageBlitter;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
Ptr<CImageBlitter> CImageCelBlitterCache::GetImageBlitter(Ptr<CImageCel> pCel)
{
	size	uiIndex;

	RemoveForgottenBlitters();
	uiIndex = FindCel((CImageCel*)pCel.Object());
	if (uiIndex == ARRAY_ELEMENT_NOT_FOUND)
	{
		return NULL;
	}
	return maBlitters.Get(uiIndex);
}


//////////////////////////////////////////////////////////////////////////
//
// The cel's blitter as a plain pointer, held by the cache, or NULL; sized
// if it can be, as CreateImageBlitter gives one it has (a destination's
// can't be).  A blitter whose cel was freed is never found (its cel is
// NULL), so the forgotten ones needn't be taken out first.
//
//////////////////////////////////////////////////////////////////////////
CImageBlitter* CImageCelBlitterCache::FindImageBlitter(CImageCel* pcCel)
{
	size			uiIndex;
	CImageBlitter*	pcBlitter;

	uiIndex = FindCel(pcCel);
	if (uiIndex == ARRAY_ELEMENT_NOT_FOUND)
	{
		return NULL;
	}
	pcBlitter = maBlitters.GetPlain(uiIndex);
	if (!pcBlitter->AllowsSizing())
	{
		pcBlitter->EnableSizing(&gcImageRowBlitterFactory);
	}
	return pcBlitter;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CImageCelBlitterCache::HasImageBlitter(Ptr<CImageCel> pCel)
{
	return GetImageBlitter(pCel).IsNotNull();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
size CImageCelBlitterCache::NumImageBlitters(void)
{
	RemoveForgottenBlitters();
	return maBlitters.NumElements();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CImageCelBlitterCache::Matches(Ptr<CImage> pImage)
{
	if (mpDestImage == pImage)
	{
		return true;
	}
	else
	{
		return false;
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
size CImageCelBlitterCache::FindCel(CImageCel* pcCel)
{
	size	i;

	//Plain pointers: a Ptr made and freed for each blitter looked at was most of a glyph's look up on the HCP65
	//(DRGViewPlan D-10).
	if (pcCel == NULL)
	{
		return ARRAY_ELEMENT_NOT_FOUND;
	}
	for (i = 0; i < maBlitters.NumElements(); i++)
	{
		if (maBlitters.GetPlain(i)->SourceCel() == pcCel)
		{
			return i;
		}
	}
	return ARRAY_ELEMENT_NOT_FOUND;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CImageCelBlitterCache::RemoveForgottenBlitters(void)
{
	size	i;

	i = maBlitters.NumElements();
	while (i > 0)
	{
		i--;
		if (maBlitters.GetPlain(i)->SourceCel() == NULL)
		{
			maBlitters.RemoveAt(i);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
Ptr<CImage> CImageCelBlitterCache::GetDestImage(void) const { return mpDestImage; }


//////////////////////////////////////////////////////////////////////////
//
// The cache's blitters draw into pcDestination (CImageBlitterDestination),
// which must outlive them.  Before any blitter is made.
//
//////////////////////////////////////////////////////////////////////////
void CImageCelBlitterCache::SetDestination(CImageBlitterDestination* pcDestination)
{
	mpcDestination = pcDestination;
}

