; FatVolume.cpp's reading for the W65C816, with the compiler's calling convention (see FatInfoSectorCacheW65C816.asm):
; mounting and unmounting, finding entries and querying directories, following and reading clusters, and the getters.
; The public functions keep their names; the protected ones are local labels here, called with jsl as the C++ calls
; them (only CFatVolume calls them).  FAT12 isn't supported (as in the C++): only FAT16 and FAT32 volumes are mounted.
; Writing (allocating and freeing clusters, creating, updating and freeing entries, mkdir, delete, rename) is
; FatVolume.cpp's C++, which leaves out only the functions here (#ifndef __W65C816_ASSEMBLY__ round each), so the HCP65
; kernal can keep it in main memory as seldom code (HCP65's Kernal/SeldomCodePlan.txt D).
;
; Every function here has the same frame (F_FRAME bytes), so the helpers (jsr, within this one section) find this,
; the current sector cache and their scratch in the same places:
;
;   F_POINTER	scratch pointer
;   F_CACHE		an SFatCache: the sector ReadCache last read (its pointer, then its stamp)
;   F_SECTOR	a sector
;   F_OFFSET	an offset in a sector
;   F_CLUSTER	a cluster
;   F_WORK, F_WORK2	scratch
;   F_DEVICE, F_FUNCTION	the device and one of its virtual functions (DeviceFunction)
;   F_LOCALS...	each function's own
;
; this is at F_THIS and the arguments follow it (F_ARGUMENT + their offset: pointers and 32 bit values take 4
; bytes, 16 bit values, bools and enums 2).  Sector, cluster and offset arithmetic is shifts and masks: Mount only
; mounts volumes whose sector and cluster sizes are powers of two.

		.include "FatW65C816.inc"

VTABLE_PAGE_SIZE	= 24					; CFileDrive's virtual GetPageSize (after Kill, Read, Read (sectors), Write,
											; Write (sectors) and Erase).

F_POINTER		= 1
F_CACHE			= 5				; 8 bytes: pvCachedSector, uiTimeStamp.
F_SECTOR		= 13
F_OFFSET		= 17
F_CLUSTER		= 21
F_WORK			= 25
F_WORK2			= 29
F_DEVICE		= 33
F_FUNCTION		= 37
F_COUNT			= 41				; RootDirectorySector's and RootDirectorySectorsBefore's loop count.
F_LOCALS		= 47
F_FRAME			= 120
F_THIS			= F_FRAME + 6
F_ARGUMENT		= F_FRAME + 10


		.section text.FatVolumeW65C816


; The frame (F_FRAME bytes) for a function called with jsl: jsr'd straight after its label.  The return address (the
; jsr's 2 bytes) is moved below the frame.
Enter:
		.width (A, X), 16
		.relax
		ply
		phd
		tsc
		sec
		sbc F_FRAME
		tcs
		tcd
		phy
		rts


; Leaves a function with A (and X) as its result.
Leave:
		.width (A, X), 16
		tay
		tdc
		clc
		adc F_FRAME
		tcs
		tya
		pld
		rtl


; Copies this's 32 bit member at offset Y to the frame at D + X.
GetMember32:
		.width (A, X), 16
		lda [[D + F_THIS]:24 + Y]
		sta [D + 0 + X]
		iny
		iny
		lda [[D + F_THIS]:24 + Y]
		sta [D + 2 + X]
		rts


; Copies the frame's D + X to this's 32 bit member at offset Y.
SetMember32:
		.width (A, X), 16
		lda [D + 0 + X]
		sta [[D + F_THIS]:24 + Y]
		iny
		iny
		lda [D + 2 + X]
		sta [[D + F_THIS]:24 + Y]
		rts


; this's 32 bit member at offset Y in A (low) and X (high).
LoadMember32:
		.width (A, X), 16
		iny
		iny
		lda [[D + F_THIS]:24 + Y]
		tax
		dey
		dey
		lda [[D + F_THIS]:24 + Y]
		rts


; this's 16 bit member at offset Y (an 8 bit member's high byte cleared with and 0xFF after).
LoadMember16:
		.width (A, X), 16
		lda [[D + F_THIS]:24 + Y]
		rts


; Z set if the volume is FAT32.
IsFat32:
		.width (A, X), 16
		ldy CFatVolume_meFileSystem
		lda [[D + F_THIS]:24 + Y]
		cmp FAT_FS_TYPE_FAT32
		rts


; &this->mcSectorCache into F_WORK2.
SectorCache:
		.width (A, X), 16
		lda [D + F_THIS]
		clc
		adc CFatVolume_mcSectorCache
		sta [D + F_WORK2]
		lda [D + F_THIS + 2]
		adc 0
		sta [D + F_WORK2 + 2]
		rts


; Reads sector F_SECTOR into the sector cache: its SFatCache into F_CACHE.  Carry set (A = FAT_CANNOT_READ_MEDIA) if
; it couldn't be read.  (READ_SECTOR.)
ReadCache:
		.width (A, X), 16
		jsr SectorCache
		pei [D + F_SECTOR + 2]
		pei [D + F_SECTOR]
		pea 0
		tdc
		clc
		adc F_CACHE
		pha
		pei [D + F_WORK2 + 2]
		pei [D + F_WORK2]
		jsl _CFatInfoSectorCache__ReadSector
		tsc
		clc
		adc 12
		tcs
		lda [D + F_CACHE]
		ora [D + F_CACHE + 2]
		bne ReadCacheRead
		lda FAT_CANNOT_READ_MEDIA
		sec
		rts
ReadCacheRead:
		clc
		rts


; Pushes F_CACHE (an SFatCache, by value) and &mcSectorCache, then calls the CFatInfoSectorCache function at X (low)
; and A (bank, as A's low byte): jsr'd to by the helpers below.  Returns what it returns, in A.
CacheCall:
		.width (A, X), 16
		stx [D + F_FUNCTION]
		sta [D + F_FUNCTION + 2]
		jsr SectorCache
		pei [D + F_CACHE + 6]
		pei [D + F_CACHE + 4]
		pei [D + F_CACHE + 2]
		pei [D + F_CACHE]
		pei [D + F_WORK2 + 2]
		pei [D + F_WORK2]
		phk
		per CacheCallReturn - 1
		jsr CallFunction
CacheCallReturn:
		.width (A, X), 16
		tay
		tsc
		clc
		adc 12
		tcs
		tya
		rts


; mcSectorCache.Dirty(F_CACHE).
DirtyCache:
		.width (A, X), 16
		ldx _CFatInfoSectorCache__Dirty & 0xFFFF
		lda _CFatInfoSectorCache__Dirty >> 16
		bra CacheCall


; mcSectorCache.Lock(F_CACHE).
LockCache:
		.width (A, X), 16
		ldx _CFatInfoSectorCache__Lock & 0xFFFF
		lda _CFatInfoSectorCache__Lock >> 16
		bra CacheCall


; ValidateFatCache(F_CACHE): A = FAT_SUCCESS (carry clear) or FAT_INVALID_FAT_CACHE (carry set).
ValidateCache:
		.width (A, X), 16
		ldx _CFatInfoSectorCache__ValidateTimeStamp & 0xFFFF
		lda _CFatInfoSectorCache__ValidateTimeStamp >> 16
		jsr CacheCall
		and 0xFF
		beq ValidateCacheInvalid
		lda FAT_SUCCESS
		clc
		rts
ValidateCacheInvalid:
		lda FAT_INVALID_FAT_CACHE
		sec
		rts


; Goes to F_FUNCTION (an address, not - 1) as rtl does: the caller pushed the arguments and its return address (phk,
; per), and jsr'd here; this jsr's return address is dropped.
CallFunction:
		.width (A, X), 16
		ply
		sep m
		lda [D + F_FUNCTION + 2]
		pha
		rep m
		lda [D + F_FUNCTION]
		dec A
		pha
		rtl


; The device (mpcDevice) into F_DEVICE and the address of its virtual function at offset Y in its vtable into
; F_FUNCTION.
DeviceFunction:
		.width (A, X), 16
		phy
		ldy CFatVolume_mpcDevice
		ldx F_DEVICE
		jsr GetMember32
		lda [[D + F_DEVICE]:24]
		sta [D + F_FUNCTION]
		ldy 2
		lda [[D + F_DEVICE]:24 + Y]
		sta [D + F_FUNCTION + 2]
		ply
		lda [[D + F_FUNCTION]:24 + Y]
		tax
		iny
		iny
		lda [[D + F_FUNCTION]:24 + Y]
		sta [D + F_FUNCTION + 2]
		stx [D + F_FUNCTION]
		rts


; F_SECTOR = the first sector of cluster F_CLUSTER: ((F_CLUSTER - 2) << muiSectorsPerClusterShift) + muiFirstDataSector.
FirstSector:
		.width (A, X), 16
		lda [D + F_CLUSTER]
		sec
		sbc 2
		sta [D + F_SECTOR]
		lda [D + F_CLUSTER + 2]
		sbc 0
		sta [D + F_SECTOR + 2]
		ldy CFatVolume_muiSectorsPerClusterShift
		lda [[D + F_THIS]:24 + Y]
		and 0xFF
		tax
FirstSectorShift:
		dex
		bmi FirstSectorAdd
		asl [D + F_SECTOR]
		rol [D + F_SECTOR + 2]
		bra FirstSectorShift
FirstSectorAdd:
		ldy CFatVolume_muiFirstDataSector
		ldx F_SECTOR
		bra AddMember32


; D + X += this's 32 bit member at offset Y.
AddMember32:
		.width (A, X), 16
		clc
		lda [D + 0 + X]
		adc [[D + F_THIS]:24 + Y]
		sta [D + 0 + X]
		iny
		iny
		lda [D + 2 + X]
		adc [[D + F_THIS]:24 + Y]
		sta [D + 2 + X]
		rts


; The FAT entry of cluster F_CLUSTER: its sector in F_SECTOR and its offset in that sector in F_OFFSET.
; (CalculateFATIndexAndOffset: the index is the cluster * 2 on FAT16 and * 4 on FAT32.)
FatEntryPlace:
		.width (A, X), 16
		lda [D + F_CLUSTER]
		asl A
		sta [D + F_OFFSET]
		lda [D + F_CLUSTER + 2]
		rol A
		sta [D + F_OFFSET + 2]
		jsr IsFat32
		bne FatEntryPlaced
		asl [D + F_OFFSET]
		rol [D + F_OFFSET + 2]
FatEntryPlaced:
		lda [D + F_OFFSET]
		sta [D + F_SECTOR]
		lda [D + F_OFFSET + 2]
		sta [D + F_SECTOR + 2]
		ldy CFatVolume_muiBytesPerSectorShift
		lda [[D + F_THIS]:24 + Y]
		and 0xFF
		tax
FatEntryShift:
		dex
		bmi FatEntryShifted
		lsr [D + F_SECTOR + 2]
		ror [D + F_SECTOR]
		bra FatEntryShift
FatEntryShifted:
		ldy CFatVolume_muiNoOfReservedSectors
		ldx F_SECTOR
		jsr AddMember32
		ldy CFatVolume_muiBytesPerSector
		lda [[D + F_THIS]:24 + Y]
		dec A
		and [D + F_OFFSET]
		sta [D + F_OFFSET]
		stz [D + F_OFFSET + 2]
		rts


; Carry set if X (high) and A (low) is the end of a chain (FatIsEOFEntry): 0xFFF8 or more on FAT16, 0x0FFFFFF8 or
; more on FAT32.  Keeps A and X.
IsEndOfChain:
		.width (A, X), 16
		sta [D + F_WORK]
		stx [D + F_WORK + 2]
		jsr IsFat32
		beq IsEndOfChain32
		ldy CFatVolume_meFileSystem
		lda [[D + F_THIS]:24 + Y]
		cmp FAT_FS_TYPE_FAT16
		bne IsEndOfChainNo
		lda [D + F_WORK + 2]
		bne IsEndOfChainYes
		lda [D + F_WORK]
		cmp 0xFFF8
		bra IsEndOfChainReturn
IsEndOfChain32:
		lda [D + F_WORK + 2]
		cmp 0x0FFF
		bne IsEndOfChainReturn
		lda [D + F_WORK]
		cmp 0xFFF8
		bra IsEndOfChainReturn
IsEndOfChainYes:
		sec
		bra IsEndOfChainReturn
IsEndOfChainNo:
		clc
IsEndOfChainReturn:
		lda [D + F_WORK]
		ldx [D + F_WORK + 2]
		rts


; Reads the FAT entry at F_SECTOR and F_OFFSET into F_CLUSTER (ReadFat16Entry, ReadFat32Entry).  Carry set (A the
; error) if it couldn't be read.
ReadFatEntryHere:
		.width (A, X), 16
		jsr ReadCache
		bcs ReadFatEntryReturn
		lda [D + F_CACHE]
		clc
		adc [D + F_OFFSET]
		sta [D + F_POINTER]
		lda [D + F_CACHE + 2]
		adc 0
		sta [D + F_POINTER + 2]
		lda [[D + F_POINTER]:24]
		sta [D + F_CLUSTER]
		stz [D + F_CLUSTER + 2]
		jsr IsFat32
		bne ReadFatEntryRead
		ldy 2
		lda [[D + F_POINTER]:24 + Y]
		and FAT32_CLUSTER_MASK >> 16
		sta [D + F_CLUSTER + 2]
ReadFatEntryRead:
		lda FAT_SUCCESS
		clc
ReadFatEntryReturn:
		rts


; F_CLUSTER = the cluster after F_CLUSTER in its chain (GetNextClusterEntry).  Carry set (A the error) if the FAT
; couldn't be read.
NextCluster:
		.width (A, X), 16
		jsr FatEntryPlace
		bra ReadFatEntryHere


; Stores X (high) and A (low) through the pointer at D + Y.
StoreThrough:
		.width (A, X), 16
		sty [D + F_WORK]
		phx
		ldx [D + F_WORK]
		sta [D + F_POINTER]
		lda [D + 0 + X]
		sta [D + F_WORK]
		lda [D + 2 + X]
		sta [D + F_WORK + 2]
		lda [D + F_POINTER]
		sta [[D + F_WORK]:24]
		pla
		ldy 2
		sta [[D + F_WORK]:24 + Y]
		rts


; The cluster a directory entry (the pointer at D + X) starts at, into F_CLUSTER (GetFirstClusterFromFatEntry: the
; high word only on FAT32; 0 for a NULL entry).
EntryFirstCluster:
		.width (A, X), 16
		stz [D + F_CLUSTER]
		stz [D + F_CLUSTER + 2]
		lda [D + 0 + X]
		sta [D + F_POINTER]
		lda [D + 2 + X]
		sta [D + F_POINTER + 2]
		ora [D + F_POINTER]
		beq EntryFirstClusterReturn
		ldy RAW_uiFirstClusterLowWord
		lda [[D + F_POINTER]:24 + Y]
		sta [D + F_CLUSTER]
		jsr IsFat32
		bne EntryFirstClusterReturn
		ldy RAW_uiFirstClusterHighWord
		lda [[D + F_POINTER]:24 + Y]
		sta [D + F_CLUSTER + 2]
EntryFirstClusterReturn:
		rts


; Z set if the directory entry at the pointer in D + X is NULL or starts at cluster 0 (both words 0: the root).
IsRootEntry:
		.width (A, X), 16
		lda [D + 0 + X]
		sta [D + F_POINTER]
		lda [D + 2 + X]
		sta [D + F_POINTER + 2]
		ora [D + F_POINTER]
		beq IsRootEntryReturn
		ldy RAW_uiFirstClusterLowWord
		lda [[D + F_POINTER]:24 + Y]
		ldy RAW_uiFirstClusterHighWord
		ora [[D + F_POINTER]:24 + Y]
IsRootEntryReturn:
		rts


; F_SECTOR = the first sector of the FAT16 root directory: muiNoOfReservedSectors + muiNoOfFatTables * muiFatSize
; (GetRootDirectorySector, CalculateRootSector's FAT16 half).
RootDirectorySector:
		.width (A, X), 16
		stz [D + F_SECTOR]
		stz [D + F_SECTOR + 2]
		ldy CFatVolume_muiNoOfFatTables
		lda [[D + F_THIS]:24 + Y]
		and 0xFF
		sta [D + F_COUNT]
RootDirectoryTables:
		dec [D + F_COUNT]
		bmi RootDirectoryReserved
		ldy CFatVolume_muiFatSize
		ldx F_SECTOR
		jsr AddMember32
		bra RootDirectoryTables
RootDirectoryReserved:
		ldy CFatVolume_muiNoOfReservedSectors
		ldx F_SECTOR
		jmp AddMember32


; Returns 0, or 1 (a bool).
ReturnFalse:
		.width (A, X), 16
		lda 0
		ldx 0
		jmp Leave
ReturnTrue:
		.width (A, X), 16
		lda 1
		ldx 0
		jmp Leave


; Getters: each the 32 bit member at the offset in X (Getter32) or the 16 bit one (Getter16) or the byte (Getter8).
; (X: Enter keeps it, not Y.)
Getter32:
		.width (A, X), 16
		jsr Enter
		txy
		jsr LoadMember32
		jmp Leave
Getter16:
		.width (A, X), 16
		jsr Enter
		txy
		jsr LoadMember16
		ldx 0
		jmp Leave
Getter8:
		.width (A, X), 16
		jsr Enter
		txy
		jsr LoadMember16
		and 0xFF
		ldx 0
		jmp Leave

		.global _CFatVolume__GetID
_CFatVolume__GetID:
		.width (A, X), 16
		ldx CFatVolume_muiID
		bra Getter32
		.global _CFatVolume__GetFatSize
_CFatVolume__GetFatSize:
		.width (A, X), 16
		ldx CFatVolume_muiFatSize
		bra Getter32
		.global _CFatVolume__GetRootCluster
_CFatVolume__GetRootCluster:
		.width (A, X), 16
		ldx CFatVolume_muiRootCluster
		bra Getter32
		.global _CFatVolume__GetRootSector
_CFatVolume__GetRootSector:
		.width (A, X), 16
		ldx CFatVolume_muiRootSector
		bra Getter32
		.global _CFatVolume__GetFirstDataSector
_CFatVolume__GetFirstDataSector:
		.width (A, X), 16
		ldx CFatVolume_muiFirstDataSector
		bra Getter32
		.global _CFatVolume__GetNoOfSectors
_CFatVolume__GetNoOfSectors:
		.width (A, X), 16
		ldx CFatVolume_muiNoOfSectors
		bra Getter32
		.global _CFatVolume__GetNumClusters
_CFatVolume__GetNumClusters:
		.width (A, X), 16
		ldx CFatVolume_muiNoOfClusters
		bra Getter32
		.global _CFatVolume__GetNextFreeCluster
_CFatVolume__GetNextFreeCluster:
		.width (A, X), 16
		ldx CFatVolume_muiNextFreeCluster
		bra Getter32
		.global _CFatVolume__GetTotalFreeClusters
_CFatVolume__GetTotalFreeClusters:
		.width (A, X), 16
		ldx CFatVolume_muiTotalFreeClusters
		bra Getter32
		.global _CFatVolume__GetFileSystemInfoSector
_CFatVolume__GetFileSystemInfoSector:
		.width (A, X), 16
		ldx CFatVolume_muiFileSystemInfoSector
		bra Getter32
		.global _CFatVolume__GetFileDrive
_CFatVolume__GetFileDrive:
		.width (A, X), 16
		ldx CFatVolume_mpcDevice
		bra Getter32
		.global _CFatVolume__GetRootDirectorySectors
_CFatVolume__GetRootDirectorySectors:
		.width (A, X), 16
		ldx CFatVolume_muiRootDirectorySectors
		bra Getter16
		.global _CFatVolume__GetFileSystemType
_CFatVolume__GetFileSystemType:
		.width (A, X), 16
		ldx CFatVolume_meFileSystem
		bra Getter16
		.global _CFatVolume__GetNoOfFatTables
_CFatVolume__GetNoOfFatTables:
		.width (A, X), 16
		ldx CFatVolume_muiNoOfFatTables
		bra Getter8


; CFatInfoSectorCache* CFatVolume::GetSectorCache(void)
		.global _CFatVolume__GetSectorCache
_CFatVolume__GetSectorCache:
		.width (A, X), 16
		jsr Enter
		jsr SectorCache
		lda [D + F_WORK2]
		ldx [D + F_WORK2 + 2]
		jmp Leave


; const char* CFatVolume::GetLabel(void) const
		.global _CFatVolume__GetLabel
_CFatVolume__GetLabel:
		.width (A, X), 16
		jsr Enter
		jsr PushLabel
		jsl _CCharsBase__T_C6CChars_C10CArrayChar__Text__K
		ply
		ply
		jmp Leave


; Pushes &mszLabel (the return address moved over it).
PushLabel:
		.width (A, X), 16
		ply
		lda [D + F_THIS]
		clc
		adc CFatVolume_mszLabel
		tax
		lda [D + F_THIS + 2]
		adc 0
		pha
		phx
		phy
		rts


; uint32 CFatVolume::GetPageSize(void): mpcDevice->GetPageSize()
		.global _CFatVolume__GetPageSize
_CFatVolume__GetPageSize:
		.width (A, X), 16
		jsr Enter
		jsr PageSize
		jmp Leave


; mpcDevice->GetPageSize() in A (low) and X (high).
PageSize:
		.width (A, X), 16
		ldy VTABLE_PAGE_SIZE
		jsr DeviceFunction
		pei [D + F_DEVICE + 2]
		pei [D + F_DEVICE]
		phk
		per PageSizeReturn - 1
		jsr CallFunction
PageSizeReturn:
		.width (A, X), 16
		ply
		ply
		rts


; bool CFatVolume::FatIsEOFEntry(fatEntry uiFat)
		.global _CFatVolume__FatIsEOFEntry
_CFatVolume__FatIsEOFEntry:
		.width (A, X), 16
		jsr Enter
		lda [D + F_ARGUMENT]
		ldx [D + F_ARGUMENT + 2]
		jsr IsEndOfChain
		bcs ReturnTrueShort
		jmp ReturnFalse
ReturnTrueShort:
		jmp ReturnTrue


; fatEntry CFatVolume::GetEndOfClusterMarker(void), GetBadClusterMarker(void) and GetClusterEntryMask(void): the
; FAT16 or FAT32 value (0 when the volume isn't mounted).  Each FAT16 value is its FAT32 one's low word, and the
; FAT32 ones' high words are all 0x0FFF.
		.global _CFatVolume__GetEndOfClusterMarker
_CFatVolume__GetEndOfClusterMarker:
		.width (A, X), 16
		jsr Enter
		lda FAT16_EOC
		bra FatMarker
		.global _CFatVolume__GetBadClusterMarker
_CFatVolume__GetBadClusterMarker:
		.width (A, X), 16
		jsr Enter
		lda FAT16_BAD_CLUSTER
		bra FatMarker
		.global _CFatVolume__GetClusterEntryMask
_CFatVolume__GetClusterEntryMask:
		.width (A, X), 16
		jsr Enter
		lda FAT16_CLUSTER_MASK
FatMarker:
		sta [D + F_WORK]
		ldy CFatVolume_meFileSystem
		lda [[D + F_THIS]:24 + Y]
		ldx FAT32_EOC >> 16
		cmp FAT_FS_TYPE_FAT32
		beq FatMarkerValue
		ldx 0
		cmp FAT_FS_TYPE_FAT16
		beq FatMarkerValue
		jmp ReturnFalse
FatMarkerValue:
		lda [D + F_WORK]
		jmp Leave


; uint32 CFatVolume::GetEntryCluster(SFatRawDirectoryEntry* psEntry): the entry's cluster masked with
; GetClusterEntryMask (both words, on FAT16 too).
		.global _CFatVolume__GetEntryCluster
_CFatVolume__GetEntryCluster:
		.width (A, X), 16
		jsr Enter
		ldy RAW_uiFirstClusterLowWord
		lda [[D + F_ARGUMENT]:24 + Y]
		sta [D + F_CLUSTER]
		ldy RAW_uiFirstClusterHighWord
		lda [[D + F_ARGUMENT]:24 + Y]
		sta [D + F_CLUSTER + 2]
		jsr IsFat32
		beq EntryCluster32
		ldy CFatVolume_meFileSystem
		lda [[D + F_THIS]:24 + Y]
		cmp FAT_FS_TYPE_FAT16
		beq EntryCluster16
		jmp ReturnFalse
EntryCluster32:
		lda [D + F_CLUSTER + 2]
		and FAT32_CLUSTER_MASK >> 16
		tax
		lda [D + F_CLUSTER]
		jmp Leave
EntryCluster16:
		lda [D + F_CLUSTER]
		ldx 0
		jmp Leave


; uint32 CFatVolume::CalculateFirstSectorOfCluster(uint32 uiCluster)
		.global _CFatVolume__CalculateFirstSectorOfCluster
_CFatVolume__CalculateFirstSectorOfCluster:
		.width (A, X), 16
		jsr Enter
		lda [D + F_ARGUMENT]
		sta [D + F_CLUSTER]
		lda [D + F_ARGUMENT + 2]
		sta [D + F_CLUSTER + 2]
		jsr FirstSector
		lda [D + F_SECTOR]
		ldx [D + F_SECTOR + 2]
		jmp Leave


; void CFatVolume::CalculateFATIndexAndOffset(uint32* puiOffsetInSector, uint32 uiClusterIndex, uint32* puiSector)
		.global _CFatVolume__CalculateFATIndexAndOffset
_CFatVolume__CalculateFATIndexAndOffset:
		.width (A, X), 16
		jsr Enter
		lda [D + F_ARGUMENT + 4]
		sta [D + F_CLUSTER]
		lda [D + F_ARGUMENT + 6]
		sta [D + F_CLUSTER + 2]
		jsr FatEntryPlace
		lda [D + F_OFFSET]
		ldx [D + F_OFFSET + 2]
		ldy F_ARGUMENT
		jsr StoreThrough
		lda [D + F_SECTOR]
		ldx [D + F_SECTOR + 2]
		ldy F_ARGUMENT + 8
		jsr StoreThrough
		jmp Leave


; SFatCache CFatVolume::ReadSector(uint32 uiFatInfoSector, bool bLock)
; this, the result pointer (F_ARGUMENT), the sector (F_ARGUMENT + 4), bLock (F_ARGUMENT + 8).
		.global _CFatVolume__ReadSector
_CFatVolume__ReadSector:
		.width (A, X), 16
		jsr Enter
		lda [D + F_ARGUMENT + 4]
		sta [D + F_SECTOR]
		lda [D + F_ARGUMENT + 6]
		sta [D + F_SECTOR + 2]
		jsr ReadLockedCache
		ldx 6
ReadSectorCopy:
		lda [D + F_CACHE + X]
		txy
		sta [[D + F_ARGUMENT]:24 + Y]
		dex
		dex
		bpl ReadSectorCopy
		lda [D + F_ARGUMENT]
		ldx [D + F_ARGUMENT + 2]
		jmp Leave


; ReadCache, then mcSectorCache.Lock(F_CACHE) if it was read and bLock (F_ARGUMENT + 8) is true.
ReadLockedCache:
		.width (A, X), 16
		jsr ReadCache
		bcs ReadLockedCacheReturn
		lda [D + F_ARGUMENT + 8]
		and 0xFF
		beq ReadLockedCacheReturn
		jsr LockCache
ReadLockedCacheReturn:
		rts


; void CFatVolume::DirtySector(SFatCache sCachedSector)
		.global _CFatVolume__DirtySector
_CFatVolume__DirtySector:
		.width (A, X), 16
		jsr Enter
		jsr ArgumentCache
		jsr DirtyCache
		jmp Leave


; F_CACHE = the SFatCache argument (F_ARGUMENT).
ArgumentCache:
		.width (A, X), 16
		ldx 6
ArgumentCacheCopy:
		lda [D + F_ARGUMENT + X]
		sta [D + F_CACHE + X]
		dex
		dex
		bpl ArgumentCacheCopy
		rts


; EFatCode CFatVolume::ValidateFatCache(SFatCache sCache)
		.global _CFatVolume__ValidateFatCache
_CFatVolume__ValidateFatCache:
		.width (A, X), 16
		jsr Enter
		jsr ArgumentCache
		jsr ValidateCache
		jmp Leave


; EFatCode CFatVolume::ReadFatEntry(uint32 uiOffsetInSector, uint32 uiClusterIndex, uint32 uiSector, fatEntry* puiFatEntry)
		.global _CFatVolume__ReadFatEntry
_CFatVolume__ReadFatEntry:
		.width (A, X), 16
		jsr Enter
		jsr IsFat32
		beq ReadFatEntryMounted
		ldy CFatVolume_meFileSystem
		lda [[D + F_THIS]:24 + Y]
		cmp FAT_FS_TYPE_FAT16
		beq ReadFatEntryMounted
		lda FAT_UNKNOWN_ERROR
		jmp Leave
ReadFatEntryMounted:
		lda [D + F_ARGUMENT]
		sta [D + F_OFFSET]
		lda [D + F_ARGUMENT + 2]
		sta [D + F_OFFSET + 2]
		lda [D + F_ARGUMENT + 8]
		sta [D + F_SECTOR]
		lda [D + F_ARGUMENT + 10]
		sta [D + F_SECTOR + 2]
		jsr ReadFatEntryHere
		bcs ReadFatEntryFailed
		lda [D + F_CLUSTER]
		ldx [D + F_CLUSTER + 2]
		ldy F_ARGUMENT + 12
		jsr StoreThrough
		lda FAT_SUCCESS
ReadFatEntryFailed:
		jmp Leave


; EFatCode CFatVolume::GetNextClusterEntry(uint32 uiCurrentCluster, fatEntry* puiNextCluster)
		.global _CFatVolume__GetNextClusterEntry
_CFatVolume__GetNextClusterEntry:
		.width (A, X), 16
		jsr Enter
		lda [D + F_ARGUMENT]
		sta [D + F_CLUSTER]
		lda [D + F_ARGUMENT + 2]
		sta [D + F_CLUSTER + 2]
		jsr NextCluster
		bcs GetNextClusterFailed
		lda [D + F_CLUSTER]
		ldx [D + F_CLUSTER + 2]
		ldy F_ARGUMENT + 4
		jsr StoreThrough
		lda FAT_SUCCESS
GetNextClusterFailed:
		jmp Leave


; EFatCode CFatVolume::Flush(void)
		.global _CFatVolume__Flush
_CFatVolume__Flush:
		.width (A, X), 16
		jsr Enter
		jsr FlushCaches
		jmp Leave


; mcSectorCache.Flush(): A = FAT_SUCCESS or FAT_CANNOT_WRITE_MEDIA.
FlushCaches:
		.width (A, X), 16
		jsr SectorCache
		pei [D + F_WORK2 + 2]
		pei [D + F_WORK2]
		jsl _CFatInfoSectorCache__Flush
		ply
		ply
		and 0xFF
		beq FlushCachesFailed
		lda FAT_SUCCESS
		rts
FlushCachesFailed:
		lda FAT_CANNOT_WRITE_MEDIA
		rts


; ------------------------------------------------------------------------------------------------------------------
; Directory queries (an SFatQueryState): QueryFirstEntry and QueryNextEntry (jsl, the C++'s arguments), the rest jsr
; helpers on the query at Q_QUERY and its current entry at Q_ENTRY.
; ------------------------------------------------------------------------------------------------------------------

Q_QUERY			= F_LOCALS			; The SFatQueryState*.
Q_ENTRY			= F_LOCALS + 4		; Its psCurrentEntryRaw.
Q_FIRST			= F_LOCALS + 10		; QueryNextEntry's bFirstEntry.
Q_PREVIOUS		= F_LOCALS + 12		; The sector the query leaves.
Q_COUNT			= F_LOCALS + 16
Q_SUM			= F_LOCALS + 18
Q_RESULT		= F_LOCALS + 20		; QueryResult's SFatDirectoryEntry**.


; Q_ENTRY = the query's psCurrentEntryRaw.
QueryEntry:
		.width (A, X), 16
		ldy SFatQueryState_psCurrentEntryRaw
		lda [[D + Q_QUERY]:24 + Y]
		sta [D + Q_ENTRY]
		ldy SFatQueryState_psCurrentEntryRaw + 2
		lda [[D + Q_QUERY]:24 + Y]
		sta [D + Q_ENTRY + 2]
		rts


; The query's 8 bit field at offset Y in A (and 0xFF'd).
QueryByte:
		.width (A, X), 16
		lda [[D + Q_QUERY]:24 + Y]
		and 0xFF
		rts


; Stores A's low byte in the query's 8 bit field at offset Y.
SetQueryByte:
		.width (A, X), 16
		sep m
		sta [[D + Q_QUERY]:24 + Y]
		rep m
		rts


; The current entry's byte at offset Y in A.
EntryByte:
		.width (A, X), 16
		lda [[D + Q_ENTRY]:24 + Y]
		and 0xFF
		rts


; The query's sBuffer into F_CACHE (for ValidateCache).
QueryCache:
		.width (A, X), 16
		ldx 6
QueryCacheCopy:
		txa
		clc
		adc SFatQueryState_sBuffer
		tay
		lda [[D + Q_QUERY]:24 + Y]
		sta [D + F_CACHE + X]
		dex
		dex
		bpl QueryCacheCopy
		rts


; F_CACHE into the query's sBuffer, and its sector pointer into psFirstEntryRaw and psCurrentEntryRaw (Q_ENTRY too).
SetQueryCache:
		.width (A, X), 16
		ldx 6
SetQueryCacheCopy:
		txa
		clc
		adc SFatQueryState_sBuffer
		tay
		lda [D + F_CACHE + X]
		sta [[D + Q_QUERY]:24 + Y]
		dex
		dex
		bpl SetQueryCacheCopy
		lda [D + F_CACHE]
		sta [D + Q_ENTRY]
		ldy SFatQueryState_psFirstEntryRaw
		sta [[D + Q_QUERY]:24 + Y]
		ldy SFatQueryState_psCurrentEntryRaw
		sta [[D + Q_QUERY]:24 + Y]
		lda [D + F_CACHE + 2]
		sta [D + Q_ENTRY + 2]
		ldy SFatQueryState_psFirstEntryRaw + 2
		sta [[D + Q_QUERY]:24 + Y]
		ldy SFatQueryState_psCurrentEntryRaw + 2
		sta [[D + Q_QUERY]:24 + Y]
		rts


; Reads sector F_SECTOR locked into the query's buffer and locks it in the query (psQuery->sBuffer = ReadSector(.., true);
; psQuery->Lock).  Carry set (A the error) if it couldn't.
QueryReadSector:
		.width (A, X), 16
		jsr ReadCache
		bcs QueryReadSectorReturn
		jsr LockCache
		jsr SetQueryCache
		pei [D + F_SECTOR + 2]
		pei [D + F_SECTOR]
		pei [D + Q_QUERY + 2]
		pei [D + Q_QUERY]
		jsl _SFatQueryState__Lock
		ply
		ply
		ply
		ply
		and 0xFF
		bne QueryReadSectorLocked
		lda FAT_NO_CACHE_LOCK
		sec
		rts
QueryReadSectorLocked:
		lda FAT_SUCCESS
		clc
QueryReadSectorReturn:
		rts


; F_SECTOR = the sector the query is in: the root directory's first (FAT16, cluster 0) plus uiCurrentSector, or its
; cluster's first plus uiCurrentSector's place in a cluster.
QuerySector:
		.width (A, X), 16
		ldy SFatQueryState_uiCurrentCluster
		lda [[D + Q_QUERY]:24 + Y]
		sta [D + F_CLUSTER]
		ldy SFatQueryState_uiCurrentCluster + 2
		ora [[D + Q_QUERY]:24 + Y]
		bne QuerySectorCluster
		jsr RootDirectorySector
		ldy SFatQueryState_uiCurrentSector
		lda [[D + Q_QUERY]:24 + Y]
		bra QuerySectorAdd
QuerySectorCluster:
		lda [[D + Q_QUERY]:24 + Y]
		sta [D + F_CLUSTER + 2]
		jsr FirstSector
		ldy CFatVolume_muiNoOfSectorsPerCluster
		lda [[D + F_THIS]:24 + Y]
		dec A
		ldy SFatQueryState_uiCurrentSector
		and [[D + Q_QUERY]:24 + Y]
QuerySectorAdd:
		clc
		adc [D + F_SECTOR]
		sta [D + F_SECTOR]
		bcc QuerySectorReturn
		inc [D + F_SECTOR + 2]
QuerySectorReturn:
		rts


; EFatCode QueryFirstEntry(SFatRawDirectoryEntry* psDirectoryEntry, uint8 attributes, SFatQueryState* psQuery, bool bBufferLocked)
QF_DIRECTORY	= F_ARGUMENT
QF_ATTRIBUTES	= F_ARGUMENT + 4
QF_QUERY		= F_ARGUMENT + 6
QF_LOCKED		= F_ARGUMENT + 10
QueryFirstEntry:
		.width (A, X), 16
		jsr Enter
		lda [D + QF_QUERY]
		sta [D + Q_QUERY]
		lda [D + QF_QUERY + 2]
		sta [D + Q_QUERY + 2]
		lda 0
		ldy SFatQueryState_auiLongFilename
		sta [[D + Q_QUERY]:24 + Y]
		lda [D + QF_DIRECTORY]
		ora [D + QF_DIRECTORY + 2]
		beq QueryFirstNotFile
		ldy RAW_uiAttributes
		lda [[D + QF_DIRECTORY]:24 + Y]
		and FAT_ATTR_DIRECTORY
		bne QueryFirstNotFile
		; An empty file has no first cluster either.
		lda FAT_NOT_A_DIRECTORY
		jmp Leave
QueryFirstNotFile:
		ldx QF_DIRECTORY
		jsr IsRootEntry
		bne QueryFirstDirectory
		ldy CFatVolume_muiRootCluster
		ldx F_CLUSTER
		jsr GetMember32
		ldy CFatVolume_muiRootSector
		ldx F_SECTOR
		jsr GetMember32
		bra QueryFirstSector
QueryFirstDirectory:
		ldx QF_DIRECTORY
		jsr EntryFirstCluster
		jsr FirstSector
QueryFirstSector:
		lda [D + F_CLUSTER]
		ldy SFatQueryState_uiCurrentCluster
		sta [[D + Q_QUERY]:24 + Y]
		lda [D + F_CLUSTER + 2]
		ldy SFatQueryState_uiCurrentCluster + 2
		sta [[D + Q_QUERY]:24 + Y]
		; The sector a walk of another directory left it in, which the entry may have been in, isn't kept locked.
		jsr KillQuery
		jsr QueryReadSector
		bcc QueryFirstRead
		jmp Leave
QueryFirstRead:
		lda [D + QF_ATTRIBUTES]
		ldy SFatQueryState_uiAttributes
		jsr SetQueryByte
		lda 0
		ldy SFatQueryState_uiCurrentSector
		sta [[D + Q_QUERY]:24 + Y]
		pea 1
		pei [D + QF_LOCKED]
		pei [D + Q_QUERY + 2]
		pei [D + Q_QUERY]
		pei [D + F_THIS + 2]
		pei [D + F_THIS]
		jsl QueryNextEntry
		tay
		tsc
		clc
		adc 12
		tcs
		tya
		jmp Leave


; EFatCode QueryNextEntry(SFatQueryState* psQuery, bool bBufferLocked, bool bFirstEntry)
QN_QUERY		= F_ARGUMENT
QN_FIRST		= F_ARGUMENT + 6
QueryNextEntry:
		.width (A, X), 16
		jsr Enter
		lda [D + QN_QUERY]
		sta [D + Q_QUERY]
		lda [D + QN_QUERY + 2]
		sta [D + Q_QUERY + 2]
		lda [D + QN_FIRST]
		and 0xFF
		sta [D + Q_FIRST]
QueryNextLoop:
		lda [D + Q_FIRST]
		bne QueryNextFirst
		jsr NextRawEntry
		cmp FAT_SHORT_NAME_FOUND
		bne QueryNextNotEnd
		lda FAT_SUCCESS
		jmp Leave
QueryNextNotEnd:
		cmp FAT_SUCCESS
		beq QueryNextEntryRead
		jmp Leave
QueryNextFirst:
		stz [D + Q_FIRST]
QueryNextEntryRead:
		jsr QueryEntry
		; A long name part that isn't free goes into the query's long name.
		ldy RAW_uiAttributes
		jsr EntryByte
		cmp FAT_ATTR_LONG_NAME
		bne QueryNextShort
		jsr IsFreeEntry
		beq QueryNextShort
		jsr LongNamePart
		ldy SFatQueryState_uiAttributes
		jsr QueryByte
		ldx 0
		cmp FAT_ATTR_LONG_NAME
		bne QueryNextPass
		inx
		bra QueryNextPass
QueryNextShort:
		ldy RAW_szShortName
		jsr EntryByte
		cmp FAT_DELETED_ENTRY
		bne QueryNextAttributes
		lda 0
		ldy SFatQueryState_uiSequence
		jsr SetQueryByte
QueryNextAttributes:
		; Each of hidden, system and volume the entry has, the query must ask for.
		ldx 0
		lda FAT_ATTR_HIDDEN
		jsr AttributeAllowed
		bcc QueryNextPass
		lda FAT_ATTR_SYSTEM
		jsr AttributeAllowed
		bcc QueryNextPass
		lda FAT_ATTR_VOLUME_ID
		jsr AttributeAllowed
		bcc QueryNextPass
		inx
QueryNextPass:
		; The directory's end is stopped at whatever attributes it has.
		ldy RAW_szShortName
		jsr EntryByte
		beq QueryNextFound
		cmp FAT_DELETED_ENTRY
		beq QueryNextLoopShort
		txa
		bne QueryNextFound
QueryNextLoopShort:
		jmp QueryNextLoop

QueryNextFound:
		; The long name belongs to this entry if all its parts (down to sequence 1) came just before it.
		ldy RAW_szShortName
		jsr EntryByte
		beq QueryNextLowerCase
		ldy SFatQueryState_uiSequence
		jsr QueryByte
		cmp 1
		bne QueryNextNoLongName
		jsr ShortNameChecksum
		ldy SFatQueryState_uiChecksum
		eor [[D + Q_QUERY]:24 + Y]
		and 0xFF
		beq QueryNextLowerCase
QueryNextNoLongName:
		lda 0
		ldy SFatQueryState_auiLongFilename
		sta [[D + Q_QUERY]:24 + Y]
QueryNextLowerCase:
		ldy SFatQueryState_auiLongFilename
		lda [[D + Q_QUERY]:24 + Y]
		bne QueryNextDone
		ldy RAW_uiReserved
		jsr EntryByte
		and FAT_LOWERCASE_EXTENSION | FAT_LOWERCASE_BASENAME
		beq QueryNextDone
		jsr LongNameFromShortName
QueryNextDone:
		lda 0
		ldy SFatQueryState_uiSequence
		jsr SetQueryByte
		ldy SFatQueryState_uiChecksum
		jsr SetQueryByte
		lda FAT_SUCCESS
		jmp Leave


; Carry clear if the current entry has attribute bit(s) A and the query asks for none of them (the entry doesn't
; pass).  Keeps X.
AttributeAllowed:
		.width (A, X), 16
		sta [D + Q_COUNT]
		ldy RAW_uiAttributes
		jsr EntryByte
		and [D + Q_COUNT]
		beq AttributeAllowedYes
		ldy SFatQueryState_uiAttributes
		jsr QueryByte
		and [D + Q_COUNT]
		beq AttributeAllowedNo
AttributeAllowedYes:
		sec
		rts
AttributeAllowedNo:
		clc
		rts


; Z set if the current entry is free: deleted or the directory's last (IsFreeDirectoryEntry).
IsFreeEntry:
		.width (A, X), 16
		ldy RAW_szShortName
		jsr EntryByte
		beq IsFreeEntryReturn
		cmp FAT_DELETED_ENTRY
IsFreeEntryReturn:
		rts


; The current entry's short name's checksum (FatLongEntryChecksum): in A.
ShortNameChecksum:
		.width (A, X), 16
		lda [D + Q_ENTRY]
		clc
		adc RAW_szShortName
		sta [D + F_POINTER]
		lda [D + Q_ENTRY + 2]
		adc 0
		sta [D + F_POINTER + 2]
		; Falls into Checksum.


; FatLongEntryChecksum of the 11 bytes at F_POINTER: in A (F_COUNT is its scratch: any function may call it).
Checksum:
		.width (A, X), 16
		stz [D + F_COUNT]
		ldy 0
ChecksumNext:
		lda [D + F_COUNT]
		lsr A
		bcc ChecksumEven
		ora 0x80
ChecksumEven:
		sta [D + F_COUNT]
		lda [[D + F_POINTER]:24 + Y]
		and 0xFF
		clc
		adc [D + F_COUNT]
		and 0xFF
		sta [D + F_COUNT]
		iny
		cpy 11
		bne ChecksumNext
		lda [D + F_COUNT]
		rts


; ConstructQueryLongFileNameFromShortName: ConstructFatLongFileNameFromShortName(auiLongFilename, szShortName,
; uiReserved & FAT_LOWERCASE_BASENAME, uiReserved & FAT_LOWERCASE_EXTENSION).
LongNameFromShortName:
		.width (A, X), 16
		ldy RAW_uiReserved
		jsr EntryByte
		and FAT_LOWERCASE_EXTENSION
		jsr PushBool
		ldy RAW_uiReserved
		jsr EntryByte
		and FAT_LOWERCASE_BASENAME
		jsr PushBool
		lda [D + Q_ENTRY]
		clc
		adc RAW_szShortName
		tax
		lda [D + Q_ENTRY + 2]
		adc 0
		pha
		phx
		lda [D + Q_QUERY]
		clc
		adc SFatQueryState_auiLongFilename
		tax
		lda [D + Q_QUERY + 2]
		adc 0
		pha
		phx
		jsl _ConstructFatLongFileNameFromShortName__FPjPcbb
		tsc
		clc
		adc 12
		tcs
		rts


; Pushes A as a bool (1 if it isn't 0), the return address moved over it.
PushBool:
		.width (A, X), 16
		ply
		cmp 0
		beq PushBoolFalse
		lda 1
PushBoolFalse:
		pha
		phy
		rts


; ProcessQueryLongFileNameEntry: the current entry is a long name part.
LongNamePart:
		.width (A, X), 16
		ldy LFN_uiSequence
		jsr EntryByte
		sta [D + Q_COUNT]
		and FAT_FIRST_LFN_ENTRY
		beq LongNamePartCheck
		; The last part (the first in the directory): the name's end is a 0.
		lda [D + Q_COUNT]
		eor FAT_FIRST_LFN_ENTRY
		inc A
		ldy SFatQueryState_uiSequence
		jsr SetQueryByte
		ldy LFN_uiChecksum
		jsr EntryByte
		ldy SFatQueryState_uiChecksum
		jsr SetQueryByte
		ldy SFatQueryState_uiSequence
		jsr QueryByte
		dec A
		jsr TimesThirteen
		cmp FAT_MAX_FILENAME + 1
		bcs LongNamePartCheck
		asl A
		clc
		adc SFatQueryState_auiLongFilename
		tay
		lda 0
		sta [[D + Q_QUERY]:24 + Y]
LongNamePartCheck:
		; A part with the checksum and the next sequence number (at most the 21st) is kept.
		ldy LFN_uiChecksum
		jsr EntryByte
		sta [D + Q_SUM]
		ldy SFatQueryState_uiChecksum
		jsr QueryByte
		cmp [D + Q_SUM]
		bne LongNamePartBroken
		lda [D + Q_COUNT]
		and 0xFF ^ FAT_FIRST_LFN_ENTRY
		sta [D + Q_COUNT]
		inc A
		sta [D + Q_SUM]
		ldy SFatQueryState_uiSequence
		jsr QueryByte
		cmp [D + Q_SUM]
		bne LongNamePartBroken
		cmp FAT_MAX_LFN_ENTRIES + 2
		bcs LongNamePartBroken
		lda [D + Q_COUNT]
		ldy SFatQueryState_uiSequence
		jsr SetQueryByte
		; SetQueryLongFilenamePart: its 13 characters as they are, 5 then 6 then 2 (the 20th part has room for 9).
		lda [D + Q_COUNT]
		beq LongNamePartReturn
		dec A
		jsr TimesThirteen
		asl A
		clc
		adc SFatQueryState_auiLongFilename
		adc [D + Q_QUERY]
		sta [D + F_POINTER]
		lda [D + Q_QUERY + 2]
		adc 0
		sta [D + F_POINTER + 2]
		ldx LFN_auiChars1
		ldy 0
		lda 10
		jsr CopyNamePart
		lda [D + Q_COUNT]
		cmp 20
		bcs LongNamePartLast
		ldx LFN_auiChars2
		ldy 10
		lda 12
		jsr CopyNamePart
		ldx LFN_auiChars3
		ldy 22
		lda 4
		jmp CopyNamePart
LongNamePartLast:
		ldx LFN_auiChars2
		ldy 10
		lda 8
		jmp CopyNamePart
LongNamePartBroken:
		lda 0
		ldy SFatQueryState_uiChecksum
		jsr SetQueryByte
		ldy SFatQueryState_uiSequence
		jsr SetQueryByte
LongNamePartReturn:
		rts


; A * 13 (A small).
TimesThirteen:
		.width (A, X), 16
		sta [D + F_WORK]
		asl A
		adc [D + F_WORK]
		asl A
		asl A
		adc [D + F_WORK]
		rts


; Copies A bytes from the current entry at offset X to F_POINTER + Y.
CopyNamePart:
		.width (A, X), 16
		sta [D + F_WORK]
		sep m
CopyNamePartNext:
		phy
		txy
		lda [[D + Q_ENTRY]:24 + Y]
		ply
		sta [[D + F_POINTER]:24 + Y]
		inx
		iny
		dec [D + F_WORK]
		bne CopyNamePartNext
		rep m
		rts


; FindNextRawDirectoryEntry: the query on to its next entry, reading the next sector (or cluster) when it is past
; its sector's last.  A = FAT_SUCCESS, FAT_SHORT_NAME_FOUND past the directory's end, or an error.
NextRawEntry:
		.width (A, X), 16
		jsr QueryEntry
		lda [D + Q_QUERY]
		clc
		adc SFatQueryState_sEndEntry
		cmp [D + Q_ENTRY]
		bne NextRawEntryNotEnd
		lda [D + Q_QUERY + 2]
		adc 0
		cmp [D + Q_ENTRY + 2]
		bne NextRawEntryNotEnd
		lda FAT_SHORT_NAME_FOUND
		rts
NextRawEntryNotEnd:
		jsr QueryCache
		jsr ValidateCache
		bcc NextRawEntryValid
		rts
NextRawEntryValid:
		; Past the sector's last entry?
		ldy SFatQueryState_psFirstEntryRaw
		lda [D + Q_ENTRY]
		sec
		sbc [[D + Q_QUERY]:24 + Y]
		clc
		adc SIZEOF_SFatRawDirectoryEntry
		ldy CFatVolume_muiBytesPerSector
		cmp [[D + F_THIS]:24 + Y]
		beq NextRawEntrySector
		lda [D + Q_ENTRY]
		clc
		adc SIZEOF_SFatRawDirectoryEntry
		ldy SFatQueryState_psCurrentEntryRaw
		sta [[D + Q_QUERY]:24 + Y]
		lda [D + Q_ENTRY + 2]
		adc 0
		ldy SFatQueryState_psCurrentEntryRaw + 2
		sta [[D + Q_QUERY]:24 + Y]
		lda FAT_SUCCESS
		rts

NextRawEntrySector:
		; Only the sector the query is in stays locked: the one it leaves is unlocked once the next is read.
		jsr QuerySector
		lda [D + F_SECTOR]
		sta [D + Q_PREVIOUS]
		lda [D + F_SECTOR + 2]
		sta [D + Q_PREVIOUS + 2]
		ldy SFatQueryState_uiCurrentCluster
		lda [[D + Q_QUERY]:24 + Y]
		ldy SFatQueryState_uiCurrentCluster + 2
		ora [[D + Q_QUERY]:24 + Y]
		beq NextRawEntryNextSector
		ldy SFatQueryState_uiCurrentSector
		lda [[D + Q_QUERY]:24 + Y]
		inc A
		sta [D + Q_COUNT]
		ldy CFatVolume_muiNoOfSectorsPerCluster
		lda [[D + F_THIS]:24 + Y]
		dec A
		and [D + Q_COUNT]
		bne NextRawEntryNextSector
		; The cluster's last sector: the chain's next cluster, or the end.
		ldy SFatQueryState_uiCurrentCluster
		lda [[D + Q_QUERY]:24 + Y]
		sta [D + F_CLUSTER]
		ldy SFatQueryState_uiCurrentCluster + 2
		lda [[D + Q_QUERY]:24 + Y]
		sta [D + F_CLUSTER + 2]
		jsr NextCluster
		bcc NextRawEntryNextCluster
		rts
NextRawEntryNextCluster:
		lda [D + F_CLUSTER]
		ldx [D + F_CLUSTER + 2]
		jsr IsEndOfChain
		bcs EndQuery
		; A chain that goes round has no end: the query ends after as many entries as a directory can have, 65536 (0 in
		; 16 bits, come to exactly, as a cluster's entries are a power of two).
		ldy CFatVolume_muiBytesPerSectorShift
		lda [[D + F_THIS]:24 + Y]
		and 0xFF
		sec
		sbc 5
		tax
		lda [D + Q_COUNT]
		bra NextRawEntryCount
NextRawEntryShift:
		asl A
NextRawEntryCount:
		dex
		bpl NextRawEntryShift
		cmp 0
		beq EndQuery
		lda [D + F_CLUSTER]
		ldy SFatQueryState_uiCurrentCluster
		sta [[D + Q_QUERY]:24 + Y]
		lda [D + F_CLUSTER + 2]
		ldy SFatQueryState_uiCurrentCluster + 2
		sta [[D + Q_QUERY]:24 + Y]
		lda [D + Q_COUNT]
		ldy SFatQueryState_uiCurrentSector
		sta [[D + Q_QUERY]:24 + Y]
		bra NextRawEntryRead
NextRawEntryNextSector:
		ldy SFatQueryState_uiCurrentSector
		lda [[D + Q_QUERY]:24 + Y]
		inc A
		sta [[D + Q_QUERY]:24 + Y]
		ldy SFatQueryState_uiCurrentCluster
		lda [[D + Q_QUERY]:24 + Y]
		ldy SFatQueryState_uiCurrentCluster + 2
		ora [[D + Q_QUERY]:24 + Y]
		bne NextRawEntryRead
		; The FAT16 root directory is a run of sectors.
		ldy SFatQueryState_uiCurrentSector
		lda [[D + Q_QUERY]:24 + Y]
		ldy CFatVolume_muiRootDirectorySectors
		cmp [[D + F_THIS]:24 + Y]
		beq EndQuery
NextRawEntryRead:
		jsr QuerySector
		jsr QueryCache
		jsr ValidateCache
		bcs NextRawEntryReturn
		jsr QueryReadSector
		bcs NextRawEntryReturn
		jsr SectorCache
		pei [D + F_WORK2 + 2]
		pei [D + F_WORK2]
		pei [D + Q_PREVIOUS + 2]
		pei [D + Q_PREVIOUS]
		pei [D + Q_QUERY + 2]
		pei [D + Q_QUERY]
		jsl _SFatQueryState__Unlock
		tsc
		clc
		adc 12
		tcs
		lda FAT_SUCCESS
NextRawEntryReturn:
		rts


; EndQuery: the query is past the directory's last sector.  Its current entry is its own zeroed sEndEntry; A =
; FAT_SHORT_NAME_FOUND.
EndQuery:
		.width (A, X), 16
		lda [D + Q_QUERY]
		clc
		adc SFatQueryState_sEndEntry
		sta [D + Q_ENTRY]
		ldy SFatQueryState_psCurrentEntryRaw
		sta [[D + Q_QUERY]:24 + Y]
		lda [D + Q_QUERY + 2]
		adc 0
		sta [D + Q_ENTRY + 2]
		ldy SFatQueryState_psCurrentEntryRaw + 2
		sta [[D + Q_QUERY]:24 + Y]
		lda 0
		ldy SIZEOF_SFatRawDirectoryEntry - 2
EndQueryClear:
		sta [[D + Q_ENTRY]:24 + Y]
		dey
		dey
		bpl EndQueryClear
		lda FAT_SHORT_NAME_FOUND
		rts


; ------------------------------------------------------------------------------------------------------------------
; Mounting
; ------------------------------------------------------------------------------------------------------------------

M_REFUSED		= F_LOCALS			; What the mount fails with if no partition is a volume.
M_HIDDEN		= F_LOCALS + 8
M_TRIED			= F_LOCALS + 12
M_PARTITION		= F_LOCALS + 14		; SFatPartitionEntry*.
M_SHIFT			= F_LOCALS + 18
M_BPB			= F_LOCALS + 20		; &msBPB.
M_QUERY			= F_LOCALS + 24		; InitialiseVolumeLabel's SFatQueryState (below the frame).
M_RESULT		= F_LOCALS + 28


; this's 16 bit BPB field at offset Y in A.
BPBWord:
		.width (A, X), 16
		lda [[D + M_BPB]:24 + Y]
		rts


; this's 8 bit BPB field at offset Y in A.
BPBByte:
		.width (A, X), 16
		lda [[D + M_BPB]:24 + Y]
		and 0xFF
		rts


; this's 32 bit BPB field at offset Y into D + X.
BPBLong:
		.width (A, X), 16
		lda [[D + M_BPB]:24 + Y]
		sta [D + 0 + X]
		iny
		iny
		lda [[D + M_BPB]:24 + Y]
		sta [D + 2 + X]
		rts


; The power of two A is (PowerOfTwoShift), in A.
PowerOfTwo:
		.width (A, X), 16
		ldx 0
PowerOfTwoNext:
		lsr A
		beq PowerOfTwoDone
		inx
		bra PowerOfTwoNext
PowerOfTwoDone:
		txa
		rts


; D + X >>= the shift in A (32 bits).
ShiftRight32:
		.width (A, X), 16
		tay
ShiftRight32Next:
		dey
		bmi ShiftRight32Done
		lsr [D + 2 + X]
		ror [D + 0 + X]
		bra ShiftRight32Next
ShiftRight32Done:
		rts


; Copies (A) the label's 11 bytes at the pointer in F_POINTER into mszLabel, stripped (mszLabel.Kill(), Init(sz, 0,
; 11), StripWhitespace()).
SetLabel:
		.width (A, X), 16
		jsr PushLabel
		jsl _CCharsBase__T_C6CChars_C10CArrayChar__Kill
		ply
		ply
		pea 11
		pea 0
		pei [D + F_POINTER + 2]
		pei [D + F_POINTER]
		jsr PushLabel
		jsl _CCharsBase__T_C6CChars_C10CArrayChar__Init__FPKcjj
		tsc
		clc
		adc 12
		tcs
		jsr PushLabel
		jsl _CCharsBase__T_C6CChars_C10CArrayChar__StripWhitespace
		ply
		ply
		rts


; F_POINTER = &msBPB + Y.
BPBPointer:
		.width (A, X), 16
		tya
		clc
		adc [D + M_BPB]
		sta [D + F_POINTER]
		lda [D + M_BPB + 2]
		adc 0
		sta [D + F_POINTER + 2]
		rts


; InitialiseVolumeParametersFromBPB(&uiPartitionsTried, &msBPB, uiHiddenSectors): the volume's sizes and places from
; its BIOS parameter block.  Carry set (and M_TRIED counted) if it isn't a FAT16 or FAT32 volume this can mount.
; The sector and cluster sizes are powers of two (FindBiosParameterBlock checked).
VolumeParameters:
		.width (A, X), 16
		ldy BPB_uiBytsPerSector
		jsr BPBWord
		ldy CFatVolume_muiBytesPerSector
		sta [[D + F_THIS]:24 + Y]
		jsr PowerOfTwo
		sta [D + M_SHIFT]
		ldy CFatVolume_muiBytesPerSectorShift
		jsr SetMemberByte
		ldy BPB_uiSectorsPerCluster
		jsr BPBByte
		ldy CFatVolume_muiNoOfSectorsPerCluster
		sta [[D + F_THIS]:24 + Y]
		jsr PowerOfTwo
		ldy CFatVolume_muiSectorsPerClusterShift
		jsr SetMemberByte
		clc
		adc [D + M_SHIFT]
		ldy CFatVolume_muiBytesPerClusterShift
		jsr SetMemberByte
		; muiBytesPerCluster = 1 << the shift.
		tax
		lda 1
		sta [D + F_WORK]
		stz [D + F_WORK + 2]
VolumeClusterBytes:
		dex
		bmi VolumeClusterBytesDone
		asl [D + F_WORK]
		rol [D + F_WORK + 2]
		bra VolumeClusterBytes
VolumeClusterBytesDone:
		ldy CFatVolume_muiBytesPerCluster
		ldx F_WORK
		jsr SetMember32
		ldy BPB_uiNumFileAllocationTables
		jsr BPBByte
		ldy CFatVolume_muiNoOfFatTables
		jsr SetMemberByte

		; muiRootDirectorySectors = (uiRootEntryCount * 32 + muiBytesPerSector - 1) >> the shift.
		ldy BPB_uiRootEntryCount
		jsr BPBWord
		sta [D + F_WORK]
		stz [D + F_WORK + 2]
		ldx 5
VolumeRootEntries:
		asl [D + F_WORK]
		rol [D + F_WORK + 2]
		dex
		bne VolumeRootEntries
		ldy CFatVolume_muiBytesPerSector
		lda [[D + F_THIS]:24 + Y]
		dec A
		clc
		adc [D + F_WORK]
		sta [D + F_WORK]
		bcc VolumeRootEntriesAdded
		inc [D + F_WORK + 2]
VolumeRootEntriesAdded:
		lda [D + M_SHIFT]
		ldx F_WORK
		jsr ShiftRight32
		lda [D + F_WORK]
		ldy CFatVolume_muiRootDirectorySectors
		sta [[D + F_THIS]:24 + Y]

		; muiFatSize and muiNoOfSectors: the FAT16 fields, else the FAT32 ones.
		ldy BPB_uiFATSzFat16
		jsr BPBWord
		sta [D + F_WORK]
		stz [D + F_WORK + 2]
		bne VolumeFatSize
		ldy BPB32_uiFATSzFat32
		ldx F_WORK
		jsr BPBLong
VolumeFatSize:
		ldy CFatVolume_muiFatSize
		ldx F_WORK
		jsr SetMember32
		ldy BPB_uiTotalSectorsFat16
		jsr BPBWord
		sta [D + F_WORK]
		stz [D + F_WORK + 2]
		bne VolumeSectors
		ldy BPB_uiTotalSectorsFat32
		ldx F_WORK
		jsr BPBLong
VolumeSectors:
		ldy CFatVolume_muiNoOfSectors
		ldx F_WORK
		jsr SetMember32

		; F_SECTOR = uiReservedSectorCount + the FATs + muiRootDirectorySectors (the sectors before the data).
		jsr RootDirectorySectorsBefore
		; muiNoOfDataSectors = muiNoOfSectors - those; muiNoOfClusters = that >> the cluster shift.
		lda [D + F_WORK]
		sec
		sbc [D + F_SECTOR]
		sta [D + F_WORK]
		lda [D + F_WORK + 2]
		sbc [D + F_SECTOR + 2]
		sta [D + F_WORK + 2]
		ldy CFatVolume_muiNoOfDataSectors
		ldx F_WORK
		jsr SetMember32
		ldy CFatVolume_muiSectorsPerClusterShift
		lda [[D + F_THIS]:24 + Y]
		and 0xFF
		ldx F_WORK
		jsr ShiftRight32
		ldy CFatVolume_muiNoOfClusters
		ldx F_WORK
		jsr SetMember32

		; FAT16 below 65525 clusters, else FAT32; FAT12 (4084 clusters or fewer) isn't mounted.
		lda FAT_FS_TYPE_FAT32
		ldx [D + F_WORK + 2]
		bne VolumeFat32
		ldx [D + F_WORK]
		cpx FAT16_MAX_CLUSTERS + 1
		bcs VolumeFat32
		cpx FAT12_MAX_CLUSTERS + 1
		bcs VolumeFat16
		jmp VolumeNotMounted
VolumeFat16:
		lda FAT_FS_TYPE_FAT16
VolumeFat32:
		ldy CFatVolume_meFileSystem
		sta [[D + F_THIS]:24 + Y]

		; CheckFileAllocationTableLargeEnough: muiFatSize >= (clusters * 2 (or 4) + muiBytesPerSector - 1) >> the shift.
		asl [D + F_WORK]
		rol [D + F_WORK + 2]
		jsr IsFat32
		bne VolumeFatEntries
		asl [D + F_WORK]
		rol [D + F_WORK + 2]
VolumeFatEntries:
		ldy CFatVolume_muiBytesPerSector
		lda [[D + F_THIS]:24 + Y]
		dec A
		clc
		adc [D + F_WORK]
		sta [D + F_WORK]
		bcc VolumeFatEntriesAdded
		inc [D + F_WORK + 2]
VolumeFatEntriesAdded:
		lda [D + M_SHIFT]
		ldx F_WORK
		jsr ShiftRight32
		ldy CFatVolume_muiFatSize + 2
		lda [[D + F_THIS]:24 + Y]
		cmp [D + F_WORK + 2]
		bne VolumeFatCompared
		ldy CFatVolume_muiFatSize
		lda [[D + F_THIS]:24 + Y]
		cmp [D + F_WORK]
VolumeFatCompared:
		bcs VolumeLargeEnough
		jmp VolumeNotMounted
VolumeLargeEnough:
		; The FAT's first two entries aren't clusters': a cluster it has no entry for isn't used.  M_SHIFT the shift of
		; a sector's entries; muiNoOfClusters = (muiFatSize << it) - 2 if muiFatSize <= (muiNoOfClusters + 1) >> it.
		dec [D + M_SHIFT]
		jsr IsFat32
		bne VolumeEntriesShift
		dec [D + M_SHIFT]
VolumeEntriesShift:
		ldy CFatVolume_muiNoOfClusters
		ldx F_WORK
		jsr GetMember32
		inc [D + F_WORK]
		bne VolumeLastEntry
		inc [D + F_WORK + 2]
VolumeLastEntry:
		lda [D + M_SHIFT]
		ldx F_WORK
		jsr ShiftRight32
		ldy CFatVolume_muiFatSize
		ldx F_CLUSTER
		jsr GetMember32
		lda [D + F_WORK]
		cmp [D + F_CLUSTER]
		lda [D + F_WORK + 2]
		sbc [D + F_CLUSTER + 2]
		bcc VolumeClustersKnown
VolumeFatClusters:
		asl [D + F_CLUSTER]
		rol [D + F_CLUSTER + 2]
		dec [D + M_SHIFT]
		bne VolumeFatClusters
		lda [D + F_CLUSTER]
		sec
		sbc 2
		sta [D + F_CLUSTER]
		bcs VolumeFatClustersSet
		dec [D + F_CLUSTER + 2]
VolumeFatClustersSet:
		ldy CFatVolume_muiNoOfClusters
		ldx F_CLUSTER
		jsr SetMember32
VolumeClustersKnown:

		; muiHiddenSectors, muiNoOfReservedSectors (with the hidden sectors), muiFirstDataSector, the information
		; sector.
		ldy CFatVolume_muiHiddenSectors
		ldx M_HIDDEN
		jsr SetMember32
		ldy BPB_uiReservedSectorCount
		jsr BPBWord
		clc
		adc [D + M_HIDDEN]
		sta [D + F_WORK]
		lda [D + M_HIDDEN + 2]
		adc 0
		sta [D + F_WORK + 2]
		ldy CFatVolume_muiNoOfReservedSectors
		ldx F_WORK
		jsr SetMember32
		lda [D + F_SECTOR]
		clc
		adc [D + M_HIDDEN]
		sta [D + F_SECTOR]
		lda [D + F_SECTOR + 2]
		adc [D + M_HIDDEN + 2]
		sta [D + F_SECTOR + 2]
		ldy CFatVolume_muiFirstDataSector
		ldx F_SECTOR
		jsr SetMember32
		ldy BPB32_uiFileSystemInformation
		jsr BPBWord
		sta [D + F_WORK]
		stz [D + F_WORK + 2]
		ldy CFatVolume_muiFileSystemInfoSector
		ldx F_WORK
		jsr SetMember32

		; The label and ID, and the root.
		jsr IsFat32
		beq VolumeLabel32
		ldy BPB16_uiVolumeID
		ldx F_WORK
		jsr BPBLong
		ldy BPB16_szVolumeLabel
		bra VolumeLabel
VolumeLabel32:
		ldy BPB32_uiVolumeID
		ldx F_WORK
		jsr BPBLong
		ldy BPB32_szVolumeLabel
VolumeLabel:
		jsr BPBPointer
		ldy CFatVolume_muiID
		ldx F_WORK
		jsr SetMember32
		jsr SetLabel
		stz [D + F_CLUSTER]
		stz [D + F_CLUSTER + 2]
		jsr IsFat32
		bne VolumeRoot16
		ldy BPB32_uiRootCluster
		ldx F_CLUSTER
		jsr BPBLong
		jsr FirstSector
		bra VolumeRoot
VolumeRoot16:
		jsr RootDirectorySector
VolumeRoot:
		ldy CFatVolume_muiRootCluster
		ldx F_CLUSTER
		jsr SetMember32
		ldy CFatVolume_muiRootSector
		ldx F_SECTOR
		jsr SetMember32
		clc
		rts
VolumeNotMounted:
		inc [D + M_TRIED]
		sec
		rts


; Stores A's low byte in this's 8 bit member at offset Y.  Keeps A.
SetMemberByte:
		.width (A, X), 16
		sep m
		sta [[D + F_THIS]:24 + Y]
		rep m
		rts


; F_SECTOR = the BPB's uiReservedSectorCount + uiNumFileAllocationTables * muiFatSize + muiRootDirectorySectors.
RootDirectorySectorsBefore:
		.width (A, X), 16
		ldy BPB_uiReservedSectorCount
		jsr BPBWord
		sta [D + F_SECTOR]
		stz [D + F_SECTOR + 2]
		ldy CFatVolume_muiRootDirectorySectors
		lda [[D + F_THIS]:24 + Y]
		clc
		adc [D + F_SECTOR]
		sta [D + F_SECTOR]
		bcc RootSectorsTables
		inc [D + F_SECTOR + 2]
RootSectorsTables:
		ldy BPB_uiNumFileAllocationTables
		jsr BPBByte
		sta [D + F_COUNT]
RootSectorsTable:
		dec [D + F_COUNT]
		bmi RootSectorsDone
		ldy CFatVolume_muiFatSize
		ldx F_SECTOR
		jsr AddMember32
		bra RootSectorsTable
RootSectorsDone:
		rts


; EFatCode CFatVolume::Mount(CFileDrive* pcDevice)
		.global _CFatVolume__Mount
_CFatVolume__Mount:
		.width (A, X), 16
		jsr Enter
		; mcSectorCache.Init(pcDevice, 3), mszLabel.Init()
		jsr SectorCache
		pea 3
		pei [D + F_ARGUMENT + 2]
		pei [D + F_ARGUMENT]
		pei [D + F_WORK2 + 2]
		pei [D + F_WORK2]
		jsl _CFatInfoSectorCache__Init
		tsc
		clc
		adc 10
		tcs
		jsr PushLabel
		jsl _CCharsBase__T_C6CChars_C10CArrayChar__Init
		ply
		ply
		; Not mounted until the BIOS parameter block is found: unmounting after a mount that fails writes nothing.
		lda FAT_FS_TYPE_UNSPECIFIED
		ldy CFatVolume_meFileSystem
		sta [[D + F_THIS]:24 + Y]
		lda 0xFFFF
		sta [D + F_WORK]
		sta [D + F_WORK + 2]
		ldy CFatVolume_muiFileSystemInfoSector
		ldx F_WORK
		jsr SetMember32
		ldy CFatVolume_mpcDevice
		ldx F_ARGUMENT
		jsr SetMember32
		lda [D + F_THIS]
		clc
		adc CFatVolume_msBPB
		sta [D + M_BPB]
		lda [D + F_THIS + 2]
		adc 0
		sta [D + M_BPB + 2]

		stz [D + F_SECTOR]
		stz [D + F_SECTOR + 2]
		jsr ReadCache
		bcc MountRead
		jmp Leave
MountRead:
		jsr FindBiosParameterBlock
		bcc MountFound
		; What was refused may have set it, and a mount that fails later hasn't worked out where the volume's
		; information sector is, nor what goes in it.
MountFailed:
		pha
		lda FAT_FS_TYPE_UNSPECIFIED
		ldy CFatVolume_meFileSystem
		sta [[D + F_THIS]:24 + Y]
		pla
		jmp Leave
MountFound:
		jsr SetFatCopies
		jsr InitialiseVolumeLabel
		cmp FAT_SUCCESS
		beq MountLabelled
		jmp MountFailed
MountLabelled:
		; Without a FAT32 information sector (a FAT16 volume has none): no cluster to start looking from, and all but
		; one taken as free.  They were left as whatever the volume's memory held.
		lda 0xFFFF
		sta [D + F_WORK]
		sta [D + F_WORK + 2]
		ldy CFatVolume_muiNextFreeCluster
		ldx F_WORK
		jsr SetMember32
		ldy CFatVolume_muiNoOfClusters
		jsr LoadMember32
		sec
		sbc 1
		sta [D + F_WORK]
		txa
		sbc 0
		sta [D + F_WORK + 2]
		ldy CFatVolume_muiTotalFreeClusters
		ldx F_WORK
		jsr SetMember32
		; A valid FAT32 information sector gives the free clusters.
		jsr IsFat32
		bne MountMounted
		ldy CFatVolume_muiFileSystemInfoSector
		jsr LoadMember32
		sta [D + F_SECTOR]
		stx [D + F_SECTOR + 2]
		ora [D + F_SECTOR + 2]
		beq MountMounted
		lda [D + F_SECTOR]
		and [D + F_SECTOR + 2]
		cmp 0xFFFF
		beq MountMounted
		jsr Fat32FileSystemInfo
		bcc MountMounted
		jmp MountFailed
MountMounted:
		lda FAT_SUCCESS
		jmp Leave


; mcSectorCache.SetFats(muiNoOfReservedSectors, muiFatSize, muiNoOfFatTables): every copy of the FAT is written, unless
; a FAT32 volume says only one of them is, and which: muiNoOfReservedSectors is moved to it, so it is the one read.
SetFatCopies:
		.width (A, X), 16
		ldy CFatVolume_muiNoOfFatTables
		lda [[D + F_THIS]:24 + Y]
		and 0xFF
		sta [D + F_WORK]
		jsr IsFat32
		bne SetFatCopiesAll
		ldy BPB32_uiExtendedFlags
		jsr BPBWord
		and FAT32_ONE_FAT_WRITTEN
		beq SetFatCopiesAll
		ldy BPB32_uiExtendedFlags
		jsr BPBWord
		and FAT32_FAT_IN_USE
		cmp [D + F_WORK]
		bcs SetFatCopiesOne
		sta [D + F_COUNT]
SetFatCopiesInUse:
		dec [D + F_COUNT]
		bmi SetFatCopiesOne
		ldy CFatVolume_muiFatSize
		jsr LoadMember32
		ldy CFatVolume_muiNoOfReservedSectors
		clc
		adc [[D + F_THIS]:24 + Y]
		sta [[D + F_THIS]:24 + Y]
		iny
		iny
		txa
		adc [[D + F_THIS]:24 + Y]
		sta [[D + F_THIS]:24 + Y]
		bra SetFatCopiesInUse
SetFatCopiesOne:
		lda 1
		sta [D + F_WORK]
SetFatCopiesAll:
		jsr SectorCache
		pei [D + F_WORK]
		ldy CFatVolume_muiFatSize
		jsr LoadMember32
		phx
		pha
		ldy CFatVolume_muiNoOfReservedSectors
		jsr LoadMember32
		phx
		pha
		pei [D + F_WORK2 + 2]
		pei [D + F_WORK2]
		jsl _CFatInfoSectorCache__SetFats
		tsc
		clc
		adc 14
		tcs
		rts


; FindBiosParameterBlock(sMBRSector = F_CACHE): the partitionless volume, else the MBR's partitions in turn.  Carry
; set and A the error if none is a FAT16 or FAT32 volume.
FindBiosParameterBlock:
		.width (A, X), 16
		jsr ValidateCache
		bcc FindBPBValid
		rts
FindBPBValid:
		stz [D + M_HIDDEN]
		stz [D + M_HIDDEN + 2]
		lda [D + F_CACHE]
		ldx [D + F_CACHE + 2]
		jsr CopyBPB
		stz [D + M_TRIED]
		lda FAT_INVALID_FAT_VOLUME
		sta [D + M_REFUSED]
FindBPBNext:
		lda [D + M_TRIED]
		bne FindBPBTried
		jmp FindBPBCheck
FindBPBTried:
		; Every partition tried: not a volume.
		cmp 5
		bcc FindBPBPartition
		lda [D + M_REFUSED]
		sec
		rts
FindBPBPartition:
		; The sectors read for the partitions tried may have taken sector 0's place in the cache.
		stz [D + F_SECTOR]
		stz [D + F_SECTOR + 2]
		jsr ReadCache
		bcc FindBPBTableRead
		rts
FindBPBTableRead:
		; M_PARTITION = sector 0 + 0x1BE + (M_TRIED - 1) * the entry's 16 bytes.
		lda [D + M_TRIED]
		dec A
		asl A
		asl A
		asl A
		asl A
		clc
		adc 0x1BE
		adc [D + F_CACHE]
		sta [D + M_PARTITION]
		lda [D + F_CACHE + 2]
		adc 0
		sta [D + M_PARTITION + 2]
		ldy SFatPartitionEntry_uiLBAFirstSector
		lda [[D + M_PARTITION]:24 + Y]
		sta [D + M_HIDDEN]
		sta [D + F_SECTOR]
		iny
		iny
		lda [[D + M_PARTITION]:24 + Y]
		sta [D + M_HIDDEN + 2]
		sta [D + F_SECTOR + 2]
		; It must be on the device: first + total <= muiMaxSector (GetTotalSectors), which a device of 2^32 sectors or more
		; always has.
		ldy CFatVolume_mpcDevice
		ldx F_POINTER
		jsr GetMember32
		ldy CFileDrive_muiMaxSector + 4
		lda [[D + F_POINTER]:24 + Y]
		iny
		iny
		ora [[D + F_POINTER]:24 + Y]
		bne FindBPBOnDevice
		ldy SFatPartitionEntry_uiTotalSectors
		lda [[D + M_PARTITION]:24 + Y]
		clc
		adc [D + M_HIDDEN]
		sta [D + F_WORK]
		iny
		iny
		lda [[D + M_PARTITION]:24 + Y]
		adc [D + M_HIDDEN + 2]
		sta [D + F_WORK + 2]
		; Past 2^32 it is past the end of any other.
		bcc FindBPBCompare
		jmp FindBPBTryNext
FindBPBCompare:
		ldy CFileDrive_muiMaxSector
		lda [[D + F_POINTER]:24 + Y]
		sta [D + F_WORK2]
		iny
		iny
		lda [[D + F_POINTER]:24 + Y]
		cmp [D + F_WORK + 2]
		bne FindBPBDeviceCompared
		lda [D + F_WORK2]
		cmp [D + F_WORK]
FindBPBDeviceCompared:
		bcs FindBPBOnDevice
		jmp FindBPBTryNext
FindBPBOnDevice:
		jsr ReadCache
		bcc FindBPBPartitionRead
		jmp FindBPBUnread
FindBPBPartitionRead:
		lda [D + F_CACHE]
		ldx [D + F_CACHE + 2]
		jsr CopyBPB
FindBPBCheck:
		; Sector and cluster sizes: not 0, and powers of two.
		ldy BPB_uiBytsPerSector
		jsr BPBWord
		tax
		beq FindBPBTryNextShort
		dec A
		sta [D + F_WORK]
		txa
		and [D + F_WORK]
		bne FindBPBTryNextShort
		ldy BPB_uiSectorsPerCluster
		jsr BPBByte
		tax
		beq FindBPBTryNextShort
		dec A
		sta [D + F_WORK]
		txa
		and [D + F_WORK]
		bne FindBPBTryNextShort
		; A sector size outside what this allows isn't mounted: it may be a partition table's boot code, so the
		; partitions are tried all the same.
		ldy BPB_uiBytsPerSector
		jsr BPBWord
		cmp MIN_SECTOR_LENGTH
		bcc FindBPBSectorRefused
		cmp MAX_SECTOR_LENGTH + 1
		bcc FindBPBSectorSize
FindBPBSectorRefused:
		lda FAT_SECTOR_SIZE_NOT_SUPPORTED
		sta [D + M_REFUSED]
		bra FindBPBTryNextShort
FindBPBSectorSize:
		jsr VolumeParameters
		bcs FindBPBNextShort
		; The FAT's first byte is the media type.
		ldy CFatVolume_muiNoOfReservedSectors
		ldx F_SECTOR
		jsr GetMember32
		jsr ReadCache
		bcs FindBPBUnread
		lda [[D + F_CACHE]:24]
		sta [D + F_WORK]
		ldy BPB_uiMediaType
		jsr BPBByte
		eor [D + F_WORK]
		and 0xFF
		bne FindBPBTryNextShort
		lda FAT_SUCCESS
		clc
		rts
FindBPBUnread:
		; Another partition may be a volume.
		lda FAT_CANNOT_READ_MEDIA
		sta [D + M_REFUSED]
FindBPBTryNextShort:
FindBPBTryNext:
		inc [D + M_TRIED]
FindBPBNextShort:
		jmp FindBPBNext


; memcpy(&msBPB, A (low) X (high), sizeof(SFatBIOSParameterBlock))
CopyBPB:
		.width (A, X), 16
		pea SIZEOF_SFatBIOSParameterBlock
		phx
		pha
		pei [D + M_BPB + 2]
		pei [D + M_BPB]
		jsl _memcpy
		tsc
		clc
		adc 10
		tcs
		rts


; InitialiseVolumeLabel: the root directory's volume ID entry, if it has one, is the label.  It can be anywhere in the
; directory (a label made after files).  A = the result of starting the walk: if not all of the directory can be read
; the volume is mounted without its label.
InitialiseVolumeLabel:
		.width (A, X), 16
		; The query on the stack, under the return address (which is pulled and pushed again around it).
		ply
		tsc
		sec
		sbc SIZEOF_SFatQueryState
		tcs
		inc A
		sta [D + M_QUERY]
		stz [D + M_QUERY + 2]
		phy
		pei [D + M_QUERY + 2]
		pei [D + M_QUERY]
		jsl _SFatQueryState__Init
		ply
		ply
		pea 1
		pei [D + M_QUERY + 2]
		pei [D + M_QUERY]
		pea FAT_ATTR_VOLUME_ID
		pea 0
		pea 0
		pei [D + F_THIS + 2]
		pei [D + F_THIS]
		jsl QueryFirstEntry
		sta [D + M_RESULT]
		tsc
		clc
		adc 16
		tcs
		lda [D + M_RESULT]
InitialiseLabelEntry:
		cmp FAT_SUCCESS
		bne InitialiseLabelDone
		ldy SFatQueryState_psCurrentEntryRaw
		lda [[D + M_QUERY]:24 + Y]
		sta [D + F_POINTER]
		ldy SFatQueryState_psCurrentEntryRaw + 2
		lda [[D + M_QUERY]:24 + Y]
		sta [D + F_POINTER + 2]
		lda [[D + F_POINTER]:24]
		and 0xFF
		beq InitialiseLabelDone
		ldy RAW_uiAttributes
		lda [[D + F_POINTER]:24 + Y]
		and 0xFF
		cmp FAT_ATTR_VOLUME_ID
		beq InitialiseLabelFound
		pea 0
		pea 1
		pei [D + M_QUERY + 2]
		pei [D + M_QUERY]
		pei [D + F_THIS + 2]
		pei [D + F_THIS]
		jsl QueryNextEntry
		tay
		tsc
		clc
		adc 12
		tcs
		tya
		bra InitialiseLabelEntry
InitialiseLabelFound:
		jsr SetLabel
InitialiseLabelDone:
		jsr SectorCache
		pei [D + F_WORK2 + 2]
		pei [D + F_WORK2]
		pei [D + M_QUERY + 2]
		pei [D + M_QUERY]
		jsl _SFatQueryState__Kill
		tsc
		clc
		adc 8
		tcs
		ply
		tsc
		clc
		adc SIZEOF_SFatQueryState
		tcs
		phy
		lda [D + M_RESULT]
		rts


; InitialiseFat32FileSystemInfo (F_SECTOR is muiFileSystemInfoSector): the next free cluster and the free clusters
; from a valid FSInfo sector.  Carry set (A the error) if it couldn't be read.
Fat32FileSystemInfo:
		.width (A, X), 16
		ldy CFatVolume_muiHiddenSectors
		ldx F_SECTOR
		jsr AddMember32
		ldy CFatVolume_muiFileSystemInfoSector
		ldx F_SECTOR
		jsr SetMember32
		jsr ReadCache
		bcc Fat32InfoRead
		rts
Fat32InfoRead:
		lda [D + F_CACHE]
		sta [D + F_POINTER]
		lda [D + F_CACHE + 2]
		sta [D + F_POINTER + 2]
		ldy SFatFileSystemInfo_uiLeadSignature
		lda 0x5252
		ldx 0x4161
		jsr InfoMatches
		bne Fat32InfoInvalid
		ldy SFatFileSystemInfo_uiStructSignature
		lda 0x7272
		ldx 0x6141
		jsr InfoMatches
		bne Fat32InfoInvalid
		ldy SFatFileSystemInfo_uiTrailSignature
		lda 0x0000
		ldx 0xAA55
		jsr InfoMatches
		bne Fat32InfoInvalid
		ldy SFatFileSystemInfo_uiNextFreeCluster
		ldx F_WORK
		jsr InfoLong
		ldy CFatVolume_muiNextFreeCluster
		ldx F_WORK
		jsr SetMember32
		; Free clusters: the FSInfo's if it is less than the volume's clusters, else the clusters - 1.
		ldy SFatFileSystemInfo_uiNumFreeClusters
		ldx F_WORK
		jsr InfoLong
		ldy CFatVolume_muiNoOfClusters + 2
		lda [D + F_WORK + 2]
		cmp [[D + F_THIS]:24 + Y]
		bne Fat32InfoCompared
		ldy CFatVolume_muiNoOfClusters
		lda [D + F_WORK]
		cmp [[D + F_THIS]:24 + Y]
Fat32InfoCompared:
		bcs Fat32InfoClusters
		bra Fat32InfoFree
Fat32InfoInvalid:
		lda 0xFFFF
		sta [D + F_WORK]
		sta [D + F_WORK + 2]
		ldy CFatVolume_muiNextFreeCluster
		ldx F_WORK
		jsr SetMember32
Fat32InfoClusters:
		ldy CFatVolume_muiNoOfClusters
		jsr LoadMember32
		sec
		sbc 1
		sta [D + F_WORK]
		txa
		sbc 0
		sta [D + F_WORK + 2]
Fat32InfoFree:
		ldy CFatVolume_muiTotalFreeClusters
		ldx F_WORK
		jsr SetMember32
		lda FAT_SUCCESS
		clc
		rts


; Z set if the FSInfo sector's 32 bit field at offset Y is X (high) and A (low).
InfoMatches:
		.width (A, X), 16
		cmp [[D + F_POINTER]:24 + Y]
		bne InfoMatchesReturn
		txa
		iny
		iny
		cmp [[D + F_POINTER]:24 + Y]
InfoMatchesReturn:
		rts


; The FSInfo sector's 32 bit field at offset Y into D + X.
InfoLong:
		.width (A, X), 16
		lda [[D + F_POINTER]:24 + Y]
		sta [D + 0 + X]
		iny
		iny
		lda [[D + F_POINTER]:24 + Y]
		sta [D + 2 + X]
		rts


; Writes X (high) and A (low) into the FSInfo sector's 32 bit field at offset Y.
SetInfoLong:
		.width (A, X), 16
		sta [[D + F_POINTER]:24 + Y]
		txa
		iny
		iny
		sta [[D + F_POINTER]:24 + Y]
		rts


; EFatCode CFatVolume::Unmount(void).  Its result is kept at S + 1 (Leave takes it off the stack): the volume is let go
; whether or not its changed sectors could be written.
		.global _CFatVolume__Unmount
_CFatVolume__Unmount:
		.width (A, X), 16
		jsr Enter
		pea FAT_SUCCESS
		jsr IsFat32
		bne UnmountFlush
		ldy CFatVolume_muiFileSystemInfoSector
		ldx F_SECTOR
		jsr GetMember32
		lda [D + F_SECTOR]
		ora [D + F_SECTOR + 2]
		beq UnmountFlush
		lda [D + F_SECTOR]
		and [D + F_SECTOR + 2]
		cmp 0xFFFF
		beq UnmountFlush
		jsr ReadCache
		bcc UnmountInfoRead
		sta [S + 1]
		bra UnmountFlush
UnmountInfoRead:
		lda [D + F_CACHE]
		sta [D + F_POINTER]
		lda [D + F_CACHE + 2]
		sta [D + F_POINTER + 2]
		ldy CFatVolume_muiNextFreeCluster
		jsr LoadMember32
		ldy SFatFileSystemInfo_uiNextFreeCluster
		jsr SetInfoLong
		ldy CFatVolume_muiTotalFreeClusters
		jsr LoadMember32
		ldy SFatFileSystemInfo_uiNumFreeClusters
		jsr SetInfoLong
		lda 0x5252
		ldx 0x4161
		ldy SFatFileSystemInfo_uiLeadSignature
		jsr SetInfoLong
		lda 0x7272
		ldx 0x6141
		ldy SFatFileSystemInfo_uiStructSignature
		jsr SetInfoLong
		lda 0x0000
		ldx 0xAA55
		ldy SFatFileSystemInfo_uiTrailSignature
		jsr SetInfoLong
		jsr DirtyCache
; Every file system's changed sectors (a FAT16 root directory's entries among them) go to the drive.
UnmountFlush:
		jsr FlushCaches
		cmp FAT_SUCCESS
		beq UnmountCaches
		sta [S + 1]
UnmountCaches:
		jsr PushLabel
		jsl _CCharsBase__T_C6CChars_C10CArrayChar__Kill
		ply
		ply
		jsr SectorCache
		pei [D + F_WORK2 + 2]
		pei [D + F_WORK2]
		jsl _CFatInfoSectorCache__Kill
		ply
		ply
		and 0xFF
		bne UnmountDone
		lda [S + 1]
		cmp FAT_SUCCESS
		bne UnmountDone
		lda FAT_NO_CACHE_LOCK
		sta [S + 1]
UnmountDone:
		lda [S + 1]
		jmp Leave


; ------------------------------------------------------------------------------------------------------------------
; Directory entries
; ------------------------------------------------------------------------------------------------------------------

; Copies Y + 2 bytes (Y even) from the pointer at F_WORK to the pointer at F_POINTER.
CopyWords:
		.width (A, X), 16
		lda [[D + F_WORK]:24 + Y]
		sta [[D + F_POINTER]:24 + Y]
		dey
		dey
		bpl CopyWords
		rts


; Copies the raw entry at F_WORK into the directory entry at F_POINTER's sRaw (F_POINTER is moved to it).
CopyRaw:
		.width (A, X), 16
		lda [D + F_POINTER]
		clc
		adc SFatDirectoryEntry_sRaw
		sta [D + F_POINTER]
		bcc CopyRawPointer
		inc [D + F_POINTER + 2]
CopyRawPointer:
		ldy SIZEOF_SFatRawDirectoryEntry - 2
		bra CopyWords


; FillDirectoryEntryFromRawEntry(psEntry = F_POINTER, psRawEntry = F_WORK): its 8.3 name, attributes, size and raw
; entry.  F_POINTER and F_WORK are kept.
FillEntry:
		.width (A, X), 16
		pei [D + F_WORK + 2]
		pei [D + F_WORK]
		pei [D + F_POINTER + 2]
		pei [D + F_POINTER]
		jsl _ConvertFATShortInternalNameInto8Dot3Format__FPhPKh
		pla
		sta [D + F_POINTER]
		pla
		sta [D + F_POINTER + 2]
		pla
		sta [D + F_WORK]
		pla
		sta [D + F_WORK + 2]
		ldy RAW_uiAttributes
		lda [[D + F_WORK]:24 + Y]
		sep m
		ldy SFatDirectoryEntry_uiAttributes
		sta [[D + F_POINTER]:24 + Y]
		rep m
		ldy RAW_uiSize
		lda [[D + F_WORK]:24 + Y]
		ldy SFatDirectoryEntry_uiSize
		sta [[D + F_POINTER]:24 + Y]
		ldy RAW_uiSize + 2
		lda [[D + F_WORK]:24 + Y]
		ldy SFatDirectoryEntry_uiSize + 2
		sta [[D + F_POINTER]:24 + Y]
		pei [D + F_POINTER + 2]
		pei [D + F_POINTER]
		jsr CopyRaw
		pla
		sta [D + F_POINTER]
		pla
		sta [D + F_POINTER + 2]
		rts


; void CFatVolume::FillDirectoryEntryFromRawEntry(SFatDirectoryEntry* psEntry, SFatRawDirectoryEntry* psRawEntry)
		.global _CFatVolume__FillDirectoryEntryFromRawEntry
_CFatVolume__FillDirectoryEntryFromRawEntry:
		.width (A, X), 16
		jsr Enter
		lda [D + F_ARGUMENT]
		sta [D + F_POINTER]
		lda [D + F_ARGUMENT + 2]
		sta [D + F_POINTER + 2]
		lda [D + F_ARGUMENT + 4]
		sta [D + F_WORK]
		lda [D + F_ARGUMENT + 6]
		sta [D + F_WORK + 2]
		jsr FillEntry
		jmp Leave


; The rest of FindFirstFATEntry and FindNextFATEntry: the query's current entry into its sCurrentEntry (Q_QUERY is the
; SFatFileSystemQuery, Q_RESULT the SFatDirectoryEntry** to set).  A = FAT_SUCCESS.
QueryResult:
		.width (A, X), 16
		; The query's sQuery for the query helpers; its sCurrentEntry at F_POINTER.
		lda [D + Q_QUERY]
		sta [D + F_POINTER]
		lda [D + Q_QUERY + 2]
		sta [D + F_POINTER + 2]
		lda [D + Q_QUERY]
		clc
		adc SFatFileSystemQuery_sQuery
		sta [D + Q_QUERY]
		bcc QueryResultQuery
		inc [D + Q_QUERY + 2]
QueryResultQuery:
		jsr QueryEntry
		lda [D + Q_ENTRY]
		ora [D + Q_ENTRY + 2]
		bne QueryResultEntry
		; No more entries: the name is empty.
		lda 0
		sep m
		ldy SFatDirectoryEntry_szName
		sta [[D + F_POINTER]:24 + Y]
		rep m
		lda FAT_SUCCESS
		rts
QueryResultEntry:
		lda [D + Q_ENTRY]
		sta [D + F_WORK]
		lda [D + Q_ENTRY + 2]
		sta [D + F_WORK + 2]
		jsr FillEntry
		jsr QuerySector
		lda [D + F_SECTOR]
		ldy SFatDirectoryEntry_uiSectorAddress
		sta [[D + F_POINTER]:24 + Y]
		lda [D + F_SECTOR + 2]
		ldy SFatDirectoryEntry_uiSectorAddress + 2
		sta [[D + F_POINTER]:24 + Y]
		jsr EntryOffset
		ldy SFatDirectoryEntry_uiSectorOffset
		sta [[D + F_POINTER]:24 + Y]
		; CopyLongFilenameIntoString(sCurrentEntry.szName, sQuery.auiLongFilename)
		lda [D + Q_QUERY]
		clc
		adc SFatQueryState_auiLongFilename
		tax
		lda [D + Q_QUERY + 2]
		adc 0
		pha
		phx
		pei [D + F_POINTER + 2]
		pei [D + F_POINTER]
		jsl _CopyLongFilenameIntoString__FPcPj
		tsc
		clc
		adc 8
		tcs
		; SafeAssign(ppsDirectoryEntry, &sCurrentEntry)
		lda [D + Q_RESULT]
		ora [D + Q_RESULT + 2]
		beq QueryResultDone
		lda [D + F_POINTER]
		sta [[D + Q_RESULT]:24]
		lda [D + F_POINTER + 2]
		ldy 2
		sta [[D + Q_RESULT]:24 + Y]
QueryResultDone:
		lda FAT_SUCCESS
		rts


; The query's current entry's offset in its sector (psCurrentEntryRaw - psFirstEntryRaw), in A.
EntryOffset:
		.width (A, X), 16
		ldy SFatQueryState_psFirstEntryRaw
		lda [D + Q_ENTRY]
		sec
		sbc [[D + Q_QUERY]:24 + Y]
		rts


; EFatCode CFatVolume::FindFirstFATEntry(const char* szParentPath, uint8 uiAttributes, SFatDirectoryEntry** ppsDirectoryEntry,
;                                        SFatFileSystemQuery* psQuery)
FF_PATH			= F_ARGUMENT
FF_ATTRIBUTES	= F_ARGUMENT + 4
FF_RESULT		= F_ARGUMENT + 6
FF_QUERY		= F_ARGUMENT + 10
FF_PARENT		= F_LOCALS + 24		; The parent's SFatDirectoryEntry (below the frame).
		.global _CFatVolume__FindFirstFATEntry
_CFatVolume__FindFirstFATEntry:
		.width (A, X), 16
		jsr Enter
		tsc
		sec
		sbc SIZEOF_SFatDirectoryEntry
		tcs
		inc A
		sta [D + FF_PARENT]
		stz [D + FF_PARENT + 2]
		pei [D + FF_PATH + 2]
		pei [D + FF_PATH]
		jsl _StepPathOverSlash__FPKc
		ply
		ply
		sta [D + F_WORK]
		stx [D + F_WORK + 2]
		; The query's sQuery.
		lda [D + FF_QUERY]
		clc
		adc SFatFileSystemQuery_sQuery
		sta [D + F_WORK2]
		lda [D + FF_QUERY + 2]
		adc 0
		sta [D + F_WORK2 + 2]
		pea 0
		pei [D + F_WORK2 + 2]
		pei [D + F_WORK2]
		pei [D + FF_ATTRIBUTES]
		lda [D + F_WORK]
		ora [D + F_WORK + 2]
		bne FindFirstParent
		; The root directory.
		pea 0
		pea 0
		bra FindFirstQuery
FindFirstParent:
		pei [D + FF_PARENT + 2]
		pei [D + FF_PARENT]
		pei [D + F_WORK + 2]
		pei [D + F_WORK]
		pei [D + F_THIS + 2]
		pei [D + F_THIS]
		jsl _CFatVolume__GetFileEntry
		tay
		tsc
		clc
		adc 12
		tcs
		tya
		cmp FAT_SUCCESS
		beq FindFirstParentFound
		jmp Leave
FindFirstParentFound:
		; Not there (an empty name) or not a directory: its entry has no first cluster, which would query the root.
		ldy SFatDirectoryEntry_szName
		lda [[D + FF_PARENT]:24 + Y]
		and 0xFF
		bne FindFirstParentNamed
		lda FAT_DIRECTORY_DOES_NOT_EXIST
		jmp Leave
FindFirstParentNamed:
		ldy SFatDirectoryEntry_uiAttributes
		lda [[D + FF_PARENT]:24 + Y]
		and FAT_ATTR_DIRECTORY
		bne FindFirstParentDirectory
		lda FAT_NOT_A_DIRECTORY
		jmp Leave
FindFirstParentDirectory:
		lda [D + FF_PARENT]
		clc
		adc SFatDirectoryEntry_sRaw
		tax
		pei [D + FF_PARENT + 2]
		phx
FindFirstQuery:
		pei [D + F_THIS + 2]
		pei [D + F_THIS]
		jsl QueryFirstEntry
		tay
		tsc
		clc
		adc 16
		tcs
		tya
		cmp FAT_SUCCESS
		beq FindFirstResult
		jmp Leave
FindFirstResult:
		lda [D + FF_QUERY]
		sta [D + Q_QUERY]
		lda [D + FF_QUERY + 2]
		sta [D + Q_QUERY + 2]
		lda [D + FF_RESULT]
		sta [D + Q_RESULT]
		lda [D + FF_RESULT + 2]
		sta [D + Q_RESULT + 2]
		jsr QueryResult
		jmp Leave


; EFatCode CFatVolume::FindNextFATEntry(SFatDirectoryEntry** ppsDirectoryEntry, SFatFileSystemQuery* psQuery)
		.global _CFatVolume__FindNextFATEntry
_CFatVolume__FindNextFATEntry:
		.width (A, X), 16
		jsr Enter
		lda [D + F_ARGUMENT + 4]
		clc
		adc SFatFileSystemQuery_sQuery
		tax
		lda [D + F_ARGUMENT + 6]
		adc 0
		pea 0
		pea 0
		pha
		phx
		pei [D + F_THIS + 2]
		pei [D + F_THIS]
		jsl QueryNextEntry
		tay
		tsc
		clc
		adc 12
		tcs
		tya
		cmp FAT_SUCCESS
		beq FindNextResult
		jmp Leave
FindNextResult:
		lda [D + F_ARGUMENT + 4]
		sta [D + Q_QUERY]
		lda [D + F_ARGUMENT + 6]
		sta [D + Q_QUERY + 2]
		lda [D + F_ARGUMENT]
		sta [D + Q_RESULT]
		lda [D + F_ARGUMENT + 2]
		sta [D + Q_RESULT + 2]
		jsr QueryResult
		jmp Leave


; CreateFakeRootEntry(psEntry at F_POINTER): "ROOT", a directory at the root cluster.
FakeRootEntry:
		.width (A, X), 16
		pea RootName >> 16
		pea RootName & 0xFFFF
		pei [D + F_POINTER + 2]
		pei [D + F_POINTER]
		jsl _strcpy
		tsc
		clc
		adc 8
		tcs
		; GetFatShortNameForEntry(sRaw.szShortName, szName, true)
		pea 1
		pei [D + F_POINTER + 2]
		pei [D + F_POINTER]
		lda [D + F_POINTER]
		clc
		adc SFatDirectoryEntry_sRaw + RAW_szShortName
		tax
		lda [D + F_POINTER + 2]
		adc 0
		pha
		phx
		jsl _GetFatShortNameForEntry__FPcPKcb
		tsc
		clc
		adc 10
		tcs
		lda FAT_ATTR_DIRECTORY
		sep m
		ldy SFatDirectoryEntry_uiAttributes
		sta [[D + F_POINTER]:24 + Y]
		ldy SFatDirectoryEntry_sRaw + RAW_uiAttributes
		sta [[D + F_POINTER]:24 + Y]
		rep m
		lda 0
		ldy SFatDirectoryEntry_uiSize
		sta [[D + F_POINTER]:24 + Y]
		ldy SFatDirectoryEntry_uiSize + 2
		sta [[D + F_POINTER]:24 + Y]
		ldy SFatDirectoryEntry_sRaw + RAW_uiSize
		sta [[D + F_POINTER]:24 + Y]
		ldy SFatDirectoryEntry_sRaw + RAW_uiSize + 2
		sta [[D + F_POINTER]:24 + Y]
		ldy SFatDirectoryEntry_uiSectorAddress
		sta [[D + F_POINTER]:24 + Y]
		ldy SFatDirectoryEntry_uiSectorAddress + 2
		sta [[D + F_POINTER]:24 + Y]
		ldy SFatDirectoryEntry_uiSectorOffset
		sta [[D + F_POINTER]:24 + Y]
		ldy CFatVolume_muiRootCluster
		lda [[D + F_THIS]:24 + Y]
		ldy SFatDirectoryEntry_sRaw + RAW_uiFirstClusterLowWord
		sta [[D + F_POINTER]:24 + Y]
		ldy CFatVolume_muiRootCluster + 2
		lda [[D + F_THIS]:24 + Y]
		ldy SFatDirectoryEntry_sRaw + RAW_uiFirstClusterHighWord
		sta [[D + F_POINTER]:24 + Y]
		lda FAT_SUCCESS
		rts
RootName:
		.byte "ROOT", 0


; EFatCode CFatVolume::GetFileEntry(const char* szPath, SFatDirectoryEntry* psEntry)
GE_PATH			= F_ARGUMENT
GE_ENTRY		= F_ARGUMENT + 4
GE_CURRENT		= F_LOCALS + 24		; The directory entry the next level is in (NULL: the root).
GE_LONG			= F_LOCALS + 28		; uint16 auiConstructedLongFilename[FAT_MAX_PATH + 1] (below the frame)
GE_LEVEL		= F_LOCALS + 32		; char szCurrentLevelPath[FAT_MAX_PATH + 1] (below the frame)
GE_SHORT		= F_LOCALS + 36		; char szConstructedShortFileName[13] (below the frame)
GE_MATCH		= F_LOCALS + 40		; bool bMatch
GE_LONG_NAME	= F_LOCALS + 42		; bool bLongFilename
GE_RESULT		= F_LOCALS + 44
GE_BELOW		= SIZEOF_SFatQueryState + (FAT_MAX_PATH + 1) * 2 + (FAT_MAX_PATH + 1) + 13 + 1
		.global _CFatVolume__GetFileEntry
_CFatVolume__GetFileEntry:
		.width (A, X), 16
		jsr Enter
		pei [D + GE_PATH + 2]
		pei [D + GE_PATH]
		jsl _StepPathOverSlash__FPKc
		ply
		ply
		sta [D + GE_PATH]
		stx [D + GE_PATH + 2]
		lda [[D + GE_PATH]:24]
		and 0xFF
		bne GetEntryPath
		lda [D + GE_ENTRY]
		sta [D + F_POINTER]
		lda [D + GE_ENTRY + 2]
		sta [D + F_POINTER + 2]
		jsr FakeRootEntry
		jmp Leave
GetEntryPath:
		; The query and the names below the frame.
		tsc
		sec
		sbc GE_BELOW
		tcs
		inc A
		sta [D + Q_QUERY]
		clc
		adc SIZEOF_SFatQueryState
		sta [D + GE_LONG]
		clc
		adc (FAT_MAX_PATH + 1) * 2
		sta [D + GE_LEVEL]
		clc
		adc FAT_MAX_PATH + 1
		sta [D + GE_SHORT]
		stz [D + Q_QUERY + 2]
		stz [D + GE_LONG + 2]
		stz [D + GE_LEVEL + 2]
		stz [D + GE_SHORT + 2]
		stz [D + GE_CURRENT]
		stz [D + GE_CURRENT + 2]
		pea FAT_MAX_PATH + 1
		pea 0
		pei [D + GE_LEVEL + 2]
		pei [D + GE_LEVEL]
		jsl _memset
		tsc
		clc
		adc 8
		tcs
		pei [D + Q_QUERY + 2]
		pei [D + Q_QUERY]
		jsl _SFatQueryState__Init
		ply
		ply
GetEntryLevel:
		jsr NextPathItem
		bcc GetEntryLevelFound
		lda FAT_INVALID_FILENAME
		jmp GetEntryDone
GetEntryLevelFound:
		pea 1
		pei [D + Q_QUERY + 2]
		pei [D + Q_QUERY]
		pea FAT_ATTR_ANY_FILE
		pei [D + GE_CURRENT + 2]
		pei [D + GE_CURRENT]
		pei [D + F_THIS + 2]
		pei [D + F_THIS]
		jsl QueryFirstEntry
		tay
		tsc
		clc
		adc 16
		tcs
		tya
		cmp FAT_SUCCESS
		beq GetEntryFirst
		jmp GetEntryDone
GetEntryFirst:
		jsr QueryEntry
		ldy RAW_szShortName
		jsr EntryByte
		bne GetEntryMatch
		jmp GetEntryNotFound
GetEntryMatch:
		; MatchesFatFileName(&bMatch, &bLongFilename, szConstructedShortFileName, auiConstructedLongFilename,
		;                    szCurrentLevelPath, sQuery.auiLongFilename, psCurrentEntryRaw->szShortName)
		lda [D + Q_ENTRY]
		clc
		adc RAW_szShortName
		tax
		lda [D + Q_ENTRY + 2]
		adc 0
		pha
		phx
		lda [D + Q_QUERY]
		clc
		adc SFatQueryState_auiLongFilename
		tax
		lda [D + Q_QUERY + 2]
		adc 0
		pha
		phx
		pei [D + GE_LEVEL + 2]
		pei [D + GE_LEVEL]
		pei [D + GE_LONG + 2]
		pei [D + GE_LONG]
		pei [D + GE_SHORT + 2]
		pei [D + GE_SHORT]
		pea 0
		tdc
		clc
		adc GE_LONG_NAME
		pha
		pea 0
		tdc
		clc
		adc GE_MATCH
		pha
		jsl _MatchesFatFileName__FPbPbPcPjPcPjPh
		tay
		tsc
		clc
		adc 28
		tcs
		tya
		cmp FAT_SUCCESS
		beq GetEntryMatching
		jmp GetEntryDone
GetEntryMatching:
		lda [D + GE_MATCH]
		and 0xFF
		beq GetEntryNext
		jmp GetEntryMatched
GetEntryNext:
		pea 0
		pea 1
		pei [D + Q_QUERY + 2]
		pei [D + Q_QUERY]
		pei [D + F_THIS + 2]
		pei [D + F_THIS]
		jsl QueryNextEntry
		tay
		tsc
		clc
		adc 12
		tcs
		tya
		cmp FAT_SUCCESS
		beq GetEntryNextFound
		jmp GetEntryDone
GetEntryNextFound:
		jsr QueryCache
		jsr ValidateCache
		bcc GetEntryNextValid
		jmp GetEntryDone			; The query's sectors unlocked on the way out.
GetEntryNextValid:
		jsr QueryEntry
		ldy RAW_szShortName
		jsr EntryByte
		bne GetEntryCompare
		jmp GetEntryNotFound
GetEntryCompare:
		lda [D + GE_LONG_NAME]
		and 0xFF
		beq GetEntryCompareShort
		lda [D + Q_QUERY]
		clc
		adc SFatQueryState_auiLongFilename
		tax
		lda [D + Q_QUERY + 2]
		adc 0
		pha
		phx
		pei [D + GE_LONG + 2]
		pei [D + GE_LONG]
		jsl _CompareFatLongName__FPjPj
		ply
		ply
		ply
		ply
		cmp 0
		bne GetEntryCompared
GetEntryCompareShort:
		lda [D + Q_ENTRY]
		clc
		adc RAW_szShortName
		tax
		lda [D + Q_ENTRY + 2]
		adc 0
		pha
		phx
		pei [D + GE_SHORT + 2]
		pei [D + GE_SHORT]
		jsl _CompareFatShortName__FPcPc
		ply
		ply
		ply
		ply
		and 0xFF
GetEntryCompared:
		sta [D + GE_MATCH]
		jmp GetEntryMatching
GetEntryMatched:
		lda [D + Q_ENTRY]
		sta [D + GE_CURRENT]
		lda [D + Q_ENTRY + 2]
		sta [D + GE_CURRENT + 2]
		lda [[D + GE_PATH]:24]
		and 0xFF
		beq GetEntryFound
		jmp GetEntryLevel

GetEntryFound:
		jsr QueryCache
		jsr ValidateCache
		bcc GetEntryValid
		jmp GetEntryDone
GetEntryValid:
		jsr QueryEntry
		lda [D + GE_ENTRY]
		sta [D + F_POINTER]
		lda [D + GE_ENTRY + 2]
		sta [D + F_POINTER + 2]
		lda [D + Q_ENTRY]
		sta [D + F_WORK]
		lda [D + Q_ENTRY + 2]
		sta [D + F_WORK + 2]
		jsr FillEntry
		jsr QuerySector
		lda [D + F_SECTOR]
		ldy SFatDirectoryEntry_uiSectorAddress
		sta [[D + F_POINTER]:24 + Y]
		lda [D + F_SECTOR + 2]
		ldy SFatDirectoryEntry_uiSectorAddress + 2
		sta [[D + F_POINTER]:24 + Y]
		jsr EntryOffset
		ldy SFatDirectoryEntry_uiSectorOffset
		sta [[D + F_POINTER]:24 + Y]
		lda FAT_SUCCESS
		bra GetEntryDone
GetEntryNotFound:
		lda 0
		sep m
		sta [[D + GE_ENTRY]:24]
		rep m
		lda FAT_SUCCESS
GetEntryDone:
		sta [D + GE_RESULT]
		jsr KillQuery
		lda [D + GE_RESULT]
		jmp Leave


; Q_QUERY->Kill(&mcSectorCache)
KillQuery:
		.width (A, X), 16
		jsr SectorCache
		pei [D + F_WORK2 + 2]
		pei [D + F_WORK2]
		pei [D + Q_QUERY + 2]
		pei [D + Q_QUERY]
		jsl _SFatQueryState__Kill
		tsc
		clc
		adc 8
		tcs
		rts


; FindNextPathItem(GE_PATH, GE_LEVEL): the path's next level into the level name and GE_PATH past it.  Carry set if
; the level is longer than FAT_MAX_PATH.
NextPathItem:
		.width (A, X), 16
		pei [D + GE_PATH + 2]
		pei [D + GE_PATH]
		jsl _StepPathOverSlash__FPKc
		ply
		ply
		sta [D + GE_PATH]
		stx [D + GE_PATH + 2]
		ldy 0
		sep m
NextPathItemCopy:
		lda [[D + GE_PATH]:24 + Y]
		beq NextPathItemEnd
		cmp '\\'
		beq NextPathItemEnd
		cpy FAT_MAX_PATH
		bcs NextPathItemLong
		sta [[D + GE_LEVEL]:24 + Y]
		iny
		bra NextPathItemCopy
NextPathItemLong:
		rep m
		sec
		rts
NextPathItemEnd:
		.width A, 8
		lda 0
		sta [[D + GE_LEVEL]:24 + Y]
		rep m
		tya
		clc
		adc [D + GE_PATH]
		sta [D + GE_PATH]
		bcc NextPathItemReturn
		inc [D + GE_PATH + 2]
NextPathItemReturn:
		clc
		rts


; EFatCode CFatVolume::SeekByClusterCount(uint32 uiClusterIndex, uint32 uiClusterCount, uint32* puiNewClusterIndex)
		.global _CFatVolume__SeekByClusterCount
_CFatVolume__SeekByClusterCount:
		.width (A, X), 16
		jsr Enter
		lda [D + F_ARGUMENT]
		sta [D + F_CLUSTER]
		lda [D + F_ARGUMENT + 2]
		sta [D + F_CLUSTER + 2]
		lda [D + F_ARGUMENT + 4]
		ora [D + F_ARGUMENT + 6]
		beq SeekDone
SeekNext:
		lda [D + F_CLUSTER + 2]
		bne SeekCluster
		lda [D + F_CLUSTER]
		cmp 2
		bcs SeekCluster
		lda FAT_INVALID_CLUSTER
		jmp Leave
SeekCluster:
		jsr NextCluster
		bcc SeekRead
		jmp Leave
SeekRead:
		lda [D + F_CLUSTER]
		ldx [D + F_CLUSTER + 2]
		jsr IsEndOfChain
		bcc SeekCount
		lda FAT_UNKNOWN_ERROR
		jmp Leave
SeekCount:
		lda [D + F_ARGUMENT + 4]
		bne SeekCountLow
		dec [D + F_ARGUMENT + 6]
SeekCountLow:
		dec A
		sta [D + F_ARGUMENT + 4]
		ora [D + F_ARGUMENT + 6]
		bne SeekNext
SeekDone:
		lda [D + F_CLUSTER]
		ldx [D + F_CLUSTER + 2]
		ldy F_ARGUMENT + 8
		jsr StoreThrough
		lda FAT_SUCCESS
		jmp Leave


; ---- Register entries (the compiler's register arguments, W65C816.txt), small rather than fast: each
; saves Y when it holds an argument, puts its stack entry's address in Y and goes to its shape's helper,
; which pushes the argument words again as the stack entry wants them (A's, X's and Y's, and the words the
; caller pushed) and calls it in this bank.  Made from the compiled C++'s labels by a script; the stack
; entries are unchanged.

		.global _CFatVolume__GetID.ax, _CFatVolume__GetFatSize.ax, _CFatVolume__GetRootCluster.ax, _CFatVolume__GetRootSector.ax, _CFatVolume__GetFirstDataSector.ax, _CFatVolume__GetNoOfSectors.ax
		.global _CFatVolume__GetNumClusters.ax, _CFatVolume__GetNextFreeCluster.ax, _CFatVolume__GetTotalFreeClusters.ax, _CFatVolume__GetFileSystemInfoSector.ax, _CFatVolume__GetFileDrive.ax
		.global _CFatVolume__GetRootDirectorySectors.ax, _CFatVolume__GetFileSystemType.ax, _CFatVolume__GetNoOfFatTables.ax, _CFatVolume__GetSectorCache.ax, _CFatVolume__GetLabel.ax
		.global _CFatVolume__GetPageSize.ax, _CFatVolume__FatIsEOFEntry.ax, _CFatVolume__GetEndOfClusterMarker.ax, _CFatVolume__GetBadClusterMarker.ax, _CFatVolume__GetClusterEntryMask.ax, _CFatVolume__GetEntryCluster.ax
		.global _CFatVolume__CalculateFirstSectorOfCluster.ax, _CFatVolume__CalculateFATIndexAndOffset.ax, _CFatVolume__ReadSector.axssssy, _CFatVolume__ReadFatEntry.ax
		.global _CFatVolume__GetNextClusterEntry.ax, _CFatVolume__Flush.ax, _CFatVolume__Mount.ax, _CFatVolume__Unmount.ax
		.global _CFatVolume__FillDirectoryEntryFromRawEntry.ax, _CFatVolume__FindFirstFATEntry.axssy, _CFatVolume__FindNextFATEntry.ax, _CFatVolume__GetFileEntry.ax, _CFatVolume__SeekByClusterCount.ax

_CFatVolume__GetID.ax:
		.width (A, X), 16
		ldy _CFatVolume__GetID & 0xFFFF
		brl RegisterEntry_ax_0

_CFatVolume__GetFatSize.ax:
		.width (A, X), 16
		ldy _CFatVolume__GetFatSize & 0xFFFF
		brl RegisterEntry_ax_0

_CFatVolume__GetRootCluster.ax:
		.width (A, X), 16
		ldy _CFatVolume__GetRootCluster & 0xFFFF
		brl RegisterEntry_ax_0

_CFatVolume__GetRootSector.ax:
		.width (A, X), 16
		ldy _CFatVolume__GetRootSector & 0xFFFF
		brl RegisterEntry_ax_0

_CFatVolume__GetFirstDataSector.ax:
		.width (A, X), 16
		ldy _CFatVolume__GetFirstDataSector & 0xFFFF
		brl RegisterEntry_ax_0

_CFatVolume__GetNoOfSectors.ax:
		.width (A, X), 16
		ldy _CFatVolume__GetNoOfSectors & 0xFFFF
		brl RegisterEntry_ax_0

_CFatVolume__GetNumClusters.ax:
		.width (A, X), 16
		ldy _CFatVolume__GetNumClusters & 0xFFFF
		brl RegisterEntry_ax_0

_CFatVolume__GetNextFreeCluster.ax:
		.width (A, X), 16
		ldy _CFatVolume__GetNextFreeCluster & 0xFFFF
		brl RegisterEntry_ax_0

_CFatVolume__GetTotalFreeClusters.ax:
		.width (A, X), 16
		ldy _CFatVolume__GetTotalFreeClusters & 0xFFFF
		brl RegisterEntry_ax_0

_CFatVolume__GetFileSystemInfoSector.ax:
		.width (A, X), 16
		ldy _CFatVolume__GetFileSystemInfoSector & 0xFFFF
		brl RegisterEntry_ax_0

_CFatVolume__GetFileDrive.ax:
		.width (A, X), 16
		ldy _CFatVolume__GetFileDrive & 0xFFFF
		brl RegisterEntry_ax_0

_CFatVolume__GetRootDirectorySectors.ax:
		.width (A, X), 16
		ldy _CFatVolume__GetRootDirectorySectors & 0xFFFF
		brl RegisterEntry_ax_0

_CFatVolume__GetFileSystemType.ax:
		.width (A, X), 16
		ldy _CFatVolume__GetFileSystemType & 0xFFFF
		brl RegisterEntry_ax_0

_CFatVolume__GetNoOfFatTables.ax:
		.width (A, X), 16
		ldy _CFatVolume__GetNoOfFatTables & 0xFFFF
		brl RegisterEntry_ax_0

_CFatVolume__GetSectorCache.ax:
		.width (A, X), 16
		ldy _CFatVolume__GetSectorCache & 0xFFFF
		brl RegisterEntry_ax_0

_CFatVolume__GetLabel.ax:
		.width (A, X), 16
		ldy _CFatVolume__GetLabel & 0xFFFF
		brl RegisterEntry_ax_0

_CFatVolume__GetPageSize.ax:
		.width (A, X), 16
		ldy _CFatVolume__GetPageSize & 0xFFFF
		brl RegisterEntry_ax_0

_CFatVolume__FatIsEOFEntry.ax:
		.width (A, X), 16
		ldy _CFatVolume__FatIsEOFEntry & 0xFFFF
		brl RegisterEntry_ax_2

_CFatVolume__GetEndOfClusterMarker.ax:
		.width (A, X), 16
		ldy _CFatVolume__GetEndOfClusterMarker & 0xFFFF
		brl RegisterEntry_ax_0

_CFatVolume__GetBadClusterMarker.ax:
		.width (A, X), 16
		ldy _CFatVolume__GetBadClusterMarker & 0xFFFF
		brl RegisterEntry_ax_0

_CFatVolume__GetClusterEntryMask.ax:
		.width (A, X), 16
		ldy _CFatVolume__GetClusterEntryMask & 0xFFFF
		brl RegisterEntry_ax_0

_CFatVolume__GetEntryCluster.ax:
		.width (A, X), 16
		ldy _CFatVolume__GetEntryCluster & 0xFFFF
		brl RegisterEntry_ax_2

_CFatVolume__CalculateFirstSectorOfCluster.ax:
		.width (A, X), 16
		ldy _CFatVolume__CalculateFirstSectorOfCluster & 0xFFFF
		brl RegisterEntry_ax_2

_CFatVolume__CalculateFATIndexAndOffset.ax:
		.width (A, X), 16
		ldy _CFatVolume__CalculateFATIndexAndOffset & 0xFFFF
		brl RegisterEntry_ax_6

_CFatVolume__ReadSector.axssssy:
		.width (A, X), 16
		phy
		ldy _CFatVolume__ReadSector & 0xFFFF
		brl RegisterEntry_axssssy_4

_CFatVolume__ReadFatEntry.ax:
		.width (A, X), 16
		ldy _CFatVolume__ReadFatEntry & 0xFFFF
		brl RegisterEntry_ax_8

_CFatVolume__GetNextClusterEntry.ax:
		.width (A, X), 16
		ldy _CFatVolume__GetNextClusterEntry & 0xFFFF
		brl RegisterEntry_ax_4


_CFatVolume__Flush.ax:
		.width (A, X), 16
		ldy _CFatVolume__Flush & 0xFFFF
		brl RegisterEntry_ax_0


_CFatVolume__Mount.ax:
		.width (A, X), 16
		ldy _CFatVolume__Mount & 0xFFFF
		brl RegisterEntry_ax_2

_CFatVolume__Unmount.ax:
		.width (A, X), 16
		ldy _CFatVolume__Unmount & 0xFFFF
		brl RegisterEntry_ax_0

_CFatVolume__FillDirectoryEntryFromRawEntry.ax:
		.width (A, X), 16
		ldy _CFatVolume__FillDirectoryEntryFromRawEntry & 0xFFFF
		brl RegisterEntry_ax_4

_CFatVolume__FindFirstFATEntry.axssy:
		.width (A, X), 16
		phy
		ldy _CFatVolume__FindFirstFATEntry & 0xFFFF
		brl RegisterEntry_axssy_6

_CFatVolume__FindNextFATEntry.ax:
		.width (A, X), 16
		ldy _CFatVolume__FindNextFATEntry & 0xFFFF
		brl RegisterEntry_ax_4

_CFatVolume__GetFileEntry.ax:
		.width (A, X), 16
		ldy _CFatVolume__GetFileEntry & 0xFFFF
		brl RegisterEntry_ax_4

_CFatVolume__SeekByClusterCount.ax:
		.width (A, X), 16
		ldy _CFatVolume__SeekByClusterCount & 0xFFFF
		brl RegisterEntry_ax_6


RegisterEntry_ax_0:
		.width (A, X), 16
		phx
		pha
		phk
		per RegisterEntry_ax_0_Return - 1
		dey
		phy
		rts
RegisterEntry_ax_0_Return:
		.width (A, X), 16
		ply
		ply
		rtl

RegisterEntry_ax_2:
		.width (A, X), 16
		pha
		lda [S + 8]
		pha
		lda [S + 8]
		pha
		phx
		lda [S + 7]
		pha
		phk
		per RegisterEntry_ax_2_Return - 1
		dey
		phy
		rts
RegisterEntry_ax_2_Return:
		.width (A, X), 16
		tay
		tsc
		clc
		adc 10
		tcs
		tya
		rtl

RegisterEntry_ax_6:
		.width (A, X), 16
		pha
		lda [S + 16]
		pha
		lda [S + 16]
		pha
		lda [S + 16]
		pha
		lda [S + 16]
		pha
		lda [S + 16]
		pha
		lda [S + 16]
		pha
		phx
		lda [S + 15]
		pha
		phk
		per RegisterEntry_ax_6_Return - 1
		dey
		phy
		rts
RegisterEntry_ax_6_Return:
		.width (A, X), 16
		tay
		tsc
		clc
		adc 18
		tcs
		tya
		rtl

RegisterEntry_axssssy_4:
		.width (A, X), 16
		pha
		lda [S + 3]
		pha
		lda [S + 16]
		pha
		lda [S + 16]
		pha
		lda [S + 16]
		pha
		lda [S + 16]
		pha
		phx
		lda [S + 13]
		pha
		phk
		per RegisterEntry_axssssy_4_Return - 1
		dey
		phy
		rts
RegisterEntry_axssssy_4_Return:
		.width (A, X), 16
		tay
		tsc
		clc
		adc 18
		tcs
		tya
		rtl

RegisterEntry_ax_4:
		.width (A, X), 16
		pha
		lda [S + 12]
		pha
		lda [S + 12]
		pha
		lda [S + 12]
		pha
		lda [S + 12]
		pha
		phx
		lda [S + 11]
		pha
		phk
		per RegisterEntry_ax_4_Return - 1
		dey
		phy
		rts
RegisterEntry_ax_4_Return:
		.width (A, X), 16
		tay
		tsc
		clc
		adc 14
		tcs
		tya
		rtl

RegisterEntry_ax_8:
		.width (A, X), 16
		pha
		lda [S + 20]
		pha
		lda [S + 20]
		pha
		lda [S + 20]
		pha
		lda [S + 20]
		pha
		lda [S + 20]
		pha
		lda [S + 20]
		pha
		lda [S + 20]
		pha
		lda [S + 20]
		pha
		phx
		lda [S + 19]
		pha
		phk
		per RegisterEntry_ax_8_Return - 1
		dey
		phy
		rts
RegisterEntry_ax_8_Return:
		.width (A, X), 16
		tay
		tsc
		clc
		adc 22
		tcs
		tya
		rtl

RegisterEntry_axssy_6:
		.width (A, X), 16
		pha
		lda [S + 18]
		pha
		lda [S + 18]
		pha
		lda [S + 18]
		pha
		lda [S + 18]
		pha
		lda [S + 11]
		pha
		lda [S + 20]
		pha
		lda [S + 20]
		pha
		phx
		lda [S + 17]
		pha
		phk
		per RegisterEntry_axssy_6_Return - 1
		dey
		phy
		rts
RegisterEntry_axssy_6_Return:
		.width (A, X), 16
		tay
		tsc
		clc
		adc 22
		tcs
		tya
		rtl
