// SPDX-License-Identifier: GPL-2.0-only
/*
 * Standalone EL2 selftest module for KMSDK builtin/vendorcompat.
 */

#include <linux/atomic.h>
#include <linux/errno.h>
#include <linux/init.h>
#include <linux/irqflags.h>
#include <linux/kernel.h>
#include <linux/module.h>
#include <linux/printk.h>
#include <linux/sort.h>
#include <linux/string.h>
#include <linux/types.h>

#include "core.h"
#include "hk.h"
#include "hk_redir.h"
#include "vendorcompat.h"

static bool g_inject_hex;
static int g_dummy_data = 1234;
static atomic_t g_at_cmp_hits = ATOMIC_INIT(0);

static noinline int vc_at_tgt0(int x)
{
	barrier();
	return x * 2;
}

static noinline int vc_at_tgt1(int x)
{
	barrier();
	return x * 3;
}

static noinline __nocfi int vc_at_repl0(int x)
{
	return x * 2 + 100;
}

static noinline __nocfi int vc_at_repl1(int x)
{
	return x * 3 + 200;
}

static noinline int vc_at_cmp(const void *a, const void *b)
{
	int va = *(const int *)a;
	int vb = *(const int *)b;

	barrier();
	return (va > vb) - (va < vb);
}

static noinline __nocfi int vc_at_cmp_repl(const void *a, const void *b)
{
	int va = *(const int *)a;
	int vb = *(const int *)b;

	atomic_inc(&g_at_cmp_hits);
	return (vb > va) - (vb < va);
}

static __nocfi int vc_repl_hex_to_bin(char ch)
{
	struct hk_redir *r = vc_handle("hex_to_bin");
	int (*orig)(char);
	int ret;

	if (!r || !r->orig)
		return -1;
	orig = (int (*)(char))r->orig;
	ret = orig(ch);
	if (r->how == HK_REDIR_KPROBE)
		hk_redir_leave(r);
	if (READ_ONCE(g_inject_hex))
		return ret + 1000;
	return ret;
}

static __nocfi char *vc_repl_bin2hex(char *dst, const void *src, size_t count)
{
	struct hk_redir *r = vc_handle("bin2hex");
	char *(*orig)(char *, const void *, size_t);
	char *ret;

	if (!r || !r->orig)
		return dst;
	orig = (char *(*)(char *, const void *, size_t))r->orig;
	ret = orig(dst, src, count);
	if (r->how == HK_REDIR_KPROBE)
		hk_redir_leave(r);
	return ret;
}

static __nocfi int vc_repl_hex2bin(u8 *dst, const char *src, size_t count)
{
	struct hk_redir *r = vc_handle("hex2bin");
	int (*orig)(u8 *, const char *, size_t);
	int ret;

	if (!r || !r->orig)
		return -EINVAL;
	orig = (int (*)(u8 *, const char *, size_t))r->orig;
	ret = orig(dst, src, count);
	if (r->how == HK_REDIR_KPROBE)
		hk_redir_leave(r);
	return ret;
}

static __nocfi unsigned long vc_repl_simple_strtoul(const char *cp, char **endp,
						    unsigned int base)
{
	struct hk_redir *r = vc_handle("simple_strtoul");
	unsigned long (*orig)(const char *, char **, unsigned int);
	unsigned long ret;

	if (!r || !r->orig)
		return 0;
	orig = (unsigned long (*)(const char *, char **, unsigned int))r->orig;
	ret = orig(cp, endp, base);
	if (r->how == HK_REDIR_KPROBE)
		hk_redir_leave(r);
	return ret;
}

static __nocfi long vc_repl_simple_strtol(const char *cp, char **endp,
					  unsigned int base)
{
	struct hk_redir *r = vc_handle("simple_strtol");
	long (*orig)(const char *, char **, unsigned int);
	long ret;

	if (!r || !r->orig)
		return 0;
	orig = (long (*)(const char *, char **, unsigned int))r->orig;
	ret = orig(cp, endp, base);
	if (r->how == HK_REDIR_KPROBE)
		hk_redir_leave(r);
	return ret;
}

static __nocfi unsigned long long vc_repl_simple_strtoull(const char *cp,
							  char **endp,
							  unsigned int base)
{
	struct hk_redir *r = vc_handle("simple_strtoull");
	unsigned long long (*orig)(const char *, char **, unsigned int);
	unsigned long long ret;

	if (!r || !r->orig)
		return 0;
	orig = (unsigned long long (*)(const char *, char **, unsigned int))
		r->orig;
	ret = orig(cp, endp, base);
	if (r->how == HK_REDIR_KPROBE)
		hk_redir_leave(r);
	return ret;
}

static __nocfi long long vc_repl_simple_strtoll(const char *cp, char **endp,
						unsigned int base)
{
	struct hk_redir *r = vc_handle("simple_strtoll");
	long long (*orig)(const char *, char **, unsigned int);
	long long ret;

	if (!r || !r->orig)
		return 0;
	orig = (long long (*)(const char *, char **, unsigned int))r->orig;
	ret = orig(cp, endp, base);
	if (r->how == HK_REDIR_KPROBE)
		hk_redir_leave(r);
	return ret;
}

static __nocfi unsigned int vc_repl_jiffies_to_msecs(const unsigned long j)
{
	struct hk_redir *r = vc_handle("jiffies_to_msecs");
	unsigned int (*orig)(const unsigned long);
	unsigned int ret;

	if (!r || !r->orig)
		return 0;
	orig = (unsigned int (*)(const unsigned long))r->orig;
	ret = orig(j);
	if (r->how == HK_REDIR_KPROBE)
		hk_redir_leave(r);
	return ret;
}

static __nocfi int vc_repl_kstrtoint(const char *s, unsigned int base, int *res)
{
	struct hk_redir *r = vc_handle("kstrtoint");
	int (*orig)(const char *, unsigned int, int *);
	int ret;

	if (!r || !r->orig)
		return -EINVAL;
	orig = (int (*)(const char *, unsigned int, int *))r->orig;
	ret = orig(s, base, res);
	if (r->how == HK_REDIR_KPROBE)
		hk_redir_leave(r);
	return ret;
}

static __nocfi int vc_repl_kstrtouint(const char *s, unsigned int base,
				      unsigned int *res)
{
	struct hk_redir *r = vc_handle("kstrtouint");
	int (*orig)(const char *, unsigned int, unsigned int *);
	int ret;

	if (!r || !r->orig)
		return -EINVAL;
	orig = (int (*)(const char *, unsigned int, unsigned int *))r->orig;
	ret = orig(s, base, res);
	if (r->how == HK_REDIR_KPROBE)
		hk_redir_leave(r);
	return ret;
}

struct vc_local_sym {
	const char *name;
	void *addr;
};

static const struct vc_local_sym g_local_syms[] = {
	{ "vc_repl_hex_to_bin", vc_repl_hex_to_bin },
	{ "vc_repl_bin2hex", vc_repl_bin2hex },
	{ "vc_repl_hex2bin", vc_repl_hex2bin },
	{ "vc_repl_simple_strtoul", vc_repl_simple_strtoul },
	{ "vc_repl_simple_strtol", vc_repl_simple_strtol },
	{ "vc_repl_simple_strtoull", vc_repl_simple_strtoull },
	{ "vc_repl_simple_strtoll", vc_repl_simple_strtoll },
	{ "vc_repl_jiffies_to_msecs", vc_repl_jiffies_to_msecs },
	{ "vc_repl_kstrtoint", vc_repl_kstrtoint },
	{ "vc_repl_kstrtouint", vc_repl_kstrtouint },
};

static unsigned long __nocfi test_resolve(const char *name)
{
	size_t i;

	if (!name)
		return 0;
	for (i = 0; i < ARRAY_SIZE(g_local_syms); i++) {
		if (!strcmp(g_local_syms[i].name, name))
			return (unsigned long)g_local_syms[i].addr;
	}
	if (kallrecon_klp)
		return kallrecon_klp(name);
	return 0;
}

static __nocfi int call_hex_to_bin_addr(unsigned long addr, char ch)
{
	return ((int (*)(char))addr)(ch);
}

static int run_selftest(void)
{
	static const struct {
		const char *sym;
		const char *repl;
	} cases[] = {
		{ "hex_to_bin", "vc_repl_hex_to_bin" },
		{ "bin2hex", "vc_repl_bin2hex" },
		{ "hex2bin", "vc_repl_hex2bin" },
		{ "simple_strtoul", "vc_repl_simple_strtoul" },
		{ "simple_strtol", "vc_repl_simple_strtol" },
		{ "simple_strtoull", "vc_repl_simple_strtoull" },
		{ "simple_strtoll", "vc_repl_simple_strtoll" },
		{ "jiffies_to_msecs", "vc_repl_jiffies_to_msecs" },
		{ "kstrtoint", "vc_repl_kstrtoint" },
		{ "kstrtouint", "vc_repl_kstrtouint" },
	};
	struct vc_result res;
	struct vc_opts opts;
	struct hk_redir *r;
	char stack_sym[32];
	unsigned long flags;
	unsigned long hex_addr;
	int (*volatile at_fn0)(int) = vc_at_tgt0;
	int (*volatile at_fn1)(int) = vc_at_tgt1;
	int ret;
	int val;
	size_t i;

	/* 1. negative route name bounds check */
	if (strcmp(vc_route_name((enum vc_route)-1), "?") ||
	    strcmp(vc_route_name((enum vc_route)99), "?")) {
		pr_err("[vc_selftest] FAIL: vc_route_name bounds\n");
		return -EINVAL;
	}

	/* 2. invalid vc_opts rejected */
	memset(&opts, 0, sizeof(opts));
	opts.guard = (enum hk_redir_guard)99;
	ret = vc_install_ex("hex_to_bin", "vc_repl_hex_to_bin", &opts, &res);
	if (ret != -EINVAL || res.ret != -EINVAL) {
		pr_err("[vc_selftest] FAIL: bad guard ret=%d res=%d\n",
		       ret, res.ret);
		return -EINVAL;
	}
	memset(&opts, 0, sizeof(opts));
	opts.ret_mode = (enum hk_inline_ret_mode)99;
	ret = vc_install_ex("hex_to_bin", "vc_repl_hex_to_bin", &opts, &res);
	if (ret != -EINVAL || res.ret != -EINVAL) {
		pr_err("[vc_selftest] FAIL: bad ret_mode ret=%d res=%d\n",
		       ret, res.ret);
		return -EINVAL;
	}

	/* 3. non-text address rejected by vc_install_at */
	ret = vc_install_at((unsigned long)&g_dummy_data,
			    (unsigned long)vc_at_repl0, &res);
	if (ret != -EOPNOTSUPP || res.ret != -EOPNOTSUPP) {
		pr_err("[vc_selftest] FAIL: data addr ret=%d res=%d\n",
		       ret, res.ret);
		return -EINVAL;
	}

	/* 4a. vc_install_at defaults to caller guard: kernel sort() calls cmp repeatedly */
	{
		int arr[4] = { 3, 1, 4, 2 };

		atomic_set(&g_at_cmp_hits, 0);
		ret = vc_install_at((unsigned long)vc_at_cmp,
				    (unsigned long)vc_at_cmp_repl, &res);
		if (ret || res.route != VC_ROUTE_KPROBE) {
			pr_err("[vc_selftest] FAIL: vc_install_at(cmp) ret=%d route=%d\n",
			       ret, res.route);
			return ret ? ret : -EIO;
		}
		sort(arr, ARRAY_SIZE(arr), sizeof(arr[0]), vc_at_cmp, NULL);
		if (atomic_read(&g_at_cmp_hits) < 3 ||
		    arr[0] != 4 || arr[1] != 3 || arr[2] != 2 || arr[3] != 1) {
			pr_err("[vc_selftest] FAIL: caller-guard multi-call hits=%d arr=%d,%d,%d,%d\n",
			       atomic_read(&g_at_cmp_hits),
			       arr[0], arr[1], arr[2], arr[3]);
			return -EIO;
		}
		vc_exit();
		sort(arr, ARRAY_SIZE(arr), sizeof(arr[0]), vc_at_cmp, NULL);
		if (vc_active() != 0 ||
		    arr[0] != 1 || arr[1] != 2 || arr[2] != 3 || arr[3] != 4) {
			pr_err("[vc_selftest] FAIL: restore after vc_install_at arr=%d,%d,%d,%d\n",
			       arr[0], arr[1], arr[2], arr[3]);
			return -EIO;
		}
	}

	/* 4b. install two address hooks first (e->sym == NULL at list head) */
	ret = vc_install_at((unsigned long)vc_at_tgt0,
			    (unsigned long)vc_at_repl0, &res);
	if (ret || res.route != VC_ROUTE_KPROBE) {
		pr_err("[vc_selftest] FAIL: vc_install_at(0) ret=%d route=%d\n",
		       ret, res.route);
		return ret ? ret : -EIO;
	}
	/* default caller guard skips calls originating from THIS_MODULE */
	val = at_fn0(21);
	if (val != 42) {
		pr_err("[vc_selftest] FAIL: vc_at_tgt0(21) caller-guard got %d want 42\n",
		       val);
		return -EIO;
	}

	memset(&opts, 0, sizeof(opts));
	opts.guard = HK_REDIR_GUARD_TASK;
	ret = vc_install_at_ex((unsigned long)vc_at_tgt1,
			       (unsigned long)vc_at_repl1, &opts, &res);
	if (ret || res.route != VC_ROUTE_KPROBE) {
		pr_err("[vc_selftest] FAIL: vc_install_at_ex(1) ret=%d\n", ret);
		return ret ? ret : -EIO;
	}
	val = at_fn1(10);
	if (val != 230) {
		pr_err("[vc_selftest] FAIL: vc_at_tgt1(10) got %d want 230\n",
		       val);
		return -EIO;
	}

	/* 5. install 10 symbol hooks (12 total > old VC_MAX=8); first via stack buf */
	strscpy(stack_sym, cases[0].sym, sizeof(stack_sym));
	memset(&opts, 0, sizeof(opts));
	opts.ret_mode = HK_INLINE_RET_X17;
	ret = vc_install_ex(stack_sym, cases[0].repl, &opts, &res);
	memset(stack_sym, 'X', sizeof(stack_sym) - 1);
	if (ret) {
		pr_err("[vc_selftest] FAIL: vc_install(%s) ret=%d\n",
		       cases[0].sym, ret);
		return ret;
	}

	for (i = 1; i < ARRAY_SIZE(cases); i++) {
		ret = vc_install(cases[i].sym, cases[i].repl, &res);
		if (ret) {
			pr_err("[vc_selftest] FAIL: vc_install(%s) ret=%d\n",
			       cases[i].sym, ret);
			return ret;
		}
	}

	if (vc_active() != 12) {
		pr_err("[vc_selftest] FAIL: vc_active=%u want 12\n",
		       vc_active());
		return -EIO;
	}

	/* 6. vc_handle past NULL-sym entries + under IRQ-disabled context */
	local_irq_save(flags);
	r = vc_handle("hex_to_bin");
	local_irq_restore(flags);
	if (!r || !r->orig) {
		pr_err("[vc_selftest] FAIL: vc_handle(hex_to_bin) null\n");
		return -ENOENT;
	}

	/* 7. verify live symbol hook execution */
	hex_addr = hk_resolve("hex_to_bin");
	WRITE_ONCE(g_inject_hex, true);
	val = call_hex_to_bin_addr(hex_addr, 'a');
	WRITE_ONCE(g_inject_hex, false);
	if (val != 1010) {
		pr_err("[vc_selftest] FAIL: hex_to_bin('a') got %d want 1010\n",
		       val);
		return -EIO;
	}

	/* 8. duplicate symbol install returns -EEXIST */
	ret = vc_install("hex_to_bin", "vc_repl_hex_to_bin", &res);
	if (ret != -EEXIST || res.ret != -EEXIST) {
		pr_err("[vc_selftest] FAIL: dup install ret=%d res=%d\n",
		       ret, res.ret);
		return -EIO;
	}

	/* 9. external hk_redir_remove + vc_exit cleanup */
	r = vc_handle("bin2hex");
	if (!r) {
		pr_err("[vc_selftest] FAIL: vc_handle(bin2hex) null\n");
		return -ENOENT;
	}
	ret = hk_redir_remove(r);
	if (ret) {
		pr_err("[vc_selftest] FAIL: external hk_redir_remove ret=%d\n",
		       ret);
		return ret;
	}
	if (vc_handle("bin2hex") != NULL) {
		pr_err("[vc_selftest] FAIL: removed handle still returned\n");
		return -EIO;
	}

	vc_exit();
	if (vc_active() != 0) {
		pr_err("[vc_selftest] FAIL: vc_active=%u after vc_exit\n",
		       vc_active());
		return -EIO;
	}

	/* 10. verify original behaviour restored */
	val = call_hex_to_bin_addr(hex_addr, 'a');
	if (val != 10) {
		pr_err("[vc_selftest] FAIL: restored hex_to_bin got %d want 10\n",
		       val);
		return -EIO;
	}
	val = at_fn0(21);
	if (val != 42) {
		pr_err("[vc_selftest] FAIL: restored vc_at_tgt0 got %d want 42\n",
		       val);
		return -EIO;
	}

	pr_info("[vc_selftest] ALL 10 CHECKS PASSED\n");
	return 0;
}

static int __init vc_selftest_init(void)
{
	struct hk_cfg cfg = {
		.resolve = test_resolve,
	};
	int ret;

	find_kallsyms_base();
	if (!test_resolve("hex_to_bin")) {
		pr_err("[vc_selftest] kallsyms recovery failed\n");
		return -ENODATA;
	}
	ret = hk_init(&cfg);
	if (ret) {
		pr_err("[vc_selftest] hk_init failed %d\n", ret);
		return ret;
	}
	ret = run_selftest();
	if (ret) {
		vc_exit();
		hk_exit();
		return ret;
	}
	return 0;
}

static void __exit vc_selftest_exit(void)
{
	vc_exit();
	hk_exit();
	pr_info("[vc_selftest] unloaded cleanly\n");
}

module_init(vc_selftest_init);
module_exit(vc_selftest_exit);

MODULE_LICENSE("GPL");
MODULE_DESCRIPTION("KMSDK vendorcompat EL2 selftest");
