#include <stdio.h>
#include <fcntl.h>
#include <unistd.h>
#include "psmem.h"

#define PATH_MAX 4096

static int basename_to_str(char* nullstr, size_t len, struct str *path) {
	size_t i = len;
	size_t j;

	while (i > 0 && nullstr[i - 1] == '/')
		i--;

	j = i;
	while (j > 0 && nullstr[j - 1] != '/')
		j--;

	nullstr[i] = '\0';

	return nullstr_to_str(nullstr + j, path->buf, path);
;
}

static int getParentName(int procfd, unsigned long ppid, struct str *exe) {
	int ppidfd;
	char ppidstr[sizeof(unsigned long) * 16 + 1];
	char path_buf[PATH_MAX];
	ssize_t n;

	snprintf(ppidstr, sizeof(ppidstr), "%ld", ppid);

	ppidfd = openat(procfd, ppidstr, O_RDONLY | O_DIRECTORY | O_CLOEXEC);
	if (ppidfd < 0) {
		return -1;
	}

	n = readlinkat(ppidfd,"exe", path_buf, sizeof(path_buf) - 1);
	close(ppidfd);

	if (n < 0)
		return -1;

	return basename_to_str(path_buf, (size_t)n, exe);
}

static int read_stat(int statfd, struct str *comm, unsigned long *ppid)
{
	char stat_buf[1024];
	unsigned long parent;
	ssize_t n;
	size_t len;
	size_t i = 0;
	size_t j;

	n = read(statfd, stat_buf, sizeof(stat_buf) -1);
	if (n <= 0)
		return -1;

	len = (size_t) n;
	stat_buf[len] = '\0';

	while(i < len && stat_buf[i] != '(')
    		i++;

	j = len - 1;
    	while(j > 0 && stat_buf[j] != ')')
    		j--;

    	if (j <= i)
    		return -1;

    	stat_buf[j] = '\0';

	if (nullstr_to_str(stat_buf + i + 1, comm->buf, comm) < 0)
		return -1;

	if (sscanf(stat_buf + j + 1, " %*c %lu", &parent) != 1)
		return -1;


	*ppid = parent;
	return 0;
}


static int getCmdName(int procfd, int pidfd, struct str *cmdName) {
	int statfd;
	char exe_path[PATH_MAX];
	struct str exe = {0};
	struct str comm = {0};
	unsigned long ppid = 0;
	ssize_t n;

	exe.buf = cmdName->buf;
	comm.buf = cmdName->buf;

	n = readlinkat(pidfd, "exe", exe_path, sizeof(exe_path) - 1);

	if (n < 0)
		return -1;

	if (basename_to_str(exe_path, (size_t) n, &exe) < 0)
		return -1;

	statfd = openat(pidfd, "stat", O_RDONLY);
	if (statfd < 0) {
		return -1;
	}

	if (read_stat(statfd, &comm, &ppid) < 0) {
		close(statfd);
		return -1;
	}
	close(statfd);

	/* comm is the default, and gets expanded to exe if comm is a prefix */
	*cmdName = comm;

	/* comm can be the prefix of exe, if it is thats the name */
	if (prefix(comm, exe)) {
		*cmdName = exe;
		return 0;
	}

	/* comm is not the prefix of exe, we check our parent and if the parent
	 * has the same exe as the child, the childs name is the exe */
	if (ppid) {
		struct str p_exe = {0};
		p_exe.buf = cmdName->buf;
		if (getParentName(procfd, ppid, &p_exe) == 0 && equal(p_exe, exe))
			*cmdName = exe;
	}

	return 0;
}

static int read_values(int fd, struct program *prog) {
	static struct buffer keys_buf = {
		"Private_CleanPrivate_DirtyPrivate_HugetlbShared_CleanShared_DirtyPss",
		NULL,
		sizeof
		"Private_CleanPrivate_DirtyPrivate_HugetlbShared_CleanShared_DirtyPss"
		-1,
		DIRECT_BUFFER_SIZE
	};
	size_t off = 0;
	struct str Private_Clean;
	struct str Private_Dirty;
	struct str Private_Hugetlb;
	struct str Shared_Clean;
	struct str Shared_Dirty;
	struct str Pss;

	char smaps_buffer[1024];
	ssize_t n;
	size_t buflen;
	size_t i = 0;

	unsigned long private_mem = 0;
	unsigned long private_huge = 0;
	unsigned long pss = 0;
	unsigned long shared = 0;
	unsigned long have_pss = 0;

/* cool hack. these strings are completely static but still fit into my interface! */
#define S(dst) do { (dst).buf = &keys_buf; (dst).offset = off; (dst).len = sizeof(#dst) - 1; off += sizeof(#dst) - 1; } while (0)
	S(Private_Clean);
	S(Private_Dirty);
	S(Private_Hugetlb);
	S(Shared_Clean);
	S(Shared_Dirty);
	S(Pss);
#undef S

	n = read(fd, smaps_buffer, sizeof(smaps_buffer) - 1);
	if (n < 0)
		return -1;

	buflen = (size_t)n;
	smaps_buffer[buflen] = '\0';

	while (i < buflen) {
		size_t start = i;
		char end;
		char nullstr_key[32];
		unsigned long value;

		while (i < buflen && smaps_buffer[i] != '\n')
			i++;

		end = smaps_buffer[i];
		smaps_buffer[i] = '\0';

		if (sscanf(smaps_buffer + start, "%31[^:]: %lu", nullstr_key, &value) == 2) {
			struct buffer key_buf = { {0}, NULL, 0, DIRECT_BUFFER_SIZE };
			struct str key = {0};
			key.buf = &key_buf;

			if (nullstr_to_str(nullstr_key, key.buf, &key) < 0) {
				bufferDestroy(&key_buf);
				return -1;
			}

			if (equal(key, Private_Clean) || equal(key, Private_Dirty)) {
				private_mem += value;
			} else if (equal(key, Private_Hugetlb)) {
				private_huge += value;
			} else if (equal(key, Shared_Clean) || equal(key, Shared_Dirty)) {
				shared += value;
			} else if (equal(key, Pss)) {
				pss += value;
				have_pss++;
			}

			/* technically unnneded, buffer will always fit on the stack but it's a good
			 * idea to do this anyways if DIRECT_BUFFER_SIZE changes. */
			bufferDestroy(&key_buf);
		}

		if (end == '\0')
			break;
		i++;
	}

	if (have_pss) {
                /* average error of 0.5 per pss , if have_pss is odd we lose some precision */
		pss += have_pss / 2;
		shared = pss - private_mem;
	}

	prog->private_mem = private_mem + private_huge;
	prog->shared_mem = shared;
	prog->count = 0;

	return 0;
}

int read_proc(struct program* prog, int procfd, int pidfd, struct buffer *buf) {

	int fd;
	struct buffer scratch = {{0},0,0, DIRECT_BUFFER_SIZE};
	struct str tmp_cmd = {0};

	fd = openat(pidfd, "smaps_rollup", O_RDONLY);
	if (fd < 0) {
		return -1;
	}

	if (read_values(fd,prog) < 0) {
		close(fd);
		return -1;
	}

	if(close(fd))
		return -1;

	tmp_cmd.buf = &scratch;
	if (getCmdName(procfd, pidfd, &tmp_cmd) < 0) {
		bufferDestroy(&scratch);
		return -1;
	}

	prog->name.buf = buf;
	/* TODO: i could probably drop a findEntry() here so that I avoid expanding the name buffer on
	 *       repeated strings, memory usage is already really low now so don't care */
	if (str_copy(tmp_cmd, &prog->name)) {
		bufferDestroy(&scratch);
		return -1;
	}

	bufferDestroy(&scratch);
	return 0;
}
