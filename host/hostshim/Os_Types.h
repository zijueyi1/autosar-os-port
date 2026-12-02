/*
 * Parse-only stand-in for the generator's <Os_Types.h>.
 *
 * Copyright 2026 Evan Yi
 * Licensed under the Apache License, Version 2.0 (see LICENSE).
 *
 * WHY THIS FILE EXISTS
 * --------------------
 * The framework headers take their base types from a header the
 * configuration generator emits (Os_Types.h). Without it, no framework header
 * parses at all, so a host unit could not include one. This file supplies the
 * names and nothing else.
 *
 * WHAT IT IS NOT
 * --------------
 *  - It is not the generator's header, and it does not claim to reproduce it.
 *  - The numeric values in the E_OS_* block below are PARSE PLACEHOLDERS. The
 *    real extended status codes are defined by the AUTOSAR CP type set that the
 *    generator emits, and those values are not in this repository. No unit in
 *    this repository asserts on any of them: the status-code algebra that IS
 *    asserted lives in host/include/hk_status.h, where the OSEK/ISO 17356-3 base
 *    codes are spelled HK_E_* and are independent of this file.
 *    If a unit ever needs a real extended code, the honest move is to derive it
 *    from the generator output, not from here.
 *  - It defines no behaviour: no function, no macro that evaluates anything.
 *
 * The reason both halves can coexist without contradiction: a header needs the
 * *names* to parse; a test needs the *values* to assert. Only the second is a
 * claim about the system, and this file makes no claim about the system.
 */

#ifndef OS_TYPES_H
#define OS_TYPES_H

#include <stdint.h>

/* Base types used across the framework headers (AUTOSAR CP naming). */
typedef uint8_t StatusType;
typedef uint16_t EventMaskType;
typedef uint16_t TaskType;
typedef uint16_t CounterType;
typedef uint16_t ScheduleTableType;
typedef uint16_t ApplicationType;
typedef uint16_t ApplicationIDType;
typedef uint16_t ResourceType;
typedef uint16_t AlarmType;
typedef uint32_t TickType;
typedef uint32_t TickRefType;
typedef uint32_t DeviateType;
typedef uint8_t CoreIdType;
typedef uint8_t OsObjIndexType;
typedef uint8_t OSServiceIdType;
typedef uint32_t ScheduleTableStatusRefType;
typedef uint32_t TaskRefType;
typedef uint32_t TaskStateRefType;
typedef uint32_t EventMaskRefType;
typedef uint32_t ApplicationStateRefType;
typedef uint8_t InterruptType;
typedef uint8_t ISRType;
typedef uint8_t SpinlockIdType;

/* Return type of TryToGetSpinlock (AUTOSAR CP: enum). */
typedef enum {
	TRY_TO_GET_SPINLOCK_SUCCESS = 0,
	TRY_TO_GET_SPINLOCK_NOT_SUCCESS = 1
} TryToGetSpinlockType;

/* Integer aliases the framework uses as its own spellings. These are the names
 * the generator's header provides (u8_t-style and uint32-style both appear in the
 * framework, so both are declared here); they are aliases only. */
typedef uint8_t u8_t;
typedef uint16_t u16_t;
typedef uint32_t u32_t;
typedef uint8_t uint8;
typedef uint16_t uint16;
typedef uint32_t uint32;
typedef uint64_t uint64;
typedef int8_t sint8;
typedef int16_t sint16;
typedef int32_t sint32;
typedef int64_t sint64;

/* AUTOSAR CP boolean. */
typedef uint8_t boolean;
#ifndef TRUE
#define TRUE ((boolean)1U)
#endif
#ifndef FALSE
#define FALSE ((boolean)0U)
#endif

/* Startup hook argument type (AUTOSAR OS-Application support). */
typedef uint8_t AppModeType;

/* Schedule-table status value type (AUTOSAR CP ScheduleTableStatusType). */
typedef uint8_t ScheduleTableStatusType;

/* Schedule-table state enum tag used by struct os_schedtable_inst. */
enum ScheduleTableStatus {
	SCHEDULETABLE_STOPPED = 0,
	SCHEDULETABLE_NEXT,
	SCHEDULETABLE_WAITING,
	SCHEDULETABLE_RUNNING,
	SCHEDULETABLE_RUNNING_AND_SYNCHRONOUS
};

/* Parse placeholders: see the header comment. The first nine are the OSEK /
 * ISO 17356-3 base codes, which ARE standard; the rest are names only. */
enum {
	E_OK = 0,
	E_OS_ACCESS = 1,
	E_OS_CALLEVEL = 2,
	E_OS_ID = 3,
	E_OS_LIMIT = 4,
	E_OS_NOFUNC = 5,
	E_OS_RESOURCE = 6,
	E_OS_STATE = 7,
	E_OS_VALUE = 8,
	/* names only from here on */
	E_OS_SERVICEID,
	E_OS_ILLEGAL_ADDRESS,
	E_OS_STACKFAULT,
	E_OS_PROTECTION_MEMORY,
	E_OS_PROTECTION_TIME,
	E_OS_PROTECTION_ARRIVAL,
	E_OS_PROTECTION_RATE,
	E_OS_PROTECTION_EXCEPTION,
	E_OS_PROTECTION_LOCKED,
	E_OS_CORE,
	E_OS_SPINLOCK,
	E_OS_DISABLEDINT,
	E_OS_MISSINGEND,
	E_OS_DISALLOWEDINT,
	E_OS_SYS_STACK,
	E_OS_INTERFERENCE_DEADLOCK,
	E_OS_NESTING_DEADLOCK,
	E_OS_PARAM_POINTER,
	E_OS_NOTFOUND,
	E_OS_TIMEOUT,
	E_OS_RATE,
	E_OS_ILLEGAL,
	E_OS_CRC,
	E_OS_FIFO_FULL,
	E_OS_FIFO_EMPTY,
	E_OS_QUEUE_FULL,
	E_OS_QUEUE_EMPTY,
	E_OS_QUEUE_OVERWRITTEN,
	E_OS_QUEUE_NOCMPFUNC,
	E_OS_IOC_UNAVAILABLE,
	E_OS_IOC_LOST_DATA,
	E_OS_IOC_NO_DATA,
	E_OS_IOC_INVALID_CLASS,
	E_OS_IOC_CHECK_FAILED,
	E_OS_IPICALL_UNAVAILABLE,
	E_OS_IPICALL_OVERFLOW,
	E_OS_INT_API_OVERFLOW,
	E_OS_INT_API_ORDER
};

#endif /* OS_TYPES_H */
