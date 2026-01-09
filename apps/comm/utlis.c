#include "utils.h"
#include <ctype.h>
#include <stdio.h>
#include <string.h>
#include "cy_debug.h"

void hexdump(const char *prefix ,const void *data, size_t size) {
    const unsigned char *p = (const unsigned char *)data;
    char line[512]; 
    size_t i, j;

    for (i = 0; i < size; i += 16) {
        char *ptr = line;
		if(prefix)	
			ptr += sprintf(ptr, "%s ", prefix);
		ptr += sprintf(ptr, "%08x  ", i);
        for (j = 0; j < 16; j++) {
            if (i + j < size)
                ptr += sprintf(ptr, "%02x ", p[i + j]);
            else
                ptr += sprintf(ptr, "   ");
            if (j == 7)
                ptr += sprintf(ptr, " ");
        }

        ptr += sprintf(ptr, " |");
        for (j = 0; j < 16 && i + j < size; j++) {
            unsigned char c = p[i + j];
            *ptr++ = isprint(c) ? c : '.';
        }
        *ptr++ = '|';
		*ptr++ = '\r';
        *ptr++ = '\n';
        *ptr = '\0';

		DBG_APP_INFO("%s", line);
    }
}