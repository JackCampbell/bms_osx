# Per-TU compiler flags, read after the project makefile by build_in_image.sh (BMS_MAK = makefile name).
# GCC_ExtraCompilerFlags is set on the make command line, so the target-specific appends need `override`.

ifeq ($(BMS_NONPIC),1)
ifneq ($(SO_File),)
LIBFILES := $(patsubst %.a,%_nopic.a,$(LIBFILES))
$(SO_File): $(filter %.a,$(LIBFILES))
endif
endif

# Retail's __DATE__/__TIME__ literals (bms-headers-r2 session 9).
BMS_RETAIL_DATE = -Wno-builtin-macro-redefined '-D__DATE__="Nov 16 2026"'

ifeq ($(BMS_MAK),engine_linux32.mak)
$(OBJ_DIR)/sys_dll2.o: override GCC_ExtraCompilerFlags += $(BMS_RETAIL_DATE) '-D__TIME__="20:40:29"'
endif
ifeq ($(BMS_MAK),engine_linux32_srv.mak)
$(OBJ_DIR)/sys_dll2.o: override GCC_ExtraCompilerFlags += $(BMS_RETAIL_DATE) '-D__TIME__="20:53:57"'
endif
ifeq ($(BMS_MAK),client_linux32_bms.mak)
$(OBJ_DIR)/init_0292_bms_show_build_info.o: override GCC_ExtraCompilerFlags += $(BMS_RETAIL_DATE) '-D__TIME__="20:39:44"'
endif

# Only bsppack pulls the codec wrapper from this archive. It calls libc
# malloc/free directly and has no opportunistic compressor.
ifeq ($(BMS_MAK),lzma_linux32.mak)
$(OBJ_DIR)/lzma.o: override GCC_ExtraCompilerFlags += -DBMS_LINUX_LZMA
endif
