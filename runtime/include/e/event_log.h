#ifndef SWAN_EVENT_LOG_H
#define SWAN_EVENT_LOG_H

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/* e's packed event stream is a byte-contiguous sequence with no alignment
 * padding. Multi-byte integers are encoded little-endian.
 *
 * EMPTY:  [tag]
 * WORD:   [tag][u32 id][u8 byte_length][UTF-8 bytes]
 * MOVE:   [tag][i32 x][i32 y]
 * SAY:    [tag][u8 byte_length][UTF-8 bytes]
 * TICK:   [tag][u32 tick]
 * QUIT:   [tag]
 */
typedef enum eEventTag {
    SWAN_EVENT_EMPTY = 0,
    SWAN_EVENT_WORD = 1,
    SWAN_EVENT_MOVE = 2,
    SWAN_EVENT_SAY = 3,
    SWAN_EVENT_TICK = 4,
    SWAN_EVENT_QUIT = 5
} eEventTag;

typedef struct eEventLog {
    uint8_t *data;
    size_t size;
    size_t capacity;
} eEventLog;

typedef struct eEventView {
    eEventTag tag;
    uint32_t id;
    int32_t x;
    int32_t y;
    uint32_t tick;
    const uint8_t *text;
    uint8_t text_length;
} eEventView;

typedef struct eEventIterator {
    const uint8_t *data;
    size_t size;
    size_t offset;
} eEventIterator;

/* The caller owns storage and must keep it alive for the log's lifetime.
 * Append returns 0 on success and -1 for invalid input or insufficient space. */
void e_event_log_init(eEventLog *log, uint8_t *storage, size_t capacity);
void e_event_log_clear(eEventLog *log);
int e_event_log_append_empty(eEventLog *log);
int e_event_log_append_word(eEventLog *log, uint32_t id,
                               const char *text, size_t length);
int e_event_log_append_move(eEventLog *log, int32_t x, int32_t y);
int e_event_log_append_say(eEventLog *log, const char *text, size_t length);
int e_event_log_append_tick(eEventLog *log, uint32_t tick);
int e_event_log_append_quit(eEventLog *log);

void e_event_iterator_init(eEventIterator *iterator, const uint8_t *data,
                              size_t size);
/* Returns 1 for an event, 0 at end, and -1 for a malformed/truncated stream. */
int e_event_iterator_next(eEventIterator *iterator, eEventView *event);

#ifdef __cplusplus
}
#endif
#endif
