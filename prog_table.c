#include <stdlib.h>
#include "psmem.h"

static unsigned long hashStr(struct str key) {
	unsigned long hash = 2166136261u;
	int i;
	for (i = 0; i < key.len; i++) {
		hash ^= (unsigned char)key.s[i];
		hash *= 1677619u;
	}
	return hash;
}

static struct program *entryAt(struct table *table, size_t index) {
	if (index < DIRECT_ENTRIES)
		return &table->directEntries[index];

	return &table->indirectEntries[index - DIRECT_ENTRIES];
}

void tableDestroy(struct table *table) {
	table->count = 0;
	table->capacity = 0;
	free(table->indirectEntries);
	table->indirectEntries = NULL;
}

static struct program* findEntry(struct table *table, struct str key) {
	size_t capacity = (size_t) table->capacity;
	size_t index = (size_t) hashStr(key) % capacity;
	for (;;) {
		struct program *entry = entryAt(table,index);
		struct str empty = {0};
		if (equal(entry->name, empty) || equal(key, entry->name))
			return entry;

		index = (index + 1) % capacity;
	}
}

static int tableResize(struct table* table, int newCapacity) {
	size_t i;
	struct table newTable = {0};

	newTable.capacity = newCapacity;

	if (newCapacity > DIRECT_ENTRIES) {
		newTable.indirectEntries = calloc((size_t)newCapacity - DIRECT_ENTRIES, sizeof(struct program));
		if (!newTable.indirectEntries)
			return 0;
	}

	for (i = 0; i < (size_t) table->capacity; i++) {
		struct program *oldEntry = entryAt(table, i);
		struct str empty = {0};
		if (!equal(empty, oldEntry->name)) {
			struct program *newEntry = findEntry(&newTable, oldEntry->name);
			*newEntry = *oldEntry;
			newTable.count++;
		}
	}

	free(table->indirectEntries);
	table->count = newTable.count;
	table->capacity = newTable.capacity;
	table->indirectEntries = newTable.indirectEntries;
	for (i = 0; i < DIRECT_ENTRIES; i++)
		table->directEntries[i] = newTable.directEntries[i];

	return 1;
}

int tableAdd(struct table *table, struct program prog) {
	struct str empty = {0};
	struct program *entry;

	if (table->count + 1 > table->capacity * MAX_LOAD) {
		if (!tableResize(table, table->capacity * 2))
			return -1;
		
	}

	entry = findEntry(table, prog.name);

	if (equal(entry->name,empty)) {
		*entry = prog;
		table->count++;
	} else {
		entry->private_mem += prog.private_mem;
		entry->shared_mem += prog.shared_mem;
		entry->count++;
	}
	return 1;
}

static void swapEntries(struct table *table, size_t a, size_t b) {
	struct program tmp = *entryAt(table, a);
	*entryAt(table, a) = *entryAt(table, b);
	*entryAt(table, b) = tmp;
}

static unsigned long ramUsed(struct program *p) {
	return p->private_mem + p->shared_mem;
}

static int tableCompact(struct table *table) {
	size_t write = 0;
	size_t read;
	struct str empty = {0};

	for (read = 0; read < (size_t)table->capacity; read++) {
		struct program *src = entryAt(table, read);
		if (!equal(src->name, empty)) {
			if (write != read)
				swapEntries(table, write, read);
		write++;
		}
	}

	table->count = (int) write;

	if (table->count <= DIRECT_ENTRIES && table->indirectEntries != NULL) {
		free(table->indirectEntries);
		table->indirectEntries = NULL;
		table->capacity = DIRECT_ENTRIES;
	}

	return 1;
}

void heapSort(struct table *table) {
	size_t i = 0;
	size_t end;
	tableCompact(table);
	for (i = 1; i < (size_t)table->count; i++) {
		size_t child = i;
		while (child > 0) {
			size_t parent = (child - 1) / 2;
			if (ramUsed(entryAt(table, child)) <= ramUsed(entryAt(table, parent)))
				break;
			swapEntries(table, child, parent);
			child = parent;
		}
	}
	for (end = (size_t) table->count; end > 1;) {
		size_t parent = 0;
		--end;
		swapEntries(table, 0, end);

		for (;;) {
		size_t child = 2 * parent + 1;

		if (child >= end)
		break;

		if (child + 1 < end && ramUsed(entryAt(table, child + 1)) > ramUsed(entryAt(table, child))) {
			child++;
		}

		if (ramUsed(entryAt(table, parent)) >= ramUsed(entryAt(table, child))) {
			break;
		}

		swapEntries(table, parent, child);
		parent = child;
		}
	}

}
