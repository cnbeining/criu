#include <errno.h>
#include <fcntl.h>
#include <limits.h>
#include <stdio.h>
#include <string.h>
#include <unistd.h>
#include <sys/inotify.h>
#include <sys/stat.h>
#include "zdtmtst.h"

const char *test_doc = "Check that IN_ONESHOT and IN_EXCL_UNLINK survive restore";
const char *test_author = "David Zhuang <i@dz.ax>";

char *dirname;
TEST_OPTION(dirname, string, "directory name", 1);

/* Linux 5.19 and later show IN_ONESHOT and IN_EXCL_UNLINK in fdinfo */
static unsigned int watch_mask(int fd)
{
	unsigned int mask = 0;
	char line[512], *p;
	FILE *f;

	ssprintf(line, "/proc/self/fdinfo/%d", fd);
	f = fopen(line, "r");
	if (!f)
		return 0;
	while (fgets(line, sizeof(line), f))
		if (strstr(line, "inotify wd:") && (p = strstr(line, " mask:")))
			sscanf(p, " mask:%x", &mask);
	fclose(f);
	return mask;
}

int main(int argc, char **argv)
{
	char path[PATH_MAX];
	int fd, wd, file;

	test_init(argc, argv);

	if (mkdir(dirname, 0700)) {
		pr_perror("mkdir");
		return 1;
	}
	fd = inotify_init1(IN_NONBLOCK);
	if (fd < 0 || (wd = inotify_add_watch(fd, dirname, IN_CREATE | IN_ONESHOT | IN_EXCL_UNLINK)) < 0) {
		pr_perror("inotify");
		return 1;
	}
	if (!(watch_mask(fd) & IN_ONESHOT)) {
		test_daemon();
		test_waitsig();
		skip("IN_ONESHOT isn't shown in fdinfo");
		pass();
		return 0;
	}

	test_daemon();
	test_waitsig();

	if (!(watch_mask(fd) & IN_EXCL_UNLINK)) {
		fail("IN_EXCL_UNLINK is lost");
		return 1;
	}

	ssprintf(path, "%s/file", dirname);
	file = open(path, O_CREAT | O_WRONLY, 0600);
	if (file < 0) {
		pr_perror("open");
		return 1;
	}
	close(file);

	if (inotify_rm_watch(fd, wd) == 0 || errno != EINVAL) {
		fail("IN_ONESHOT watch is still there after an event");
		return 1;
	}

	pass();
	return 0;
}
