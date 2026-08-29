CONFIG_MODULE_SIG=n

obj-m := my_vfs.o

UNAME_R := $(shell uname -r)
KDIR_DEB := /lib/modules/$(UNAME_R)/build
# Prepared Microsoft WSL2 kernel tree (see setup-wsl-msft-kernel-src.sh)
MSFT_PREPARED := $(HOME)/wsl2-linux-msft-src

ifneq ($(wildcard wsl-kernel.path),)
    KDIR := $(shell tr -d '\r' < wsl-kernel.path | head -n1)
else ifneq ($(wildcard $(KDIR_DEB)/Makefile),)
    KDIR := $(KDIR_DEB)
else ifneq ($(wildcard $(MSFT_PREPARED)/Makefile),)
    KDIR := $(MSFT_PREPARED)
else
    KDIR := $(KDIR_DEB)
endif

PWD := $(shell pwd)

# #region agent log
ANYA_DIR := $(abspath $(dir $(lastword $(MAKEFILE_LIST))))
# #endregion agent log

default:
# #region agent log
	@python3 "$(ANYA_DIR)/agent_mk_log.py" "$(KDIR)" || true
# #endregion agent log
ifeq ($(wildcard $(KDIR)/Makefile),)
	$(error No kernel build tree found. Install linux-headers ($(UNAME_R)) \
		or run ./setup-wsl-msft-kernel-src.sh and rebuild, \
		or set KDIR manually via ./wsl-kernel.path )
endif
	@if [ -f "$(KDIR)/vmlinux.symvers" ] && [ ! -f "$(KDIR)/Module.symvers" ]; then cp -f "$(KDIR)/vmlinux.symvers" "$(KDIR)/Module.symvers"; fi
	$(MAKE) -C $(KDIR) M=$(PWD) modules

clean:
	@rm -f *.o .*.cmd .*.flags *.mod.c *.order *.mod *.ko *.symvers 
	@rm -f .*.*.cmd *~ *.*~ TODO.* .*.d
	@rm -fR .tmp* 
	@rm -rf .tmp_versions

disclean: clean
	@rm -f *.ko *.symvers