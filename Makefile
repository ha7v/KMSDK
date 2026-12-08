obj-m := vc_selftest.o kmsdk_builtins_check.o

KDIR := $(KDIR)
MDIR := $(realpath $(dir $(abspath $(lastword $(MAKEFILE_LIST)))))
ODIR := $(MDIR)/out/$(if $(VER),$(VER),default)

KALLRECON_OBJS := deps/KallRecon/lib/core.o deps/KallRecon/lib/access.o \
	deps/KallRecon/lib/discover.o deps/KallRecon/lib/symbol.o \
	deps/KallRecon/lib/slide.o deps/KallRecon/lib/fastboot.o \
	deps/KallRecon/lib/hint.o deps/KallRecon/lib/variant.o \
	deps/KallRecon/lib/anchor.o

HOOKERN_OBJS := deps/HooKern/lib/hk.o deps/HooKern/lib/hk_ksym.o \
	deps/HooKern/lib/hk_patch.o deps/HooKern/lib/hk_flush.o \
	deps/HooKern/lib/hk_ptr.o deps/HooKern/lib/hk_slot.o \
	deps/HooKern/lib/hk_inline.o deps/HooKern/lib/hk_inline_stub.o \
	deps/HooKern/lib/hk_kprobe.o deps/HooKern/lib/hk_redir.o \
	deps/HooKern/lib/hk_kretprobe.o deps/HooKern/lib/hk_inspect.o \
	deps/HooKern/lib/hk_hook.o deps/HooKern/lib/hk_sighook.o \
	deps/HooKern/lib/hk_signal.o deps/HooKern/lib/hk_cfi.o \
	deps/HooKern/lib/hk_binder.o deps/HooKern/lib/hk_lsm.o \
	deps/HooKern/lib/hk_xref.o

TYPEINFO_OBJS := deps/Type_info/lib/port.o deps/Type_info/lib/btf.o \
	deps/Type_info/lib/query.o deps/Type_info/lib/reg.o \
	deps/Type_info/lib/lib.o deps/Type_info/lib/anchor.o \
	deps/Type_info/lib/dwarf.o deps/Type_info/lib/slide.o

KERNCALL_OBJS := deps/KernCall/lib/sc.o deps/KernCall/lib/sc_slide.o \
	deps/KernCall/lib/sc_sock.o

BUILTIN_OBJS := \
	builtin/apksig/lib/apksig.o \
	builtin/atmm/lib/atmm.o \
	builtin/credroot/lib/credroot.o \
	builtin/credroot/lib/credroot_kdp.o \
	builtin/execshim/lib/execshim.o \
	builtin/fdwrap/lib/fdwrap.o \
	builtin/hidedir/lib/hidedir.o \
	builtin/hwbreakpoint/lib/hwbreakpoint.o \
	builtin/kevent/lib/kevent.o \
	builtin/kfile/lib/kfile.o \
	builtin/mntns/lib/mntns.o \
	builtin/moduleblacklist/lib/moduleblacklist.o \
	builtin/pgtool/lib/pgtool.o \
	builtin/pkgwatch/lib/pkgwatch.o \
	builtin/seccomp/lib/seccomp.o \
	builtin/selinuxhide/lib/selinuxhide.o \
	builtin/selinuxid/lib/selinuxid.o \
	builtin/sepolicy/lib/sepolicy.o \
	builtin/sulog/lib/sulog.o \
	builtin/uiddb/lib/uiddb.o \
	builtin/vendorcompat/lib/vendorcompat.o

vc_selftest-y := ci_vc_selftest.o \
	builtin/vendorcompat/lib/vendorcompat.o \
	$(HOOKERN_OBJS) \
	$(KALLRECON_OBJS)

kmsdk_builtins_check-y := ci_builtins_check.o \
	$(BUILTIN_OBJS) \
	$(HOOKERN_OBJS) \
	$(TYPEINFO_OBJS) \
	$(KERNCALL_OBJS) \
	$(KALLRECON_OBJS)

ccflags-y += -std=gnu11
ccflags-y += -Wno-declaration-after-statement
ccflags-y += -Wno-unused-variable
ccflags-y += -Wno-unused-function
ccflags-y += -Wno-strict-prototypes
ccflags-y += -DCONFIG_HK_LSM -DCONFIG_KERNSC_TP -DCONFIG_KERNSC_DISCOVER -DCONFIG_KERNSC_PATCH -DCONFIG_KERNSC_REDIR -DCONFIG_KERNSC_SOCK
ccflags-y += -I$(src)/deps/KallRecon/lib
ccflags-y += -I$(src)/deps/HooKern/lib
ccflags-y += -I$(src)/deps/Type_info/lib
ccflags-y += -I$(src)/deps/KernCall/lib
ccflags-y += $(addprefix -I$(src)/builtin/,$(addsuffix /lib,apksig atmm credroot execshim fdwrap hidedir hwbreakpoint kevent kfile mntns moduleblacklist pgtool pkgwatch seccomp selinuxhide selinuxid sepolicy sulog uiddb vendorcompat))

# Enforce zero-warning gate on all KMSDK builtins and selftest
$(foreach o,$(BUILTIN_OBJS) ci_vc_selftest.o ci_builtins_check.o,$(eval CFLAGS_$(o) += -Werror -Wunused-variable -Wunused-function))

.PHONY: all clean
all:
	@mkdir -p $(sort $(dir $(addprefix $(ODIR)/,$(vc_selftest-y) $(kmsdk_builtins_check-y))))
	make -C $(KDIR) M=$(ODIR) src=$(MDIR) srcroot=$(MDIR) modules

clean:
	make -C $(KDIR) M=$(ODIR) src=$(MDIR) srcroot=$(MDIR) clean

$(obj)/%.o: $(src)/%.c $(recordmcount_source) FORCE
	$(call if_changed_rule,cc_o_c)
	$(call cmd,force_checksrc)

$(obj)/%.o: $(src)/%.S FORCE
	$(call if_changed_rule,as_o_S)
