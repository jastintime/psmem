#include "psmem.h"

int errstr(struct str s1) {
	if (s1.len < 0)
		return 1;
	return 0;
}

/* turns a nullstr to a length str, if the nullstr is larger than the fixed 8192, this returns
 * an error string with a negative length.
*/
struct str nullstr_to_str(char* nullstr) {
	struct str result = {0};
	if (!nullstr)
		return result;

	while(result.len < (int) sizeof(result.s) - 1 && nullstr[result.len] != '\0') {
		result.s[result.len] = nullstr[result.len];
		result.len++;
	}

	if (nullstr[result.len] != '\0') {
		result.len = -1;
		return result;
	}

	result.s[result.len] = '\0';
	return result;
}

int equal(struct str s1, struct str s2) {
	int i;
	if (s1.len != s2.len)
		return 0;
	for (i = 0; i < s1.len; i++) {
		if (s1.s[i] != s2.s[i])
			return 0;
	}

	return 1;
}

int prefix(struct str s1, struct str s2) {
	int i;
	if (s1.len > s2.len)
		return 0;
	for (i = 0; i < s1.len; i++) {
		if (s1.s[i] != s2.s[i])
			return 0;
	}

	return 1;
}
