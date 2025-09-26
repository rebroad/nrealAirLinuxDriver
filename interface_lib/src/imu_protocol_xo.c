#include "imu_protocol.h"
#include "device_imu.h"
#include "imu_protocol.h"

#include <hidapi/hidapi.h>
#include <string.h>
#include <stdio.h>
#include <stdlib.h>
#include <math.h>

#include <xreal_one_driver.h>

typedef struct {
    XrealOneHandle* h;
} xo_ctx;

static bool xo_open_impl(device_imu_type* device, struct hid_device_info* info) {
    #ifndef NDEBUG
        printf("[xreal_one] Found IMU device pid=0x%x\n", info->product_id);
    #endif

    (void)device;
    xo_ctx* ctx = (xo_ctx*)malloc(sizeof(xo_ctx));
    if (!ctx) return false;
    ctx->h = xo_new();
    if (!ctx->h) { free(ctx); return false; }
    device->handle = ctx; // store context in handle for symmetry
    return true;
}

static void xo_close_impl(device_imu_type* device) {
    if (!device->handle) return;
    xo_ctx* ctx = (xo_ctx*)device->handle;
    if (ctx->h) xo_free(ctx->h);
    free(ctx);
    device->handle = NULL;
}

static bool xo_start_stream(device_imu_type* dev) { (void)dev; return true; }
static bool xo_stop_stream(device_imu_type* dev) { (void)dev; return true; }
static bool xo_get_static_id(device_imu_type* dev, uint32_t* out_id) { if (out_id) *out_id = 0; return true; }
static bool xo_load_calibration_json(device_imu_type* dev, uint32_t* len, char** data) { (void)dev; if(len) *len=0; if(data) *data=NULL; return false; }

static int xo_next_sample(device_imu_type* device, struct imu_sample* out, int timeout_ms) {
    (void)timeout_ms;
    xo_ctx* ctx = (xo_ctx*)device->handle;
    XOImu imu = {0};
    int rc = xo_next(ctx->h, &imu);
    if (rc != 0) return rc; // negative on error or non-zero
    memset(out, 0, sizeof(*out));
    out->gx = imu.gyro[0];
    out->gy = imu.gyro[1];
    out->gz = imu.gyro[2];
    out->ax = imu.accel[0];
    out->ay = imu.accel[1];
    out->az = imu.accel[2];
    out->mx = out->my = out->mz = NAN; // XO protocol doesn't provide mag
    out->temperature_c = NAN;
    out->timestamp_ns = imu.timestamp * 1000000; // incoming value in ms, convert to ns
    out->flags = 0;
    return 1;
}

const imu_protocol imu_protocol_xreal_one = {
    .open = xo_open_impl,
    .close = xo_close_impl,
    .start_stream = xo_start_stream,
    .stop_stream = xo_stop_stream,
    .get_static_id = xo_get_static_id,
    .load_calibration_json = xo_load_calibration_json,
    .next_sample = xo_next_sample,
};
