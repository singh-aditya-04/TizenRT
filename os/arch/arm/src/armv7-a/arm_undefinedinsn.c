/****************************************************************************
 *
 * Copyright 2023 Samsung Electronics All Rights Reserved.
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
 * arch/arm/src/armv7-a/arm_undefinedinsn.c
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
#include <debug.h>

#include <tinyara/arch.h>
#include <tinyara/security_level.h>
#include <sched/sched.h>

#include "arm_internal.h"

/****************************************************************************
 * Public Functions
 ****************************************************************************/

/****************************************************************************
 * Name: arm_undefinedinsn
 ****************************************************************************/

uint32_t *arm_undefinedinsn(uint32_t *regs)
{
	struct tcb_s *tcb = this_task();

	tcb->xcp.regs = regs;
	up_set_interrupt_context(true);

	/* Minimal context for a fault that panics before logtask can drain
	 * buffered syslog (and independent of the security-level gate):
	 * without this the boot log shows only "<AS>?:0 panic". */

	lowsyslog("<UI>pc=%08x lr=%08x sp=%08x psr=%08x pid=%d name=%s\n",
		  (unsigned)regs[REG_PC], (unsigned)regs[REG_LR],
		  (unsigned)regs[REG_SP], (unsigned)regs[REG_CPSR],
		  (int)tcb->pid, (tcb->name && tcb->name[0]) ? tcb->name : "?");
	if ((regs[REG_PC] >= 0x0c000000 && regs[REG_PC] < 0x10000000) ||
	    (regs[REG_PC] >= 0x60000000 && regs[REG_PC] < 0x64000000)) {
		if (regs[REG_CPSR] & 0x20) {
			lowsyslog("<UI>insn=%04x (thumb)\n",
				  *(FAR uint16_t *)regs[REG_PC]);
		} else {
			lowsyslog("<UI>insn=%08x (arm)\n",
				  *(FAR uint32_t *)regs[REG_PC]);
		}
	}

	/* Do not print the abort detail if the security level is high. */

	if (!IS_SECURE_STATE()) {
		if (regs[REG_PC] >= (uint32_t)_stext && regs[REG_PC] < (uint32_t)_etext) {
			_alert("Undefined instruction at 0x%" PRIx32 ": 0x%" PRIx32 "\n",
			       regs[REG_PC], *(uint32_t *)regs[REG_PC]);
		} else {
			_alert("Undefined instruction at 0x%" PRIx32 "\n", regs[REG_PC]);
		}
	}

	PANIC_WITH_REGS("panic", regs);
	return regs; /* To keep the compiler happy */
}
