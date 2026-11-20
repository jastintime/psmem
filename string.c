#include <stdlib.h>
#include "psmem.h"



void bufferDestroy(struct buffer *buf) {
	free(buf->indirect);
	buf->len = 0;
	buf->capacity = DIRECT_BUFFER_SIZE;
}

char* str_data(struct str s) {
	if (s.offset < DIRECT_BUFFER_SIZE)
		return s.buf->direct + s.offset;

	return s.buf->indirect + (s.offset - DIRECT_BUFFER_SIZE);
}

static size_t nullstr_length(char* nullstr) {
	size_t i;
	for (i = 0; nullstr[i]; i++);
	return i;
}

static int growIndirect(struct buffer *buf, size_t needed) {
	size_t availableCapacity = buf->capacity - buf->len;
	size_t required = buf->len + needed;
	size_t new_capacity = buf->capacity;
	char *new_indirect;

	if (needed <= availableCapacity)
		return 0;

	while (new_capacity < required)
		new_capacity *= 2;

	/* round capacity up to a multiple of 8 ~(size_t)7 strips off bits below 8 */
	new_capacity = (new_capacity + 7) & ~(size_t)7;

	new_indirect = realloc(buf->indirect, new_capacity - DIRECT_BUFFER_SIZE);

	if (!new_indirect)
		return 1;

	buf->indirect = new_indirect;
	buf->capacity = new_capacity;
	return 0;
}

int str_copy(struct str src, struct str *dst) {
	struct buffer *buf = dst->buf;
	size_t offset = buf->len;
	size_t len = src.len;
	const char *data;
	size_t i;

	if (offset < DIRECT_BUFFER_SIZE && offset + len > DIRECT_BUFFER_SIZE)
		offset = DIRECT_BUFFER_SIZE;

	if (offset + len <= DIRECT_BUFFER_SIZE) {
		data = str_data(src);
		for (i = 0; i < len; i++)
			buf->direct[i + offset] = data[i];
	} else {
		if (growIndirect(buf, offset + len - buf->len))
			return 1;
		data = str_data(src);
		for (i = 0; i < len; i++)
			buf->indirect[offset + i - DIRECT_BUFFER_SIZE] = data[i];
	}

	buf->len = offset + len;
	dst->offset = offset;
	dst->len = len;
	return 0;
}

int nullstr_to_str(char* nullstr, struct buffer *buf, struct str *str) {
	size_t offset = buf->len;
	size_t len = nullstr_length(nullstr);
	size_t i;

	/* if we have to waste some space in the direct buffer we do */
	if (offset < DIRECT_BUFFER_SIZE && offset + len > DIRECT_BUFFER_SIZE)
		offset = DIRECT_BUFFER_SIZE;

	if (offset + len <= DIRECT_BUFFER_SIZE) {
		for (i = 0; i < len; i++)
			buf->direct[i + offset] = nullstr[i];
	} else {
		if (growIndirect(buf, offset + len - buf->len))
			return 1;
		for (i = 0; i < len; i++)
			buf->indirect[offset + i - DIRECT_BUFFER_SIZE] = nullstr[i];
	}

	buf->len = offset + len;

	str->buf = buf;
	str->offset = offset;
	str->len = len;
	return 0;
}

int equal(struct str s1, struct str s2) {
	size_t i;
	char *s1_s, *s2_s;
	if (s1.len != s2.len)
		return 0;

	s1_s = str_data(s1);
	s2_s = str_data(s2);
	for (i = 0; i < s1.len; i++) {
		if (s1_s[i] != s2_s[i])
			return 0;
	}

	return 1;
}

int prefix(struct str s1, struct str s2) {
	size_t i;
	char *s1_s, *s2_s;
	if (s1.len > s2.len)
		return 0;

	s1_s = str_data(s1);
	s2_s = str_data(s2);
	for (i = 0; i < s1.len; i++) {
		if (s1_s[i] != s2_s[i])
			return 0;
	}

	return 1;
}
