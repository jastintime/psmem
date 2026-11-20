#include <stdio.h>
#include "psmem.h"

void printHeader(void) {
	printf(" Private  +   Shared  =  RAM used\tProgram\n\n");
}

/* printFormatSize prints memory as KiB in the format MEM.X XiB */
static void printFormatSize(unsigned long rawSize) {
	const char* const sizes[] = {"KiB", "MiB", "GiB", "TiB", "PiB", "EiB", "ZiB", "YiB"};
	int maxOrder = sizeof(sizes) / sizeof(sizes[0]);
	int order = 0;
	unsigned long whole = rawSize;
	unsigned long rem = 0;
	unsigned long tenths;

	/* this is NOT an error, division by 1000 is done to keep it 3 digits long */
	while (whole >= 1000 && order < maxOrder) {
		rem = whole % 1024;
		whole /= 1024;
		order++;
	}

	/* round the remainder */
	tenths = (rem * 10 + 512) / 1024;
	if (tenths == 10) {
		whole++;
		tenths = 0;
	}

	/* our memory is higher than YiB */
	if (order == maxOrder) {
		printf("%9s","MEMOUT");
	} else {
		printf("%3lu.%1lu %3s", whole, tenths, sizes[order]);
	}
}

void printTotal(unsigned long total) {
	printf("---------------------------------\n");
	printf("%24s"," ");
	printFormatSize(total);
	printf("\n=================================\n");

}

void printSizes(struct program p) {
	printFormatSize(p.private_mem);
	printf(" + ");
	printFormatSize(p.shared_mem);
	printf(" = ");
	printFormatSize(p.private_mem + p.shared_mem);
	printf("\t");
	fwrite(str_data(p.name), 1, p.name.len, stdout);
	if (p.count > 0) {
		printf(" (%u)", p.count + 1);
	}
	printf("\n");
}
