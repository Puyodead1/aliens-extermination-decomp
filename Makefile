# ---------------------------------------------------------------------------
# ABH (abh.exe, Dec 2006 debug build) decompilation - build script
#
# GNU make (mingw32-make) driving the original toolchain:
#   cl.exe 12.00.8804 / c1+c2 12.00.9782 (Visual C++ 6.0 SP6)
#   link.exe / lib.exe 6.00.8447
#   LIBCD.LIB + Win32 import libs from VC98 SP6
#
#   mingw32-make            build build/abh.exe + build/abh.pdb
#   mingw32-make compare    build, then run reccmp against orig/abh.exe
#   mingw32-make clean
#
# Recipes run under cmd.exe. Tool flags use the '-' spelling.
# ---------------------------------------------------------------------------

SHELL := cmd.exe
.SHELLFLAGS := /c

ROOT     := $(CURDIR)
TOOLS    ?= $(ROOT)/tools
MSVC_BIN ?= $(TOOLS)/msvc6/Bin
VC98     ?= $(TOOLS)/MSVC600/VC98
TP       := $(ROOT)/3rdparty
BUILD    := $(ROOT)/build
VENV     ?= $(TOOLS)/venv/Scripts
PYTHON   ?= $(VENV)/python.exe

win = $(subst /,\,$(1))

CC     := "$(MSVC_BIN)/CL.EXE"
LD     := "$(MSVC_BIN)/LINK.EXE"
LIBEXE := "$(MSVC_BIN)/LIB.EXE"

# cl/link read these from the environment. Only VC98 headers/libs are used
# from there; third party SDKs come from 3rdparty/ via explicit paths.
export INCLUDE := $(call win,$(VC98)/Include)
export LIB     := $(call win,$(VC98)/Lib)
export PATH    := $(call win,$(MSVC_BIN));$(PATH)

# --- compiler -------------------------------------------------------------
# VC6 AppWizard "Win32 Debug" settings + /Gr (__fastcall by default).
# Evidence for every flag: docs/toolchain.md.
DEFINES := -DWIN32 -D_DEBUG -D_WINDOWS -D_MBCS
INCDIRS := -I"$(ROOT)/include" \
           -I"$(TP)/glut/include" \
           -I"$(TP)/openal/include" \
           -I"$(TP)/freealut/include" \
           -I"$(TP)/ddk/include"
# Most objects were built with /Gr. Objects listed in NOGR_OBJECTS
# (src/objects.mk) were not: their functions lack the push/pop ecx that /Gr
# puts around the stack fill and take their arguments on the stack.
# (Recursive variables: $@ is only known inside the recipe.)
CALLCONV = $(if $(filter $(basename $(notdir $@)),$(NOGR_OBJECTS)),,-Gr)
CFLAGS   = -nologo $(CALLCONV) -MLd -W3 -Gm -ZI -Od -GZ $(DEFINES) $(INCDIRS) \
           -Fd"$(BUILD)/vc60.pdb"

# --- linker ---------------------------------------------------------------
# Library order reproduces the import directory order of the original
# (KERNEL32 USER32 GDI32 ADVAPI32 WS2_32 OpenAL32 alut WINMM OPENGL32
#  GLU32 glut32 HID SETUPAPI AVIFIL32 MSVFW32).
SYSLIBS := kernel32.lib user32.lib gdi32.lib winspool.lib comdlg32.lib \
           advapi32.lib shell32.lib ole32.lib oleaut32.lib uuid.lib \
           odbc32.lib odbccp32.lib ws2_32.lib
TPLIBS  := "$(TP)/openal/lib/OpenAL32.lib" "$(TP)/freealut/lib/alut.lib" \
           winmm.lib opengl32.lib glu32.lib "$(TP)/glut/lib/glut32.lib" \
           "$(BUILD)/hid.lib" setupapi.lib vfw32.lib
LDFLAGS := -nologo -subsystem:windows -incremental:yes -debug -machine:I386 \
           -pdb:"$(BUILD)/abh.pdb" -out:"$(BUILD)/abh.exe"

# --- sources --------------------------------------------------------------
# One entry per original object file, in original link (address) order.
include src/objects.mk
OBJS := $(patsubst %,$(BUILD)/%.obj,$(OBJECTS))

# Stub libraries: no /ZI (and so no /Gy), like a prebuilt release library,
# so the incremental linker does not route calls to them through thunks.
STUBLIB_FILES := $(patsubst %,$(BUILD)/%.lib,$(STUBLIBS))
STUBCFLAGS := -nologo -Zl -Z7 -Od -W3 $(DEFINES) -I"$(ROOT)/include"

# hid.lib is generated from hid.def (the WS2003 SP1 DDK original cannot be
# shipped). OpenAL32.lib is the original Creative OpenAL 1.1 SDK file.
GENLIBS := $(BUILD)/hid.lib

.PHONY: all clean compare

all: $(BUILD)/abh.exe $(BUILD)/reccmp-build.yml

$(BUILD):
	@if not exist "$(call win,$@)" mkdir "$(call win,$@)"

$(BUILD)/%.obj: src/%.c | $(BUILD)
	@$(CC) $(CFLAGS) -c -Fo"$@" "$<"

# Every source includes abh.h; flag changes need a clean build.
$(OBJS) $(patsubst %,$(BUILD)/lib_%.obj,$(STUBLIBS)): include/abh.h include/modres.h src/objects.mk

$(BUILD)/lib_%.obj: src/lib/%.c | $(BUILD)
	@$(CC) $(STUBCFLAGS) -c -Fo"$@" "$<"

$(BUILD)/%.lib: $(BUILD)/lib_%.obj
	@$(LIBEXE) -nologo -out:"$@" "$<"

# The dongle library came after LIBCD in the original, so stub libraries
# go last.
$(BUILD)/abh.exe: $(OBJS) $(GENLIBS) $(STUBLIB_FILES)
	$(LD) $(LDFLAGS) $(OBJS) $(SYSLIBS) $(TPLIBS) $(STUBLIB_FILES)
	@if exist "$(call win,$(BUILD)/hid.dll)" del "$(call win,$(BUILD)/hid.dll)"

# HID import library (see docs/libraries.md). LIB -def would keep the @N
# decoration in the import names; LINK -dll with an undecorated .def over
# stdcall stand-ins gives "undecorate" imports, as in the DDK hid.lib.
# The stand-in DLL is only a by-product and goes in a subdirectory: next to
# abh.exe it would be loaded instead of the system HID.DLL, by the game and
# by winmm's joystick code (joyGetPosEx then fails with JOYERR_PARMS). The
# abh.exe rule removes one left there by older builds.
$(BUILD)/hid.lib: $(TP)/ddk/lib/hid.def $(TP)/ddk/lib/hid_exports.c | $(BUILD)
	@if not exist "$(call win,$(BUILD)/hidstub)" mkdir "$(call win,$(BUILD)/hidstub)"
	@$(CC) -nologo -c -Zl -O1 -Fo"$(BUILD)/hidstub/hid_exports.obj" "$(TP)/ddk/lib/hid_exports.c"
	@$(LD) -nologo -dll -noentry -nodefaultlib -machine:I386 \
		-def:"$(TP)/ddk/lib/hid.def" -out:"$(BUILD)/hidstub/hid.dll" -implib:"$@" \
		"$(BUILD)/hidstub/hid_exports.obj"

# Tells reccmp where the recompiled binary and its PDB are.
$(BUILD)/reccmp-build.yml: | $(BUILD)
	@echo project: $(ROOT)> "$@"
	@echo targets:>> "$@"
	@echo   ABH:>> "$@"
	@echo     path: $(BUILD)/abh.exe>> "$@"
	@echo     pdb: $(BUILD)/abh.pdb>> "$@"

compare: all
	cd "$(call win,$(BUILD))" && "$(call win,$(VENV)/reccmp-reccmp.exe)" --target ABH --nolib

clean:
	@if exist "$(call win,$(BUILD))" rmdir /s /q "$(call win,$(BUILD))"