#include <sysutil/msg.h>
#include <sysutil/sysutil.h>

static volatile int dialog_done = 0;
static volatile int exit_requested = 0;

extern "C" {

static void system_callback(u64 status, u64 param, void *userdata)
{
    if (status == SYSUTIL_EXIT_GAME) {
        exit_requested = 1;
    }
}

static void dialog_callback(msgButton button, void *userdata)
{
    if (button == MSG_DIALOG_BTN_OK ||
        button == MSG_DIALOG_BTN_ESCAPE ||
        button == MSG_DIALOG_BTN_NONE) {
        dialog_done = 1;
    }
}

}

int main(int argc, char *argv[])
{
    if (sysUtilRegisterCallback(
            SYSUTIL_EVENT_SLOT0,
            system_callback,
            NULL) != SYSUTIL_OK) {
        return 1;
    }

    int result = msgDialogOpen2(
        (msgType)(MSG_DIALOG_NORMAL | MSG_DIALOG_BTN_OK),
        "MajedSport PS3 - Runtime Test",
        dialog_callback,
        NULL,
        NULL
    );

    if (result != 0) {
        sysUtilUnregisterCallback(SYSUTIL_EVENT_SLOT0);
        return 2;
    }

    while (!dialog_done && !exit_requested) {
        sysUtilCheckCallback();
    }

    sysUtilUnregisterCallback(SYSUTIL_EVENT_SLOT0);
    return 0;
}
