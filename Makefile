.SUFFIXES:

ifeq ($(strip $(PSL1GHT)),)
$(error "Please set PSL1GHT in your environment")
endif

include $(PSL1GHT)/ppu_rules

TARGET := majedsport
BUILD := build
SOURCES := src
DATA :=
INCLUDES :=

TITLE := MajedSport PS3 Runtime Test
APPID := MJSP00001
CONTENTID := UP0001-$(APPID)_00-0000000000000000

CFLAGS = -O2 -Wall -mcpu=cell $(MACHDEP) $(INCLUDE)
CXXFLAGS = $(CFLAGS)
LDFLAGS = $(MACHDEP)

LIBS := -lrsx -lgcm_sys -lio -lsysutil -lrt -llv2 -lm
LIBDIRS :=

ifneq ($(strip $(BUILD)),$(notdir $(CURDIR)))

export OUTPUT := $(CURDIR)/$(TARGET)
export VPATH := $(CURDIR)/$(SOURCES)
export DEPSDIR := $(CURDIR)/$(BUILD)
export BUILDDIR := $(CURDIR)/$(BUILD)

CPPFILES := $(notdir $(wildcard $(SOURCES)/*.cpp))
CFILES := $(notdir $(wildcard $(SOURCES)/*.c))

ifeq ($(strip $(CPPFILES)),)
export LD := $(CC)
else
export LD := $(CXX)
endif

export OFILES := $(CPPFILES:.cpp=.o) $(CFILES:.c=.o)
export INCLUDE := $(LIBPSL1GHT_INC) -I$(CURDIR)/$(BUILD)
export LIBPATHS := $(LIBPSL1GHT_LIB)

.PHONY: all clean

all: $(BUILD)

$(BUILD):
	@mkdir -p $@
	@$(MAKE) --no-print-directory -C $@ -f $(CURDIR)/Makefile $(OUTPUT).pkg

clean:
	rm -rf $(BUILD) $(OUTPUT).elf $(OUTPUT).self \
		$(OUTPUT).fake.self $(OUTPUT).pkg $(OUTPUT).gnpdrm.pkg

else

DEPENDS := $(OFILES:.o=.d)

$(OUTPUT).pkg: $(OUTPUT).self

$(OUTPUT).self: $(OUTPUT).elf

$(OUTPUT).elf: $(OFILES)

-include $(DEPENDS)

endif
