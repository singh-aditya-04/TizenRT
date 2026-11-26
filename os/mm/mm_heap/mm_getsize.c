/****************************************************************************
 * Copyright 2016 Samsung Electronics All Rights Reserved.
 *
 * Licensed under the Apache License, Version 2.0 (the "License");
 * you may not use this file except in compliance with the License.
 * You may obtain a copy of the License at
 *
 * http://www.apache.org/licenses/LICENSE-2.0
 *
 * Unless required by applicable law or agreed to in writing,
 * software distributed under the License is distributed on an
 * "AS IS" BASIS, WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND,
 * either express or implied. See the License for the specific
 * language governing permissions and limitations under the License.
 *
 ****************************************************************************/

/****************************************************************************
 * Included Files
 ****************************************************************************/

#include <tinyara/config.h>
#include <debug.h>
#include <sys/types.h>
#include <tinyara/mm/mm.h>

#include "mm_heap/mm.h"

/****************************************************************************
 * Private Functions
 ****************************************************************************/

/****************************************************************************
 * Name: mm_get_largest_freesize_from_specific_heap
 *
 * Description:
 *   Returns the largest free node size in the given heap.  Walks all the
 *   free lists under the heap lock so the result is consistent.
 *
 ****************************************************************************/

static size_t mm_get_largest_freesize_from_specific_heap(FAR struct mm_heap_s *heap)
{
	size_t largest_size = 0;
	int ndx;

	if (heap == NULL) {
		return 0;
	}

	mm_lock(heap);
	for (ndx = 0; ndx < MM_NNODES; ndx++) {
		FAR struct mm_freenode_s *node = heap->mm_nodelist[ndx].flink;

		while (node != &heap->mm_nodelist[ndx]) {
			size_t nodesize = MM_SIZEOF_NODE(node);

			if (nodesize > largest_size) {
				largest_size = nodesize;
			}
			node = node->flink;
		}
	}
	mm_unlock(heap);

	return largest_size;
}

/****************************************************************************
 * Public Functions
 ****************************************************************************/

/****************************************************************************
 * Name: mm_get_largest_freenode_size_of
 *
 * Description:
 *   Returns the largest free node size of the given heap.
 *   NOTE : The available size to allocate is smaller than
 *         the return of this API, because of the size of alloc node.
 *         available size = largest free size - MM_SIZEOF_ALLOCNODE
 *
 ****************************************************************************/

size_t mm_get_largest_freenode_size_of(FAR struct mm_heap_s *heap)
{
	return mm_get_largest_freesize_from_specific_heap(heap);
}

/****************************************************************************
 * Name: mm_get_largest_freenode_size
 *
 * Description:
 *   Returns the largest free node size in the user heap.
 *
 ****************************************************************************/

size_t mm_get_largest_freenode_size(void)
{
	return mm_get_largest_freesize_from_specific_heap((FAR struct mm_heap_s *)USR_HEAP);
}

#ifdef CONFIG_DEBUG_MM_HEAPINFO

/****************************************************************************
 * Name: mm_get_heap_free_size_of
 *
 * Description:
 *   Returns free size in the given heap.
 *
 ****************************************************************************/

size_t mm_get_heap_free_size_of(FAR struct mm_heap_s *heap)
{
	if (heap == NULL) {
		return 0;
	}

	return heap->mm_heapsize - heap->total_alloc_size;
}

/****************************************************************************
 * Name: mm_get_heap_free_size
 *
 * Description:
 *   Returns free size in the user heap.
 *
 ****************************************************************************/

size_t mm_get_heap_free_size(void)
{
	return mm_get_heap_free_size_of((FAR struct mm_heap_s *)USR_HEAP);
}

#endif /* CONFIG_DEBUG_MM_HEAPINFO */
