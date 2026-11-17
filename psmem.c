#include <stdio.h>
#include <dirent.h>
#include <unistd.h>
#include "psmem.h"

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
	struct str path = {0};
	struct str selfpath = {0};
	int len = 0;
	unsigned long total = 0;
	struct program curr_program = {0};
	struct dirent *curr;
	struct table table = TABLE_INIT;
	int i;
	if (!dp) {
		return 1;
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
	len = snprintf(selfpath.s, sizeof(selfpath.s), "%ld", (long) getpid());
	if (len < 0) {
		ret = 1;
		goto close_dp;
	}
	selfpath.len = len;

	printHeader();
	while((curr = readdir(dp))) {
		if(curr->d_type == DT_DIR && all_digits(curr->d_name) == 0) {
			struct str d_name = nullstr_to_str(curr->d_name);
			struct str proc = S(PROC_DIRECTORY);
			path = concat_str(proc, d_name);
			if (errstr(path))
				return 1;
			if (equal(d_name, selfpath)) {
				continue;
			}
			if (read_proc(&curr_program, path) != 0) {
				continue;
			}
			if (tableAdd(&table, curr_program) < 0) {
				ret = 1;
				goto close_dp;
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
close_dp:
	if (closedir(dp) < 0) {
		return 1;
	}
	return ret;

}
