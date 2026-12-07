
.SUFFIXES:

ifeq ($(strip $(PSL1GHT)),)
$(error "PSL1GHT is not set")
endif

include $(PSL1GHT)/ppu_rules

TARGET := majedsport
BUILD := build
SOURCES := src
INCLUDES :=

TITLE := MajedSport PS3
APPID := MJSP00001

CXXFLAGS := -O2 -Wall -mcpu=cell $(MACHDEP)
LDFLAGS := $(MACHDEP)

LIBS := -lsysutil -lio -llv2 -lm
LIBDIRS :=

ifneq ($(BUILD),$(notdir $(CURDIR)))

export OUTPUT := $(CURDIR)/$(TARGET)
export VPATH := $(CURDIR)/$(SOURCES)
export DEPSDIR := $(CURDIR)/$(BUILD)
export BUILDDIR := $(CURDIR)/$(BUILD)

CPPFILES := $(notdir $(wildcard $(SOURCES)/*.cpp))
export OFILES := $(CPPFILES:.cpp=.o)

export INCLUDE := -I$(CURDIR)/$(BUILD)
export LIBPATHS :=

export LD := $(CXX)

.PHONY: all clean

all: $(BUILD)

$(BUILD):
	@mkdir -p $@
	@$(MAKE) --no-print-directory -C $(BUILD) -f $(CURDIR)/Makefile

clean:
	rm -rf $(BUILD) $(OUTPUT).elf $(OUTPUT).self

else

DEPENDS := $(OFILES:.o=.d)

$(OUTPUT).self: $(OUTPUT).elf
$(OUTPUT).elf: $(OFILES)

-include $(DEPENDS)

endif
