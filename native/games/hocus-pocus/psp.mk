TARGET = hocus-pocus
PSP_EBOOT_TITLE = Hocus Pocus
BUILD_PRX = 1
PSP_LARGE_MEMORY = 0
EXTRA_TARGETS = EBOOT.PBP

VPATH = src $(PORT_ROOT)
INCDIR = src $(PORT_ROOT)
OBJS = main.o audio.o campaign.o dat_archive.o demo.o level.o native_settings.o \
       pcx.o registered_executable.o save.o sprite.o ui.o psp_platform.o
CXXFLAGS = -O2 -G0 -std=gnu++20 -DSDL_MAIN_HANDLED -DHOCUS_PSP
LIBS = $(shell psp-pkg-config --static --libs SDL2_mixer) -lpspdebug -lstdc++ -lm

ifeq ($(HOCUS_FIXTURE),1)
VPATH += $(PORT_ROOT)/../../tests
OBJS = hocus_pocus_ppsspp.o psp_platform.o audio.o save.o
endif

PSPSDK := $(shell psp-config --pspsdk-path)
include $(PSPSDK)/lib/build.mak
