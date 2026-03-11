TARGET = bagrr
OBJS = main.o \
       src/engine/gu.o \
       src/engine/font.o \
       src/engine/input.o \
       src/engine/math_utils.o \
       src/engine/tilemap.o \
       src/engine/sprite.o \
       src/game/menu.o \
       src/game/ssl.o \
       src/game/level.o \
       src/game/playground.o

CFLAGS   = -O2 -G0 -Wall -Isrc
CXXFLAGS = $(CFLAGS) -fno-exceptions -fno-rtti
ASFLAGS  = $(CFLAGS)

LIBS = -lpspgu -lm

BUILD_PRX         = 1
PSP_FW_VERSION    = 500
EXTRA_TARGETS     = EBOOT.PBP
PSP_EBOOT_TITLE   = BAGRR
PSP_EBOOT_ICON    = ICON0.PNG
PSP_EBOOT_PIC1    = PIC1.PNG

PSPSDK=$(shell psp-config --pspsdk-path)
include $(PSPSDK)/lib/build.mak
