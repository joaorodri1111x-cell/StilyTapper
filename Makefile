ifeq ($(strip $(DEVKITARM)),)
$(error "Please set DEVKITARM in your environment. export DEVKITARM=<path to>/devkitARM")
endif

TOPDIR ?= $(CURDIR)
include $(DEVKITARM)/3ds_rules

TARGET   := StilyTapper
BUILD    := build
SOURCES  := source
ROMFS    := romfs

APP_TITLE       := StilyTapper
APP_DESCRIPTION := Tap the circles
APP_AUTHOR      := Rodri
BANNERTOOL      ?= bannertool
MAKEROM         ?= makerom
CIA_BUILD       := build-cia

ARCH     := -march=armv6k -mtune=mpcore -mfloat-abi=hard -mtp=soft

CFLAGS   := -g -Wall -O2 -mword-relocations -ffunction-sections \
            $(ARCH) $(INCLUDE) -D__3DS__ \
            -DAPP_VERSION=\"$(shell cat $(TOPDIR)/VERSION)\"
ASFLAGS  := -g $(ARCH)
LDFLAGS   = -specs=3dsx.specs -g $(ARCH) -Wl,-Map,$(notdir $*.map)

LIBS     := -lcurl -lmbedtls -lmbedx509 -lmbedcrypto -lz -lcitro2d -lcitro3d -lctru -lm
LIBDIRS  := $(PORTLIBS) $(CTRULIB)

ifneq ($(BUILD),$(notdir $(CURDIR)))

export OUTPUT  := $(CURDIR)/$(TARGET)
export TOPDIR  := $(CURDIR)
export VPATH   := $(foreach dir,$(SOURCES),$(CURDIR)/$(dir))
export DEPSDIR := $(CURDIR)/$(BUILD)

CFILES := $(foreach dir,$(SOURCES),$(notdir $(wildcard $(dir)/*.c)))

export LD       := $(CC)
export OFILES   := $(CFILES:.c=.o)
export INCLUDE  := $(foreach dir,$(LIBDIRS),-I$(dir)/include) -I$(CURDIR)/$(BUILD)
export LIBPATHS := $(foreach dir,$(LIBDIRS),-L$(dir)/lib)
export _3DSXFLAGS += --romfs=$(CURDIR)/$(ROMFS)
export APP_ICON := $(CURDIR)/cia/icon.png
export _3DSXFLAGS += --smdh=$(CURDIR)/$(TARGET).smdh

.PHONY: all cia clean

all: $(BUILD)
	@$(MAKE) --no-print-directory -C $(BUILD) -f $(CURDIR)/Makefile

cia: $(TARGET).cia

$(BUILD):
	@mkdir -p $@

clean:
	@echo clean ...
	@rm -rf $(BUILD) $(CIA_BUILD) $(TARGET).3dsx $(TARGET).elf $(TARGET).smdh $(TARGET).cia

$(CIA_BUILD):
	@mkdir -p $@

$(CIA_BUILD)/banner.bnr: cia/banner.png cia/silent.wav | $(CIA_BUILD)
	# bannertool embeds the banner artwork in its CGFX 3D scene.
	$(BANNERTOOL) makebanner -i cia/banner.png -a cia/silent.wav -o $@

$(CIA_BUILD)/icon.icn: cia/icon.png | $(CIA_BUILD)
	$(BANNERTOOL) makesmdh -s "$(APP_TITLE)" -l "$(APP_DESCRIPTION)" \
		-p "$(APP_AUTHOR)" -i cia/icon.png -o $@

$(TARGET).cia: all $(CIA_BUILD)/banner.bnr $(CIA_BUILD)/icon.icn cia/app.rsf VERSION
	$(MAKEROM) -f cia -o $@ -elf $(TARGET).elf -rsf cia/app.rsf \
		-icon $(CIA_BUILD)/icon.icn -banner $(CIA_BUILD)/banner.bnr \
		-exefslogo -target t \
		-major $$(cut -d. -f1 VERSION) -minor $$(cut -d. -f2 VERSION) \
		-micro $$(cut -d. -f3 VERSION)

else

DEPENDS := $(OFILES:.o=.d)

$(OUTPUT).3dsx: $(OUTPUT).elf $(OUTPUT).smdh
$(OUTPUT).elf: $(OFILES)

-include $(DEPENDS)

endif
