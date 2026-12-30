/****************************************************************************
 *
 * Copyright 2026 Samsung Electronics All Rights Reserved.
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
 * libs/libc/tls/tls_cleanup.c
 *
 * SPDX-License-Identifier: Apache-2.0
 *
 * Licensed to the Apache Software Foundation (ASF) under one or more
 * contributor license agreements.  See the NOTICE file distributed with
 * this work for additional information regarding copyright ownership.  The
 * ASF licenses this file to you under the Apache License, Version 2.0 (the
 * "License"); you may not use this file except in compliance with the
 * License.  You may obtain a copy of the License at
 *
 *   http://www.apache.org/licenses/LICENSE-2.0
 *
 * Unless required by applicable law or agreed to in writing, software
 * distributed under the License is distributed on an "AS IS" BASIS, WITHOUT
 * WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.  See the
 * License for the specific language governing permissions and limitations
 * under the License.
 *
 ****************************************************************************/

/****************************************************************************
 * Included Files
 ****************************************************************************/

#include <tinyara/config.h>

#include <stdint.h>
#include <assert.h>

#include <tinyara/sched.h>
#include <tinyara/tls.h>
#include <tinyara/pthread.h>
#include <debug.h>

/* TLS cleanup-slot sanity window: all valid code on this target lives in
 * the flash XIP aperture (kernel 0x0c000000.., user binaries 0x0e......).
 * A cleaner outside it means the tls_info (which sits at the base of the
 * task's stack allocation) has been trampled, usually by a stack overflow
 * of the task itself. */

#define TLS_CLEANER_ADDR_MIN  0x0c000000
#define TLS_CLEANER_ADDR_MAX  0x10000000

/****************************************************************************
 * Public Functions
 ****************************************************************************/

void tls_cleanup_push(FAR struct tls_info_s *tls,
                      tls_cleanup_t routine, FAR void *arg)
{
	DEBUGASSERT(tls != NULL);
	DEBUGASSERT(tls->tl_tos < CONFIG_TLS_NCLEANUP);

	/* Never record a NULL cleaner: a NULL slot later executed by
	 * tls_cleanup_pop() is a branch to address zero. */

	if (tls == NULL || routine == NULL) {
		return;
	}

	if (tls->tl_tos < CONFIG_TLS_NCLEANUP) {
		unsigned int ndx = tls->tl_tos;

		tls->tl_tos++;
		tls->tl_stack[ndx].tc_cleaner = routine;
		tls->tl_stack[ndx].tc_arg = arg;
	}
}

void tls_cleanup_pop(FAR struct tls_info_s *tls, int execute)
{
	DEBUGASSERT(tls != NULL);

	if (tls->tl_tos > 0) {
		unsigned int ndx;

		/* Get the index to the last cleaner pushed onto the stack.
		 * A corrupted/overflowed TLS block can hold an absurd tl_tos
		 * (observed: 112 with CONFIG_TLS_NCLEANUP=4); reject it before
		 * tls->tl_stack[ndx] is even addressed, otherwise popall()
		 * walks out of the tls_info block reading arbitrary memory.
		 */

		ndx = tls->tl_tos - 1;
		if (ndx >= CONFIG_TLS_NCLEANUP) {
#ifdef __KERNEL__
			lowsyslog("<TLS>bados ndx=%u tls=%08x fn=%08x arg=%08x\n",
				  (unsigned int)ndx,
				  (unsigned)(uintptr_t)tls,
				  (unsigned)(uintptr_t)tls->tl_stack[0].tc_cleaner,
				  (unsigned)(uintptr_t)tls->tl_stack[0].tc_arg);
#endif
			tls->tl_tos = 0;
			return;
		}
		DEBUGASSERT(ndx < CONFIG_TLS_NCLEANUP);

		/* Should we execute the cleanup routine at the top of the stack? */

		if (execute != 0) {
			FAR struct tls_cleanup_s *cb;

			/* Yes..  Execute the clean-up routine - but only if the
			 * slot still holds a plausible code pointer.  The tls_info
			 * block lives at the base of the task's stack allocation;
			 * a stack overflow (or a corrupted tcb->stack_alloc_ptr)
			 * can overwrite tl_stack[] with data, and the raw call
			 * then branches into nowhere (observed: BLX 0x80000000
			 * prefetch abort on heapinfo task exit).
			 */

			cb = &tls->tl_stack[ndx];

			if ((uintptr_t)cb->tc_cleaner >= TLS_CLEANER_ADDR_MIN &&
			    (uintptr_t)cb->tc_cleaner <  TLS_CLEANER_ADDR_MAX) {
				cb->tc_cleaner(cb->tc_arg);
			} else {
#ifdef __KERNEL__
				lowsyslog("<TLS>badcleaner ndx=%u fn=%08x arg=%08x\n",
					  (unsigned int)ndx,
					  (unsigned)(uintptr_t)cb->tc_cleaner,
					  (unsigned)(uintptr_t)cb->tc_arg);
#endif
			}
		}

		tls->tl_tos = ndx;
	}
}

void tls_cleanup_popall(FAR struct tls_info_s *tls)
{
	DEBUGASSERT(tls != NULL);

	while (tls->tl_tos > 0) {
		tls_cleanup_pop(tls, 1);
	}
}
