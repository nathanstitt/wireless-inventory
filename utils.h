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

#ifdef __cplusplus
extern "C" {
#endif

MemPtr GetObjectPtr (UInt16 objectID);
void SetFieldText( UInt16 nFieldID, const Char *  pSrcText, Int16 nMaxSize, Boolean bRedraw );
void FreeFieldHandle( Int16 ID );
//Boolean ScanGetBarTypeStr( UInt8 barType, Char *  pszBarType, UInt16 nStrLen );

#ifdef __cplusplus
}
#endif


#endif // _UTILS_H_