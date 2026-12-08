// SPDX-License-Identifier: GPL-2.0-only
/*
 * Link-and-compile gate module exercising all 20 KMSDK builtin modules.
 */

#include <linux/init.h>
#include <linux/module.h>

#include "apksig.h"
#include "atmm.h"
#include "credroot.h"
#include "credroot_kdp.h"
#include "execshim.h"
#include "fdwrap.h"
#include "hidedir.h"
#include "hwbreakpoint.h"
#include "kevent.h"
#include "kfile.h"
#include "mntns.h"
#include "moduleblacklist.h"
#include "pgtool.h"
#include "pkgwatch.h"
#include "seccomp.h"
#include "selinuxhide.h"
#include "selinuxid.h"
#include "sepolicy.h"
#include "sulog.h"
#include "uiddb.h"
#include "vendorcompat.h"

static int __init kmsdk_check_init(void)
{
	return 0;
}

static void __exit kmsdk_check_exit(void)
{
}

module_init(kmsdk_check_init);
module_exit(kmsdk_check_exit);

MODULE_LICENSE("GPL");
MODULE_DESCRIPTION("KMSDK all-builtins compile and link verification");
