// x_keys <window title> <key>...: waits up to 10 seconds for the window with the title to show, gives it
// the input focus and presses each key in it, by its X keysym name (F3, dollar); "close" asks the window
// to close, as a window manager does. Exits 1 when no such window shows.
#include <stdio.h>
#include <string.h>
#include <time.h>

#include <X11/XKBlib.h>
#include <X11/Xlib.h>
#include <X11/Xutil.h>



static Window find(Display * display, Window under, char const * title)
{
    char * name = NULL;
    if (XFetchName(display, under, &name) && NULL != name)
    {
        int const same = 0 == strcmp(name, title);
        XFree(name);
        XWindowAttributes attributes;
        if (same && XGetWindowAttributes(display, under, &attributes) && IsViewable == attributes.map_state)
            return under;
    }

    Window root;
    Window parent;
    Window * children = NULL;
    unsigned int count = 0;
    Window found = None;
    if (XQueryTree(display, under, &root, &parent, &children, &count))
    {
        for (unsigned int i = 0; i < count && None == found; ++i)
            found = find(display, children[i], title);
        if (NULL != children)
            XFree(children);
    }
    return found;
}


static void pause_ms(long ms)
{
    struct timespec const t = {ms / 1000, (ms % 1000) * 1000000};
    nanosleep(&t, NULL);
}


static void press(Display * display, Window window, KeySym keysym)
{
    KeyCode const code = XKeysymToKeycode(display, keysym);
    XKeyEvent key;
    memset(&key, 0, sizeof key);
    key.display = display;
    key.window = window;
    key.root = DefaultRootWindow(display);
    key.subwindow = None;
    key.time = CurrentTime;
    key.same_screen = True;
    key.keycode = code;
    key.state = XkbKeycodeToKeysym(display, code, 0, 0) == keysym ? 0 : ShiftMask;
    key.type = KeyPress;
    XSendEvent(display, window, True, KeyPressMask, (XEvent *) &key);
    key.type = KeyRelease;
    XSendEvent(display, window, True, KeyReleaseMask, (XEvent *) &key);
    XFlush(display);
}


static void close_window(Display * display, Window window)
{
    XEvent event;
    memset(&event, 0, sizeof event);
    event.xclient.type = ClientMessage;
    event.xclient.window = window;
    event.xclient.message_type = XInternAtom(display, "WM_PROTOCOLS", False);
    event.xclient.format = 32;
    event.xclient.data.l[0] = (long) XInternAtom(display, "WM_DELETE_WINDOW", False);
    event.xclient.data.l[1] = CurrentTime;
    XSendEvent(display, window, False, NoEventMask, &event);
    XFlush(display);
}


int main(int argc, char ** argv)
{
    if (argc < 3)
    {
        fprintf(stderr, "usage: x_keys <window title> <key>...\n");
        return 2;
    }
    Display * display = XOpenDisplay(NULL);
    if (NULL == display)
    {
        fprintf(stderr, "x_keys: no display\n");
        return 1;
    }

    Window window = None;
    for (int tries = 0; tries < 100 && None == window; ++tries)
    {
        window = find(display, DefaultRootWindow(display), argv[1]);
        if (None == window)
            pause_ms(100);
    }
    if (None == window)
    {
        fprintf(stderr, "x_keys: no window \"%s\" showed\n", argv[1]);
        XCloseDisplay(display);
        return 1;
    }

    XSetInputFocus(display, window, RevertToParent, CurrentTime);
    XSync(display, False);
    pause_ms(300);

    int ret = 0;
    for (int i = 2; i < argc; ++i)
    {
        if (0 == strcmp(argv[i], "close"))
        {
            close_window(display, window);
            continue;
        }
        KeySym const keysym = XStringToKeysym(argv[i]);
        if (NoSymbol == keysym)
        {
            fprintf(stderr, "x_keys: no key \"%s\"\n", argv[i]);
            ret = 2;
            break;
        }
        press(display, window, keysym);
        pause_ms(200);
    }
    XCloseDisplay(display);
    return ret;
}
