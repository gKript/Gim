//
//  gim_prsr_get_mem.cc
//
//  Helper of gim_prsr_get_test.cc: the memory in use by the process (working set), read with psapi.
//  It is in its own file because windows.h defines names that clash with the Gim headers.
//  Standard library and Windows API used on purpose: no Gim class measures the memory of the process.
//
#include <cstring>
#include <windows.h>
#include <psapi.h>

size_t memory_in_use( void ) {
	PROCESS_MEMORY_COUNTERS pmc;
	memset( &pmc , 0 , sizeof( pmc ) );
	pmc.cb = sizeof( pmc );
	GetProcessMemoryInfo( GetCurrentProcess() , &pmc , sizeof( pmc ) );
	return pmc.WorkingSetSize;
}
