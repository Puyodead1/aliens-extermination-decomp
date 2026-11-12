/* hidsdi.h - minimal re-creation of the Windows Server 2003 SP1 DDK header
 * (inc/wxp/hidsdi.h) for the ABH decompilation. Layouts and calling
 * conventions follow the DDK; every prototype spells out __stdcall because
 * the project compiles with /Gr. Import library: 3rdparty/ddk/lib/hid.def. */
#ifndef _HIDSDI_H
#define _HIDSDI_H

#include <pshpack4.h>
#include "hidpi.h"

typedef struct _HIDD_ATTRIBUTES {
    ULONG  Size;
    USHORT VendorID;
    USHORT ProductID;
    USHORT VersionNumber;
} HIDD_ATTRIBUTES, *PHIDD_ATTRIBUTES;

BOOLEAN __stdcall HidD_GetAttributes(HANDLE HidDeviceObject, PHIDD_ATTRIBUTES Attributes);
void    __stdcall HidD_GetHidGuid(LPGUID HidGuid);
BOOLEAN __stdcall HidD_GetPreparsedData(HANDLE HidDeviceObject, PHIDP_PREPARSED_DATA *PreparsedData);
BOOLEAN __stdcall HidD_FreePreparsedData(PHIDP_PREPARSED_DATA PreparsedData);

#include <poppack.h>

#endif /* _HIDSDI_H */
