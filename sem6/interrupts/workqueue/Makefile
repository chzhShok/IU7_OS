ifneq ($(KERNELRELEASE),)
	obj-m := my_workqueue.o
else
	CURRENT := $(shell uname -r)
	KDIR := /lib/modules/$(CURRENT)/build
	PWD := $(shell pwd)

default:
	$(MAKE) -C $(KDIR) M=$(PWD) modules

clean:
	@rm -f *.o .*.cmd .*.flags *.mod.c *.order
	@rm -f .*.*.cmd *~ *.*~
	@rm -fR .tmp*
	@rm -rf .tmp_versions

distclean: clean
	@rm -f *.ko *.symvers *.mod
endif
