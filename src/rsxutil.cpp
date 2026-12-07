#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <malloc.h>

#include <ppu-types.h>
#include <rsx/rsx.h>
#include <sysutil/video.h>

#include "rsxutil.h"

#define GCM_LABEL_INDEX 255

static videoResolution res;

gcmContextData *context = NULL;

u32 curr_fb = 0;
static u32 first_fb = 1;

u32 display_width = 0;
u32 display_height = 0;

static u32 depth_pitch = 0;
static u32 depth_offset = 0;
static u32 *depth_buffer = NULL;

static u32 color_pitch = 0;
static u32 color_offset[2] = {0, 0};
static u32 *color_buffer[2] = {NULL, NULL};

static u32 label_value = 1;

static void waitFinish()
{
    rsxSetWriteBackendLabel(
        context,
        GCM_LABEL_INDEX,
        label_value
    );

    rsxFlushBuffer(context);

    while (*(volatile u32 *)gcmGetLabelAddress(GCM_LABEL_INDEX)
           != label_value) {
        usleep(30);
    }

    ++label_value;
}

static void waitRSXIdle()
{
    rsxSetWriteBackendLabel(
        context,
        GCM_LABEL_INDEX,
        label_value
    );

    rsxSetWaitLabel(
        context,
        GCM_LABEL_INDEX,
        label_value
    );

    ++label_value;

    waitFinish();
}

void setRenderTarget(u32 index)
{
    if (context == NULL || index > 1 ||
        color_buffer[index] == NULL) {
        return;
    }

    gcmSurface surface;

    memset(&surface, 0, sizeof(surface));

    surface.colorFormat = GCM_SURFACE_X8R8G8B8;
    surface.colorTarget = GCM_SURFACE_TARGET_0;

    surface.colorLocation[0] = GCM_LOCATION_RSX;
    surface.colorOffset[0] = color_offset[index];
    surface.colorPitch[0] = color_pitch;

    surface.colorLocation[1] = GCM_LOCATION_RSX;
    surface.colorLocation[2] = GCM_LOCATION_RSX;
    surface.colorLocation[3] = GCM_LOCATION_RSX;

    surface.colorOffset[1] = 0;
    surface.colorOffset[2] = 0;
    surface.colorOffset[3] = 0;

    surface.colorPitch[1] = 64;
    surface.colorPitch[2] = 64;
    surface.colorPitch[3] = 64;

    surface.depthFormat = GCM_SURFACE_ZETA_Z16;
    surface.depthLocation = GCM_LOCATION_RSX;
    surface.depthOffset = depth_offset;
    surface.depthPitch = depth_pitch;

    surface.type = GCM_SURFACE_TYPE_LINEAR;
    surface.antiAlias = GCM_SURFACE_CENTER_1;

    surface.width = display_width;
    surface.height = display_height;
    surface.x = 0;
    surface.y = 0;

    rsxSetSurface(context, &surface);
}

int init_screen(void *host_addr, u32 size)
{
    if (host_addr == NULL) {
        return -1;
    }

    if (rsxInit(&context, CB_SIZE, size, host_addr) != 0 ||
        context == NULL) {
        return -2;
    }

    videoState state;

    if (videoGetState(0, 0, &state) != 0) {
        return -3;
    }

    if (videoGetResolution(
            state.displayMode.resolution,
            &res) != 0) {
        return -4;
    }

    videoConfiguration config;
    memset(&config, 0, sizeof(config));

    config.resolution = state.displayMode.resolution;
    config.format = VIDEO_BUFFER_FORMAT_XRGB;
    config.pitch = res.width * sizeof(u32);

    waitRSXIdle();

    if (videoConfigure(0, &config, NULL, 0) != 0) {
        return -5;
    }

    display_width = res.width;
    display_height = res.height;

    gcmSetFlipMode(GCM_FLIP_VSYNC);

    color_pitch = display_width * sizeof(u32);

    color_buffer[0] = (u32 *)rsxMemalign(
        64,
        display_height * color_pitch
    );

    color_buffer[1] = (u32 *)rsxMemalign(
        64,
        display_height * color_pitch
    );

    if (color_buffer[0] == NULL ||
        color_buffer[1] == NULL) {
        return -6;
    }

    if (rsxAddressToOffset(
            color_buffer[0],
            &color_offset[0]) != 0) {
        return -7;
    }

    if (rsxAddressToOffset(
            color_buffer[1],
            &color_offset[1]) != 0) {
        return -8;
    }

    gcmSetDisplayBuffer(
        0,
        color_offset[0],
        color_pitch,
        display_width,
        display_height
    );

    gcmSetDisplayBuffer(
        1,
        color_offset[1],
        color_pitch,
        display_width,
        display_height
    );

    depth_pitch = display_width * sizeof(u32);

    depth_buffer = (u32 *)rsxMemalign(
        64,
        (display_height * depth_pitch) * 2
    );

    if (depth_buffer == NULL) {
        return -9;
    }

    if (rsxAddressToOffset(
            depth_buffer,
            &depth_offset) != 0) {
        return -10;
    }

    curr_fb = 0;
    first_fb = 1;

    return 0;
}

void waitflip()
{
    while (gcmGetFlipStatus() != 0) {
        usleep(200);
    }

    gcmResetFlipStatus();
}

void flip()
{
    if (context == NULL) {
        return;
    }

    if (!first_fb) {
        waitflip();
    } else {
        gcmResetFlipStatus();
    }

    gcmSetFlip(context, curr_fb);
    rsxFlushBuffer(context);
    gcmSetWaitFlip(context);

    curr_fb ^= 1;

    setRenderTarget(curr_fb);

    first_fb = 0;
}

u32 *get_framebuffer(void)
{
    if (curr_fb > 1)
        return NULL;

    return color_buffer[curr_fb];
}

