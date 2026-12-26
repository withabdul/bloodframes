#ifndef BFGPU_LANE_H
#define BFGPU_LANE_H
#include <stddef.h>
#include <stdint.h>

typedef struct Blob { size_t size; uint8_t data[]; } Blob;
typedef struct { double n; Blob *blob; } Cell;

typedef struct GpuFrame {
    uint8_t *pixels;
    int width, height, refs;
    volatile long busy;
    struct GpuFrame *next;
} GpuFrame;

enum { EVENT_ERROR = 1, EVENT_SCOPE, EVENT_SHADER, EVENT_ADAPTER, EVENT_DEVICE, EVENT_CRASH };

typedef struct Event {
    struct Event *next;
    int kind;
    double a, b, mark;
    size_t size;
    char text[];
} Event;

enum { RUN_BATCH = 1, RUN_SHOOT, RUN_SETTLE, RUN_READ, RUN_OPEN, RUN_CLOSE };

typedef struct {
    int kind;
    Cell *cells;
    size_t count;
    uint64_t bytes;
    GpuFrame *frame;
    int opaque, slow;
    uint32_t thing;
    uint64_t from, size;
    uint8_t *out;
} Work;

typedef struct Lane Lane;

void lane_prefer(const uint8_t *folder, size_t length, int warp);
Lane *lane_open(char *message, size_t capacity);
void lane_close(Lane *lane);
uint64_t lane_post(Lane *lane, Work work);
int lane_wait(Lane *lane, uint64_t serial);
int lane_is_dead(Lane *lane);
Event *lane_events(Lane *lane);
void lane_free_cells(Cell *cells, size_t count);

#endif
