/************************************************************************
* COPYRIGHT: 	Copyright  ©  1998 Symbol Technologies, Inc. 
*
* FILE: 		Utils.c
*
* SYSTEM: 		Symbol barcode scanner for Palm III.
*
* MODULE: 		Utility functions.
*
* DESCRIPTION: 	Commonly used utility functions.
*
* FUNCTIONS: 	GetObjectPtr		// Get a UI element contained in a Form
*				SetFieldText		// Set the text in a field
*				FreeFieldText		// Free the field's allocated text handle
*				ScanGetBarTypeS...	// Get barCode type string from resource
*
* HISTORY:     3/2/97    SS   Created
*              ...
*************************************************************************/
#ifdef __cplusplus
extern "C" {
#endif
#include <PalmOS.h>
#include <StringMgr.h>
#include <PalmTypes.h>
#include <PalmCompatibility.h>
#include <DLServer.h>
#include <SysEvtMgr.h>

#include "utils.h"
#include "inventory.h"
#include "scan-manager-defs.h"

	extern FormPtr Form;
	extern UInt8 NumCompressedWords;
	extern MemHandle CompressedWordsMemHandle;
	extern MemHandle CompressedWordsMemHandle;
	extern char *CompressedWordsString;
	extern char *CompressedWords[ 255 ];
	extern char *DeviceName;
#ifdef __cplusplus
}
#endif

extern char msg[40];
static Boolean network_=false;
static UInt16 NetRefnum;
static NetSocketRef netSocket;
static Err error;

/***********************************************************************
 *
 * FUNCTION:    GetObjectPtr
 *
 * DESCRIPTION: This routine returns a pointer to an object in the current
 *              form.
 *
 * PARAMETERS:  objectID (in) - The resource ID of the control to get.
 *
 * RETURNED:    Pointer to the control.
 *
 ***********************************************************************/
MemPtr GetObjectPtr (UInt16 objectID)
{
	FormPtr frm;
	frm = FrmGetActiveForm ();
	if( frm )
		return (FrmGetObjectPtr (frm, FrmGetObjectIndex (frm, objectID)));
	else
		return NULL;
}

Char* GetField( FieldPtr field )
{
	Char *p = FldGetTextPtr(field);
	return (p ? p : "");
}

FieldPtr SetField(  UInt16 fieldID, MemPtr str)
{

	UInt16		obj;
	FieldPtr	fld;
	CharPtr		p;
	VoidHand	h;
	
	obj = FrmGetObjectIndex( Form, fieldID);
	fld = (FieldPtr)FrmGetObjectPtr( Form, obj);
	h = (VoidHand)FldGetTextHandle(fld);
	if (h == NULL)
	{
		h = MemHandleNew (FldGetMaxChars(fld)+1);
		ErrFatalDisplayIf(!h, "No Memory");
	}
	
	p = (CharPtr)MemHandleLock(h);
	StrCopy(p, str);
	MemHandleUnlock(h);
	
	FldSetTextHandle(fld, (Handle)h);

	FrmDrawForm( Form );
	return fld;
}



Err makeUpper(Char * outDstText, Char * inSrcText)
{
	// I assume outDstText is at least as big as inSrcText
	UInt16 ioDstLength = StrLen(inSrcText);
	Err err;
	// convert string
	err = TxtTransliterate (inSrcText, StrLen(inSrcText),
				outDstText, &ioDstLength, translitOpUpperCase);
	// terminate the converted string
	if (!err)
		outDstText[ioDstLength] = '\0';
	return err;
}


Err RomVersionCompatible(UInt32 requiredVersion, UInt16 launchFlags)
{
   UInt32 romVersion;

   // See if we're on in minimum required version of the ROM or later.
   FtrGet(sysFtrCreator, sysFtrNumROMVersion, &romVersion);
   if (romVersion < requiredVersion) {
      if ((launchFlags & (sysAppLaunchFlagNewGlobals | sysAppLaunchFlagUIApp)) ==
          (sysAppLaunchFlagNewGlobals | sysAppLaunchFlagUIApp)) {
         FrmAlert (RomIncompatibleAlert);
        
         // Palm OS 1.0 will continuously relaunch this app unless we switch to 
         // another safe one.
         if (romVersion <= kPalmOS10Version) {
            AppLaunchWithCommand(sysFileCDefaultApp, sysAppLaunchCmdNormalLaunch, NULL);
         }
      }
        
      return sysErrRomIncompatible;
   }

   return errNone;
}


#define GeneralAlert                              1201



Boolean
RefreshNetwork (Boolean reconnectIfDown ) {

	UInt16		ifErrs	= 0;
	Boolean	allUp		= false;
	Boolean	isConn		= false;

	// check the status of the connection, and bring it up if 
	// reconnectIfDown is true. allUp will contain the
	// connection status.
	error = NetLibConnectionRefresh ( NetRefnum, reconnectIfDown, &allUp, &ifErrs );
													
	if ( error != 0 )
	{
		ErrDisplay("Refresh Network Failed");
	}
	else if ( ifErrs != 0 )
	{
		StrPrintF (msg, "Refresh Network Err: x%x",ifErrs);
		ErrDisplay(msg);
	}
	else
		isConn = allUp;
	
	return isConn;
			
}	

Boolean
inline is_err( ret ){
	if ( 0 == ret ){
		ErrDisplay("lost connection");
		return true;
	} else if ( -1 == ret ){
		switch ( error ){
		case netErrTimeout:
			ErrDisplay("Network Timed Out");
			break;
		case netErrNotOpen:
			ErrDisplay("Conn not open");
			break;
		case netErrParamErr:
			ErrDisplay("Conn param error");
			break;
		case netErrSocketNotOpen:
			ErrDisplay("Conn socket not open");
			break;
		case netErrWouldBlock:
			ErrDisplay("Would Block");
			break;
		case netErrUserCancel:
			ErrDisplay("Op canceled by user");
			break;
		default:
			ErrDisplay("Unkown");
		}
		return true;
	}
	return false;
}

Boolean
SetRecordFromNet( DBRecordType *rec, UInt16 index ){
	UInt16 ret=0;
	UInt16 sent=0;

	if ( ! RefreshNetwork( true ) ){
		return 0;
	}
	sent=NetLibSend ( NetRefnum, netSocket, &index, 2, 0, 0, 0, -1, &error );
	if ( -1 == sent ){
		ErrAlert( error );
		return false;
	}
	if ( ! sent ) {
		ErrDisplay("lost connection");
		return false;
	}
	if ( sent != 2 ){
		ErrDisplay("didn't send all");
	}
	if ( is_err(  NetLibReceive( NetRefnum, netSocket, &(rec->qty), 2, 0, 0, 0, 3, &error ) ) ){
		return false;
	}
	if ( is_err( NetLibReceive( NetRefnum, netSocket, &(rec->desc), MAX_DB_REC_DESC, 0, 0, 0, 3, &error ) ) ){
		return false;
	}
	return ret;
}



Boolean
SendQty( UInt16 index, UInt16 qty ){
	char m[5];
	Int16 sent=0;
	if ( ! network_capable() ) {
		return false;
	}
	if ( ! RefreshNetwork( true ) ){
		return false;
	}
	MemMove( &m[0], &index, 2 );
	MemMove( &m[2], &qty, 2 );
	m[4]='\n';
	sent=NetLibSend ( NetRefnum, netSocket, &m, 4, 0, 0, 0, -1, &error );
	return ( 5 == sent );
}




DmOpenRef
initDB(){
	DmOpenRef db;
	LocalID dbID;
	UInt16	dbCard;

	if ( ( db = DmOpenDatabaseByTypeCreator(DBType, CreatorID, dmModeReadWrite | dmModeShowSecret) ) ) {
		DmOpenDatabaseInfo( db, &dbID, NULL, NULL, &dbCard, NULL);
	} else {
		/* create DB */		
		if ( ( error = DmCreateDatabase(0, DBName, CreatorID, DBType, false) ) )
			ErrAlert( error );

		if (!(db = DmOpenDatabaseByTypeCreator(DBType, CreatorID, dmModeReadWrite | dmModeShowSecret)))
			ErrAlert( dmErrCantOpen );
	}
	return db;
}

Boolean
inline network_capable(){
	return network_;
}

void stopNetwork(){
	if ( network_capable() ) {
		if ( -1 == NetLibSocketClose( NetRefnum, // Network Library
					       netSocket,       // Socket reference
					       -1,           // Timeout
					       &error        // Error result
					       )
		     ){
			ErrAlert( error );
		}
		NetLibClose(NetRefnum, false);
	}
	network_=false;
}


Boolean CheckForNetwork ( void ) {
	UInt16 ifErrs;

	error = SysLibFind( "Net.lib", &NetRefnum );
	if (error) {
		return false;
	}
		
	error = NetLibOpen( NetRefnum, &ifErrs );
	if ( error == netErrAlreadyOpen ) {
		return true;  // thats ok
	}

	if ( error || ifErrs ) {
		NetLibClose( NetRefnum, false );
		return false;
	}

	return true;
}

void initNetwork(){

	NetSocketAddrINType destAddr;
	char nm[30];
	network_=false;

	if ( ! CheckForNetwork() )
		return;

	netSocket = NetLibSocketOpen( NetRefnum,        // Network library
				      netSocketAddrINET,   // Address domain
				      netSocketTypeStream, // Socket type
				      netSocketProtoIPTCP, // Protocol
				      -1,                  // Timeout
				      &error               // Error result
				      );
	if ( netSocket == -1 ) {
		return;
	}

	MemSet(&destAddr, sizeof(destAddr), 0);
	destAddr.family = netSocketAddrINET; // This should match the second argument to NetLibSocketOpen
	destAddr.port = 1111;
	destAddr.addr = NetLibAddrAToIN(NetRefnum, "192.168.1.127");


	if ( -1 == NetLibSocketConnect(NetRefnum,                  // Network library
				       netSocket,                        // Socket reference
				       (NetSocketAddrType*)&destAddr, // Destination address
				       sizeof(destAddr),              // Length of destAddr
				       1,                            // Timeout
				       &error                         // Error result
				       ) 
	     ){


		return;
	}


	DlkGetSyncInfo( NULL,NULL,NULL,nm,NULL,NULL );
	StrPrintF (msg, "%s\n",nm);
	NetLibSend ( NetRefnum, netSocket, msg, StrLen(msg), 0, 0, 0, 5, &error );
	network_=true;
}







#if 0
static void SendTCP(void)
{
   UInt16 ifErrs;
   NetSocketRef socket;
   Int16 result;
   NetSocketAddrINType destAddr;
   const UInt16 bufLen = 15;
   UInt16 sentBytes = 0;
   NetIPAddr ip;
   char buf[15] = "Hello NetLib!\n";


   // Find the network library

   ip=NetLibAddrAToIN(NetRefnum, "192.168.1.127");

   ShowResult("MainSysLibFindResult", error);
   if (error) return;

   // Get and validate the destination
//    if (!GetAddr(NetRefnum, &gPrefs.addr, &gPrefs.port)) {
//       FrmAlert(InvalidDestAlert);
//       return;
//    }

   // Open the network library
   ShowResult("MainNetLibOpenResultLabel", PROCESSING_RESULT);
   ShowResult("MainNetLibOpenIFResultLabel", PROCESSING_RESULT);
   error = NetLibOpen(NetRefnum, &ifErrs);
   ShowResult("MainNetLibOpenResultLabel", error);
   ShowResult("MainNetLibOpenIFResultLabel", ifErrs);

   if (ifErrs || (error && error != netErrAlreadyOpen)) goto CloseNetLib;

   // Open a socket
   ShowResult("MainNetLibSocketOpenResult", PROCESSING_RESULT);
   socket = NetLibSocketOpen(NetRefnum,        // Network library
                             netSocketAddrINET,   // Address domain
                             netSocketTypeStream, // Socket type
                             netSocketProtoIPTCP, // Protocol
                             -1,                  // Timeout
                             &error               // Error result
                             );
   ShowResult("MainNetLibSocketOpenResult", error);
   if (error) goto CloseNetLib;

   // Connect the socket to its destination
   MemSet(&destAddr, sizeof(destAddr), 0);
   destAddr.family = netSocketAddrINET; // This should match the second argument to NetLibSocketOpen
   destAddr.port = 1111;
   destAddr.addr = ip;
   error = 0;
   ShowResult("MainNetLibSocketConnectResult", PROCESSING_RESULT);
   result = NetLibSocketConnect(NetRefnum,                  // Network library
                                socket,                        // Socket reference
                                (NetSocketAddrType*)&destAddr, // Destination address
                                sizeof(destAddr),              // Length of destAddr
                                -1,                            // Timeout
                                &error                         // Error result
                                );
   if (result == -1) {
      ShowResult("MainNetLibSocketConnectResult", error);
      goto CloseSocket;
   } else {
      ShowResult("MainNetLibSocketConnectResult", 0);
   }

   // Send data
   ShowResult("MainBytesSentResult", PROCESSING_RESULT);
   while (sentBytes < bufLen) {
      ShowResult("MainNetLibSendResult", PROCESSING_RESULT);
      result = NetLibSend (NetRefnum,       // Network library
                           socket,             // Socket reference
                           buf + sentBytes,    // Buffer to send
                           bufLen - sentBytes, // Bytes to send from buffer
                           0,                  // Flags
                           NULL,               // Destination address -- does not apply to TCP sockets
                           0,                  // Length of destination address
                           -1,                 // Timeout
                           &error              // Error result
                           );
      if (result == -1) {
         ShowResult("MainNetLibSendResult", error);
         goto CloseSocket;
      }
      sentBytes += result;
      ShowResult("MainBytesSentResult", sentBytes);
   }
   ShowResult("MainNetLibSendResult", 0);

   // Close the socket
 CloseSocket:
   ShowResult("MainNetLibSocketCloseResult", PROCESSING_RESULT);
   result = NetLibSocketClose (NetRefnum, // Network Library
                               socket,       // Socket reference
                               -1,           // Timeout
                               &error        // Error result
                               );
   if (result == -1) {
      ShowResult("MainNetLibSocketCloseResult", error);
   } else {
      ShowResult("MainNetLibSocketCloseResult", 0);
   }

   // Close the network library

 CloseNetLib:
   ShowResult("MainNetLibCloseResult", PROCESSING_RESULT);
   error = NetLibClose(NetRefnum, false);
   ShowResult("MainNetLibCloseResult", error);
}

#endif
