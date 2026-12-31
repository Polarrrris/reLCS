// The files on the disc: a table of all names with their sectors is made at the start, reading goes through CdStream.
// Umd... are the names of the PSP version (in the Android library too), CdFile... and the rest are ours
#pragma once
#include "types.h"
struct cUmdFile; // a file number as a pointer
struct cUmdRequest;
cUmdFile *UmdOpen(const char *name);  // 0x2E5D18, nil: not there
void UmdClose(cUmdFile *file);   // 0x2E5D38
int32 UmdSeek(cUmdFile *file, int32 offset, int32 origin); // 0x2E5D58
int32 UmdLength(cUmdFile *file);  // 0x2E5D78
int32 UmdRead(cUmdFile *file, void *buffer, uint32 size); // 0x2E5DA0 (the table calls it UmdLength): waits
void UmdCancel(cUmdRequest *request);  // 0x2E5E68, empty
int32 UmdWait(cUmdRequest *request, int32 *result); // 0x2E5E70: the size of the last read, does not wait
bool IsDiscError();    // 0x2E5EA8
int32 FindCdFile(const char *name, const char **entryName, uint32 *sector, uint32 *size); // 0x2E60F8
int32 CdFileOpen(const char *name);  // 0x2E6208, 0: not there or too many
int32 CdFileClose(int32 file);   // 0x2E6350
int32 CdFileSeek(int32 file, int32 offset, int32 origin); // 0x2E6380
int32 CdFileGetSize(int32 file);  // 0x2E6418
int32 CdFileTell(int32 file);   // 0x2E6438
cUmdRequest *CdFileRead(
	int32 file, void *buffer, int32 size, void (*callback)(cUmdRequest *), int32 channel); // 0x2E6458
cUmdRequest *CdFileReadAsync(
	int32 file, void *buffer, int32 size, int32 priority, void (*callback)(cUmdRequest *)); // 0x2E65B8
void InitialiseDiscDirectory(); // 0x2E5E88
