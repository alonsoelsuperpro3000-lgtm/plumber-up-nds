.SUFFIXES:

ifeq ($(strip $(DEVKITARM)),)
$(error "Please set DEVKITARM in your environment. export DEVKITARM=<path to>devkitARM")
endif

include $(DEVKITARM)/ds_rules

TARGET      := $(shell basename $(CURDIR))
BUILD       := build
SOURCES     := source
INCLUDES    := include

export OUTPUT   := $(CURDIR)/$(TARGET)
export VPATH    := $(foreach dir,$(SOURCES),$(CURDIR)/$(dir))
export DEPSDIR  := $(CURDIR)/$(BUILD)

CFILES      := $(foreach dir,$(SOURCES),$(notdir $(wildcard $(dir)/*.c)))
export OFILES   := $(CFILES:.c=.o)
export INCLUDE  := $(foreach dir,$(INCLUDES),-I$(CURDIR)/$(dir)) \
                   $(foreach dir,$(LIBDIRS),-I$(dir)/include) \
                   -I$(CURDIR)/$(BUILD)

ARCH    := -mthumb -mthumb-interwork

CFLAGS  := -g -Wall -O2 -march=armv5te -mtune=arm946e-s -fomit-frame-pointer \
           -ffast-math $(ARCH) $(INCLUDE) -DARM9

LDFLAGS = -specs=ds_arm9.specs -g $(ARCH) -mno-fpu

LIBS    := -lnds9

.PHONY: all clean

all: $(OUTPUT).nds

$(OUTPUT).nds: $(OUTPUT).arm9
	ndstool -c $@ -9 $<

$(OUTPUT).arm9: $(OFILES)
	$(CC) $(LDFLAGS) $(OFILES) $(LIBPATHS) $(LIBS) -o $(OUTPUT).elf
	$(OBJCOPY) -O binary $(OUTPUT).elf $@

%.o: %.c
	$(CC) $(CFLAGS) -c $< -o $@

clean:
	rm -rf $(BUILD) $(OUTPUT).elf $(OUTPUT).arm9 $(OUTPUT).nds *.o
