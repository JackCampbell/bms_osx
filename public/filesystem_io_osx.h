//===== Mac only (lane bms-r12-playhitch): the main thread's file I/O for the engine's hitch line =====//
//
// filesystem_stdio counts the time the main thread spends opening and reading files (VPK chunks included); the
// engine's host_hitch_ms line (engine/host.cpp) reads and clears it once per frame through
// dlsym( RTLD_DEFAULT, "FileSystemMainThreadIO_OSX" ). Linux never builds this.
//
//=============================================================================================================//

#ifndef FILESYSTEM_IO_OSX_H
#define FILESYSTEM_IO_OSX_H

struct FileSystemIO_OSX_t
{
	double				flOpenMs;		// CFileSystem_Stdio::FS_fopen on the main thread
	double				flReadMs;		// CFileSystem_Stdio::FS_fread on the main thread
	unsigned int		nOpens;
	unsigned int		nReads;
	unsigned long long	nBytes;
};

typedef FileSystemIO_OSX_t *( *FileSystemIOFn_OSX_t )();

#endif // FILESYSTEM_IO_OSX_H
