obj-m += main.o

main-y := src/main.o src/src.o src/pci.o src/register.o src/controller.o src/dma.o

KDIR ?= /lib/modules/$(shell uname -r)/build

all:
	$(MAKE) -C $(KDIR) M=$(PWD) modules

clean:
	$(MAKE) -C $(KDIR) M=$(PWD) clean
