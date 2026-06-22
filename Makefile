TARGET = umd_driver_probe
BUILD_PRX = 1

USE_KERNEL_LIBC = 1
USE_KERNEL_LIBS = 1

OBJS = umd_driver_probe.o

INCDIR =
CFLAGS = -Os -G0 -Wall -fno-strict-aliasing
ASFLAGS = $(CFLAGS)

LIBDIR =
LDFLAGS =
LIBS = -lpspsystemctrl_kernel -lpspsystemctrl_user -lpspkernel

PSPSDK = $(shell psp-config --pspsdk-path)
include $(PSPSDK)/lib/build_prx.mak
