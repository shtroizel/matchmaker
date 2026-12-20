// display_kept: marks the root window, leaves the display, and comes back half a second later. A server
// that reset when its last client left has lost the mark. Exits 1 when the mark is gone.
#include <stdio.h>
#include <unistd.h>

#include <X11/Xatom.h>
#include <X11/Xlib.h>



int main(void)
{
    Display * display = XOpenDisplay(NULL);
    if (NULL == display)
    {
        fprintf(stderr, "display_kept: no display\n");
        return 2;
    }
    unsigned char const mark = 1;
    XChangeProperty(display, DefaultRootWindow(display), XInternAtom(display, "DISPLAY_KEPT", False),
                    XA_CARDINAL, 8, PropModeReplace, &mark, 1);
    XCloseDisplay(display);

    usleep(500000);

    display = XOpenDisplay(NULL);
    if (NULL == display)
    {
        fprintf(stderr, "display_kept: the display is gone\n");
        return 2;
    }
    Atom type = None;
    int format = 0;
    unsigned long count = 0;
    unsigned long left = 0;
    unsigned char * value = NULL;
    XGetWindowProperty(display, DefaultRootWindow(display), XInternAtom(display, "DISPLAY_KEPT", False),
                       0, 1, False, XA_CARDINAL, &type, &format, &count, &left, &value);
    int const kept = 1 == count && NULL != value && 1 == value[0];
    if (NULL != value)
        XFree(value);
    XCloseDisplay(display);

    if (!kept)
        fprintf(stderr, "display_kept: the server reset when its last client left\n");
    return kept ? 0 : 1;
}
