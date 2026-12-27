#include <stdint.h>
#include <unistd.h>
#include <sys/timerfd.h>
#include "zdtmtst.h"

const char *test_doc = "Check that expirations of a periodic timerfd are not lost";
const char *test_author = "David Zhuang <i@dz.ax>";

int main(int argc, char **argv)
{
	struct itimerspec its = { .it_interval = { 0, 10000000 }, .it_value = { 0, 10000000 } };
	uint64_t ticks = 0;
	int fd;

	test_init(argc, argv);

	fd = timerfd_create(CLOCK_MONOTONIC, TFD_NONBLOCK);
	if (fd < 0 || timerfd_settime(fd, 0, &its, NULL)) {
		pr_perror("timerfd");
		return 1;
	}
	/* At least 50 periods expire unread before the dump */
	usleep(500000);

	test_daemon();
	test_waitsig();

	if (read(fd, &ticks, sizeof(ticks)) != sizeof(ticks) || ticks < 50) {
		fail("expected at least 50 ticks, got %llu", (unsigned long long)ticks);
		return 1;
	}

	pass();
	return 0;
}
