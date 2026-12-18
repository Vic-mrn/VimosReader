#---------------------------------------------------------------------------------
.SUFFIXES:
#---------------------------------------------------------------------------------

ifeq ($(strip $(DEVKITPRO)),)
$(error "Please set DEVKITPRO in your environment. export DEVKITPRO=<path to>/devkitpro")
endif

TOPDIR ?= $(CURDIR)
include $(DEVKITPRO)/libnx/switch_rules

#---------------------------------------------------------------------------------
# TARGET is the name of the output
#---------------------------------------------------------------------------------
TARGET      := VimosReader
BUILD       := build
SOURCES     := source
DATA        := data
INCLUDES    := source
ROMFS       := romfs

APP_TITLE   := Vimo's Reader
APP_AUTHOR  := Vimo
APP_VERSION := 1.1.0
APP_ICON    := $(TOPDIR)/icon.jpg

#---------------------------------------------------------------------------------
# pkg-config for Switch portlibs
#---------------------------------------------------------------------------------
PORTLIBS_DIR := $(if $(strip $(PORTLIBS)),$(PORTLIBS),$(DEVKITPRO)/portlibs/switch)
PKGCONF := $(PORTLIBS_DIR)/bin/aarch64-none-elf-pkg-config

ifeq ($(wildcard $(PKGCONF)),)
$(warning "aarch64-none-elf-pkg-config not found; falling back to pkg-config with PKG_CONFIG_LIBDIR")
PKGCONF := PKG_CONFIG_LIBDIR=$(PORTLIBS_DIR)/lib/pkgconfig pkg-config
endif

SDL_CFLAGS     := $(shell $(PKGCONF) --cflags sdl2 SDL2_image SDL2_ttf 2>/dev/null)
SDL_LIBS       := $(shell $(PKGCONF) --libs --static sdl2 SDL2_image SDL2_ttf 2>/dev/null)
ARCHIVE_CFLAGS := $(shell $(PKGCONF) --cflags libarchive 2>/dev/null)
ARCHIVE_LIBS   := $(shell $(PKGCONF) --libs --static libarchive 2>/dev/null)
MUPDF_CFLAGS   := $(shell $(PKGCONF) --cflags mupdf 2>/dev/null)
MUPDF_LIBS     := $(shell $(PKGCONF) --libs --static mupdf 2>/dev/null)

ifeq ($(strip $(MUPDF_LIBS)),)
MUPDF_LIBS := $(patsubst lib%, -l%, $(basename $(notdir $(wildcard $(PORTLIBS_DIR)/lib/libmupdf*.a))))
MUPDF_LIBS += -lharfbuzz -lfreetype -lopenjp2 -ljbig2dec -ljpeg -lpng -lmujs -lgumbo -lz -lbz2 -lpng16
# Filter only libraries that actually exist in portlibs to avoid missing-lib link failures
EXISTING_PORTLIBS := $(wildcard $(PORTLIBS_DIR)/lib/lib*.a)
MUPDF_LIBS := $(foreach l,$(MUPDF_LIBS),$(if $(filter $(PORTLIBS_DIR)/lib/lib$(patsubst -l%,%,$(l)).a,$(EXISTING_PORTLIBS)),$(l),))
endif

ifeq ($(strip $(SDL_LIBS)),)
SDL_LIBS := -lSDL2_ttf -lSDL2_image -lSDL2 -lfreetype -lpng -ljpeg -lwebp -lwebpdemux -lEGL -lglapi -ldrm_nouveau -lz
endif

ifeq ($(strip $(ARCHIVE_LIBS)),)
ARCHIVE_LIBS := -larchive -lz -lbz2 -llzma -lzstd -lnettle -lexpat
endif

#---------------------------------------------------------------------------------
# options for code generation
#---------------------------------------------------------------------------------
ARCH := -march=armv8-a+crc+crypto -mtune=cortex-a57 -mtp=soft -fPIE

CFLAGS   := -g -Wall -O2 -ffunction-sections \
            $(ARCH) $(DEFINES) \
            -I$(PORTLIBS_DIR)/include \
            $(SDL_CFLAGS) $(ARCHIVE_CFLAGS) $(MUPDF_CFLAGS) \
            -D__SWITCH__

CXXFLAGS := $(CFLAGS) -fno-rtti -fno-exceptions -std=gnu++17

ASFLAGS  := -g $(ARCH)
LDFLAGS   = -specs=$(DEVKITPRO)/libnx/switch.specs -g $(ARCH) -Wl,-Map,$(notdir $*.map)

LIBS     := -Wl,--start-group \
            $(SDL_LIBS) \
            $(ARCHIVE_LIBS) \
            $(MUPDF_LIBS) \
            -lstdc++ -lm \
            -Wl,--end-group \
            -lnx

#---------------------------------------------------------------------------------
# list of directories containing libraries
#---------------------------------------------------------------------------------
LIBDIRS := $(PORTLIBS) $(LIBNX)

#---------------------------------------------------------------------------------
# no real need to edit anything past this point unless you need to add additional
# rules for different file extensions
#---------------------------------------------------------------------------------
ifneq ($(BUILD),$(notdir $(CURDIR)))

export OUTPUT   := $(CURDIR)/$(TARGET)
export TOPDIR   := $(CURDIR)

export VPATH    := $(foreach dir,$(SOURCES),$(CURDIR)/$(dir)) \
                   $(foreach dir,$(DATA),$(CURDIR)/$(dir))

export DEPSDIR  := $(CURDIR)/$(BUILD)

CFILES      := $(foreach dir,$(SOURCES),$(notdir $(wildcard $(dir)/*.c)))
CPPFILES    := $(foreach dir,$(SOURCES),$(notdir $(wildcard $(dir)/*.cpp)))
SFILES      := $(foreach dir,$(SOURCES),$(notdir $(wildcard $(dir)/*.s)))
BINFILES    := $(foreach dir,$(DATA),$(notdir $(wildcard $(dir)/*.*)))

ifeq ($(strip $(CPPFILES)),)
	export LD := $(CC)
else
	export LD := $(CXX)
endif

export OFILES_BIN := $(addsuffix .o,$(BINFILES))
export OFILES_SRC := $(CPPFILES:.cpp=.o) $(CFILES:.c=.o) $(SFILES:.s=.o)
export OFILES     := $(OFILES_BIN) $(OFILES_SRC)
export HFILES_BIN := $(addsuffix .h,$(subst .,_,$(BINFILES)))

export INCLUDE := $(foreach dir,$(INCLUDES),-I$(CURDIR)/$(dir)) \
                  $(foreach dir,$(LIBDIRS),-I$(dir)/include) \
                  -I$(CURDIR)/$(BUILD)

export LIBPATHS := $(foreach dir,$(LIBDIRS),-L$(dir)/lib)

export BUILD_EXEFS_SRC := $(TOPDIR)/$(EXEFS_SRC)

ifeq ($(strip $(APP_ICON)),)
	icons := $(wildcard *.jpg)
	ifneq (,$(findstring $(TARGET).jpg,$(icons)))
		export APP_ICON := $(TOPDIR)/$(TARGET).jpg
	else
		ifneq (,$(findstring icon.jpg,$(icons)))
			export APP_ICON := $(TOPDIR)/icon.jpg
		endif
	endif
else
	export APP_ICON := $(APP_ICON)
endif

ifeq ($(strip $(NO_ICON)),)
	export NROFLAGS += --icon=$(APP_ICON)
endif

ifeq ($(strip $(NO_NACP)),)
	export NROFLAGS += --nacp=$(CURDIR)/$(TARGET).nacp
endif

ifneq ($(strip $(ROMFS)),)
	export NROFLAGS += --romfsdir=$(CURDIR)/$(ROMFS)
endif

.PHONY: $(BUILD) clean all

all: $(APP_ICON) $(BUILD)

$(APP_ICON):
	@if command -v python3 >/dev/null 2>&1; then \
		python3 $(TOPDIR)/scripts/make_icon.py; \
	else \
		echo "Error: icon.jpg missing and python3 not found. Place a baseline 256x256 icon.jpg in project root."; \
		exit 1; \
	fi

$(BUILD):
	@[ -d $@ ] || mkdir -p $@
	@$(MAKE) --no-print-directory -C $(BUILD) -f $(CURDIR)/Makefile

clean:
	@echo clean ...
	@rm -fr $(BUILD) $(TARGET).nro $(TARGET).nacp $(TARGET).elf

else

.PHONY: all

DEPENDS := $(OFILES:.o=.d)

all: $(OUTPUT).nro

ifeq ($(strip $(NO_NACP)),)
$(OUTPUT).nro: $(OUTPUT).elf $(OUTPUT).nacp
else
$(OUTPUT).nro: $(OUTPUT).elf
endif

$(OUTPUT).elf: $(OFILES)

$(OFILES_SRC): $(HFILES_BIN)

-include $(DEPENDS)

endif
