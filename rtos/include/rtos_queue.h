#ifndef RTOS_QUEUE_H
#define RTOS_QUEUE_H

/**
 * @file
 * @brief Queue of 32-bit items in a caller-provided ring.
 *
 * Do not wait on a queue while holding a mutex or inside rtos_crit_enter.
 */

#include <stdbool.h>
#include <stdint.h>

#include "rtos_task.h"

/** @brief Queue state. Fields are kernel-owned; use the calls below. */
typedef struct {
    uint32_t *buf;         /**< caller-provided ring buffer */
    rtos_tcb_t *recv_wait; /**< receivers waiting (the ring is empty) */
    rtos_tcb_t *send_wait; /**< senders waiting (the ring is full) */
    uint8_t depth;         /**< size of buf */
    uint8_t head;          /**< index of the oldest item */
    uint8_t count;         /**< number of items in buf */
    uint8_t peak;          /**< most items buf has held since init */
} rtos_queue_t;

/**
 * @brief Initialize an empty queue with buf[depth].
 *
 * @param q     Queue to initialize.
 * @param buf   Ring storage.
 * @param depth Items @p buf holds.
 */
void rtos_queue_init(rtos_queue_t *q, uint32_t *buf, uint8_t depth);

/**
 * @brief Send item to the queue.
 *
 * Waits up to @p timeout_ticks for a free slot. If a receiver is already
 * waiting, @p item goes straight to it instead of into the ring.
 *
 * @param q             Queue to send to.
 * @param item          Value to send.
 * @param timeout_ticks Ticks to wait for a free slot. 0 tries once and never
 *                      blocks, RTOS_WAIT_FOREVER waits without a countdown.
 *
 * @note Can be called from any context when @p timeout_ticks is 0, otherwise
 *       from the running task only.
 *
 * @retval true  Sent.
 * @retval false Timed out, or the single try failed.
 */
bool rtos_queue_send(rtos_queue_t *q, uint32_t item, uint32_t timeout_ticks);

/**
 * @brief Receive the oldest item, waiting up to @p timeout_ticks.
 *
 * @param[in]  q             Queue to receive from.
 * @param[out] item          Receives the item on success.
 * @param[in]  timeout_ticks 0 tries once, RTOS_WAIT_FOREVER waits without a
 *                           countdown.
 *
 * @note Task context only.
 *
 * @retval true  Received.
 * @retval false Timed out, or the single try failed.
 */
bool rtos_queue_recv(rtos_queue_t *q, uint32_t *item, uint32_t timeout_ticks);

/** @brief Items stored in the ring. */
uint8_t rtos_queue_count(const rtos_queue_t *q);

/** @brief Free slots in the ring. */
uint8_t rtos_queue_space(const rtos_queue_t *q);

/**
 * @brief Most items the ring has held since init.
 *
 * An item that goes straight to a waiting receiver never enters the ring, so
 * it does not count.
 */
uint8_t rtos_queue_peak(const rtos_queue_t *q);

#endif /* RTOS_QUEUE_H */
