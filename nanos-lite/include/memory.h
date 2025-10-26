#ifndef __MEMORY_H__
#define __MEMORY_H__

#include <common_2.h>

#ifndef PGSIZE
#define PGSIZE 4096
#endif

#define PG_ALIGN __attribute((aligned(PGSIZE)))

void *new_page(size_t);

#endif
