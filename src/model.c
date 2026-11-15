/*
 * model.c - the static model table (.mxm meshes with their textures):
 * per-level requests (an actor type pulls in its parts and debris),
 * loading and parsing of mesh files, releasing them between levels, and
 * vertex colour adjustments.
 *
 * Original object boundaries: functions 0x450380..0x45280F, strings
 * 0x5126DC..0x51271B, .data 0x9B2C70..0x9DAFB3 (g_models and
 * g_debugModels). Its counters (g_modelTable, g_modelCount) are in the game
 * block and defined in game.c for now.
 */
#include "abh.h"

#define MODEL_ENTRY(file, tex1, id1, tex2, id2, flags) { file, tex1, id1, tex2, id2, flags }

/* Vertex of a coloured (fmt 5) model, 0x24 bytes. */
typedef struct MODEL_CVERT {
    float unk00[8];
    unsigned int color;             /* 0x20: ABGR, red in the low byte */
} MODEL_CVERT;

// GLOBAL: ABH 0x9b2c70
MODEL_REC g_models[495] = {
    MODEL_ENTRY("MEGACRATE.mxm", "MEGACRATETex1.tga", 0x50, "", 0, 0xD),
    MODEL_ENTRY("LiquidBarrel.mxm", "LiquidBarrelTex1.tga", 0x52, "LiquidBarrelTex2.tga", 0x53, 3),
    MODEL_ENTRY("OILbarrel.mxm", "OILbarrelTex1.tga", 0x54, "OILbarrelTex2.tga", 0x55, 3),
    MODEL_ENTRY("CardBoardYutaniBoxDamaged.mxm", "CardBoardYutaniBoxTex1.tga", 0xC0, "", 0, 1),
    MODEL_ENTRY("ScreenCrate.mxm", "ScreenCrateTex1.tga", 0x58, "", 0, 1),
    MODEL_ENTRY("ForkPallet.mxm", "ForkPalletTex1.tga", 0x5A, "ForkPalletTex2.tga", 0x5B, 3),
    MODEL_ENTRY("Kegbarrel.mxm", "KegbarrelTex1.tga", 0x5C, "KegbarrelTex2.tga", 0x5D, 3),
    MODEL_ENTRY("Freezer01Door.mxm", "Freezer01DoorTex1.tga", 0x5E, "Freezer01DoorTex2.tga", 0x5F, 3),
    MODEL_ENTRY("HangingMeat.mxm", "HangingMeatTex1.tga", 0x60, "HangingMeatTex2.tga", 0x61, 3),
    MODEL_ENTRY("VendingMachine.mxm", "VendingMachineTex1.tga", 0x62, "", 0, 1),
    MODEL_ENTRY("SoupCan01.mxm", "SoupCan01Tex1.tga", 0x64, "", 0, 1),
    MODEL_ENTRY("BeverageCenter.mxm", "BeverageCenterTex1.tga", 0x66, "BeverageCenterTex2.tga", 0x67, 3),
    MODEL_ENTRY("CompressedGasTank01.mxm", "CompressedGasTank01Tex1.tga", 0x68, "", 0, 1),
    MODEL_ENTRY("FanBase.mxm", "FanBaseTex1.tga", 0x6A, "FanBaseTex2.tga", 0x6B, 3),
    MODEL_ENTRY("FanBlades.mxm", "FanBaseTex1.tga", 0x6A, "FanBaseTex2.tga", 0x6B, 3),
    MODEL_ENTRY("BroomSweep.mxm", "BroomSweepTex1.tga", 0x6E, "", 0, 1),
    MODEL_ENTRY("ProvisionsBox.mxm", "ProvisionsBoxTex1.tga", 0x70, "", 0, 1),
    MODEL_ENTRY("GalleyBox01.mxm", "GalleyBox01Tex1.tga", 0x72, "GalleyBox01Tex2.tga", 0x73, 3),
    MODEL_ENTRY("MoldedCase.mxm", "MoldedCaseTex1.tga", 0x74, "", 0, 1),
    MODEL_ENTRY("PotEmpty01.mxm", "PotEmpty01Tex1.tga", 0x76, "", 0, 1),
    MODEL_ENTRY("SkilletChili01.mxm", "SkilletChili01Tex1.tga", 0x78, "", 0, 1),
    MODEL_ENTRY("SkilletCornbread01.mxm", "SkilletChili01Tex1.tga", 0x78, "", 0, 1),
    MODEL_ENTRY("SkilletEggs01.mxm", "SkilletChili01Tex1.tga", 0x78, "", 0, 1),
    MODEL_ENTRY("SkilletEmpty01.mxm", "SkilletChili01Tex1.tga", 0x78, "", 0, 1),
    MODEL_ENTRY("CoffeeMachine.mxm", "CoffeeMachineTex1.tga", 0x80, "", 0, 1),
    MODEL_ENTRY("SilverwareDamaged.mxm", "GlassRackTex1.tga", 0x86, "GlassRackTex2.tga", 0x87, 3),
    MODEL_ENTRY("Spool.mxm", "SpoolTex1.tga", 0x84, "SpoolTex2.tga", 0x85, 3),
    MODEL_ENTRY("GlassRack.mxm", "GlassRackTex1.tga", 0x86, "GlassRackTex2.tga", 0x87, 3),
    MODEL_ENTRY("ploaderMars.mxs", "PLoader_marsliteTex1.tga", 0x88, "PLoader_marsliteTex2.tga", 0x89, 7),
    MODEL_ENTRY("PLoader_saw.mxs", "PLoader_sawTex1.tga", 0x8A, "PLoader_sawTex2.tga", 0x8B, 7),
    MODEL_ENTRY("eggbase.mxs", "", 0, "", 1, 0x800003),
    MODEL_ENTRY("Silverware.mxm", "GlassRackTex1.tga", 0x86, "GlassRackTex2.tga", 0x87, 3),
    MODEL_ENTRY("CompressedGasTank02.mxm", "CompressedGasTank02Tex1.tga", 0x90, "", 0, 1),
    MODEL_ENTRY("CompressedGasTank03.mxm", "CompressedGasTank03Tex1.tga", 0x92, "", 0, 1),
    MODEL_ENTRY("DoubleBarLight.mxm", "DoubleBarLightTex1.tga", 0x94, "DoubleBarLightTex2.tga", 0x95, 0xB),
    MODEL_ENTRY("paper_1.mxm", "paper_1Tex1.tga", 0x96, "", 0, 1),
    MODEL_ENTRY("paper_2.mxm", "paper_1Tex1.tga", 0x96, "", 0, 1),
    MODEL_ENTRY("paper_dense.mxm", "paper_1Tex1.tga", 0x96, "", 0, 1),
    MODEL_ENTRY("FileCabinetUPRIGHT.mxm", "FileCabinetUPRIGHTTex1.tga", 0x9C, "FileCabinetUPRIGHTTex2.tga", 0x9D, 3),
    MODEL_ENTRY("FileCabHighOpen.mxm", "FileCabinetUPRIGHTTex1.tga", 0x9C, "FileCabinetUPRIGHTTex2.tga", 0x9D, 3),
    MODEL_ENTRY("FoodTray.mxm", "FoodTrayTex1.tga", 0xA0, "FoodTrayTex2.tga", 0xA1, 3),
    MODEL_ENTRY("BlankTray.mxm", "BlankTrayTex1.tga", 0xA2, "BlankTrayTex2.tga", 0xA3, 3),
    MODEL_ENTRY("PushBroom.mxm", "PushBroomTex1.tga", 0xA4, "", 0, 1),
    MODEL_ENTRY("WaterHeater.mxm", "WaterHeaterTex1.tga", 0xA6, "", 0, 1),
    MODEL_ENTRY("CrowdBarrier.mxm", "CrowdBarrierTex1.tga", 0xA8, "", 0, 0xD),
    MODEL_ENTRY("FlashLight.mxm", "FlashLightTex1.tga", 0xAA, "FlashLightTex2.tga", 0xAB, 0xB),
    MODEL_ENTRY("Bucket.mxm", "BucketTex1.tga", 0xAC, "", 0, 1),
    MODEL_ENTRY("MonitorScreen.mxm", "MonitorScreenTex1.tga", 0xAE, "", 0, 0xD),
    MODEL_ENTRY("FruitBasket.mxm", "FruitBasketTex1.tga", 0xB0, "", 0, 1),
    MODEL_ENTRY("VendingMachineGlass.mxm", "VendingMachineGlassTex1.tga", 0xB2, "", 0, 5),
    MODEL_ENTRY("StyrofoamCup.mxm", "StyrofoamCupTex1.tga", 0xB4, "", 0, 1),
    MODEL_ENTRY("hlv.mxm", "hlvTex1.tga", 0xB6, "", 0, 1),
    MODEL_ENTRY("HallDoorLeft.mxm", "HallDoorLeftTex1.tga", 0xB8, "HallDoorLeftTex2.tga", 0xB9, 3),
    MODEL_ENTRY("HallDoorRight.mxm", "HallDoorRightTex1.tga", 0xBA, "HallDoorRightTex2.tga", 0xBB, 3),
    MODEL_ENTRY("FireExtinguisher.mxm", "FireExtinguisherTex1.tga", 0xBC, "", 0, 1),
    MODEL_ENTRY("stewpot.mxm", "stewpotTex1.tga", 0xBE, "", 0, 1),
    MODEL_ENTRY("CardBoardYutaniBox.mxm", "CardBoardYutaniBoxTex1.tga", 0xC0, "", 0, 1),
    MODEL_ENTRY("BigMixer.mxm", "BigMixerTex1.tga", 0xC2, "BigMixerTex2.tga", 0xC3, 3),
    MODEL_ENTRY("ShippingUnit01.mxm", "ShippingUnit01Tex1.tga", 0xC4, "", 0, 1),
    MODEL_ENTRY("LiquidBarrelDamaged.mxm", "LiquidBarrelTex1.tga", 0x52, "LiquidBarrelTex2.tga", 0x53, 3),
    MODEL_ENTRY("BigMixerDamaged.mxm", "BigMixerTex1.tga", 0xC2, "BigMixerTex2.tga", 0xC3, 3),
    MODEL_ENTRY("missile000.mxm", "missileTex1.tga", 0xCA, "", 0, 9),
    MODEL_ENTRY("ScreenCrateDAMAGED.mxm", "ScreenCrateTex1.tga", 0x58, "", 0, 1),
    MODEL_ENTRY("OilBarrelDamaged.mxm", "OILbarrelTex1.tga", 0x54, "OILbarrelTex2.tga", 0x55, 3),
    MODEL_ENTRY("dome.mxm", "domeTex1.tga", 0xD0, "domeTex2.tga", 0xD1, 7),
    MODEL_ENTRY("jarhead_helmet.mxm", "jarhead_helmetTex1.tga", 0xD2, "jarhead_helmetTex2.tga", 0xD3, 0xB),
    MODEL_ENTRY("jarhead_gun_LED.mxm", "jarhead_helmetTex1.tga", 0xD2, "jarhead_helmetTex2.tga", 0xD3, 0xB),
    MODEL_ENTRY("jarhead_gun.mxm", "jarhead_helmetTex1.tga", 0xD2, "jarhead_helmetTex2.tga", 0xD3, 0xB),
    MODEL_ENTRY("jarhead_bullethold.mxm", "jarhead_helmetTex1.tga", 0xD2, "jarhead_helmetTex2.tga", 0xD3, 0xB),
    MODEL_ENTRY("jarhead_lightpak.mxm", "jarhead_helmetTex1.tga", 0xD2, "jarhead_helmetTex2.tga", 0xD3, 0xB),
    MODEL_ENTRY("jarhead_webbag.mxm", "jarhead_helmetTex1.tga", 0xD2, "jarhead_helmetTex2.tga", 0xD3, 0xB),
    MODEL_ENTRY("DoubleBarLightDamLev01.mxm", "DoubleBarLightTex1.tga", 0x94, "DoubleBarLightTex2.tga", 0x95, 0xB),
    MODEL_ENTRY("CrowdBarrierDamaged.mxm", "CrowdBarrierTex1.tga", 0xA8, "", 0, 0xD),
    MODEL_ENTRY("FlashLightDamaged.mxm", "FlashLightTex1.tga", 0xAA, "FlashLightTex2.tga", 0xAB, 0xB),
    MODEL_ENTRY("FanBaseDamLev01.mxm", "FanBaseTex1.tga", 0x6A, "FanBaseTex2.tga", 0x6B, 3),
    MODEL_ENTRY("BlankTrayDamaged.mxm", "BlankTrayTex1.tga", 0xA2, "BlankTrayTex2.tga", 0xA3, 1),
    MODEL_ENTRY("FoodTrayDamaged.mxm", "FoodTrayTex1.tga", 0xA0, "FoodTrayTex2.tga", 0xA1, 1),
    MODEL_ENTRY("Freezer01Frame.mxm", "Freezer01DoorTex1.tga", 0x5E, "Freezer01DoorTex2.tga", 0x5F, 3),
    MODEL_ENTRY("Freezer02Door.mxm", "Freezer01DoorTex1.tga", 0x5E, "Freezer01DoorTex2.tga", 0x5F, 3),
    MODEL_ENTRY("Freezer02Frame.mxm", "Freezer01DoorTex1.tga", 0x5E, "Freezer01DoorTex2.tga", 0x5F, 3),
    MODEL_ENTRY("MedFridge.mxm", "MedFridgeTex1.tga", 0xF0, "MedFridgeTex2.tga", 0xF1, 3),
    MODEL_ENTRY("MedFridgeDamLev01.mxm", "MedFridgeTex1.tga", 0xF0, "MedFridgeTex2.tga", 0xF1, 3),
    MODEL_ENTRY("MedFridgeDamLev02.mxm", "MedFridgeTex1.tga", 0xF0, "MedFridgeTex2.tga", 0xF1, 3),
    MODEL_ENTRY("WaterHeaterDamaged.mxm", "WaterHeaterTex1.tga", 0xA6, "", 0, 1),
    MODEL_ENTRY("CompressedGasTankDAMAGED01.mxm", "CompressedGasTank01Tex1.tga", 0x68, "", 0, 1),
    MODEL_ENTRY("CompressedGasTankDAMAGED02.mxm", "CompressedGasTank02Tex1.tga", 0x90, "", 0, 1),
    MODEL_ENTRY("CompressedGasTankDAMAGED03.mxm", "CompressedGasTank03Tex1.tga", 0x92, "", 0, 1),
    MODEL_ENTRY("CoffeeMachineDamLev01.mxm", "CoffeeMachineTex1.tga", 0x80, "", 0, 1),
    MODEL_ENTRY("BeverageCenterDamaged.mxm", "BeverageCenterTex1.tga", 0x66, "BeverageCenterTex2.tga", 0x67, 3),
    MODEL_ENTRY("MonitorScreenDamaged.mxm", "MonitorScreenTex1.tga", 0xAE, "", 0, 0xD),
    MODEL_ENTRY("HangingMeatHook.mxm", "HangingMeatTex1.tga", 0x60, "HangingMeatTex2.tga", 0x61, 3),
    MODEL_ENTRY("HangingMeatDamaged.mxm", "HangingMeatTex1.tga", 0x60, "HangingMeatTex2.tga", 0x61, 3),
    MODEL_ENTRY("KegbarrelDamaged.mxm", "KegbarrelTex1.tga", 0x5C, "KegbarrelTex2.tga", 0x5D, 3),
    MODEL_ENTRY("LeftBarricadeDoor.mxm", "LeftBarricadeDoorTex1.tga", 0x10A, "", 0, 1),
    MODEL_ENTRY("RightBarricadeDoor.mxm", "LeftBarricadeDoorTex1.tga", 0x10A, "", 0, 1),
    MODEL_ENTRY("LeftPiston.mxm", "LeftPistonTex1.tga", 0x10E, "", 0, 1),
    MODEL_ENTRY("RightPiston.mxm", "LeftPistonTex1.tga", 0x10E, "", 0, 1),
    MODEL_ENTRY("MetalPlate01Barricade.mxm", "MetalPlate01BarricadeTex1.tga", 0x112, "", 0, 1),
    MODEL_ENTRY("MetalPlate02Barricade.mxm", "MetalPlate01BarricadeTex1.tga", 0x112, "", 0, 1),
    MODEL_ENTRY("MetalPlate03Barricade.mxm", "MetalPlate01BarricadeTex1.tga", 0x112, "", 0, 1),
    MODEL_ENTRY("MetalPlate04Barricade.mxm", "MetalPlate01BarricadeTex1.tga", 0x112, "", 0, 1),
    MODEL_ENTRY("MetalPlate05Barricade.mxm", "MetalPlate01BarricadeTex1.tga", 0x112, "", 0, 1),
    MODEL_ENTRY("MetalPlate06Barricade.mxm", "MetalPlate01BarricadeTex1.tga", 0x112, "", 0, 1),
    MODEL_ENTRY("MetalPlate07Barricade.mxm", "MetalPlate01BarricadeTex1.tga", 0x112, "", 0, 1),
    MODEL_ENTRY("MetalPlate08Barricade.mxm", "MetalPlate01BarricadeTex1.tga", 0x112, "", 0, 1),
    MODEL_ENTRY("MetalPlate09Barricade.mxm", "MetalPlate01BarricadeTex1.tga", 0x112, "", 0, 1),
    MODEL_ENTRY("MetalPlate10Barricade.mxm", "MetalPlate01BarricadeTex1.tga", 0x112, "", 0, 1),
    MODEL_ENTRY("MetalPlate11Barricade.mxm", "MetalPlate01BarricadeTex1.tga", 0x112, "", 0, 1),
    MODEL_ENTRY("MetalPlate12Barricade.mxm", "MetalPlate01BarricadeTex1.tga", 0x112, "", 0, 1),
    MODEL_ENTRY("MetalPlate13Barricade.mxm", "MetalPlate01BarricadeTex1.tga", 0x112, "", 0, 1),
    MODEL_ENTRY("WeldLine.mxm", "MetalPlate01BarricadeTex1.tga", 0x112, "", 0, 1),
    MODEL_ENTRY("ForkPalletDamaged.mxm", "ForkPalletTex1.tga", 0x5A, "ForkPalletTex2.tga", 0x5B, 3),
    MODEL_ENTRY("jarhead_googles.mxm", "jarhead_helmetTex1.tga", 0xD2, "jarhead_helmetTex2.tga", 0xD3, 0xB),
    MODEL_ENTRY("jarhead_bandana.mxm", "jarhead_helmetTex1.tga", 0xD2, "jarhead_helmetTex2.tga", 0xD3, 0xB),
    MODEL_ENTRY("jarhead_wristwatch.mxm", "jarhead_helmetTex1.tga", 0xD2, "jarhead_helmetTex2.tga", 0xD3, 0xB),
    MODEL_ENTRY("DuctFanBlades.mxm", "DuctFanBladesTex1.tga", 0x136, "DuctFanBladesTex2.tga", 0x137, 3),
    MODEL_ENTRY("DuctFanMotor.mxm", "DuctFanBladesTex1.tga", 0x136, "DuctFanBladesTex2.tga", 0x137, 3),
    MODEL_ENTRY("DuctFanBladesDamaged.mxm", "DuctFanBladesTex1.tga", 0x136, "DuctFanBladesTex2.tga", 0x137, 3),
    MODEL_ENTRY("DuctFanMotorDamaged.mxm", "DuctFanBladesTex1.tga", 0x136, "DuctFanBladesTex2.tga", 0x137, 3),
    MODEL_ENTRY("FileCabDrawer.mxm", "FileCabinetUPRIGHTTex1.tga", 0x9C, "FileCabinetUPRIGHTTex2.tga", 0x9D, 3),
    MODEL_ENTRY("FileCabDrawerDamaged.mxm", "FileCabinetUPRIGHTTex1.tga", 0x9C, "FileCabinetUPRIGHTTex2.tga", 0x9D, 3),
    MODEL_ENTRY("FileCabHighOpenDamaged.mxm", "FileCabinetUPRIGHTTex1.tga", 0x9C, "FileCabinetUPRIGHTTex2.tga", 0x9D, 3),
    MODEL_ENTRY("FileCabinetUPRIGHTdamLev01.mxm", "FileCabinetUPRIGHTTex1.tga", 0x9C, "FileCabinetUPRIGHTTex2.tga", 0x9D, 3),
    MODEL_ENTRY("FileCabLowOpen.mxm", "FileCabinetUPRIGHTTex1.tga", 0x9C, "FileCabinetUPRIGHTTex2.tga", 0x9D, 3),
    MODEL_ENTRY("FileCabLowOpenDamaged.mxm", "FileCabinetUPRIGHTTex1.tga", 0x9C, "FileCabinetUPRIGHTTex2.tga", 0x9D, 3),
    MODEL_ENTRY("LeftSteelDoor.mxm", "LeftBarricadeDoorTex1.tga", 0x10A, "", 0, 3),
    MODEL_ENTRY("RightSteelDoor.mxm", "LeftBarricadeDoorTex1.tga", 0x10A, "", 0, 3),
    MODEL_ENTRY("MAINHALLdoorFrame.mxm", "MAINHALLdoorFrameTex1.tga", 0x14E, "", 0, 0xD),
    MODEL_ENTRY("MAINHALLdoorSingle.mxm", "MAINHALLdoorSingleTex1.tga", 0x150, "", 0, 1),
    MODEL_ENTRY("MAINHALLdoorLeft.mxm", "MAINHALLdoorSingleTex1.tga", 0x150, "", 0, 1),
    MODEL_ENTRY("MAINHALLdoorRight.mxm", "MAINHALLdoorSingleTex1.tga", 0x150, "", 0, 1),
    MODEL_ENTRY("MAINHALLdoorSides.mxm", "MAINHALLdoorSidesTex1.tga", 0x156, "", 0, 1),
    MODEL_ENTRY("HALLchunk.mxm", "MAINHALLdoorSidesTex1.tga", 0x156, "", 0, 1),
    MODEL_ENTRY("MainHallDoorMegaFrame.mxm", "MAINHALLdoorFrameTex1.tga", 0x14E, "", 0, 0xD),
    MODEL_ENTRY("MainHallDoorMegaFrameSides.mxm", "MAINHALLdoorSidesTex1.tga", 0x156, "", 0, 1),
    MODEL_ENTRY("VendingMachineGlassBottomDamage.mxm", "VendingMachineGlassTex1.tga", 0xB2, "", 0, 5),
    MODEL_ENTRY("VendingMachineGlassTopDamage.mxm", "VendingMachineGlassTex1.tga", 0xB2, "", 0, 5),
    MODEL_ENTRY("ui_main.mxm", "ui_mainTex1.tga", 0x162, "", 0, 1),
    MODEL_ENTRY("paper_mid.mxm", "paper_1Tex1.tga", 0x96, "", 0, 1),
    MODEL_ENTRY("paper_sheet_1.mxm", "paper_1Tex1.tga", 0x96, "", 0, 1),
    MODEL_ENTRY("paper_sheet_2.mxm", "paper_1Tex1.tga", 0x96, "", 0, 1),
    MODEL_ENTRY("paper_sheet_3.mxm", "paper_1Tex1.tga", 0x96, "", 0, 1),
    MODEL_ENTRY("paper_sheet_4.mxm", "paper_1Tex1.tga", 0x96, "", 0, 1),
    MODEL_ENTRY("ui_ekg.mxm", "ui_mainTex1.tga", 0x162, "", 0, 1),
    MODEL_ENTRY("ui_life.mxm", "ui_mainTex1.tga", 0x162, "", 0, 1),
    MODEL_ENTRY("ui_score.mxm", "ui_mainTex1.tga", 0x162, "", 0, 1),
    MODEL_ENTRY("jarhead_cigar.mxm", "jarhead_helmetTex1.tga", 0xD2, "jarhead_helmetTex2.tga", 0xD3, 0xB),
    MODEL_ENTRY("SolarPanel.mxm", "SolarPanelTex1.tga", 0x176, "SolarPanelTex2.tga", 0x177, 3),
    MODEL_ENTRY("chair.mxm", "chairTex1.tga", 0x178, "chairTex2.tga", 0x179, 3),
    MODEL_ENTRY("chair_damaged.mxm", "chairTex1.tga", 0x178, "chairTex2.tga", 0x179, 3),
    MODEL_ENTRY("ChairOffice.mxm", "ChairOfficeTex1.tga", 0x17C, "", 0, 1),
    MODEL_ENTRY("ProvisionsBoxDamaged.mxm", "ProvisionsBoxTex1.tga", 0x70, "", 0, 3),
    MODEL_ENTRY("Frame.mxm", "FrameTex1.tga", 0x180, "", 0, 0xD),
    MODEL_ENTRY("bigscreen.mxm", "FrameTex1.tga", 0x180, "", 0, 0xD),
    MODEL_ENTRY("BoxxCenter.mxm", "FrameTex1.tga", 0x180, "", 0, 0xD),
    MODEL_ENTRY("BoxxLeft.mxm", "FrameTex1.tga", 0x180, "", 0, 0xD),
    MODEL_ENTRY("BoxxRight.mxm", "FrameTex1.tga", 0x180, "", 0, 0xD),
    MODEL_ENTRY("ControlConsole.mxm", "FrameTex1.tga", 0x180, "", 0, 0xD),
    MODEL_ENTRY("DiskConsole.mxm", "FrameTex1.tga", 0x180, "", 0, 0xD),
    MODEL_ENTRY("MainConsole.mxm", "FrameTex1.tga", 0x180, "", 0, 0xD),
    MODEL_ENTRY("smallscreen.mxm", "FrameTex1.tga", 0x180, "", 0, 0xD),
    MODEL_ENTRY("GarageDoor.mxm", "GarageDoorTex1.tga", 0x192, "", 0, 1),
    MODEL_ENTRY("ClosetDoorFrame.mxm", "MAINHALLdoorFrameTex1.tga", 0x14E, "", 0, 0xD),
    MODEL_ENTRY("pebbles_clump.mxm", "pebbles_clumpTex1.tga", 0x196, "", 0, 1),
    MODEL_ENTRY("pebbles_dense.mxm", "pebbles_clumpTex1.tga", 0x196, "", 0, 1),
    MODEL_ENTRY("pebbles_sparse.mxm", "pebbles_clumpTex1.tga", 0x196, "", 0, 1),
    MODEL_ENTRY("LeftLockDoor.mxm", "", 0, "", 1, 0x800001),
    MODEL_ENTRY("RightLockDoor.mxm", "", 0, "", 1, 0x800001),
    MODEL_ENTRY("LockDoorFrame.mxm", "", 0, "", 1, 0x800001),
    MODEL_ENTRY("AmmoPowerup.mxm", "AmmoPowerupTex1.tga", 0x1A2, "", 0, 1),
    MODEL_ENTRY("GrenadePowerup.mxm", "AmmoPowerupTex1.tga", 0x1A2, "", 0, 1),
    MODEL_ENTRY("healthPowerup.mxm", "AmmoPowerupTex1.tga", 0x1A2, "", 0, 1),
    MODEL_ENTRY("MisslePowerup.mxm", "AmmoPowerupTex1.tga", 0x1A2, "", 0, 1),
    MODEL_ENTRY("SolarPanelDamaged.mxm", "SolarPanelTex1.tga", 0x176, "SolarPanelTex2.tga", 0x177, 3),
    MODEL_ENTRY("warrior_g_01.mxm", "", 0, "", 1, 0x800003),
    MODEL_ENTRY("warrior_g_02.mxm", "", 0, "", 1, 0x800003),
    MODEL_ENTRY("warrior_g_head_01.mxm", "", 0, "", 1, 0x800003),
    MODEL_ENTRY("meatGib1.mxm", "HangingMeatTex1.tga", 0x60, "HangingMeatTex2.tga", 0x61, 3),
    MODEL_ENTRY("meatGib2.mxm", "HangingMeatTex1.tga", 0x60, "HangingMeatTex2.tga", 0x61, 3),
    MODEL_ENTRY("meatGib3.mxm", "HangingMeatTex1.tga", 0x60, "HangingMeatTex2.tga", 0x61, 3),
    MODEL_ENTRY("meatGib4.mxm", "HangingMeatTex1.tga", 0x60, "HangingMeatTex2.tga", 0x61, 3),
    MODEL_ENTRY("meatGib5.mxm", "HangingMeatTex1.tga", 0x60, "HangingMeatTex2.tga", 0x61, 3),
    MODEL_ENTRY("meatGib6.mxm", "HangingMeatTex1.tga", 0x60, "HangingMeatTex2.tga", 0x61, 3),
    MODEL_ENTRY("meatGib7.mxm", "HangingMeatTex1.tga", 0x60, "HangingMeatTex2.tga", 0x61, 3),
    MODEL_ENTRY("meatGib8.mxm", "HangingMeatTex1.tga", 0x60, "HangingMeatTex2.tga", 0x61, 3),
    MODEL_ENTRY("meatGib9.mxm", "HangingMeatTex1.tga", 0x60, "HangingMeatTex2.tga", 0x61, 3),
    MODEL_ENTRY("meatGib10.mxm", "HangingMeatTex1.tga", 0x60, "HangingMeatTex2.tga", 0x61, 3),
    MODEL_ENTRY("meatGib11.mxm", "HangingMeatTex1.tga", 0x60, "HangingMeatTex2.tga", 0x61, 3),
    MODEL_ENTRY("meatGib12.mxm", "HangingMeatTex1.tga", 0x60, "HangingMeatTex2.tga", 0x61, 3),
    MODEL_ENTRY("GlassRackDamaged.mxm", "GlassRackTex1.tga", 0x86, "GlassRackTex2.tga", 0x87, 3),
    MODEL_ENTRY("GunShield.mxm", "GunShieldTex1.tga", 0x1CC, "", 0, 1),
    MODEL_ENTRY("Loadernailgun.mxm", "LoadernailgunTex1.tga", 0x1CE, "", 0, 1),
    MODEL_ENTRY("spotlight_1.mxm", "spotlight_1Tex1.tga", 0x1D0, "spotlight_1Tex2.tga", 0x1D1, 3),
    MODEL_ENTRY("Sheath.mxm", "LoadernailgunTex1.tga", 0x1CE, "", 0, 1),
    MODEL_ENTRY("LoadernailgunDamaged.mxm", "LoadernailgunTex1.tga", 0x1CE, "", 0, 1),
    MODEL_ENTRY("MainFrameTower.mxm", "MainFrameTowerTex1.tga", 0x1D6, "", 0, 0xD),
    MODEL_ENTRY("MainFramePanelOne.mxm", "MainFrameTowerTex1.tga", 0x1D6, "", 0, 0xD),
    MODEL_ENTRY("MainFramePanelTwo.mxm", "MainFrameTowerTex1.tga", 0x1D6, "", 0, 0xD),
    MODEL_ENTRY("MainFramePanelThree.mxm", "MainFrameTowerTex1.tga", 0x1D6, "", 0, 0xD),
    MODEL_ENTRY("MainFramePanelFour.mxm", "MainFrameTowerTex1.tga", 0x1D6, "", 0, 0xD),
    MODEL_ENTRY("MainFrameCoverOne.mxm", "MainFrameTowerTex1.tga", 0x1D6, "", 0, 0xD),
    MODEL_ENTRY("MainFrameCoverTwo.mxm", "MainFrameTowerTex1.tga", 0x1D6, "", 0, 0xD),
    MODEL_ENTRY("MainFrameCoverThree.mxm", "MainFrameTowerTex1.tga", 0x1D6, "", 0, 0xD),
    MODEL_ENTRY("MainFrameCoverFour.mxm", "MainFrameTowerTex1.tga", 0x1D6, "", 0, 0xD),
    MODEL_ENTRY("Chain01.mxm", "MainFrameTowerTex1.tga", 0x1D6, "", 0, 0xD),
    MODEL_ENTRY("MainFramePanelOneDmg.mxm", "MainFrameTowerTex1.tga", 0x1D6, "", 0, 0xD),
    MODEL_ENTRY("MainFramePanelTwoDmg.mxm", "MainFrameTowerTex1.tga", 0x1D6, "", 0, 0xD),
    MODEL_ENTRY("MainFramePanelThreeDmg.mxm", "MainFrameTowerTex1.tga", 0x1D6, "", 0, 0xD),
    MODEL_ENTRY("MainFramePanelFourDmg.mxm", "MainFrameTowerTex1.tga", 0x1D6, "", 0, 0xD),
    MODEL_ENTRY("WarehouseJawDoor.mxm", "WarehouseJawDoorTex1.tga", 0x1F2, "", 0, 1),
    MODEL_ENTRY("eggGib1.mxm", "", 0, "", 1, 0x800001),
    MODEL_ENTRY("eggGib2.mxm", "", 0, "", 1, 0x800001),
    MODEL_ENTRY("eggGib3.mxm", "", 0, "", 1, 0x800001),
    MODEL_ENTRY("eggGib4.mxm", "", 0, "", 1, 0x800001),
    MODEL_ENTRY("eggGib5.mxm", "", 0, "", 1, 0x800001),
    MODEL_ENTRY("eggGib6.mxm", "", 0, "", 1, 0x800001),
    MODEL_ENTRY("eggGib7.mxm", "", 0, "", 1, 0x800001),
    MODEL_ENTRY("eggGib8.mxm", "", 0, "", 1, 0x800001),
    MODEL_ENTRY("eggGib9.mxm", "", 0, "", 1, 0x800001),
    MODEL_ENTRY("eggGib10.mxm", "", 0, "", 1, 0x800001),
    MODEL_ENTRY("eggGib11.mxm", "", 0, "", 1, 0x800001),
    MODEL_ENTRY("eggGib12.mxm", "", 0, "", 1, 0x800001),
    MODEL_ENTRY("eggGib13.mxm", "", 0, "", 1, 0x800001),
    MODEL_ENTRY("eggGib14.mxm", "", 0, "", 1, 0x800001),
    MODEL_ENTRY("eggGib15.mxm", "", 0, "", 1, 0x800001),
    MODEL_ENTRY("eggGib16.mxm", "", 0, "", 1, 0x800001),
    MODEL_ENTRY("eggGib17.mxm", "", 0, "", 1, 0x800001),
    MODEL_ENTRY("eggGib18.mxm", "", 0, "", 1, 0x800001),
    MODEL_ENTRY("eggGib19.mxm", "", 0, "", 1, 0x800001),
    MODEL_ENTRY("eggGib20.mxm", "", 0, "", 1, 0x800001),
    MODEL_ENTRY("eggGib21.mxm", "", 0, "", 1, 0x800001),
    MODEL_ENTRY("eggGib22.mxm", "", 0, "", 1, 0x800001),
    MODEL_ENTRY("VentCover.mxm", "VentCoverTex1.tga", 0x220, "", 0, 5),
    MODEL_ENTRY("warrior_arm_left.mxm", "", 0, "", 1, 0x800003),
    MODEL_ENTRY("warrior_arm_right.mxm", "", 0, "", 1, 0x800003),
    MODEL_ENTRY("warrior_head.mxm", "", 0, "", 1, 0x800003),
    MODEL_ENTRY("warrior_hips.mxm", "", 0, "", 1, 0x800003),
    MODEL_ENTRY("warrior_leg_left.mxm", "", 0, "", 1, 0x800003),
    MODEL_ENTRY("warrior_leg_right.mxm", "", 0, "", 1, 0x800003),
    MODEL_ENTRY("warrior_tail1.mxm", "", 0, "", 1, 0x800003),
    MODEL_ENTRY("warrior_tail2.mxm", "", 0, "", 1, 0x800003),
    MODEL_ENTRY("warrior_tail3.mxm", "", 0, "", 1, 0x800003),
    MODEL_ENTRY("warrior_tail4.mxm", "", 0, "", 1, 0x800003),
    MODEL_ENTRY("warrior_tail5.mxm", "", 0, "", 1, 0x800003),
    MODEL_ENTRY("warrior_tail6.mxm", "", 0, "", 1, 0x800003),
    MODEL_ENTRY("warrior_torso1.mxm", "", 0, "", 1, 0x800003),
    MODEL_ENTRY("warrior_torso2.mxm", "", 0, "", 1, 0x800003),
    MODEL_ENTRY("warrior_torso3.mxm", "", 0, "", 1, 0x800003),
    MODEL_ENTRY("warrior_torso4.mxm", "", 0, "", 1, 0x800003),
    MODEL_ENTRY("warrior_torso5.mxm", "", 0, "", 1, 0x800003),
    MODEL_ENTRY("Huggy_g_01.mxm", "", 0, "", 1, 0x800003),
    MODEL_ENTRY("Huggy_g_02.mxm", "", 0, "", 1, 0x800003),
    MODEL_ENTRY("Huggy_g_finger.mxm", "", 0, "", 1, 0x800003),
    MODEL_ENTRY("Grenade.mxm", "GrenadeTex1.tga", 0x24A, "GrenadeTex2.tga", 0x24B, 3),
    MODEL_ENTRY("jibcrane.mxm", "jibcraneTex1.tga", 0x24C, "", 0, 1),
    MODEL_ENTRY("pbgib1.mxm", "GalleyBox01Tex1.tga", 0x72, "GalleyBox01Tex2.tga", 0x73, 1),
    MODEL_ENTRY("pbgib2.mxm", "GalleyBox01Tex1.tga", 0x72, "GalleyBox01Tex2.tga", 0x73, 1),
    MODEL_ENTRY("pbgib3.mxm", "GalleyBox01Tex1.tga", 0x72, "GalleyBox01Tex2.tga", 0x73, 1),
    MODEL_ENTRY("pbgib4.mxm", "GalleyBox01Tex1.tga", 0x72, "GalleyBox01Tex2.tga", 0x73, 1),
    MODEL_ENTRY("pbgib5.mxm", "GalleyBox01Tex1.tga", 0x72, "GalleyBox01Tex2.tga", 0x73, 1),
    MODEL_ENTRY("pbgib7.mxm", "GalleyBox01Tex1.tga", 0x72, "GalleyBox01Tex2.tga", 0x73, 1),
    MODEL_ENTRY("pbgib8.mxm", "GalleyBox01Tex1.tga", 0x72, "GalleyBox01Tex2.tga", 0x73, 1),
    MODEL_ENTRY("pbgib9.mxm", "GalleyBox01Tex1.tga", 0x72, "GalleyBox01Tex2.tga", 0x73, 1),
    MODEL_ENTRY("pbgib10.mxm", "GalleyBox01Tex1.tga", 0x72, "GalleyBox01Tex2.tga", 0x73, 1),
    MODEL_ENTRY("pbgib11.mxm", "GalleyBox01Tex1.tga", 0x72, "GalleyBox01Tex2.tga", 0x73, 1),
    MODEL_ENTRY("pbgib12.mxm", "GalleyBox01Tex1.tga", 0x72, "GalleyBox01Tex2.tga", 0x73, 1),
    MODEL_ENTRY("pbgib13.mxm", "GalleyBox01Tex1.tga", 0x72, "GalleyBox01Tex2.tga", 0x73, 1),
    MODEL_ENTRY("GalleyBox01Damaged.mxm", "GalleyBox01Tex1.tga", 0x72, "GalleyBox01Tex2.tga", 0x73, 1),
    MODEL_ENTRY("glassgib1.mxm", "GlassRackTex1.tga", 0x86, "GlassRackTex2.tga", 0x87, 1),
    MODEL_ENTRY("glassgib2.mxm", "GlassRackTex1.tga", 0x86, "GlassRackTex2.tga", 0x87, 1),
    MODEL_ENTRY("glassgib3.mxm", "GlassRackTex1.tga", 0x86, "GlassRackTex2.tga", 0x87, 1),
    MODEL_ENTRY("glassgib4.mxm", "GlassRackTex1.tga", 0x86, "GlassRackTex2.tga", 0x87, 1),
    MODEL_ENTRY("glassgib5.mxm", "GlassRackTex1.tga", 0x86, "GlassRackTex2.tga", 0x87, 1),
    MODEL_ENTRY("glassgib6.mxm", "GlassRackTex1.tga", 0x86, "GlassRackTex2.tga", 0x87, 1),
    MODEL_ENTRY("glassgib7.mxm", "GlassRackTex1.tga", 0x86, "GlassRackTex2.tga", 0x87, 1),
    MODEL_ENTRY("glassgib8.mxm", "GlassRackTex1.tga", 0x86, "GlassRackTex2.tga", 0x87, 1),
    MODEL_ENTRY("glassgib9.mxm", "GlassRackTex1.tga", 0x86, "GlassRackTex2.tga", 0x87, 1),
    MODEL_ENTRY("glassgib10.mxm", "GlassRackTex1.tga", 0x86, "GlassRackTex2.tga", 0x87, 1),
    MODEL_ENTRY("glassgib11.mxm", "GlassRackTex1.tga", 0x86, "GlassRackTex2.tga", 0x87, 1),
    MODEL_ENTRY("glassgib12.mxm", "GlassRackTex1.tga", 0x86, "GlassRackTex2.tga", 0x87, 1),
    MODEL_ENTRY("glassgib13.mxm", "GlassRackTex1.tga", 0x86, "GlassRackTex2.tga", 0x87, 1),
    MODEL_ENTRY("glassgib14.mxm", "GlassRackTex1.tga", 0x86, "GlassRackTex2.tga", 0x87, 1),
    MODEL_ENTRY("progib001.mxm", "ProvisionsBoxTex1.tga", 0x70, "", 0, 1),
    MODEL_ENTRY("progib002.mxm", "ProvisionsBoxTex1.tga", 0x70, "", 0, 1),
    MODEL_ENTRY("progib003.mxm", "ProvisionsBoxTex1.tga", 0x70, "", 0, 1),
    MODEL_ENTRY("progib004.mxm", "ProvisionsBoxTex1.tga", 0x70, "", 0, 1),
    MODEL_ENTRY("progib005.mxm", "ProvisionsBoxTex1.tga", 0x70, "", 0, 1),
    MODEL_ENTRY("progib006.mxm", "ProvisionsBoxTex1.tga", 0x70, "", 0, 1),
    MODEL_ENTRY("progib007.mxm", "ProvisionsBoxTex1.tga", 0x70, "", 0, 1),
    MODEL_ENTRY("progib008.mxm", "ProvisionsBoxTex1.tga", 0x70, "", 0, 1),
    MODEL_ENTRY("progib009.mxm", "ProvisionsBoxTex1.tga", 0x70, "", 0, 1),
    MODEL_ENTRY("geigerskin.mxm", "geigerskinTex1.tga", 0x296, "geigerskinTex2.tga", 0x297, 3),
    MODEL_ENTRY("liftcrate.mxm", "liftcrateTex1.tga", 0x298, "", 0, 1),
    MODEL_ENTRY("geigershank.mxm", "geigershankTex1.tga", 0x29A, "geigershankTex2.tga", 0x29B, 3),
    MODEL_ENTRY("Tentacle01.mxm", "geigershankTex1.tga", 0x29A, "geigershankTex2.tga", 0x29B, 3),
    MODEL_ENTRY("Tentacle02.mxm", "geigershankTex1.tga", 0x29A, "geigershankTex2.tga", 0x29B, 3),
    MODEL_ENTRY("Tentacle03.mxm", "geigershankTex1.tga", 0x29A, "geigershankTex2.tga", 0x29B, 3),
    MODEL_ENTRY("Tentacle04.mxm", "geigershankTex1.tga", 0x29A, "geigershankTex2.tga", 0x29B, 3),
    MODEL_ENTRY("Tentacle05.mxm", "geigershankTex1.tga", 0x29A, "geigershankTex2.tga", 0x29B, 3),
    MODEL_ENTRY("Tentacle06.mxm", "geigershankTex1.tga", 0x29A, "geigershankTex2.tga", 0x29B, 3),
    MODEL_ENTRY("Tentacle07.mxm", "geigershankTex1.tga", 0x29A, "geigershankTex2.tga", 0x29B, 3),
    MODEL_ENTRY("MainShaft_damaged.mxm", "geigershankTex1.tga", 0x29A, "geigershankTex2.tga", 0x29B, 3),
    MODEL_ENTRY("paper2.mxm", "FileCabinetUPRIGHTTex1.tga", 0x9C, "FileCabinetUPRIGHTTex2.tga", 0x9D, 3),
    MODEL_ENTRY("paper3.mxm", "FileCabinetUPRIGHTTex1.tga", 0x9C, "FileCabinetUPRIGHTTex2.tga", 0x9D, 3),
    MODEL_ENTRY("paper4.mxm", "FileCabinetUPRIGHTTex1.tga", 0x9C, "FileCabinetUPRIGHTTex2.tga", 0x9D, 3),
    MODEL_ENTRY("paper5.mxm", "FileCabinetUPRIGHTTex1.tga", 0x9C, "FileCabinetUPRIGHTTex2.tga", 0x9D, 3),
    MODEL_ENTRY("paper6.mxm", "FileCabinetUPRIGHTTex1.tga", 0x9C, "FileCabinetUPRIGHTTex2.tga", 0x9D, 3),
    MODEL_ENTRY("top.mxm", "geigershankTex1.tga", 0x29A, "geigershankTex2.tga", 0x29B, 3),
    MODEL_ENTRY("LeftBlastdoor.mxm", "LeftBlastdoorTex1.tga", 0x2B8, "", 0, 1),
    MODEL_ENTRY("RightBlastdoor.mxm", "LeftBlastdoorTex1.tga", 0x2B8, "", 0, 1),
    MODEL_ENTRY("powerswirl.mxm", "powerswirlTex1.tga", 0x2BC, "", 0, 0xD),
    MODEL_ENTRY("ControlGlassWhole.mxm", "ControlGlassWholeTex1.tga", 0x2BE, "", 0, 5),
    MODEL_ENTRY("ControlGlassEdge.mxm", "ControlGlassWholeTex1.tga", 0x2BE, "", 0, 5),
    MODEL_ENTRY("ControlGlassChunk01.mxm", "ControlGlassWholeTex1.tga", 0x2BE, "", 0, 5),
    MODEL_ENTRY("ControlGlassChunk02.mxm", "ControlGlassWholeTex1.tga", 0x2BE, "", 0, 5),
    MODEL_ENTRY("ControlGlassChunk03.mxm", "ControlGlassWholeTex1.tga", 0x2BE, "", 0, 5),
    MODEL_ENTRY("ControlGlassChunk04.mxm", "ControlGlassWholeTex1.tga", 0x2BE, "", 0, 5),
    MODEL_ENTRY("ControlGlassChunk05.mxm", "ControlGlassWholeTex1.tga", 0x2BE, "", 0, 5),
    MODEL_ENTRY("ControlGlassChunk06.mxm", "ControlGlassWholeTex1.tga", 0x2BE, "", 0, 5),
    MODEL_ENTRY("eyepiece.mxm", "eyepieceTex1.tga", 0x2CE, "", 0, 0xD),
    MODEL_ENTRY("WareHouseElevator.mxm", "WareHouseElevatorTex1.tga", 0x2D0, "WareHouseElevatorTex2.tga", 0x2D1, 3),
    MODEL_ENTRY("FlamerPowerup.mxm", "FlamerPowerupTex1.tga", 0x2D2, "", 0, 1),
    MODEL_ENTRY("bag01.mxm", "VendingMachineTex1.tga", 0x62, "", 0, 1),
    MODEL_ENTRY("bag02.mxm", "VendingMachineTex1.tga", 0x62, "", 0, 1),
    MODEL_ENTRY("bag03.mxm", "VendingMachineTex1.tga", 0x62, "", 0, 1),
    MODEL_ENTRY("bag04.mxm", "VendingMachineTex1.tga", 0x62, "", 0, 1),
    MODEL_ENTRY("bag05.mxm", "VendingMachineTex1.tga", 0x62, "", 0, 1),
    MODEL_ENTRY("bag06.mxm", "VendingMachineTex1.tga", 0x62, "", 0, 1),
    MODEL_ENTRY("bag07.mxm", "VendingMachineTex1.tga", 0x62, "", 0, 1),
    MODEL_ENTRY("bag08.mxm", "VendingMachineTex1.tga", 0x62, "", 0, 1),
    MODEL_ENTRY("bag09.mxm", "VendingMachineTex1.tga", 0x62, "", 0, 1),
    MODEL_ENTRY("bag010.mxm", "VendingMachineTex1.tga", 0x62, "", 0, 1),
    MODEL_ENTRY("bag011.mxm", "VendingMachineTex1.tga", 0x62, "", 0, 1),
    MODEL_ENTRY("bag012.mxm", "VendingMachineTex1.tga", 0x62, "", 0, 1),
    MODEL_ENTRY("bag013.mxm", "VendingMachineTex1.tga", 0x62, "", 0, 1),
    MODEL_ENTRY("bag014.mxm", "VendingMachineTex1.tga", 0x62, "", 0, 1),
    MODEL_ENTRY("bag015.mxm", "VendingMachineTex1.tga", 0x62, "", 0, 1),
    MODEL_ENTRY("VendGlassShatterInner.mxm", "VendingMachineGlassTex1.tga", 0xB2, "", 0, 5),
    MODEL_ENTRY("VendGlassShatterOuter.mxm", "VendingMachineGlassTex1.tga", 0xB2, "", 0, 5),
    MODEL_ENTRY("rwarrior_arm_left.mxm", "", 0, "", 1, 0x800003),
    MODEL_ENTRY("rwarrior_arm_right.mxm", "", 0, "", 1, 0x800003),
    MODEL_ENTRY("rwarrior_gibs_working.mxm", "", 0, "", 1, 0x800003),
    MODEL_ENTRY("rwarrior_head.mxm", "", 0, "", 1, 0x800003),
    MODEL_ENTRY("rwarrior_hips.mxm", "", 0, "", 1, 0x800003),
    MODEL_ENTRY("rwarrior_leg_left.mxm", "", 0, "", 1, 0x800003),
    MODEL_ENTRY("rwarrior_leg_right.mxm", "", 0, "", 1, 0x800003),
    MODEL_ENTRY("rwarrior_tail1.mxm", "", 0, "", 1, 0x800003),
    MODEL_ENTRY("rwarrior_tail2.mxm", "", 0, "", 1, 0x800003),
    MODEL_ENTRY("rwarrior_tail3.mxm", "", 0, "", 1, 0x800003),
    MODEL_ENTRY("rwarrior_tail4.mxm", "", 0, "", 1, 0x800003),
    MODEL_ENTRY("rwarrior_tail5.mxm", "", 0, "", 1, 0x800003),
    MODEL_ENTRY("rwarrior_tail6.mxm", "", 0, "", 1, 0x800003),
    MODEL_ENTRY("rwarrior_torso1.mxm", "", 0, "", 1, 0x800003),
    MODEL_ENTRY("rwarrior_torso2.mxm", "", 0, "", 1, 0x800003),
    MODEL_ENTRY("rwarrior_torso3.mxm", "", 0, "", 1, 0x800003),
    MODEL_ENTRY("rwarrior_torso4.mxm", "", 0, "", 1, 0x800003),
    MODEL_ENTRY("rwarrior_torso5.mxm", "", 0, "", 1, 0x800003),
    MODEL_ENTRY("Red_Warrior_g_01.mxm", "", 0, "", 1, 0x800003),
    MODEL_ENTRY("Red_Warrior_g_02.mxm", "", 0, "", 1, 0x800003),
    MODEL_ENTRY("Red_Warrior_g_head_01.mxm", "", 0, "", 1, 0x800003),
    MODEL_ENTRY("GarageDoorOne.mxm", "GarageDoorTex1.tga", 0x192, "", 0, 1),
    MODEL_ENTRY("GarageDoorTwo.mxm", "GarageDoorTex1.tga", 0x192, "", 0, 1),
    MODEL_ENTRY("GarageDoorThree.mxm", "GarageDoorTex1.tga", 0x192, "", 0, 1),
    MODEL_ENTRY("GarageDoorSTOP.mxm", "GarageDoorTex1.tga", 0x192, "", 0, 1),
    MODEL_ENTRY("dragon_head_obj.mxm", "", 0, "", 1, 0x800003),
    MODEL_ENTRY("dragonbursty_g_01.mxm", "", 0, "", 1, 0x800001),
    MODEL_ENTRY("dragonbursty_g_02.mxm", "", 0, "", 1, 0x800001),
    MODEL_ENTRY("dragonbursty_g_head.mxm", "", 0, "", 1, 0x800001),
    MODEL_ENTRY("left_dome.mxm", "", 0, "", 1, 0x800001),
    MODEL_ENTRY("right_dome.mxm", "", 0, "", 1, 0x800001),
    MODEL_ENTRY("center_dome.mxm", "", 0, "", 1, 0x800001),
    MODEL_ENTRY("meddrawer.mxm", "", 0, "", 1, 0x800001),
    MODEL_ENTRY("medcap.mxm", "", 0, "", 1, 0x800001),
    MODEL_ENTRY("pod.mxm", "podTex1.tga", 0x33A, "", 0, 0xD),
    MODEL_ENTRY("podglass.mxm", "ControlGlassWholeTex1.tga", 0x2BE, "", 0, 5),
    MODEL_ENTRY("shardd001.mxm", "ControlGlassWholeTex1.tga", 0x2BE, "", 0, 5),
    MODEL_ENTRY("shardd002.mxm", "ControlGlassWholeTex1.tga", 0x2BE, "", 0, 5),
    MODEL_ENTRY("shardd003.mxm", "ControlGlassWholeTex1.tga", 0x2BE, "", 0, 5),
    MODEL_ENTRY("shardd004.mxm", "ControlGlassWholeTex1.tga", 0x2BE, "", 0, 5),
    MODEL_ENTRY("shardd005.mxm", "ControlGlassWholeTex1.tga", 0x2BE, "", 0, 5),
    MODEL_ENTRY("shardd006.mxm", "ControlGlassWholeTex1.tga", 0x2BE, "", 0, 5),
    MODEL_ENTRY("shardd007.mxm", "ControlGlassWholeTex1.tga", 0x2BE, "", 0, 5),
    MODEL_ENTRY("shardd008.mxm", "ControlGlassWholeTex1.tga", 0x2BE, "", 0, 5),
    MODEL_ENTRY("shardd009.mxm", "ControlGlassWholeTex1.tga", 0x2BE, "", 0, 5),
    MODEL_ENTRY("shardd0010.mxm", "ControlGlassWholeTex1.tga", 0x2BE, "", 0, 5),
    MODEL_ENTRY("shardd0011.mxm", "ControlGlassWholeTex1.tga", 0x2BE, "", 0, 5),
    MODEL_ENTRY("shardd0012.mxm", "ControlGlassWholeTex1.tga", 0x2BE, "", 0, 5),
    MODEL_ENTRY("shardd0013.mxm", "ControlGlassWholeTex1.tga", 0x2BE, "", 0, 5),
    MODEL_ENTRY("shardd0014.mxm", "ControlGlassWholeTex1.tga", 0x2BE, "", 0, 5),
    MODEL_ENTRY("shardd0015.mxm", "ControlGlassWholeTex1.tga", 0x2BE, "", 0, 5),
    MODEL_ENTRY("shardd0016.mxm", "ControlGlassWholeTex1.tga", 0x2BE, "", 0, 5),
    MODEL_ENTRY("shardd0017.mxm", "ControlGlassWholeTex1.tga", 0x2BE, "", 0, 5),
    MODEL_ENTRY("HuggieTank.mxm", "HuggieTankTex1.tga", 0x360, "", 0, 0xD),
    MODEL_ENTRY("HuggieTankTop.mxm", "HuggieTankTex1.tga", 0x360, "", 0, 0xD),
    MODEL_ENTRY("HuggieTankGlass.mxm", "ControlGlassWholeTex1.tga", 0x2BE, "", 0, 5),
    MODEL_ENTRY("HuggieTankDamaged.mxm", "HuggieTankTex1.tga", 0x360, "", 0, 0xD),
    MODEL_ENTRY("HuggieTankTopDamaged.mxm", "HuggieTankTex1.tga", 0x360, "", 0, 0xD),
    MODEL_ENTRY("Glass2.mxm", "ControlGlassWholeTex1.tga", 0x2BE, "", 0, 5),
    MODEL_ENTRY("Glass3.mxm", "ControlGlassWholeTex1.tga", 0x2BE, "", 0, 5),
    MODEL_ENTRY("Glass4.mxm", "ControlGlassWholeTex1.tga", 0x2BE, "", 0, 5),
    MODEL_ENTRY("Glass5.mxm", "ControlGlassWholeTex1.tga", 0x2BE, "", 0, 5),
    MODEL_ENTRY("Glass6.mxm", "ControlGlassWholeTex1.tga", 0x2BE, "", 0, 5),
    MODEL_ENTRY("Glass7.mxm", "ControlGlassWholeTex1.tga", 0x2BE, "", 0, 5),
    MODEL_ENTRY("Glass8.mxm", "ControlGlassWholeTex1.tga", 0x2BE, "", 0, 5),
    MODEL_ENTRY("Glass9.mxm", "ControlGlassWholeTex1.tga", 0x2BE, "", 0, 5),
    MODEL_ENTRY("Glass10.mxm", "ControlGlassWholeTex1.tga", 0x2BE, "", 0, 5),
    MODEL_ENTRY("Glass11.mxm", "ControlGlassWholeTex1.tga", 0x2BE, "", 0, 5),
    MODEL_ENTRY("Glass12.mxm", "ControlGlassWholeTex1.tga", 0x2BE, "", 0, 5),
    MODEL_ENTRY("Glass13.mxm", "ControlGlassWholeTex1.tga", 0x2BE, "", 0, 5),
    MODEL_ENTRY("Glass14.mxm", "ControlGlassWholeTex1.tga", 0x2BE, "", 0, 5),
    MODEL_ENTRY("Glass15.mxm", "ControlGlassWholeTex1.tga", 0x2BE, "", 0, 5),
    MODEL_ENTRY("Glass16.mxm", "ControlGlassWholeTex1.tga", 0x2BE, "", 0, 5),
    MODEL_ENTRY("Glass17.mxm", "ControlGlassWholeTex1.tga", 0x2BE, "", 0, 5),
    MODEL_ENTRY("Glass18.mxm", "ControlGlassWholeTex1.tga", 0x2BE, "", 0, 5),
    MODEL_ENTRY("Glass19.mxm", "ControlGlassWholeTex1.tga", 0x2BE, "", 0, 5),
    MODEL_ENTRY("Glass20.mxm", "ControlGlassWholeTex1.tga", 0x2BE, "", 0, 5),
    MODEL_ENTRY("Glass21.mxm", "ControlGlassWholeTex1.tga", 0x2BE, "", 0, 5),
    MODEL_ENTRY("Glass22.mxm", "ControlGlassWholeTex1.tga", 0x2BE, "", 0, 5),
    MODEL_ENTRY("bursty_d_tail_only.mxm", "", 0, "", 1, 0x800001),
    MODEL_ENTRY("bursty_g_01.mxm", "", 0, "", 1, 0x800001),
    MODEL_ENTRY("bursty_g_02.mxm", "", 0, "", 1, 0x800001),
    MODEL_ENTRY("bursty_g_head.mxm", "", 0, "", 1, 0x800001),
    MODEL_ENTRY("CeilingGlass.mxm", "CeilingGlassTex1.tga", 0x39C, "", 0, 5),
    MODEL_ENTRY("window01.mxm", "CeilingGlassTex1.tga", 0x39C, "", 0, 5),
    MODEL_ENTRY("window02.mxm", "CeilingGlassTex1.tga", 0x39C, "", 0, 5),
    MODEL_ENTRY("window03.mxm", "CeilingGlassTex1.tga", 0x39C, "", 0, 5),
    MODEL_ENTRY("window04.mxm", "CeilingGlassTex1.tga", 0x39C, "", 0, 5),
    MODEL_ENTRY("window05.mxm", "CeilingGlassTex1.tga", 0x39C, "", 0, 5),
    MODEL_ENTRY("window06.mxm", "CeilingGlassTex1.tga", 0x39C, "", 0, 5),
    MODEL_ENTRY("window07.mxm", "CeilingGlassTex1.tga", 0x39C, "", 0, 5),
    MODEL_ENTRY("window08.mxm", "CeilingGlassTex1.tga", 0x39C, "", 0, 5),
    MODEL_ENTRY("window09.mxm", "CeilingGlassTex1.tga", 0x39C, "", 0, 5),
    MODEL_ENTRY("window10.mxm", "CeilingGlassTex1.tga", 0x39C, "", 0, 5),
    MODEL_ENTRY("window11.mxm", "CeilingGlassTex1.tga", 0x39C, "", 0, 5),
    MODEL_ENTRY("window12.mxm", "CeilingGlassTex1.tga", 0x39C, "", 0, 5),
    MODEL_ENTRY("window13.mxm", "CeilingGlassTex1.tga", 0x39C, "", 0, 5),
    MODEL_ENTRY("window14.mxm", "CeilingGlassTex1.tga", 0x39C, "", 0, 5),
    MODEL_ENTRY("window15.mxm", "CeilingGlassTex1.tga", 0x39C, "", 0, 5),
    MODEL_ENTRY("window16.mxm", "CeilingGlassTex1.tga", 0x39C, "", 0, 5),
    MODEL_ENTRY("window17.mxm", "CeilingGlassTex1.tga", 0x39C, "", 0, 5),
    MODEL_ENTRY("window18.mxm", "CeilingGlassTex1.tga", 0x39C, "", 0, 5),
    MODEL_ENTRY("window19.mxm", "CeilingGlassTex1.tga", 0x39C, "", 0, 5),
    MODEL_ENTRY("window20.mxm", "CeilingGlassTex1.tga", 0x39C, "", 0, 5),
    MODEL_ENTRY("window21.mxm", "CeilingGlassTex1.tga", 0x39C, "", 0, 5),
    MODEL_ENTRY("window22.mxm", "CeilingGlassTex1.tga", 0x39C, "", 0, 5),
    MODEL_ENTRY("medglass.mxm", "CeilingGlassTex1.tga", 0x39C, "", 0, 5),
    MODEL_ENTRY("medglass02.mxm", "CeilingGlassTex1.tga", 0x39C, "", 0, 5),
    MODEL_ENTRY("medglass03.mxm", "CeilingGlassTex1.tga", 0x39C, "", 0, 5),
    MODEL_ENTRY("medglass04.mxm", "CeilingGlassTex1.tga", 0x39C, "", 0, 5),
    MODEL_ENTRY("medglass05.mxm", "CeilingGlassTex1.tga", 0x39C, "", 0, 5),
    MODEL_ENTRY("medglass06.mxm", "CeilingGlassTex1.tga", 0x39C, "", 0, 5),
    MODEL_ENTRY("medglass07.mxm", "CeilingGlassTex1.tga", 0x39C, "", 0, 5),
    MODEL_ENTRY("medglass08.mxm", "CeilingGlassTex1.tga", 0x39C, "", 0, 5),
    MODEL_ENTRY("medglass09.mxm", "CeilingGlassTex1.tga", 0x39C, "", 0, 5),
    MODEL_ENTRY("medglass10.mxm", "CeilingGlassTex1.tga", 0x39C, "", 0, 5),
    MODEL_ENTRY("medglass11.mxm", "CeilingGlassTex1.tga", 0x39C, "", 0, 5),
    MODEL_ENTRY("medglass12.mxm", "CeilingGlassTex1.tga", 0x39C, "", 0, 5),
    MODEL_ENTRY("medglass13.mxm", "CeilingGlassTex1.tga", 0x39C, "", 0, 5),
    MODEL_ENTRY("medglass14.mxm", "CeilingGlassTex1.tga", 0x39C, "", 0, 5),
    MODEL_ENTRY("medglass15.mxm", "CeilingGlassTex1.tga", 0x39C, "", 0, 5),
    MODEL_ENTRY("medglass16.mxm", "CeilingGlassTex1.tga", 0x39C, "", 0, 5),
    MODEL_ENTRY("medglass17.mxm", "CeilingGlassTex1.tga", 0x39C, "", 0, 5),
    MODEL_ENTRY("medglass18.mxm", "CeilingGlassTex1.tga", 0x39C, "", 0, 5),
    MODEL_ENTRY("medglass19.mxm", "CeilingGlassTex1.tga", 0x39C, "", 0, 5),
    MODEL_ENTRY("medglass20.mxm", "CeilingGlassTex1.tga", 0x39C, "", 0, 5),
    MODEL_ENTRY("medglass21.mxm", "CeilingGlassTex1.tga", 0x39C, "", 0, 5),
    MODEL_ENTRY("tubecarrier.mxm", "tubecarrierTex1.tga", 0x3F4, "", 0, 1),
    MODEL_ENTRY("tubecarrierdoor2.mxm", "tubecarrierTex1.tga", 0x3F4, "", 0, 1),
    MODEL_ENTRY("tubecarrierdoor.mxm", "tubecarrierTex1.tga", 0x3F4, "", 0, 1),
    MODEL_ENTRY("Beakertray.mxm", "BeakertrayTex1.tga", 0x3FA, "", 0, 5),
    MODEL_ENTRY("gib001.mxm", "BeakertrayTex1.tga", 0x3FA, "", 0, 5),
    MODEL_ENTRY("gib002.mxm", "BeakertrayTex1.tga", 0x3FA, "", 0, 5),
    MODEL_ENTRY("gib003.mxm", "BeakertrayTex1.tga", 0x3FA, "", 0, 5),
    MODEL_ENTRY("gib006.mxm", "BeakertrayTex1.tga", 0x3FA, "", 0, 5),
    MODEL_ENTRY("gib007.mxm", "BeakertrayTex1.tga", 0x3FA, "", 0, 5),
    MODEL_ENTRY("gib008.mxm", "BeakertrayTex1.tga", 0x3FA, "", 0, 5),
    MODEL_ENTRY("gib009.mxm", "BeakertrayTex1.tga", 0x3FA, "", 0, 5),
    MODEL_ENTRY("gib0010.mxm", "BeakertrayTex1.tga", 0x3FA, "", 0, 5),
    MODEL_ENTRY("gib0011.mxm", "BeakertrayTex1.tga", 0x3FA, "", 0, 5),
    MODEL_ENTRY("BeakerTrayDamaged.mxm", "BeakertrayTex1.tga", 0x3FA, "", 0, 5),
    MODEL_ENTRY("Slug_g_01.mxm", "", 0, "", 1, 0x800001),
    MODEL_ENTRY("Slug_g_02.mxm", "", 0, "", 1, 0x800001),
    MODEL_ENTRY("Synth_A_g_01.mxm", "", 0, "", 1, 0x800001),
    MODEL_ENTRY("Synth_A_g_02.mxm", "", 0, "", 1, 0x800001),
    MODEL_ENTRY("Synth_A_g_head.mxm", "", 0, "", 1, 0x800001),
    MODEL_ENTRY("ElevatorPlatform.mxm", "", 0, "", 1, 0x800001),
    MODEL_ENTRY("stasiscrane.mxm", "stasiscraneTex1.tga", 0x3FF, "", 0, 1),
    MODEL_ENTRY("chest.mxm", "", 0, "", 1, 0x800001),
    MODEL_ENTRY("head.mxm", "", 0, "", 1, 0x800001),
    MODEL_ENTRY("L_arm.mxm", "", 0, "", 1, 0x800001),
    MODEL_ENTRY("L_hand.mxm", "", 0, "", 1, 0x800001),
    MODEL_ENTRY("L_leg.mxm", "", 0, "", 1, 0x800001),
    MODEL_ENTRY("R_arm.mxm", "", 0, "", 1, 0x800001),
    MODEL_ENTRY("R_leg.mxm", "", 0, "", 1, 0x800001),
    MODEL_ENTRY("torso.mxm", "", 0, "", 1, 0x800001),
};

/* Models the game itself uses, loaded once at start-up (ModelsInit). */
// GLOBAL: ABH 0x9dae68
MODEL_REC g_debugModels[1] = {
    MODEL_ENTRY("sphere.mxm", "white.tga", 1, "", 0, 0),
};

// FUNCTION: ABH 0x450380
MODEL *ModelGetDebug(int i)
{
    MODEL_REC *r;

    r = &g_debugModels[i];
    return &r->model;
}

// FUNCTION: ABH 0x4503d0
MODEL *ModelGet(int id)
{
    MODEL_REC *r;

    r = &g_models[id & 0xFFFF];
    if (!r->loaded) {
        DebugPrintf("%s not loaded! Will load...", r->file);
        r->needed = 1;
        r->stage = 0;
        ModelRecLoad(r);
    }
    return &r->model;
}

// FUNCTION: ABH 0x450480
void InstSetModel(ACTOR_INST *inst, int id)
{
    MODEL_REC *r;

    r = &g_models[id & 0xFFFF];
    if (!r->loaded) {
        DebugPrintf("%s not loaded! Will load...", r->file);
        r->stage = 0;
        r->needed = 1;
        ModelRecLoad(r);
    }
    inst->model = &r->model;
    if (r->tex1Id & 0x1000) {
        inst->texFlags |= 1;
        inst->tex = r->tex1Id;
    }
}

/* Start-up: loads the debug models, clears the table and requests the
   types every level uses. */
// FUNCTION: ABH 0x450590
void ModelsInit(void)
{
    int i;
    MODEL_REC *r;

    for (i = 0; i < sizeof(g_debugModels) / sizeof(g_debugModels[0]); i++) {
        r = &g_debugModels[i];
        r->loaded = 0;
        r->needed = 1;
        r->keep = 0;
        r->stage = 0;
        ModelRecLoad(r);
    }
    for (i = 0; i < sizeof(g_models) / sizeof(g_models[0]); i++) {
        r = &g_models[i];
        r->loaded = 0;
        r->needed = 0;
        r->keep = 0;
        r->stage = 0;
    }
    g_modelCount = sizeof(g_models) / sizeof(g_models[0]);
    g_modelTable = g_models;
    ModelRequest(0x200FD);
    ModelRequest(0x2003D);
    ModelRequest(0x200A9);
    ModelRequest(0x200AA);
    ModelRequest(0x200AB);
    ModelRequest(0x200AC);
    ModelRequest(0x20141);
    ModelRequest(0x20136);
    ModelRequest(0x20000);
    ModelRequest(0x20001);
    ModelRequest(0x20002);
    ModelRequest(0x20004);
    ModelRequest(0x20006);
    ModelRequest(0x2000C);
    ModelRequest(0x20020);
    ModelRequest(0x20021);
    ModelRequest(0x20008);
    ModelRequest(0x2001B);
    ModelRequest(0x20098);
    ModelRequest(0x20011);
    ModelRequest(0x20010);
    ModelRequest(0x20009);
    ModelRequest(0x20077);
    ModelRequest(0x200C3);
    ModelRequest(0x20137);
    ModelRequest(0x2005D);
    ModelRequest(0x200A6);
    ModelRequest(0x200A7);
    ModelRequest(0x20061);
    ModelRequest(0x20064);
    ModelRequest(0x20066);
    ModelRequest(0x20068);
    ModelRequest(0x20069);
    ModelRequest(0x20027);
    ModelRequest(0x20077);
    ModelRequest(0x20060);
    ModelRequest(0x2008B);
    ModelRequest(0x2008C);
    ModelRequest(0x2008D);
    ModelRequest(0x20023);
    ModelRequest(0x2008A);
    ModelRequest(0x20025);
    ModelRequest(0x2002D);
    ModelRequest(0x20063);
    ModelRequest(0x2006D);
    ModelRequest(0x2005F);
    ModelRequest(0x200A4);
    ModelRequest(0x2003A);
    ModelRequest(0x20134);
    ModelRequest(0x20135);
    ModelRequest(0x20033);
    ModelRequest(0x20074);
    ModelRequest(0x20073);
    ModelRequest(0x2006B);
}

/* Marks a model (actor type 0x2xxxx) as needed by the level, with the
   parts and debris pieces it spawns. */
// FUNCTION: ABH 0x450980
void ModelRequest(unsigned int type)
{
    int kind;
    int idx;
    int i;

    kind = type & 0xFF0000;
    if (kind == 0x20000) {
        idx = type & 0xFFFF;
        switch (type) {
        case 0x20038:
            g_modelTable[idx].needed = 1;
            ModelRequest(0x20003);
            break;
        case 0x20004:
            g_modelTable[idx].needed = 1;
            ModelRequest(0x2003E);
            break;
        case 0x20001:
            g_modelTable[idx].needed = 1;
            ModelRequest(0x2003B);
            break;
        case 0x20002:
            g_modelTable[idx].needed = 1;
            ModelRequest(0x2003F);
            break;
        case 0x20022:
            g_modelTable[idx].needed = 1;
            ModelRequest(0x20047);
            break;
        case 0x20050:
            g_modelTable[idx].needed = 1;
            ModelRequest(0x20051);
            ModelRequest(0x20052);
            break;
        case 0x20006:
            g_modelTable[idx].needed = 1;
            ModelRequest(0x2005C);
            break;
        case 0x2001F:
            g_modelTable[idx].needed = 1;
            ModelRequest(0x20019);
            break;
        case 0x2001B:
            g_modelTable[idx].needed = 1;
            ModelRequest(0x200BD);
            for (i = 0; i < 14; i++)
                ModelRequest(i + 0x2010C);
            break;
        case 0x20098:
            g_modelTable[idx].needed = 1;
            ModelRequest(0x20099);
            ModelRequest(0x2009A);
            ModelRequest(0x2009B);
            ModelRequest(0x2009C);
            ModelRequest(0x2009D);
            ModelRequest(0x2009E);
            ModelRequest(0x2009F);
            ModelRequest(0x200A0);
            break;
        case 0x20039:
            g_modelTable[idx].needed = 1;
            ModelRequest(0x2003C);
            break;
        case 0x20008:
            g_modelTable[idx].needed = 1;
            ModelRequest(0x2005B);
            ModelRequest(0x200B1);
            ModelRequest(0x200B2);
            ModelRequest(0x200B3);
            ModelRequest(0x200B4);
            ModelRequest(0x200B5);
            ModelRequest(0x200B6);
            ModelRequest(0x200B7);
            ModelRequest(0x200B8);
            ModelRequest(0x200B9);
            ModelRequest(0x200BA);
            ModelRequest(0x200BB);
            ModelRequest(0x200BC);
            break;
        case 0x201D5:
            g_modelTable[idx].needed = 1;
            ModelRequest(0x201D6);
            ModelRequest(0x201D7);
            ModelRequest(0x201D8);
            ModelRequest(0x201D9);
            ModelRequest(0x201DA);
            ModelRequest(0x201DB);
            ModelRequest(0x201DC);
            ModelRequest(0x201DD);
            ModelRequest(0x201DE);
            ModelRequest(0x201DF);
            break;
        case 0x2000D:
            g_modelTable[idx].needed = 1;
            ModelRequest(0x2004A);
            ModelRequest(0x2000E);
            break;
        case 0x2000C:
            g_modelTable[idx].needed = 1;
            ModelRequest(0x20054);
            break;
        case 0x20020:
            g_modelTable[idx].needed = 1;
            ModelRequest(0x20055);
            break;
        case 0x20021:
            g_modelTable[idx].needed = 1;
            ModelRequest(0x20056);
            break;
        case 0x20005:
            g_modelTable[idx].needed = 1;
            ModelRequest(0x2006F);
            break;
        case 0x2000B:
            g_modelTable[idx].needed = 1;
            ModelRequest(0x20058);
            break;
        case 0x2002C:
            g_modelTable[idx].needed = 1;
            ModelRequest(0x20048);
            break;
        case 0x2002D:
            g_modelTable[idx].needed = 1;
            ModelRequest(0x20049);
            break;
        case 0x20028:
            g_modelTable[idx].needed = 1;
            ModelRequest(0x2004C);
            break;
        case 0x20029:
            g_modelTable[idx].needed = 1;
            ModelRequest(0x2004B);
            break;
        case 0x2002B:
            g_modelTable[idx].needed = 1;
            ModelRequest(0x20053);
            break;
        case 0x20094:
            g_modelTable[idx].needed = 1;
            ModelRequest(0x20095);
            break;
        case 0x20018:
            g_modelTable[idx].needed = 1;
            ModelRequest(0x20057);
            break;
        case 0x2002F:
            g_modelTable[idx].needed = 1;
            ModelRequest(0x20059);
            break;
        case 0x20011:
            g_modelTable[idx].needed = 1;
            ModelRequest(0x2010B);
            for (i = 0; i < 13; i++)
                ModelRequest(i + 0x200FF);
            break;
        case 0x20010:
            g_modelTable[idx].needed = 1;
            ModelRequest(0x20097);
            for (i = 0; i < 9; i++)
                ModelRequest(i + 0x2011A);
            break;
        case 0x20009:
            g_modelTable[idx].needed = 1;
            ModelRequest(0x20151);
            ModelRequest(0x20152);
            for (i = 0; i < 15; i++)
                ModelRequest(i + 0x20142);
            break;
        case 0x20175:
            g_modelTable[idx].needed = 1;
            ModelRequest(0x20176);
            for (i = 0; i < 17; i++)
                ModelRequest(i + 0x20177);
            break;
        case 0x20188:
            g_modelTable[idx].needed = 1;
            ModelRequest(0x2018A);
            ModelRequest(0x20189);
            ModelRequest(0x2018B);
            ModelRequest(0x2018C);
            for (i = 0; i < 21; i++)
                ModelRequest(i + 0x2018D);
            break;
        case 0x201A6:
            g_modelTable[idx].needed = 1;
            for (i = 0; i < 22; i++)
                ModelRequest(i + 0x201A7);
            break;
        case 0x201BD:
            g_modelTable[idx].needed = 1;
            for (i = 0; i < 20; i++)
                ModelRequest(i + 0x201BE);
            break;
        case 0x201D2:
            g_modelTable[idx].needed = 1;
            ModelRequest(0x201D4);
            ModelRequest(0x201D3);
            break;
        case 0x20077:
            g_modelTable[idx].needed = 1;
            ModelRequest(0x2012E);
            ModelRequest(0x2012F);
            ModelRequest(0x20130);
            ModelRequest(0x20131);
            ModelRequest(0x20132);
            break;
        case 0x200C3:
            g_modelTable[idx].needed = 1;
            ModelRequest(0x200C4);
            ModelRequest(0x200C5);
            ModelRequest(0x200C6);
            ModelRequest(0x200C7);
            ModelRequest(0x200C8);
            ModelRequest(0x200C9);
            ModelRequest(0x200CA);
            ModelRequest(0x200CB);
            ModelRequest(0x200CD);
            ModelRequest(0x200CE);
            ModelRequest(0x200CF);
            ModelRequest(0x200D0);
            break;
        case 0x20137:
            g_modelTable[idx].needed = 1;
            ModelRequest(0x20138);
            ModelRequest(0x20139);
            ModelRequest(0x2013A);
            ModelRequest(0x2013B);
            ModelRequest(0x2013C);
            ModelRequest(0x2013D);
            ModelRequest(0x2013E);
            break;
        case 0x20125:
            g_modelTable[idx].needed = 1;
            ModelRequest(0x20133);
            ModelRequest(0x20126);
            ModelRequest(0x20127);
            ModelRequest(0x20128);
            ModelRequest(0x20129);
            ModelRequest(0x2012A);
            ModelRequest(0x2012B);
            ModelRequest(0x2012C);
            ModelRequest(0x2012D);
            break;
        default:
            g_modelTable[idx].needed = 1;
        }
    }
}

/* Level start: frees the models not kept, re-uploads the kept ones and
   requests every type the level's spawn list uses. */
// FUNCTION: ABH 0x4519a0
void ModelsReload(int unused)
{
    int i;
    MODEL_REC *r;
    int count;
    ACTOR_DEF *def;

    g_modelCount = sizeof(g_models) / sizeof(g_models[0]);
    g_modelTable = g_models;
    g_unk7163920 = 1;
    for (i = 0; i < g_modelCount; i++) {
        r = &g_models[i];
        if (!r->keep) {
            if (r->loaded)
                ModelRelease(&r->model);
            r->needed = 0;
            r->loaded = 0;
            r->stage = 0;
        } else {
            if (r->tex1Id)
                TexBindId(r->tex1Id);
            if (r->tex2Id)
                TexBindId(r->tex2Id);
            ModelDraw(&r->model);
        }
    }
    count = SpawnCount();
    for (i = 0; i < count; i++) {
        def = SpawnGet(i);
        if (!(def->flags & 1))
            ModelRequest(def->type);
    }
}

// FUNCTION: ABH 0x451b60
void ModelsFree(void)
{
    int i;
    MODEL_REC *r;

    GlFinish();
    g_modelCount = sizeof(g_models) / sizeof(g_models[0]);
    g_modelTable = g_models;
    for (i = g_modelCount - 1; i >= 0; i--) {
        r = &g_models[i];
        if (!r->keep) {
            if (r->loaded)
                ModelRelease(&r->model);
            r->needed = 0;
            r->loaded = 0;
            r->stage = 0;
        }
    }
    GlFinish();
}

/* Sets up a model over a loaded .mxm image: a 0x20-byte header of counts,
   then vertices, strip lengths, two 12-byte record arrays and keyframes.
   Returns the end of the image. */
// FUNCTION: ABH 0x451c60
char *ModelParse(void *data, MODEL *m, int tex1, int tex2, unsigned int flags)
{
    char *p;
    int *hdr;
    int stride;

    stride = 0x28;
    m->fmt = 0;
    m->mode = 0xB02;
    m->bind = MeshBind;
    if (flags & 0x10) {
        stride = 0x24;
        m->fmt = 5;
        m->mode = 0xB0B;
        m->bind = MeshBind;
    }
    if (flags & 0x800000) {
        m->mode = 0xB07;
        m->bind = MeshBindLevel;
    }
    if (flags & 2) {
        if (flags & 4) {
            stride = 0x40;
            m->fmt = 1;
            m->mode = 0xF06;
            m->bind = MeshBindDual;
        } else {
            stride = 0x40;
            m->fmt = 1;
            m->mode = 0xB00;
            m->bind = MeshBindCreature;
        }
        if (flags & 8)
            m->mode = 0xB0A;
    } else if (flags & 8) {
        m->mode = 0xB07;
    } else if (flags & 4) {
        m->mode = 0xF0F;
    }
    m->hasList = 0;
    m->list = 0;
    hdr = data;
    p = data;
    p += 0x20;
    m->verts = p;
    m->vertCount = hdr[0];
    p += stride * hdr[0];
    m->stripCount = hdr[1];
    m->strips = (int *)p;
    p += hdr[1] * 4;
    m->hit.vertCount = hdr[2];
    m->hit.verts = (VEC3 *)p;
    p += m->hit.vertCount * 12;
    m->hit.triCount = hdr[3];
    m->hit.tris = (HIT_TRI *)p;
    p += m->hit.triCount * 12;
    if (hdr[4] > 0) {
        m->frames = hdr[4];
        m->keys = (PATH_KEY *)p;
        p += m->frames * 0x18;
    } else {
        m->frames = 0;
        m->keys = NULL;
    }
    m->tex1 = TexGet(tex1);
    if (tex2)
        m->tex2 = TexGet(tex2);
    else
        m->tex2 = NULL;
    return p;
}

// FUNCTION: ABH 0x451f80
int ModelLoadFile(MODEL *m, MODEL_REC *r)
{
    void *data;

    if (fload_alloc(r->file, &data) > 0)
        ModelParse(data, m, r->tex1Id, r->tex2Id, r->flags);
    else
        DebugPrintf("Error loading mesh file %s", r);
    return 0;
}

// FUNCTION: ABH 0x452020
void ModelSetTextures(int type, int tex1, int tex2)
{
    int idx;
    MODEL_REC *r;

    idx = type & 0xFFFF;
    r = &g_models[idx];
    r->tex1Id = tex1;
    r->tex2Id = tex2;
    r->flags &= ~0x800000;
}

// FUNCTION: ABH 0x4520c0
void ModelScaleColors(MODEL *m, float s)
{
    int i;
    MODEL_CVERT *v;
    float r, g, a, b;

    if (m->fmt != 5)
        return;
    v = m->verts;
    for (i = 0; i < m->vertCount; i++) {
        a = (float)(v->color >> 24 & 0xFF) / 255.0f;
        r = (float)(v->color & 0xFF) / 255.0f;
        g = (float)(v->color >> 8 & 0xFF) / 255.0f;
        b = (float)(v->color >> 16 & 0xFF) / 255.0f;
        a = a * s;
        r = r * s;
        g = g * s;
        b = b * s;
        if (a > 1.0f)
            a = 1.0f;
        if (r > 1.0f)
            r = 1.0f;
        if (g > 1.0f)
            g = 1.0f;
        if (b > 1.0f)
            b = 1.0f;
        v->color = ((int)(r * 255.0f) & 0xFF) | ((int)(g * 255.0f) & 0xFF) << 8
            | ((int)(b * 255.0f) & 0xFF) << 16 | ((int)(a * 255.0f) & 0xFF) << 24;
        v++;
    }
}

// FUNCTION: ABH 0x452320
void ModelAddColors(MODEL *m, float dr, float dg, float db)
{
    int i;
    MODEL_CVERT *v;
    float r, g, a, b;

    if (m->fmt != 5)
        return;
    v = m->verts;
    for (i = 0; i < m->vertCount; i++) {
        a = (float)(v->color >> 24 & 0xFF) / 255.0f;
        r = (float)(v->color & 0xFF) / 255.0f;
        g = (float)(v->color >> 8 & 0xFF) / 255.0f;
        b = (float)(v->color >> 16 & 0xFF) / 255.0f;
        r = r + dr;
        g = g + dg;
        b = b + db;
        if (a > 1.0f)
            a = 1.0f;
        if (r > 1.0f)
            r = 1.0f;
        if (g > 1.0f)
            g = 1.0f;
        if (b > 1.0f)
            b = 1.0f;
        v->color = ((int)(r * 255.0f) & 0xFF) | ((int)(g * 255.0f) & 0xFF) << 8
            | ((int)(b * 255.0f) & 0xFF) << 16 | ((int)(a * 255.0f) & 0xFF) << 24;
        v++;
    }
}

/* Brightens the colour channels along 1 - (1 - c)^2; alpha is kept. */
// FUNCTION: ABH 0x452570
void ModelBrightenColors(MODEL *m)
{
    int i;
    MODEL_CVERT *v;
    float r, g, a, b;

    if (m->fmt != 5)
        return;
    v = m->verts;
    for (i = 0; i < m->vertCount; i++) {
        a = (float)(v->color >> 24 & 0xFF) / 255.0f;
        r = (float)(v->color & 0xFF) / 255.0f;
        g = (float)(v->color >> 8 & 0xFF) / 255.0f;
        b = (float)(v->color >> 16 & 0xFF) / 255.0f;
        r = 1.0f - (1.0f - r) * (1.0f - r);
        g = 1.0f - (1.0f - g) * (1.0f - g);
        b = 1.0f - (1.0f - b) * (1.0f - b);
        if (a > 1.0f)
            a = 1.0f;
        if (r > 1.0f)
            r = 1.0f;
        if (g > 1.0f)
            g = 1.0f;
        if (b > 1.0f)
            b = 1.0f;
        v->color = ((int)(r * 255.0f) & 0xFF) | ((int)(g * 255.0f) & 0xFF) << 8
            | ((int)(b * 255.0f) & 0xFF) << 16 | ((int)(a * 255.0f) & 0xFF) << 24;
        v++;
    }
}