/*
 * Copyright 2026 Evan Yi
 * Licensed under the Apache License, Version 2.0 (see LICENSE).
 *
 * Host self-check for the framework's intrusive last-pointer list.
 *
 * This unit deliberately includes inc/hkos_list.h directly rather
 * than a host-side copy of it. That is the whole point of the exercise: the code
 * under test is the framework's code, and what the host adds is only the type
 * declarations the generator would normally supply (see
 * host/hostshim/Os_Types.h and the note in docs/BUILD-NOTES.md).
 *
 * What it therefore proves: this header carries no operating-system dependency
 * beyond a handful of standard type names. What it does not prove: anything
 * about the framework's behaviour that needs NuttX, the generator output or a
 * target core.
 */

#include <stdio.h>

#include "hk_check.h"

/* Porting note, discovered while making this header compile on the host:
 * hkos_types.h typedefs `register_t` as uintptr_t, while Darwin/BSD system
 * headers (<arm/types.h>, reached through <stdio.h>) already typedef it as
 * int64_t. The register_t typedef itself is left untouched - the
 * collision is a real portability issue on BSD-derived systems, not a mistake to
 * silently patch here. This scoped rename keeps the two apart inside this
 * translation unit only. */
#define register_t hkos_register_t
#include "hkos_list.h"
#undef register_t

struct hk_item {
	int key;
	os_list_node_t node;
};

int hk_list_selftest(void)
{
	os_list_t list;
	struct hk_item items[3];
	os_list_node_t *node;
	int walked = 0;

	hk_check_reset();

	/* An initialised list is empty and has no head. */
	os_list_init_empty(&list);
	HK_CHECK(OS_LIST_IS_EMPTY(&list));
	HK_CHECK(OS_LIST_LAST(&list) == NULL);

	/* Append preserves arrival order: the tail is the newest node, and walking
	 * back through prev recovers insertion order 0,1,2. */
	for (int i = 0; i < 3; i++) {
		items[i].key = i;
		items[i].node.next = NULL;
		items[i].node.prev = NULL;
		os_list_append(&list, &items[i].node);
	}
	HK_CHECK(!OS_LIST_IS_EMPTY(&list));
	HK_CHECK(OS_LIST_LAST(&list) == &items[2].node);
	HK_CHECK(items[2].node.prev == &items[1].node);

	node = OS_LIST_LAST(&list);
	walked = 2;
	while (node != NULL) {
		struct hk_item *item = OS_LIST_ENTRY(node, struct hk_item, node);

		HK_CHECK(item->key == walked);
		walked--;
		node = node->prev;
	}
	HK_CHECK(walked == -1);

	/* Removing the middle node closes the chain without touching the tail. */
	os_list_remove(&list, &items[1].node);
	HK_CHECK(OS_LIST_LAST(&list) == &items[2].node);
	HK_CHECK(items[0].node.next == &items[2].node);
	HK_CHECK(items[2].node.prev == &items[0].node);

	/* Removing the tail moves the list tail pointer back one node. */
	os_list_remove(&list, &items[2].node);
	HK_CHECK(OS_LIST_LAST(&list) == &items[0].node);
	HK_CHECK(items[0].node.next == NULL);

	/* Insert-after requires a successor on the anchor node: re-adding the middle
	 * element between items[0] and items[2] restores 0,1,2 order and must not
	 * disturb the tail pointer. */
	os_list_append(&list, &items[1].node);
	os_list_append(&list, &items[2].node);
	os_list_remove(&list, &items[1].node);
	os_list_insert(&items[0].node, &items[1].node);
	HK_CHECK(items[0].node.next == &items[1].node);
	HK_CHECK(items[1].node.prev == &items[0].node);
	HK_CHECK(items[1].node.next == &items[2].node);
	HK_CHECK(items[2].node.prev == &items[1].node);
	HK_CHECK(OS_LIST_LAST(&list) == &items[2].node);

	/* Drain from the tail backwards, the only removal shape the framework
	 * performs on a last-pointer list, and confirm the empty state returns. */
	os_list_remove(&list, &items[2].node);
	os_list_remove(&list, &items[1].node);
	os_list_remove(&list, &items[0].node);
	HK_CHECK(OS_LIST_IS_EMPTY(&list));

	return hk_check_failures();
}
