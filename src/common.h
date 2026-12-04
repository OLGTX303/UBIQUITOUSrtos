#ifndef UWB_COMMON_H
#define UWB_COMMON_H
#include <stdint.h>
#define BROKER_NAME "greenhouse_broker"
#define ACTUATOR_NAME "greenhouse_actuator"
#define AUTH_TOKEN 0x514E5838u
#define ANCHORS 4
#define MAX_FRAMES 50
#define MSG_RANGE 1
#define MSG_TELEMETRY 2
#define MSG_STOP 3
#define MSG_CONTROL 4
#define MSG_CONTROL_STOP 5
typedef struct {
    int type;
    uint32_t token;
    uint32_t seq;
    uint32_t nlos_mask; /* Synthetic channel-state classifier output. */
    double range[ANCHORS];
    double truth_x, truth_y; /* SIL instrumentation only. */
    uint32_t checksum;
} RangeMsg;
typedef struct {
    int type;
    uint32_t seq;
    double raw_x, raw_y, fixed_x, fixed_y;
    double truth_x, truth_y;
    int outlier_rejected;
} PositionReply;
typedef struct { int type; uint32_t seq; unsigned queue_depth; } TelemetryMsg;
typedef struct { int type; uint32_t seq; double x, y; int stop; } ControlMsg;
typedef struct { int ok; } Ack;
uint32_t range_checksum(const RangeMsg *m);
int estimate_xy(const double ranges[ANCHORS], int omit, double *x, double *y);
#endif
