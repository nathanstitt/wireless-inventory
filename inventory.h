//
//	Palm App Name:   		"BasicApp"
//
//	Palm App Version:		"1.0"


#ifndef _INVENTORY_H_
#define _INVENTORY_H_

#include "pilot.h"

typedef struct {
	char	code[ MAX_DB_REC_CODE ];
	char    desc[ MAX_DB_REC_DESC ];
	char    um[ MAX_DB_REC_UM ];
	Boolean valid;
	UInt16 index;
	UInt16  qty;
} DBRecordType;



#endif // _INVENTORY_H_
