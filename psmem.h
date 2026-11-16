#define NAME_SIZE 8192
#define PATH_SIZE 4096
#define PROC_DIRECTORY "/proc/"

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

/* a node of programs, used for implementing a linked list. */
struct node {
	struct program prog;
	struct node *next;
};

/*
 * prog_list_add adds a program to the linked list.
 * If there exists a node in the linked list with the same
 * name their values will be combined,otherwise it is appended.
*/ 
int prog_list_add(struct node **list, struct program);

/*
 * prog_list_free frees the linked list.
*/
void prog_list_free(struct node **list);

/*
 * mergeSort sorts the linked list by the total memory usage
 * in ascending order.
*/
void mergeSort(struct node **list);
