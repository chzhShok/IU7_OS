obj-m += my_module.o
ccflags-y += -std=gnu18 -Wall

CURRENT ?= $(shell uname -r)
MODULES_BUILD := /lib/modules/$(CURRENT)/build
ifneq ($(wildcard $(MODULES_BUILD)),)
KDIR ?= $(MODULES_BUILD)
else
ifneq ($(wildcard wsl-kernel.path),)
KDIR ?= $(shell tr -d '\015' < wsl-kernel.path)
else
KDIR ?= $(MODULES_BUILD)
endif
endif
PWD ?= $(shell pwd)

all:
	$(MAKE) -C $(KDIR) M=$(PWD) modules

load:
	sudo insmod $(PWD)/my_module.ko
	dmesg | tail -n 40

unload:
	sudo rmmod my_module
	dmesg | tail -n 20

clean:
	@rm -f *.o .*.cmd .*.flags *.mod.c *.order
	@rm -f .*.*.cmd *~ *.*~ TODO.*
	@rm -fR .tmp*
	@rm -rf .tmp_versions

disclean: clean
	@rm -f *.ko *.symvers
