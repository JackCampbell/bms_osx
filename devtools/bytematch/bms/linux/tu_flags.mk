# Per-TU compiler flags, read after the project makefile by build_in_image.sh (BMS_MAK = makefile name).
# GCC_ExtraCompilerFlags is set on the make command line, so the target-specific appends need `override`.

ifeq ($(BMS_NONPIC),1)
ifneq ($(SO_File),)
LIBFILES := $(patsubst %.a,%_nopic.a,$(LIBFILES))
$(SO_File): $(filter %.a,$(LIBFILES))
endif
endif

# VPC sorts CPPFILES by path. Restore the game server's project order at
# link time, including the allocator from source_dll_base after public/.
ifeq ($(BMS_MAK),server_linux32_bms.mak)
ifneq ($(BMS_NONPIC),1)
BMS_SERVER_FILES := $(shell awk '$$1 == "$$File" {gsub(/"/, "", $$2); print $$2}' server_bms.vpc)
BMS_SERVER_NAMES := $(notdir $(subst \,/,$(BMS_SERVER_FILES)))
BMS_SERVER_OBJS := $(addprefix $(OBJ_DIR)/,\
    $(patsubst studio.o,studio.o memoverride.o,$(BMS_SERVER_NAMES:.cpp=.o)))
ifneq ($(sort $(OBJS)),$(sort $(BMS_SERVER_OBJS)))
$(error server_bms.vpc and $(BMS_MAK) disagree on server objects)
endif
BMS_SERVER_COUNT := $(words $(sort $(OBJS)))
ifneq ($(words $(OBJS)) $(words $(BMS_SERVER_OBJS)),$(BMS_SERVER_COUNT) $(BMS_SERVER_COUNT))
$(error duplicate server object in server_bms.vpc or $(BMS_MAK))
endif
OBJS := $(BMS_SERVER_OBJS)
$(SO_File): server_bms.vpc /tu_flags.mk
endif
endif

# GCC 4.8 predates SOURCE_DATE_EPOCH. Use the source timestamp for the
# engine and client build strings, and for Qt's embedded shader mtimes.
ifneq ($(SOURCE_DATE_EPOCH),)
ifneq ($(filter engine_linux32.mak engine_linux32_srv.mak,$(BMS_MAK)),)
BMS_CLOCK_OBJECT := $(OBJ_DIR)/sys_dll2.o
else ifeq ($(BMS_MAK),client_linux32_bms.mak)
BMS_CLOCK_OBJECT := $(OBJ_DIR)/init_0292_bms_show_build_info.o
endif
ifdef BMS_CLOCK_OBJECT
BMS_DATE := $(shell LC_ALL=C date -u -d "@$$SOURCE_DATE_EPOCH" '+%b %e %Y')
BMS_TIME := $(shell LC_ALL=C date -u -d "@$$SOURCE_DATE_EPOCH" '+%T')
$(BMS_CLOCK_OBJECT): override GCC_ExtraCompilerFlags += -Wno-builtin-macro-redefined '-D__DATE__="$(BMS_DATE)"' '-D__TIME__="$(BMS_TIME)"'
$(BMS_CLOCK_OBJECT): $(OBJ_DIR)/.source-date-epoch
else ifeq ($(BMS_MAK),BlackMesaUI_linux32.mak)
$(OBJ_DIR)/qrc_BlackMesaUI.cpp: $(OBJ_DIR)/.source-date-epoch
endif
endif

# Keep the workshop availability check separate from the logon check.
ifneq ($(filter engine_linux32.mak engine_linux32_srv.mak,$(BMS_MAK)),)
$(OBJ_DIR)/sv_steamauth.o: override GCC_ExtraCompilerFlags += -DBMS_SCOUT_WORKSHOP
$(OBJ_DIR)/sv_steamauth.o: /tu_flags.mk
endif

# Only bsppack pulls the codec wrapper from this archive. It calls libc
# malloc/free directly and has no opportunistic compressor.
ifeq ($(BMS_MAK),lzma_linux32.mak)
$(OBJ_DIR)/lzma.o: override GCC_ExtraCompilerFlags += -DBMS_LINUX_LZMA
endif

# Scout archives the local constraint system before the individual constraints.
ifneq ($(filter havana_constraints_linux32.mak havana_constraints_linux32_srv.mak,$(BMS_MAK)),)
BMS_LOCAL_CONSTRAINT := $(filter %/local_constraint_system.o,$(OBJS))
OBJS := $(BMS_LOCAL_CONSTRAINT) $(filter-out $(BMS_LOCAL_CONSTRAINT),$(OBJS))
$(LIB_File): /tu_flags.mk
endif

# Only the pragma implementation units need to suppress out-of-line copies.
ifneq ($(filter ivp_physics_linux32.mak ivp_physics_linux32_srv.mak,$(BMS_MAK)),)
BMS_IVP_IMPL := ivp_actuator.o ivp_physic_private.o ivu_linear.o
$(addprefix $(OBJ_DIR)/,$(BMS_IVP_IMPL)): override GCC_ExtraCompilerFlags += -DBMS_SCOUT_IVP_IMPL
endif

# Inline CrossProduct and simplexvert_t assignment in the tetrahedron solver.
ifneq ($(filter vphysics_linux32.mak vphysics_linux32_srv.mak,$(BMS_MAK)),)
$(OBJ_DIR)/trace.o: override GCC_ExtraCompilerFlags += --param inline-unit-growth=31
# Keep the pair hash removal logic together without changing AddObjectPair.
$(OBJ_DIR)/physics_environment.o: override GCC_ExtraCompilerFlags += --param early-inlining-insns=10
endif

ifeq ($(BMS_MAK),stdshader_dx9_linux32.mak)
BMS_POST_SHADERS := bms_flare bms_flare_modulate bms_flare_threshold bms_postprocess bms_scanlines
$(addprefix $(OBJ_DIR)/,$(addsuffix .o,$(BMS_POST_SHADERS))): override GCC_ExtraCompilerFlags += -DBMS_SCOUT_EARLY_SHADER_ACCESSORS
$(OBJ_DIR)/gblight.o $(OBJ_DIR)/gbxog.o: override GCC_ExtraCompilerFlags += -DBMS_SCOUT_EARLY_SHADER_NAME
endif

# Keep the vertex builder and render context cleanup calls in the texture upload path.
ifneq ($(filter materialsystem_linux32.mak materialsystem_linux32_srv.mak,$(BMS_MAK)),)
$(OBJ_DIR)/texturemanager.o: override GCC_ExtraCompilerFlags += --param max-inline-insns-auto=35
$(OBJ_DIR)/texturemanager.o: /tu_flags.mk
endif

# GCC 4.8 inlines the binary block cleanup and insertion in the DMX element
# methods. Keep the string insertion and the binary array reader's GetType
# call out of line. Only the shared PIC archive uses these limits.
ifeq ($(BMS_MAK),dmxloader_linux32.mak)
ifneq ($(BMS_NONPIC),1)
$(OBJ_DIR)/dmxattribute.o: override GCC_ExtraCompilerFlags += \
    --param large-function-insns=215 --param large-function-growth=125 \
    --param max-inline-insns-single=150 --param max-inline-insns-auto=36 \
    --param large-unit-insns=10060
$(OBJ_DIR)/dmxattribute.o: /tu_flags.mk
endif
endif

# Match the VVD, IK and MDL file swappers in both Scout datacache variants.
ifneq ($(filter datacache_linux32.mak datacache_linux32_srv.mak,$(BMS_MAK)),)
$(OBJ_DIR)/studiobyteswap.o: override GCC_ExtraCompilerFlags += --param max-inline-insns-single=200 -DBMS_SCOUT_MDL_COUNTS
$(OBJ_DIR)/mdlcache.o: override GCC_ExtraCompilerFlags += -DBMS_SCOUT_MDL_TIERS
$(OBJ_DIR)/studiobyteswap.o $(OBJ_DIR)/mdlcache.o: /tu_flags.mk
endif

# The i386 client engine embeds TLS-enabled curl. Keep this private to the
# comparison build. The dedicated engine and game use different link inputs.
ifeq ($(BMS_MAK):$(BMS_ENGINE_HTTP),engine_linux32.mak:1)
BMS_HTTP_DIR := ../lib/common/linux32/http
SystemLibraries := $(filter-out -lcurl-gnutls,$(SystemLibraries))
BMS_CURL := $(BMS_HTTP_DIR)/libcurlssl.a $(BMS_HTTP_DIR)/libssl.a
LIBFILES := $(subst ../lib/public/linux32/libz.a,$(BMS_CURL) ../lib/public/linux32/libz.a,$(LIBFILES))
LIBFILES := $(patsubst %/libcrypto.a,$(BMS_HTTP_DIR)/libcrypto.a,$(LIBFILES))
$(SO_File): $(filter $(BMS_HTTP_DIR)/%,$(LIBFILES))
endif
