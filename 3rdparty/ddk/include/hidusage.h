/* hidusage.h - minimal re-creation of the Windows Server 2003 SP1 DDK header
 * (inc/wxp/hidusage.h) for the ABH decompilation. Only what abh.exe needs is
 * declared; names, types and values follow the DDK. */
#ifndef __HIDUSAGE_H__
#define __HIDUSAGE_H__

typedef USHORT USAGE, *PUSAGE;

#define HID_USAGE_PAGE_GENERIC          ((USAGE) 0x01)
#define HID_USAGE_PAGE_BUTTON           ((USAGE) 0x09)
#define HID_USAGE_GENERIC_JOYSTICK      ((USAGE) 0x04)
#define HID_USAGE_GENERIC_GAMEPAD       ((USAGE) 0x05)

#endif /* __HIDUSAGE_H__ */
