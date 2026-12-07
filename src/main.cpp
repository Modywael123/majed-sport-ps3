
#include <stdlib.h>
#include <string.h>
#include <malloc.h>

#include <io/pad.h>
#include <sysutil/sysutil.h>

#include "rsxutil.h"
#include "ui.h"

static volatile int exit_requested = 0;

extern "C" {

static void system_callback(
    u64 status,
    u64 param,
    void *userdata
)
{
    if (status == SYSUTIL_EXIT_GAME)
        exit_requested = 1;
}

static void program_exit_callback()
{
    if (context != NULL) {
        gcmSetWaitFlip(context);
        rsxFinish(context, 1);
        context = NULL;
    }
}

}

int main(int argc, char *argv[])
{
    void *host_addr = memalign(1024 * 1024, HOST_SIZE);

    if (host_addr == NULL)
        return 1;

    int screen_result = init_screen(host_addr, HOST_SIZE);

    if (screen_result != 0)
        return 2;

    atexit(program_exit_callback);

    if (sysUtilRegisterCallback(
            SYSUTIL_EVENT_SLOT0,
            system_callback,
            NULL
        ) != SYSUTIL_OK)
        return 3;

    ioPadInit(7);
    ui_init();

    while (!exit_requested) {
        sysUtilCheckCallback();

        padInfo info;
        memset(&info, 0, sizeof(info));

        if (ioPadGetInfo(&info) == PAD_OK && info.status[0]) {
            padData data;
            memset(&data, 0, sizeof(data));

            if (ioPadGetData(0, &data) == PAD_OK &&
                data.len > 0) {
                ui_update(
                    data.BTN_LEFT,
                    data.BTN_RIGHT,
                    data.BTN_UP,
                    data.BTN_DOWN,
                    data.BTN_CROSS,
                    data.BTN_CIRCLE
                );
            }
        }

        ui_draw();
        flip();
    }

    ioPadEnd();
    sysUtilUnregisterCallback(SYSUTIL_EVENT_SLOT0);

    return 0;
}
