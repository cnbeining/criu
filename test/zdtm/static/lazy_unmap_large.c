#include <limits.h>
#include <stdio.h>
#include <string.h>
#include <unistd.h>
#include <sys/mman.h>
#include "zdtmtst.h"

#if (LONG_MAX == 2147483647L) /* 32 bit */

#define TEST_SKIP_REASON "64-bit arch required"
#include "skip-me.c"

#else

const char *test_doc = "Unmap an 8 GiB area while its lazy pages are still pending";
const char *test_author = "David Zhuang <i@dz.ax>";

#define BIG_SIZE  (8UL << 30) /* truncates to 0 as an int */
#define BUSY_SIZE (64UL << 20)

/* VMAs keep the "um" flag until lazy-pages is done and closes the uffd */
static int uffd_registered(void)
{
	char line[512];
	int ret = 0;
	FILE *f = fopen("/proc/self/smaps", "r");

	if (!f)
		return -1;
	while (fgets(line, sizeof(line), f))
		if (!strncmp(line, "VmFlags:", 8) && strstr(line, " um"))
			ret = 1;
	fclose(f);
	return ret;
}

int main(int argc, char **argv)
{
	char *big, *busy;
	int i, ret;

	test_init(argc, argv);

	big = mmap(NULL, BIG_SIZE, PROT_READ | PROT_WRITE, MAP_PRIVATE | MAP_ANONYMOUS | MAP_NORESERVE, -1, 0);
	/* Mapped below big, so lazy-pages transfers it first and big stays pending */
	busy = mmap(NULL, BUSY_SIZE, PROT_READ | PROT_WRITE, MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);
	if (big == MAP_FAILED || busy == MAP_FAILED) {
		pr_perror("mmap");
		return 1;
	}
	big[0] = big[BIG_SIZE - 1] = 1;
	memset(busy, 1, BUSY_SIZE);

	test_daemon();
	test_waitsig();

	if (munmap(big, BIG_SIZE)) {
		pr_perror("munmap");
		return 1;
	}

	/* Stale IOVs of the unmapped area make lazy-pages retry forever */
	for (i = 0; (ret = uffd_registered()) > 0; i++) {
		if (i == 300) {
			fail("lazy-pages did not finish after munmap");
			return 1;
		}
		usleep(100000);
	}
	if (ret < 0) {
		pr_perror("smaps");
		return 1;
	}

	pass();
	return 0;
}

#endif
