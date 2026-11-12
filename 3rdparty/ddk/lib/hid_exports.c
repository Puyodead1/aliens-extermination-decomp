/*
 * hid_exports.c - empty stand-ins for the HID.DLL exports, only used to
 * build the import library hid.lib (see hid.def and docs/libraries.md).
 * Each takes as many argument bytes as the real stdcall export, so the
 * symbols get the right @N decoration. Never linked into abh.exe.
 */
int __stdcall HidD_FlushQueue(int a1) { return 0; }
int __stdcall HidD_FreePreparsedData(int a1) { return 0; }
int __stdcall HidD_GetAttributes(int a1, int a2) { return 0; }
int __stdcall HidD_GetConfiguration(int a1, int a2, int a3) { return 0; }
int __stdcall HidD_GetFeature(int a1, int a2, int a3) { return 0; }
int __stdcall HidD_GetHidGuid(int a1) { return 0; }
int __stdcall HidD_GetIndexedString(int a1, int a2, int a3, int a4) { return 0; }
int __stdcall HidD_GetInputReport(int a1, int a2, int a3) { return 0; }
int __stdcall HidD_GetManufacturerString(int a1, int a2, int a3) { return 0; }
int __stdcall HidD_GetMsGenreDescriptor(int a1, int a2, int a3) { return 0; }
int __stdcall HidD_GetNumInputBuffers(int a1, int a2) { return 0; }
int __stdcall HidD_GetPhysicalDescriptor(int a1, int a2, int a3) { return 0; }
int __stdcall HidD_GetPreparsedData(int a1, int a2) { return 0; }
int __stdcall HidD_GetProductString(int a1, int a2, int a3) { return 0; }
int __stdcall HidD_GetSerialNumberString(int a1, int a2, int a3) { return 0; }
int __stdcall HidD_Hello(int a1, int a2) { return 0; }
int __stdcall HidD_SetConfiguration(int a1, int a2, int a3) { return 0; }
int __stdcall HidD_SetFeature(int a1, int a2, int a3) { return 0; }
int __stdcall HidD_SetNumInputBuffers(int a1, int a2) { return 0; }
int __stdcall HidD_SetOutputReport(int a1, int a2, int a3) { return 0; }
int __stdcall HidP_GetButtonCaps(int a1, int a2, int a3, int a4) { return 0; }
int __stdcall HidP_GetCaps(int a1, int a2) { return 0; }
int __stdcall HidP_GetData(int a1, int a2, int a3, int a4, int a5, int a6) { return 0; }
int __stdcall HidP_GetExtendedAttributes(int a1, int a2, int a3, int a4, int a5) { return 0; }
int __stdcall HidP_GetLinkCollectionNodes(int a1, int a2, int a3) { return 0; }
int __stdcall HidP_GetScaledUsageValue(int a1, int a2, int a3, int a4, int a5, int a6, int a7, int a8) { return 0; }
int __stdcall HidP_GetSpecificButtonCaps(int a1, int a2, int a3, int a4, int a5, int a6, int a7) { return 0; }
int __stdcall HidP_GetSpecificValueCaps(int a1, int a2, int a3, int a4, int a5, int a6, int a7) { return 0; }
int __stdcall HidP_GetUsageValue(int a1, int a2, int a3, int a4, int a5, int a6, int a7, int a8) { return 0; }
int __stdcall HidP_GetUsageValueArray(int a1, int a2, int a3, int a4, int a5, int a6, int a7, int a8, int a9) { return 0; }
int __stdcall HidP_GetUsages(int a1, int a2, int a3, int a4, int a5, int a6, int a7, int a8) { return 0; }
int __stdcall HidP_GetUsagesEx(int a1, int a2, int a3, int a4, int a5, int a6, int a7) { return 0; }
int __stdcall HidP_GetValueCaps(int a1, int a2, int a3, int a4) { return 0; }
int __stdcall HidP_InitializeReportForID(int a1, int a2, int a3, int a4, int a5) { return 0; }
int __stdcall HidP_MaxDataListLength(int a1, int a2) { return 0; }
int __stdcall HidP_MaxUsageListLength(int a1, int a2, int a3) { return 0; }
int __stdcall HidP_SetData(int a1, int a2, int a3, int a4, int a5, int a6) { return 0; }
int __stdcall HidP_SetScaledUsageValue(int a1, int a2, int a3, int a4, int a5, int a6, int a7, int a8) { return 0; }
int __stdcall HidP_SetUsageValue(int a1, int a2, int a3, int a4, int a5, int a6, int a7, int a8) { return 0; }
int __stdcall HidP_SetUsageValueArray(int a1, int a2, int a3, int a4, int a5, int a6, int a7, int a8, int a9) { return 0; }
int __stdcall HidP_SetUsages(int a1, int a2, int a3, int a4, int a5, int a6, int a7, int a8) { return 0; }
int __stdcall HidP_TranslateUsagesToI8042ScanCodes(int a1, int a2, int a3, int a4, int a5, int a6) { return 0; }
int __stdcall HidP_UnsetUsages(int a1, int a2, int a3, int a4, int a5, int a6, int a7, int a8) { return 0; }
int __stdcall HidP_UsageListDifference(int a1, int a2, int a3, int a4, int a5) { return 0; }

