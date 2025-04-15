// SPDX-License-Identifier: GPL-2.0
/*
 * Simple doubly linked list implementation.
 *
 * Some of the internal functions ("__xxx") are useful when
 * manipulating whole lists rather than single entries, as
 * sometimes we already know the next/prev entries and we can
 * generate better code by using them directly rather than
 * using the generic single-entry routines.
 *
 * Copyright (c) 2023 Rockchip Electronics Co., Ltd
 */
#ifndef __OSAL_INCLUDE_RC_LIST_H__
#define __OSAL_INCLUDE_RC_LIST_H__

#include "rc_type.h"

struct rc_list_head {
    struct rc_list_head *next, *prev;
};

#define RC_LIST_HEAD_INIT(name) { &(name), &(name) }
#define RC_LIST_HEAD(name) \
    struct rc_list_head name = RC_LIST_HEAD_INIT(name)

#define RC_LIST_POISON1  ((void *)0x00100100)
#define RC_LIST_POISON2  ((void *)0x00200200)

static inline void RC_INIT_LIST_HEAD(struct rc_list_head *list)
{
    list->next = list;
    list->prev = list;
}

/**
 * @brief Insert a new entry between two known consecutive entries
 *
 * @note This is only for internal list manipulation where we know
 * the prev/next entries already!
 */
static inline void __rc_list_add(struct rc_list_head *new,
                  struct rc_list_head *prev,
                  struct rc_list_head *next)
{
    next->prev = new;
    new->next = next;
    new->prev = prev;
    prev->next = new;
}

/**
 * @brief add a new entry
 *
 * @details Insert a new entry after the specified head.
 *  This is good for implementing stacks.
 *
 * @param new: new entry to be added
 * @param head: list head to add it after
 */
static inline void
rc_list_add(struct rc_list_head *new, struct rc_list_head *head)
{
    __rc_list_add(new, head, head->next);
}

/**
 * @brief add a new entry in tail
 *
 * @details Insert a new entry before the specified head.
 *  This is useful for implementing queues.
 *
 * @param new: new entry to be added
 * @param head: list head to add it before
 */
static inline void
rc_list_add_tail(struct rc_list_head *new, struct rc_list_head *head)
{
    __rc_list_add(new, head->prev, head);
}

/**
 * @brief Delete a list entry by making the prev/next entries point to each other
 *
 * @note This is only for internal list manipulation where we know the prev/next
 *  entries already!
 */
static inline void
__rc_list_del(struct rc_list_head *prev, struct rc_list_head *next)
{
    next->prev = prev;
    prev->next = next;
}

/**
 * @brief deletes entry from list
 *
 * @note list_empty() on entry does not return true after this, the entry is
 * in an undefined state.
 *
 * @param entry: the element to delete from the list
 */
static inline void __rc_list_del_entry(struct rc_list_head *entry)
{
    __rc_list_del(entry->prev, entry->next);
}

static inline void rc_list_del(struct rc_list_head *entry)
{
    __rc_list_del(entry->prev, entry->next);
    entry->next = RC_LIST_POISON1;
    entry->prev = RC_LIST_POISON2;
}

/**
 * @brief replace old entry by new one
 *
 * @note If @old was empty, it will be overwritten
 *
 * @param old: the element to be replaced
 * @param new: the new element to insert
 */
static inline void rc_list_replace(struct rc_list_head *old,
                struct rc_list_head *new)
{
    new->next = old->next;
    new->next->prev = new;
    new->prev = old->prev;
    new->prev->next = new;
}

static inline void rc_list_replace_init(struct rc_list_head *old,
                    struct rc_list_head *new)
{
    rc_list_replace(old, new);
    RC_INIT_LIST_HEAD(old);
}

/**
 * @brief deletes entry from list and reinitialize it
 *
 * @param entry: the element to delete from the list
 */
static inline void rc_list_del_init(struct rc_list_head *entry)
{
    __rc_list_del_entry(entry);
    RC_INIT_LIST_HEAD(entry);
}

/**
 * @brief delete from one list and add as another's head
 *
 * @param list: the entry to move
 * @param head: the head that will precede our entry
 */
static inline void
rc_list_move(struct rc_list_head *list, struct rc_list_head *head)
{
    __rc_list_del_entry(list);
    rc_list_add(list, head);
}

/**
 * @brief delete from one list and add as another's tail
 *
 * @param list: the entry to move
 * @param head: the head that will follow our entry
 */
static inline void rc_list_move_tail(struct rc_list_head *list,
                  struct rc_list_head *head)
{
    __rc_list_del_entry(list);
    rc_list_add_tail(list, head);
}

/**
 * @brief tests whether @list is the last entry in list @head
 *
 * @param list: the entry to test
 * @param head: the head of the list
 */
static inline int rc_list_is_last(const struct rc_list_head *list,
                const struct rc_list_head *head)
{
    return list->next == head;
}

/**
 * @brief tests whether a list is empty
 *
 * @param head: the list to test
 */
static inline int rc_list_empty(const struct rc_list_head *head)
{
    return head->next == head;
}

/**
 * @brief get the struct for this entry
 *
 * @param ptr: the &struct list_head pointer
 * @param type: the type of the struct this is embedded in
 * @param member: the name of the list_struct within the struct
 */
#define rc_list_entry(ptr, type, member) \
    rc_container_of(ptr, type, member)

/**
 * @brief get the first element from a list
 *
 * @note that list is expected to be not empty
 *
 * @param ptr: the list head to take the element from
 * @param type: the type of the struct this is embedded in
 * @param member: the name of the list_struct within the struct
 */
#define rc_list_first_entry(ptr, type, member) \
    rc_list_entry((ptr)->next, type, member)

/**
 * @brief iterate over a list
 *
 * @param pos: the &struct list_head to use as a loop cursor.
 * @param head: the head for your list.
 */
#define rc_list_for_each(pos, head) \
    for (pos = (head)->next; pos != (head); pos = pos->next)

/**
 * @brief iterate over a list backwards
 *
 * @param pos: the &struct list_head to use as a loop cursor.
 * @param head: the head for your list.
 */
#define rc_list_for_each_prev(pos, head) \
    for (pos = (head)->prev; pos != (head); pos = pos->prev)

/**
 * @brief iterate over a list safe against removal of list entry
 *
 * @param pos: the &struct list_head to use as a loop cursor.
 * @param n: another &struct list_head to use as temporary storage
 * @param head: the head for your list.
 */
#define rc_list_for_each_safe(pos, n, head) \
    for (pos = (head)->next, n = pos->next; pos != (head); \
        pos = n, n = pos->next)

/**
 * @brief iterate over a list backwards safe against removal of list entry
 *
 * @param pos: the &struct list_head to use as a loop cursor.
 * @param n: another &struct list_head to use as temporary storage
 * @param head: the head for your list.
 */
#define rc_list_for_each_prev_safe(pos, n, head) \
    for (pos = (head)->prev, n = pos->prev; \
         pos != (head); \
         pos = n, n = pos->prev)

/**
 * @brief iterate over list of given type
 *
 * @param pos: the type * to use as a loop cursor.
 * @param head: the head for your list.
 * @param member: the name of the list_struct within the struct.
 */
#define rc_list_for_each_entry(pos, head, member)                \
    for (pos = rc_list_entry((head)->next, __typeof__(*pos), member);    \
         &pos->member != (head);     \
         pos = rc_list_entry(pos->member.next, __typeof__(*pos), member))

/**
 * @brief iterate backwards over list of given type.
 *
 * @param pos: the type * to use as a loop cursor.
 * @param head: the head for your list.
 * @param member: the name of the list_struct within the struct.
 */
#define rc_list_for_each_entry_reverse(pos, head, member)            \
    for (pos = rc_list_entry((head)->prev, __typeof__(*pos), member);    \
         &pos->member != (head);     \
         pos = rc_list_entry(pos->member.prev, __typeof__(*pos), member))

/**
 * @brief iterate over list of given type safe against removal of list entry
 *
 * @param pos: the type * to use as a loop cursor.
 * @param n: another type * to use as temporary storage
 * @param head: the head for your list.
 * @param member: the name of the list_struct within the struct.
 */
#define rc_list_for_each_entry_safe(pos, n, head, member)            \
    for (pos = rc_list_entry((head)->next, __typeof__(*pos), member),    \
        n = rc_list_entry(pos->member.next, __typeof__(*pos), member);    \
         &pos->member != (head);                     \
         pos = n, n = rc_list_entry(n->member.next, __typeof__(*n), member))

/**
 * @brief iterate backwards over list safe against removal
 *
 * @details Iterate backwards over list of given type, safe against removal
 *  of list entry.
 *
 * @param pos: the type * to use as a loop cursor.
 * @param n: another type * to use as temporary storage
 * @param head: the head for your list.
 * @param member: the name of the list_struct within the struct.
 */
#define rc_list_for_each_entry_safe_reverse(pos, n, head, member)        \
    for (pos = rc_list_entry((head)->prev, __typeof__(*pos), member),    \
        n = rc_list_entry(pos->member.prev, __typeof__(*pos), member);    \
         &pos->member != (head);                     \
         pos = n, n = rc_list_entry(n->member.prev, __typeof__(*n), member))

#endif  // __OSAL_INCLUDE_RC_LIST_H__
