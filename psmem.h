#include <stddef.h>
#define DIRECT_BUFFER_SIZE 4096
#define PROC_DIRECTORY "/proc/"
#define DIRECT_ENTRIES 64

/* buffer that backs strings, direct is used until capacity > DIRECT_BUFFER_SIZE
 * strings are stored as offsets and as such indirect can be reallocated.
 * in the common case, no dynamic allocation is used.
*/
struct buffer {
	char direct[DIRECT_BUFFER_SIZE];
	char *indirect;
	size_t len;
	size_t capacity;
};

void bufferDestroy(struct buffer *);

/* strings are immutable length strings, they are allocated in an underlying buffer
 * with offsets smaller than DIRECT_BUFFER_SIZE being directly in direct, with larger
 * offsets being at indirect + (offset- DIRECT_BUFFER_SIZE)
*/
struct str {
	struct buffer *buf;
	size_t offset;
	size_t len;
};

/* turns a nullstr to a length str, if the nullstr is larger than the fixed 8192, this returns
 * an error string with a negative length.
*/
int nullstr_to_str(char* nullstr, struct buffer *buf, struct str *str);

int str_copy(struct str src, struct str *dst);
char* str_data(struct str);
int equal(struct str s1, struct str s2);
int prefix(struct str s1, struct str s2);

/* program stores memory usage, a name and a count.
 * read_proc fills this struct, printSizes prints this struct.
*/
struct program {
	unsigned long private_mem;
	unsigned long shared_mem;
	struct str name;
	unsigned int count;
};

/* printSizes prints a line showing all the fields of the 
 * program struct in the following format
 * PRIVATE_MEM + SHARED_MEM = TOTAL_MEM  NAME (COUNT)
*/
void printSizes(struct program);

/* printHeader prints the header in the form of
 * Private + Shared  = Ram Used  Program
*/
void printHeader(void);

/*
 * printTotal prints the total memory usage in the format
 * --------------------------
 *                  MEM.X XiB
 * ==========================
*/
void printTotal(unsigned long);

/*
 * read_proc fills a program struct with the information for that pid.
 * pidfd is the file descriptor for /proc/PID, and procfd is the file descriptor for /proc/
 * return 0 on success, -1 on failure.
 */
int read_proc(struct program*, int procfd, int pidfd, struct buffer *namebuf);


/* entries are kept directly in the table, malloc is only used for the less common case where
 * we have more entries
*/ 
struct table {
	size_t capacity;
	size_t count;
	struct program directEntries[DIRECT_ENTRIES];
	struct program *indirectEntries;
};

#define TABLE_INIT { DIRECT_ENTRIES, 0, {{0}}, NULL }
void tableDestroy(struct table *table);
int tableAdd(struct table *table, struct program prog);
void heapSort(struct table*);
