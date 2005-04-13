/************************************************************************
* COPYRIGHT: 	Copyright  ©  1998 Symbol Technologies, Inc. 
*
* FILE: 		Utils.h
*
* SYSTEM: 		Symbol barcode scanner for Palm III.
* 
* HEADER: 		Scan Demo Utility Functions
* 
* DESCRIPTION: 	Various utility functions.
*
* HISTORY: 		3/2/97    SS   Created
* 				...
*************************************************************************/
#ifndef _UTILS_H_
#define _UTILS_H_


#define kPalmOS10Version        sysMakeROMVersion(1,0,0,sysROMStageRelease,0)

#include "inventory.h"

#ifdef __cplusplus
extern "C" {
#endif

	MemPtr GetObjectPtr (UInt16 objectID);
	Err makeUpper(Char * outDstText, Char * inSrcText);
	Err RomVersionCompatible(UInt32 requiredVersion, UInt16 launchFlags);
	Char* GetField( FieldPtr field );
	FieldPtr SetField(  UInt16 fieldID, MemPtr str);
	void ShowResult( char *str, Err error);
	void initBarcodeScanner();
	void initNetwork();
	void stopNetwork();
	DmOpenRef initDB();
	Boolean inline network_capable();
	UInt16 GetQty( UInt16 index );
	Boolean SendQty( UInt16 index, UInt16 qty );
	Boolean SetRecordFromNet( DBRecordType *rec, UInt16 index );

#ifdef __cplusplus
}
#endif


#endif // _UTILS_H_
