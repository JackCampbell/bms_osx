//===== Mac only (lane bms-r13-loadtime): level-load file I/O trace and VPK prefetch =====//
// vpklib/vpkprefetch_osx.cpp; Linux and Windows never build or include this.
#ifndef VPKPREFETCH_OSX_H
#define VPKPREFETCH_OSX_H

class CPackedStore;

// CPackedStore::OpenFile found pFileName in pStore: trace it, remember the store, and start prefetching a map's
// content when it is a map's BSP.
void VPKPrefetchOnOpen_OSX( CPackedStore *pStore, const char *pFileName, int nArchive, int nOffset, int nSize );
// The end of CPackedStore's constructor: the prefetch looks files up in every registered store.
void VPKPrefetchRegisterStore_OSX( CPackedStore *pStore );
// ~CPackedStore
void VPKPrefetchUnregisterStore_OSX( CPackedStore *pStore );

// BMS_IO_TRACE=<file>: true when tracing.
bool VPKTraceOn_OSX();
// One trace line: tag, time, thread, then the formatted fields (tab-separated).
void VPKTrace_OSX( char chTag, const char *pFmt, ... ) __attribute__(( format( printf, 2, 3 ) ));

// An 'L' line for a 1 MiB read-cache line read that began at flStartSeconds (0: not tracing).
void VPKTraceLine_OSX( const char *pStore, int nArchive, int nLine, int nBytes, double flStartSeconds );

#endif // VPKPREFETCH_OSX_H
