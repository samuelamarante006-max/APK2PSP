TARGET = main
OBJS = main.o

CFLAGS = -O2 -G0 -Wall
CXXFLAGS = $(CFLAGS)
ASFLAGS = $(CFLAGS)

BUILD_PRX = 1
PSP_FW_VERSION = 660

LIBS = -lpspdebug -lpspdisplay -lpspctrl -lpspuser

EXTRA_TARGETS = EBOOT.PBP
PSP_EBOOT_TITLE = APK2PSP - Ari Test

PSPSDK=$(shell psp-config --pspsdk-path)
include $(PSPSDK)/lib/build.mak
