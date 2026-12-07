#include <stdlib.h>
#include <malloc.h>

#include <sysutil/msg.h>
#include <sysutil/sysutil.h>

#include "rsxutil.h"

static volatile int dialog_done = 0;
static volatile int exit_requested = 0;

extern "C" {

static void dialog_callback(msgButton button, void *userdata)
{
    switch (button) {
        case MSG_DIALOG_BTN_OK:
        case MSG_DIALOG_BTN_ESCAPE:
        case MSG_DIALOG_BTN_NONE:
            dialog_done = 1;
            break;

        default:
            break;
    }
}

static void system_callback(
    u64 status,
    u64 param,
    void *userdata
)
{
    if (status == SYSUTIL_EXIT_GAME) {
        exit_requested = 1;
    }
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

static void do_flip()
{
    sysUtilCheckCallback();
    flip();
}

int main(int argc, char *argv[])
{
    /*
     * Allocate memory required by the RSX command buffer.
     */
    void *host_addr = memalign(
        1024 * 1024,
        HOST_SIZE
    );

    if (host_addr == NULL) {
        return 1;
    }

    /*
     * Register cleanup before attempting RSX initialization.
     */
    atexit(program_exit_callback);

    /*
     * Initialize the PS3 graphics system.
     */
    int screen_result = init_screen(
        host_addr,
        HOST_SIZE
    );

    if (screen_result != 0) {
        return 2;
    }

    /*
     * Register system event handling.
     */
    if (sysUtilRegisterCallback(
            SYSUTIL_EVENT_SLOT0,
            system_callback,
            NULL
        ) != SYSUTIL_OK) {
        return 3;
    }

    /*
     * Open a native PS3 system dialog.
     */
    int dialog_result = msgDialogOpen2(
        (msgType)(
            MSG_DIALOG_NORMAL |
            MSG_DIALOG_BTN_TYPE_OK
        ),
        "MajedSport PS3 - Runtime Test\n\n"
        "Native PS3 application started successfully.",
        dialog_callback,
        NULL,
        NULL
    );

    if (dialog_result != 0) {
        sysUtilUnregisterCallback(SYSUTIL_EVENT_SLOT0);
        return 4;
    }

    /*
     * Keep processing system events and RSX frames
     * until the dialog closes or the game exits.
     */
    while (!dialog_done && !exit_requested) {
        do_flip();
    }

    /*
     * Close the dialog and unregister our callback.
     */
    msgDialogAbort();

    sysUtilUnregisterCallback(SYSUTIL_EVENT_SLOT0);

    return 0;
}
