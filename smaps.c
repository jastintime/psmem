#include <stdio.h>
#include <fcntl.h>
#include <unistd.h>
#include "psmem.h"

static struct str basename(struct str path) {
	struct str ans = {0};
	int i = path.len;
	int j;
	if (i < 0)
		return path;

	/* remove trailing slash */
	while (i > 0 && path.s[i - 1] == '/')
		i--;

	j = i;
	while (j > 0 && path.s[j - 1] != '/')
		j--;

	for (; j < i; j++)
		ans.s[ans.len++] = path.s[j];
	return ans;
}

static struct str getParentName(int procfd, unsigned long ppid) {
	struct str exe = {0};
	int ppidfd;
	char ppidstr[sizeof(unsigned long) * 16 + 1] = {0};
	/* replace this with a string to long function */
	snprintf(ppidstr, sizeof(ppidstr), "%ld", ppid);

	ppidfd = openat(procfd, ppidstr, O_RDONLY | O_DIRECTORY | O_CLOEXEC);
	if (ppidfd < 0) {
		exe.len = -1;
		return exe;
	}

	exe.len = (int) readlinkat(ppidfd,"exe", exe.s, sizeof(exe.s) - 1);
	close(ppidfd);

	if (exe.len < 0) {
		exe.len = -1;
		return exe;
	}

	exe = basename(exe);

	return exe;
}

static int read_stat(int statfd, struct str *comm, unsigned long *ppid)
{
	struct str buf = {0};
	unsigned long parent = 14;
	int i = 0;
	int j;
	(void) comm;

	buf.len = (int) read(statfd, buf.s, sizeof(buf.s) -1);

	while(i < buf.len && buf.s[i] != '(')
    		i++;

	j = buf.len - 1;
    	while(j > 0 && buf.s[j] != ')' )
    		j--;

    	if ( j <= i)
    		return -1;

    	buf.s[j] = '\0';
    	buf.len = buf.len - j;

    	*comm = nullstr_to_str(buf.s + i + 1);

	if (sscanf(buf.s + j + 1, " %*c %lu", &parent) != 1)
		return -1;


	*ppid = parent;
	return 0;
}


static struct str getCmdName(int procfd, int pidfd) {
	struct str cmdName = {0};
	int statfd;
	struct str exe = {0};
	struct str comm = {0};
	unsigned long ppid = 0;

	/* default to err str */
	cmdName.len = -1;

	exe.len = (int) readlinkat(pidfd, "exe", exe.s, sizeof(exe.s) - 1);

	if (exe.len < 0)
		return cmdName;

	exe = basename(exe);

	if (exe.len < 0)
		return cmdName;

	statfd = openat(pidfd, "stat", O_RDONLY);

	if (statfd < 0) {
		cmdName.len = -1;
		return cmdName;
	}

	read_stat(statfd, &comm, &ppid);

	/* comm is the default, and gets expanded to exe if comm is a prefix */
	cmdName = comm;

	/* comm can be the prefix of exe, if it is thats the name */
	if (prefix(comm, exe)) {
		cmdName = exe;
		goto close_down;
	}

	/* comm is not the prefix of exe, we check our parent and if the parent
	 * has the same exe as the child, the childs name is the exe */
	if (ppid) {
		struct str p_exe = getParentName(procfd, ppid);
		if (equal(p_exe, exe)) {
			cmdName = exe;
		}
	}
close_down:

	if(close(statfd)) {
		cmdName.len = -1;
		return cmdName;
	}

	return cmdName;
}

static int read_values(int fd, struct program *prog)
{
	int i = 0;
	struct str buf = {0};

	unsigned long private = 0;
	unsigned long private_huge = 0;
	unsigned long pss = 0;
	unsigned long shared = 0;
	unsigned long have_pss = 0;

	/* complete smap fits into one read( 698 len)  */
	buf.len = (int)read(fd, buf.s, sizeof(buf.s) - 1);
	if (buf.len < 0)
		return -1;
	buf.s[buf.len] = '\0';

	while (i < buf.len) {
		char end;
		int start = i;
		char nullstr_key[32];
		unsigned long value;

		while (i < buf.len && buf.s[i] != '\n')
			i++;

		end = buf.s[i];
		buf.s[i] = '\0';

		if (sscanf(buf.s + start, "%31[^:]: %lu", nullstr_key, &value) == 2) {
			struct str key = nullstr_to_str(nullstr_key);
			struct str Private_Clean = S("Private_Clean");
			struct str Private_Dirty = S("Private_Dirty");
			struct str Private_Hugetlb = S("Private_Hugetlb");
			struct str Shared_Clean = S("Shared_Clean");
			struct str Shared_Dirty = S("Shared_Dirty");
			struct str Pss = S("Pss");
			if (equal(key, Private_Clean) || equal(key, Private_Dirty))
				private += value;
			else if (equal(key,Private_Hugetlb))
				private_huge += value;
			else if (equal(key, Shared_Clean) || equal(key, Shared_Dirty))
				shared += value;
			else if (equal(key, Pss)) {
				pss += value;
				have_pss++;
			}

		}

		if (end == '\0')
			break;
		i++;
	}

	if (have_pss) {
		/* average error of 0.5 per pss , if have_pss is odd we lose some precision */
		pss += have_pss / 2;
		shared = pss - private;
	}

	prog->private_mem = private + private_huge;
	prog->shared_mem = shared;
	prog->count = 0;

	return 0;
}

int read_proc(struct program* prog, int procfd, int pidfd) {

	int fd;

	fd = openat(pidfd, "smaps_rollup", O_RDONLY);
	if (fd < 0) {
		return -1;
	}
	read_values(fd, prog);
	if(close(fd)) {
		return -1;
	}
	prog->name = getCmdName(procfd, pidfd);
	if (errstr(prog->name)) {
		return -1;
	}
	return 0;
}
