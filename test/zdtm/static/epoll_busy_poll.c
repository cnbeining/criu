#include <errno.h>
#include <stdint.h>
#include <string.h>
#include <sys/epoll.h>
#include <sys/ioctl.h>
#include "zdtmtst.h"

/* Since Linux 6.9 and glibc 2.40 */
#ifndef EPIOCSPARAMS
struct epoll_params {
	uint32_t busy_poll_usecs;
	uint16_t busy_poll_budget;
	uint8_t prefer_busy_poll;
	uint8_t __pad;
};
#define EPIOCSPARAMS _IOW(0x8A, 0x01, struct epoll_params)
#define EPIOCGPARAMS _IOR(0x8A, 0x02, struct epoll_params)
#endif

const char *test_doc = "Check that epoll busy poll parameters are restored";
const char *test_author = "David Zhuang <i@dz.ax>";

int main(int argc, char **argv)
{
	struct epoll_params set = { .busy_poll_usecs = 25, .busy_poll_budget = 8, .prefer_busy_poll = 1 };
	struct epoll_params get = {};
	int fd;

	test_init(argc, argv);

	fd = epoll_create1(0);
	if (fd < 0) {
		pr_perror("epoll_create1");
		return 1;
	}
	if (ioctl(fd, EPIOCSPARAMS, &set)) {
		if (errno != ENOTTY && errno != EOPNOTSUPP) {
			pr_perror("EPIOCSPARAMS");
			return 1;
		}
		test_daemon();
		test_waitsig();
		skip("epoll busy poll isn't supported");
		pass();
		return 0;
	}

	test_daemon();
	test_waitsig();

	if (ioctl(fd, EPIOCGPARAMS, &get)) {
		pr_perror("EPIOCGPARAMS");
		return 1;
	}
	if (memcmp(&set, &get, sizeof(set))) {
		fail("got usecs %u budget %u prefer %u", get.busy_poll_usecs, get.busy_poll_budget,
		     get.prefer_busy_poll);
		return 1;
	}

	pass();
	return 0;
}
