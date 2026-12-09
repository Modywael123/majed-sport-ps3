#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <malloc.h>

#include <ppu-types.h>
#include <rsx/rsx.h>
#include <sysutil/video.h>

#include "rsxutil.h"

static videoResolution res;
gcmContextData *context = NULL;

u32 curr_fb = 0;
u32 display_width = 0;
u32 display_height = 0;

static u32 color_pitch = 0;
static u32 color_offset = 0;
static u32 *color_buffer = NULL;

static void waitFinish()
{
    static u32 label_value = 1;
    const u8 label_index = 255;

    rsxSetWriteBackendLabel(context, label_index, label_value);
    rsxFlushBuffer(context);

    while (*(volatile u32 *)gcmGetLabelAddress(label_index) != label_value)
        usleep(30);

    ++label_value;
}

int init_screen(void *host_addr, u32 size)
{
    if (host_addr == NULL)
        return -1;

    if (rsxInit(&context, CB_SIZE, size, host_addr) != 0 || context == NULL)
        return -2;

    videoState state;
    if (videoGetState(0, 0, &state) != 0)
        return -3;

    if (videoGetResolution(state.displayMode.resolution, &res) != 0)
        return -4;

    videoConfiguration config;
    memset(&config, 0, sizeof(config));
    config.resolution = state.displayMode.resolution;
    config.format = VIDEO_BUFFER_FORMAT_XRGB;
    config.pitch = res.width * sizeof(u32);

    waitFinish();

    if (videoConfigure(0, &config, NULL, 0) != 0)
        return -5;

    display_width = res.width;
    display_height = res.height;
    color_pitch = display_width * sizeof(u32);

    color_buffer = (u32 *)rsxMemalign(
        64, display_height * color_pitch
    );
    if (color_buffer == NULL)
        return -6;

    if (rsxAddressToOffset(color_buffer, &color_offset) != 0)
        return -7;

    if (gcmSetDisplayBuffer(
            0, color_offset, color_pitch, display_width, display_height
        ) != 0)
        return -8;

    gcmSetFlipMode(GCM_FLIP_VSYNC);

    /* Activate buffer 0 once, then keep it as the only scanout buffer. */
    if (gcmSetFlip(context, 0) != 0)
        return -9;
    rsxFlushBuffer(context);
    gcmSetWaitFlip(context);

    curr_fb = 0;

    /* One fixed scanout buffer for diagnosis: no further buffer swaps. */
    return 0;
}

void setRenderTarget(u32 index)
{
    (void)index;
}

void waitflip(void)
{
    /* No flips are queued in the single-buffer diagnostic build. */
}

void flip(void)
{
    /* Intentionally no-op. ui_draw() updates the single scanout buffer. */
}

u32 *get_framebuffer(void)
{
    return color_buffer;
}
