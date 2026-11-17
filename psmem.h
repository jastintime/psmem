#define NAME_SIZE 8192
#define PROC_DIRECTORY "/proc/"
#define MAX_LOAD 0.75
#define DIRECT_ENTRIES 64

struct str {
	char s[NAME_SIZE];
	int len;
};

#define S(s) {s, (int)(sizeof(s) - 1)}

int errstr(struct str s1);

/* concatenates two strings, s1 and s2 must be valid strings.
 * output is always null terminated, if s1 and s2 are longer than the allowed sizes than
 * this returns an invalid string with a negative length.
*/
struct str concat_str(struct str s1, struct str s2);

/* turns a nullstr to a length str, if the nullstr is larger than the fixed 8192, this returns
 * an error string with a negative length.
*/
struct str nullstr_to_str(char* nullstr);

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
 * read_proc fills a program struct with the information 
 * available at pid_dir, a string of the pid directory in the
 * /proc/INT format.
 * NOTE: This function modifies the current working directory,
 * save it if you need it.
 * return 0 on success, -1 on failure.
 */
int read_proc(struct program*, struct str pid_dir);


/* entries are kept directly in the table, malloc is only used for the less common case where
 * we have more entries
*/ 
struct table {
	int capacity;
	int count;
	struct program directEntries[DIRECT_ENTRIES];
	struct program *indirectEntries;
};

#define TABLE_INIT { DIRECT_ENTRIES, 0, {{0}}, NULL }
void tableDestroy(struct table *table);
int tableAdd(struct table *table, struct program prog);
void heapSort(struct table*);
