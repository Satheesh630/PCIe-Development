obj-m += main.o

main-y := src/main.o src/src.o src/pci.o src/register.o src/dma.o src/admin_queue.o src/doorbell.o src/admin_commands.o
KDIR ?= /lib/modules/$(shell uname -r)/build

all:
	$(MAKE) -C $(KDIR) M=$(PWD) modules

clean:
	$(MAKE) -C $(KDIR) M=$(PWD) clean
