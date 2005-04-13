/* -*- Mode: C++; tab-width: 8; indent-tabs-mode: t; c-basic-offset: 8 -*- */
/******************************************************************************
 *
 * Copyright (c) 1999-2004 PalmSource, Inc. All rights reserved.
 *
 * File: AppMain.c
 *
 *****************************************************************************/

#include <PalmOS.h>
#include <StringMgr.h>
#include <PalmTypes.h>
#include <PalmCompatibility.h>
#include <DLServer.h>
#include "inventory.h"

#define  SCANDATA_WIDTH	145

#include "utils.h"					// miscellaneous utility functions for this app
#include "scan-manager-defs.h"				// Scan Manager constant definitions
#include "scan-manager-struct.h"			// Scan Manager structure definitions 
#include "scan-manager.h"	 			// Scan Manager API function definitions


DmOpenRef       	db;

char msg[40];
char ItemCode[16];

/***********************************************************************
 *
 *	Entry Points
 *
 ***********************************************************************/


/***********************************************************************
 *
 *	Internal Constants
 *
 ***********************************************************************/
#define appFileCreator			'ALLM'	// register your own at http://www.palmos.com/dev/creatorid/
#define appVersionNum			0x01
#define appPrefID				0x00
#define appPrefVersionNum		0x01

#define MAX_RECORD_SIZE 100

#define ourMinVersion           sysMakeROMVersion(3,0,0,sysROMStageRelease,0)

#define SEPERATOR '|'
typedef DBRecordType* DBRecordTypePtr;

static DBRecordType CurrentRecord;


FieldPtr InputField;
FieldPtr QtyField;
FormPtr Form;
ListPtr ItemsList;


extern NetSocketRef netSocket;
char *CompressedWordsString;
char *CompressedWords[ 255 ];
UInt8 NumCompressedWords;
MemHandle CompressedWordsMemHandle;
void BlankFields( Boolean all );
Boolean updateItemsList();

Boolean SaveRecord();

/***********************************************************************
 *
 *	Internal Functions
 *
 ***********************************************************************/


char *
SearchCode(){
	char *code = GetField( InputField );
	makeUpper( ItemCode, code );
	return ItemCode;
}



static Boolean SelectRecord( UInt16 index, Boolean set_input )
{
	MemHandle recH;
	char *rec, *begin;
	char qty[5];
	SaveRecord();



	if ( ( recH = (MemHandle)DmQueryRecord(db, index) ) ) {
		rec = ( begin = MemHandleLock ( recH ) )+2;

		CurrentRecord.index=index;



		StrNCopy( CurrentRecord.code, rec, MAX_DB_REC_CODE );
		rec+=StrLen( CurrentRecord.code )+1;
		StrNCopy( CurrentRecord.um, rec, MAX_DB_REC_UM );


		if ( network_capable() ){
			if ( ! SetRecordFromNet( &CurrentRecord ) ){
				CurrentRecord.valid=false;
				MemHandleUnlock( recH );
				return false;
			}
		} else {
			((char*)&CurrentRecord.qty)[0] = begin[0];
			((char*)&CurrentRecord.qty)[1] = begin[1];
			rec+=StrLen( CurrentRecord.um )+1;

			StrNCopy( CurrentRecord.desc, rec, MAX_DB_REC_DESC );
		}

		MemHandleUnlock( recH );
		DmReleaseRecord(db, index, false);

		SetField( ItemUMField, CurrentRecord.um );
		SetField( ItemCodeField, CurrentRecord.code );
		SetField( ItemDescField, CurrentRecord.desc );

		if ( CurrentRecord.qty ){
			StrIToA(qty,CurrentRecord.qty);
			SetField( ItemQtyField,qty );
		} else {
			SetField( ItemQtyField,"" );
		}
		if ( set_input ){
			SetField( ItemInputField, CurrentRecord.code );
		}

		CurrentRecord.valid=true;

		FldSetDirty( QtyField, false );
			
		return true;
	} else {
		ErrAlert( DmGetLastErr() );
		return false;
	}
}


 static void ListDrawFunc(UInt index, RectanglePtr bounds, CharPtr *data)
 {
 	MemHandle		recH;
	char *rec;
 	if ( ( recH = (MemHandle)DmQueryRecord(db, index) ) ) {
		rec=MemHandleLock ( recH );
		if ( rec ){
			rec+=2;
			WinDrawChars( rec, StrLen(rec), bounds->topLeft.x, bounds->topLeft.y);
		}
		MemHandleUnlock( recH );
		DmReleaseRecord(db, index, false);
	}
}


static Boolean
FindRecord( char *code ){
	char 		*rec=0;
	MemHandle 	 recH;
	UInt16 		 mid = 0;
	UInt16 		 btm = 0;
	UInt16 		 max = DmNumRecords(db)-1;
	UInt16 		 top = max;
	Boolean 	 cont = true;
	Boolean          ret  = false;
	Int16 		 res=0;

	while ( cont ) {
		mid = (UInt16)( (float) ( top + btm ) / 2 + 0.5 );

		if ( ( recH = (MemHandle)DmQueryRecord(db, mid ) ) ) {
			rec=MemHandleLock ( recH );
			if ( rec ){
				res = StrNCompare( rec+2, code, MAX_DB_REC_CODE );
				if ( ! res ){
					cont=false;
					ret=true;
				} else if ( res < 0 ) {
					btm = mid+1;
				} else {
					top = mid-1;
				}
			} else {
				cont = false;
			}
			MemHandleUnlock( recH );
			DmReleaseRecord(db, mid, false);
		} else {
			cont = false;
			mid = 0;
		}
		
		if ( top < btm ){
			cont = false;
		}
//       		StrPrintF( msg, "%i %i %i %i %s", btm, mid, top, res, rec+2 );
//       		ErrDisplay( msg );

	}
	if ( ret ){
		SelectRecord( mid, false );
	} else {
		LstSetSelection( ItemsList, mid );
		CurrentRecord.index=mid;
	}
	return ret;
}



/***********************************************************************
 *
 * FUNCTION: 		OnDecoderData
 *
 * DESCRIPTION:	Called when the app receives a scanDecodeEvent, which
 * 					signals that a decode operation has been completed.
 * 					Calls the Scan Manager function "ScanGetDecodedData" 
 * 					to get the scan data and barcode type from the last 
 * 					scan.  Fills in the controls on the main form that 
 * 					display this information.
 *
 * RETURNED:		True if the event is handled, false otherwise.
 *
 ***********************************************************************/
Boolean OnDecoderData( Int16 extendedDataLength, Boolean extend )
{

	MESSAGE 		decodeDataMsg;
	Int16			status;
	MemHandle		hExtendedData;
	UInt8			*pExtendedData;
	Int16			extendedDataType;
	//	UInt16			numlines;
	Boolean ret=false;
	if ( extend )	{
		hExtendedData = MemHandleNew( extendedDataLength );
		pExtendedData = (UInt8 *)MemHandleLock( hExtendedData );
		status = ScanGetExtendedDecodedData(extendedDataLength, &extendedDataType, pExtendedData);
	}
	else	{
		status = ScanGetDecodedData( &decodeDataMsg );
		extendedDataType = decodeDataMsg.type;
		extendedDataLength = decodeDataMsg.length;
		hExtendedData = MemHandleNew(extendedDataLength+1);
		pExtendedData = (UInt8 *)MemHandleLock( hExtendedData );
		pExtendedData[extendedDataLength] = '\0';
		MemMove( &pExtendedData[0], &decodeDataMsg.data[0], extendedDataLength+1 );		
	}
	
	if( status == STATUS_OK ) // if we successfully got the decode data from the API...
	{
		//FieldPtr 		pField;
		// Check to see if this scan was a "No Data Read" (indicated by type of zero).
		if( extendedDataType) {

// 		  	/* Set up data display field to display the memory */
// 			pField = (FieldPtr)GetObjectPtr(ItemInputField);

 			FldDelete(InputField, 0, FldGetTextLength(InputField));		// clear out old data
			// hide field so we don't
			// see the data scroll in
			if (extendedDataLength > FldGetMaxChars(InputField))	
				FldEraseField(InputField);

			FldInsert(InputField, (Char *)&pExtendedData[0], extendedDataLength);

			// move to top of scroll bar
			//	numlines = FldCalcFieldHeight((Char *)&pExtendedData[0], SCANDATA_WIDTH);

			FldDrawField(InputField);								// show field
			ret=true;
		}
	}

	MemHandleUnlock( hExtendedData );
	MemHandleFree( hExtendedData );

	return ret;
}


Boolean SaveRecord(){
	void* recPtr;
	Err err;
	char *qty_str =  GetField( QtyField );
	Int16 new_qty = StrAToI( qty_str );
	MemHandle rec;

  	if ( ! qty_str || StrLen( qty_str ) < 1 ) // || ! FldDirty( QtyField ) )
  		return false;

	if ( new_qty !=  CurrentRecord.qty ){
		CurrentRecord.qty=new_qty;
		if ( network_capable() ){
			SendQty( CurrentRecord.index, new_qty );
		} else {
			rec = DmGetRecord( db, CurrentRecord.index );
			if ( ! rec )
				return false;
			recPtr = MemHandleLock(rec);
			err = DmWrite( recPtr, 0, &(CurrentRecord.qty) , 2 );
			if ( err != errNone ){
				ErrAlert( err );
			}
			MemHandleUnlock(rec);
			DmReleaseRecord(db, CurrentRecord.index, false);
		}
	}
	return true;
}



static Boolean FindItem( void ){
  	if ( FindRecord( SearchCode() ) ){
		FrmSetFocus(  FrmGetActiveForm() ,
			      FrmGetObjectIndex( FrmGetActiveForm(), ItemQtyField ) );
	} else {
 		SndPlaySystemSound( sndWarning );
 		BlankFields( false );
 	}

	return true;
}


/***********************************************************************
 *
 * FUNCTION:    MainFormDoCommand
 *
 * DESCRIPTION: This routine performs the menu command specified.
 *
 * PARAMETERS:  command  - menu item id
 *
 * RETURNED:    nothing
 *
 * REVISION HISTORY:
 *
 *
 ***********************************************************************/
static Boolean MainFormDoCommand(UInt16 command)
{
	Boolean handled = false;
//	FormType * pForm;

	switch (command) {
// 		case MainOptionsAboutStarterApp:
// 			pForm = FrmInitForm(AboutForm);
// 			FrmDoDialog(pForm);					// Display the About Box.
// 			FrmDeleteForm(pForm);
// 			handled = true;
// 			break;

	}
	
	return handled;
}



static Boolean NewSearch(){
	BlankFields( true );
	return true;
}

Boolean IncrementQty(){
 	char qty[5];
	if ( ! 	CurrentRecord.valid ){
		return false;
	}
	StrIToA(qty, StrAToI( GetField( QtyField ) ) + 1 );
	SetField( ItemQtyField,qty );

	FldSetDirty( QtyField, true );

	return true;
};

Boolean MinusQty(){
 	char qty[5];
	UInt16 nq;
	if ( ! 	CurrentRecord.valid ){
		return false;
	}
	nq = StrAToI( GetField( QtyField ) );
	if ( nq ){
		StrIToA(qty, nq - 1 );
		SetField( ItemQtyField,qty );
		FldSetDirty( QtyField, true );
		return true;
	} else {
		return false;
	}
};

void BlankFields( Boolean all ){
	SaveRecord();
	CurrentRecord.valid=false;
	if ( all ){
		SetField( ItemInputField, "" );
	}
	SetField( ItemUMField, "" );
	SetField( ItemCodeField,"" );
	SetField( ItemDescField, "");
	SetField( ItemQtyField, "" );
	FrmSetFocus(  FrmGetActiveForm() ,
		      FrmGetObjectIndex( FrmGetActiveForm(), ItemInputField ) );
}


/***********************************************************************
 *
 * FUNCTION:    MainFormHandleEvent
 *
 * DESCRIPTION: This routine is the event handler for the 
 *              "MainForm" of this application.
 *
 * PARAMETERS:  pEvent  - a pointer to an EventType structure
 *
 * RETURNED:    true if the event has handle and should not be passed
 *              to a higher level handler.
 *
 * REVISION HISTORY:
 *
 *
 ***********************************************************************/
static Boolean MainFormHandleEvent(EventPtr event)
{
	Boolean 	handled = false;

	Int16 index;
	if ( event->eType == ctlSelectEvent) {
		handled=true;
		switch ( event->data.ctlSelect.controlID ){
		case FindButton:
			FindItem();
			break;
		case QtyPlusButton:
			IncrementQty();
			break;
		case QtyMinusButton:
			MinusQty();
			break;
		case DoneButton:
			BlankFields( true );
			break;
		default:
			ErrDisplay( "Got Unkown Ctrl Event" );
		}
	} else if ( event->eType == scanDecodeEvent ) {
		handled=true;
		if ( OnDecoderData( (Int16)(((ScanEventPtr)event)->scanData.scanGen.data2 ), 
				    ((ScanEventPtr)event)->scanData.scanGen.data1 & EXTENDED_DATA_FLAG) ){
			FindItem();
 			if ( CurrentRecord.valid ){
 				IncrementQty();
 			}
		}
	} else if ( event->eType == keyDownEvent ) {
		index = FrmGetFocus( Form );
		switch ( FrmGetObjectId( Form, index ) ) {
		case ItemInputField:
			if ( event->data.keyDown.chr == '\n' ) {
				FindItem();
			}
			break;
		case ItemQtyField:
			if ( event->data.keyDown.chr == '\n' ) {
				NewSearch();
			}
			break;
		};
	} else if ( event->eType ==  lstSelectEvent){
		SelectRecord( event->data.lstSelect.selection,true );
		FrmSetFocus(  FrmGetActiveForm() ,
			      FrmGetObjectIndex( FrmGetActiveForm(), ItemQtyField ) );
	} else if ( event->eType == menuEvent ) {
			handled = MainFormDoCommand(event->data.menu.itemID);
	} else if ( event->eType == frmOpenEvent ) {
		Form = FrmGetActiveForm();
		InputField = (FieldPtr)FrmGetObjectPtr(Form, FrmGetObjectIndex( Form, ItemInputField ) );
		QtyField = (FieldPtr)FrmGetObjectPtr(Form, FrmGetObjectIndex( Form, ItemQtyField ) );

  		ItemsList = FrmGetObjectPtr(Form,FrmGetObjectIndex(Form, ListBoxCtrl ));
 
  		LstSetListChoices(ItemsList, NULL, DmNumRecords(db) );
  		LstSetDrawFunction(ItemsList, (ListDrawDataFuncPtr)ListDrawFunc );
		FrmDrawForm( Form );

		DlkGetSyncInfo( NULL,NULL,NULL,msg,NULL,NULL );
		FrmCopyLabel( Form, DevIdLabel, msg );

		handled = true;
	}
	return handled;
}


/***********************************************************************
 *
 * FUNCTION:    AppHandleEvent
 *
 * DESCRIPTION: This routine loads form resources and set the event
 *              handler for the form loaded.
 *
 * PARAMETERS:  event  - a pointer to an EventType structure
 *
 * RETURNED:    true if the event has handle and should not be passed
 *              to a higher level handler.
 *
 * REVISION HISTORY:
 *
 *
 ***********************************************************************/
static Boolean AppHandleEvent(EventType* pEvent)
{
	UInt16 		formId;
	FormType* 	pForm;
	Boolean		handled = false;

	if (pEvent->eType == frmLoadEvent) {
		// Load the form resource.
		formId = pEvent->data.frmLoad.formID;
		
		pForm = FrmInitForm(formId);
		FrmSetActiveForm(pForm);
		FrmSetFocus(pForm,FrmGetObjectIndex(pForm,ItemInputField));
		
		// Set the event handler for the form.  The handler of the currently
		// active form is called by FrmHandleEvent each time is receives an
		// event.
		switch (formId) {
			case MainForm:
				FrmSetEventHandler(pForm, MainFormHandleEvent);
				break;

			default:
				break; 
		}
		handled = true;
	}
	
	return handled;
}

void
initBarcodeScanner(){
	Err error;
	// Now, open the scan manager library	
	error = ScanOpenDecoder();
	if (!error) {
		// Set decoder parameters we care about...
		ScanCmdScanEnable(); 				// enable scanning
		ScanSetTriggeringModes( HOST ); 	// allow software-triggered scans (from our Scan button)
		ScanSetBarcodeEnabled( barUPCA, true ); 	// Enable any barcodes to be scanned
		ScanSetBarcodeEnabled( barUPCE, true );
		ScanSetBarcodeEnabled( barUPCE1, true );
		ScanSetBarcodeEnabled( barEAN13, true );
		ScanSetBarcodeEnabled( barEAN8, true );
		ScanSetBarcodeEnabled( barBOOKLAND_EAN, true);
		ScanSetBarcodeEnabled( barCOUPON, true);
		ScanSetBarcodeEnabled( barPDF417, true);
	}
}



/***********************************************************************
 *
 * FUNCTION:     AppStart
 *
 * DESCRIPTION:  Get the current application's preferences.
 *
 * PARAMETERS:   nothing
 *
 * RETURNED:     Err value errNone if nothing went wrong
 *
 * REVISION HISTORY:
 *
 *
 ***********************************************************************/
static Err AppStart(void)
{

	// Make sure we're running on Symbol hardware before attempting to 
	// open the decoder or netlib
	if ( ScanIsPalmSymbolUnit() ) {
		initBarcodeScanner();
	}
	initNetwork();

	db=initDB();

	FrmGotoForm(MainForm);

	CurrentRecord.valid = false;
	CurrentRecord.index = 0;

	return errNone;
}


/***********************************************************************
 *
 * FUNCTION:    AppStop
 *
 * DESCRIPTION: Save the current state of the application.
 *
 * PARAMETERS:  nothing
 *
 * RETURNED:    nothing
 *
 * REVISION HISTORY:
 *
 *
 ***********************************************************************/
static void AppStop(void)
{
	// Close all the open forms.
	FrmCloseAllForms();
	if (ScanIsPalmSymbolUnit())
	{
		// Disable the scanner and Close Scan Manager shared library
		ScanCmdScanDisable(); 			
		ScanCloseDecoder(); 	
	}
	stopNetwork();
	DmCloseDatabase(db);
}


/***********************************************************************
 *
 * FUNCTION:    AppEventLoop
 *
 * DESCRIPTION: This routine is the event loop for the application.  
 *
 * PARAMETERS:  nothing
 *
 * RETURNED:    nothing
 *
 * REVISION HISTORY:
 *
 *
 ***********************************************************************/
static void AppEventLoop(void)
{
	Err		error;
	EventType	event;

//    	char keyval[5];
	do {
		EvtGetEvent(&event, evtWaitForever);
		
		if (  event.eType == keyDownEvent ){
			UInt16 key = event.data.keyDown.chr;

			if ( 518 == key || 519 == key ){
				SndPlaySystemSound( sndClick );
				IncrementQty();
				continue;
			} else if ( 517 == key || 516 == key){
				SndPlaySystemSound( sndClick );
				MinusQty();
				continue;
			} else if ( 11 == key || 12 == key ){
				UInt16 indx=CurrentRecord.index;
				if ( 12==key && indx < DmNumRecords(db)-1 ) {
					indx+=1;
				} else if ( indx) {
					indx-=1;
				}
				SelectRecord( indx,true );
				LstSetSelection( ItemsList, indx );
			}
			// 11 up 12 down

		}
		
		if (SysHandleEvent(&event))
			continue;
			
		if (MenuHandleEvent(0, &event, &error))
			continue;
			
		if (AppHandleEvent(&event))
			continue;

		FrmDispatchEvent(&event);

	} while (event.eType != appStopEvent);
}


/***********************************************************************
 *
 * FUNCTION:    PilotMain
 *
 * DESCRIPTION: This is the main entry point for the application.
 *
 * PARAMETERS:  cmd - word value specifying the launch code. 
 *              cmdPB - pointer to a structure that is associated with the launch code. 
 *              launchFlags -  word value providing extra information about the launch.
 * RETURNED:    Result of launch
 *
 * REVISION HISTORY: 
 *
 *
 ***********************************************************************/
UInt32 PilotMain(UInt16 cmd, MemPtr cmdPBP, UInt16 launchFlags)
{

	Err error;

	error = RomVersionCompatible (ourMinVersion, launchFlags);
	if (error) return (error);

	switch (cmd) {
		case sysAppLaunchCmdNormalLaunch:
			if ((error = AppStart()) == 0) {			
				AppEventLoop();
				AppStop();
			}
			break;

		default:
			break;
	}
	
	return error;
}


