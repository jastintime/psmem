#include <stdio.h>
#include <dirent.h>
#include <unistd.h>
#include <fcntl.h>
#include "psmem.h"


static int nullstr_equal(char *a, char *b) {
	while(*a != '\0' && *a == *b) ++a, ++b;
	return *a == *b;
}

/*
 * all_digits reports if a string is all numbers.
 * returns 0 if the given string is all numbers and 1 if 
 * it contains any character that isn't a number.
 */
static int all_digits(const char *str) {
	for(; *str != '\0'; ++str) {
		if((*str) < '0' || (*str) > '9') {
			return 1;
		}
	}
	return 0;
}


int main(int argc, char **argv) {
	int ret = 0;
	DIR* dp = opendir(PROC_DIRECTORY);
	int procfd;
	unsigned long total = 0;
	char pidstr[sizeof(unsigned long) * 16 + 1];
	struct buffer namebuf = { {0}, NULL, 0, DIRECT_BUFFER_SIZE };
	struct program curr_program = {0};
	struct dirent *curr;
	struct table table = TABLE_INIT;
	size_t i;
	if (!dp) {
		return 1;
	}
	procfd = dirfd(dp);
	if (procfd < 0) {
		ret = 1;
		goto close_dp;
	}
	setbuf(stdout, NULL);
	(void) argv;
	if (argc > 1) {
		printf("psmem version 1.0\n"
		       "Usage: psmem [NO OPTIONS]\n\n"
		       "report memory usage of running programs.\n"
		       "running psmem with superuser permissions will provide more accurate results.\n"
		       "\nTry `man psmem` for more information.\n"
		       "Report bugs to <https://github.com/jastintime/psmem/issues>\n");
		goto close_dp;
	}
	if (snprintf(pidstr, sizeof(pidstr), "%ld", (long) getpid()) < 0) {
		ret = 1;
		goto close_dp;
	}

	printHeader();
	while((curr = readdir(dp))) {
		if(curr->d_type == DT_DIR && all_digits(curr->d_name) == 0) {
			int pidfd;
			int readError;
			if (nullstr_equal(curr->d_name, pidstr)) {
				continue;
			}
			pidfd = openat(procfd, curr->d_name, O_RDONLY | O_DIRECTORY | O_CLOEXEC);
			if (pidfd < 0)
				continue;

			readError = read_proc(&curr_program, procfd, pidfd, &namebuf);
			close(pidfd);

			if (readError)
				continue;

			if (tableAdd(&table, curr_program) < 0) {
				ret = 1;
				goto close_namebuf;
			}

			total += curr_program.private_mem + curr_program.shared_mem;
		}
	}
	heapSort(&table);
	for (i = 0; i < table.capacity; i++) {
		struct program *entry;
		struct str empty = {0};

		if (i < DIRECT_ENTRIES)
			entry = &table.directEntries[i];
		else
			entry = &table.indirectEntries[i - DIRECT_ENTRIES];

		if (!equal(empty, entry->name))
			printSizes(*entry);
	}
	tableDestroy(&table);
	printTotal(total);
close_namebuf:
	bufferDestroy(&namebuf);
close_dp:
	if (closedir(dp) < 0) {
		return 1;
	}
	return ret;

}
