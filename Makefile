PS3DEV   ?= /usr/local/ps3dev
PSL1GHT  ?= $(PS3DEV)
PORTLIBS ?= $(PS3DEV)/portlibs/ppu
VER_NUM  := 0.1
TIMESTAMP ?= $(shell date +"%m%d-%H%M")
BUILD_ID := v$(VER_NUM) ($(TIMESTAMP))
FILE_TAG := v$(VER_NUM)_$(TIMESTAMP)
PKG_NAME := Test-Fixers_PS3_$(FILE_TAG).pkg
TITLE    := UFO TESTER & DEAD PIXEL PS3 $(BUILD_ID)
APPID    := TESTFIX01
CONTENTID:= UP0001-$(APPID)_00-0000000000000000
ICON0    := $(CURDIR)/pkg/ICON0.PNG
PKGFILES := $(CURDIR)/pkg
OUT_DIR  := $(CURDIR)/out
TARGET   := $(OUT_DIR)/Test-Fixers_PS3_$(FILE_TAG)

CXX      := $(PS3DEV)/ppu/bin/ppu-g++
CPP_SRCS := ps3/main.cpp ps3/render.cpp ps3/log.cpp
OBJS     := $(CPP_SRCS:.cpp=.o)
INCLUDES := -Ips3 -I$(PS3DEV)/ppu/include -I$(PS3DEV)/ppu/include/simdmath -I$(PORTLIBS)/include
DEFS     := -DPS3 -D__PS3__ -DNDEBUG \
            -DPKG_BUILD_STAMP='"$(BUILD_ID)"' \
            -DPKG_FILE_NAME='"$(PKG_NAME)"' \
            -DPKG_TITLE='"$(TITLE)"'
CXXFLAGS := -O2 -mcpu=cell -std=c++11 -fno-exceptions -fno-rtti -Wall $(INCLUDES) $(DEFS)
LDFLAGS  := -L$(PS3DEV)/ppu/lib -L$(PORTLIBS)/lib
LIBS     := -lrsx -lgcm_sys -lio -lsysutil -lsysmodule -lrt -llv2 -lm -lc

include $(PS3DEV)/ppu_rules

all: $(TARGET).elf

$(TARGET).elf: $(OBJS)
	@mkdir -p $(OUT_DIR)
	@$(CXX) $(LDFLAGS) $(OBJS) $(LIBS) -o $@
	@echo "ELF: $@"

pkg:
	@rm -f $(OBJS) $(TARGET).elf $(TARGET).self $(TARGET).fake.self EBOOT.BIN
	@mkdir -p backups out
	@$(MAKE) TIMESTAMP=$(TIMESTAMP) $(TARGET).pkg
	@cp -f $(TARGET).pkg backups/
	@rm -f $(TARGET).gnpdrm.pkg $(TARGET).elf $(TARGET).self $(TARGET).fake.self EBOOT.BIN
	@echo "PKG: $(TARGET).pkg"
	@python3 tools/ftp_upload.py $(TARGET).pkg

deploy: pkg

clean:
	@rm -f $(OBJS) $(OUT_DIR)/* build/*.self build/*.elf EBOOT.BIN
	@rm -rf build

.PHONY: all pkg deploy clean
