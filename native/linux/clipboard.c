// Copies of images on the Wayland clipboard. A window may only use the clipboard while it has the keyboard, and `ui` keeps its
// connection to itself. So this has its own one, through the protocol for clipboard managers. A thread listens to it, as other
// programs ask for the image whenever they like. Desktops without that protocol, such as GNOME, take no images.
#include "ext-data-control-v1.h"
#include <errno.h>
#include <fcntl.h>
#include <poll.h>
#include <pthread.h>
#include <signal.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <wayland-client.h>

// How long another program may stay silent in the middle of an image.
enum { PATIENCE_MS = 5000 };
static const char png_name[] = "image/png";

typedef struct {
    int users;
    size_t size;
    uint8_t bytes[];
} Blob;

static pthread_once_t once = PTHREAD_ONCE_INIT;
// Holds for everything below.
static pthread_mutex_t lock = PTHREAD_MUTEX_INITIALIZER;
static struct wl_display *display;
static struct ext_data_control_manager_v1 *manager;
static struct ext_data_control_device_v1 *device;
static struct wl_seat *seat;
static int live;
static struct ext_data_control_source_v1 *source;
static Blob *given;

static void drop(Blob *b) {
    if (b && !--b->users) free(b);
}

// ---- What the desktop tells. The thread has the lock during these.

// What other programs copy is of no interest here.
static void device_offer(void *data, struct ext_data_control_device_v1 *d, struct ext_data_control_offer_v1 *offer) { (void)data, (void)d, (void)offer; }
static void device_selection(void *data, struct ext_data_control_device_v1 *d, struct ext_data_control_offer_v1 *offer) {
    (void)data, (void)d;
    if (offer) ext_data_control_offer_v1_destroy(offer);
}
static void device_finished(void *data, struct ext_data_control_device_v1 *d) {
    (void)data, (void)d;
    live = 0;
}
static const struct ext_data_control_device_v1_listener device_events = {
    .data_offer = device_offer, .selection = device_selection, .finished = device_finished, .primary_selection = device_selection};

// Another program wants the image. Writing can take long, so nobody waits for the lock meanwhile.
static void source_send(void *data, struct ext_data_control_source_v1 *s, const char *name, int32_t fd) {
    (void)data;
    Blob *b = s == source && !strcmp(name, png_name) ? given : NULL;
    if (b) {
        b->users++;
        pthread_mutex_unlock(&lock);
        fcntl(fd, F_SETFL, fcntl(fd, F_GETFL) | O_NONBLOCK);
        for (size_t at = 0; at < b->size;) {
            ssize_t n = write(fd, b->bytes + at, b->size - at);
            if (n >= 0) at += (size_t)n;
            else if (errno == EAGAIN) {
                struct pollfd p = {.fd = fd, .events = POLLOUT};
                if (poll(&p, 1, PATIENCE_MS) <= 0) break;
            } else if (errno != EINTR) break;
        }
        pthread_mutex_lock(&lock);
        drop(b);
    }
    close(fd);
}

static void source_cancelled(void *data, struct ext_data_control_source_v1 *s) {
    (void)data;
    ext_data_control_source_v1_destroy(s);
    if (s != source) return;
    source = NULL;
    drop(given);
    given = NULL;
}
static const struct ext_data_control_source_v1_listener source_events = {.send = source_send, .cancelled = source_cancelled};

// The older protocol differs from this one only in its name.
static struct wl_interface older;

static void global(void *data, struct wl_registry *registry, uint32_t name, const char *interface, uint32_t version) {
    (void)version;
    struct wl_interface const **kind = data;
    if (!seat && !strcmp(interface, wl_seat_interface.name)) seat = wl_registry_bind(registry, name, &wl_seat_interface, 1);
    int newer = !strcmp(interface, ext_data_control_manager_v1_interface.name);
    if (!newer && (manager || strcmp(interface, older.name))) return;
    if (manager && *kind == &ext_data_control_manager_v1_interface) return;
    if (manager) wl_proxy_destroy((struct wl_proxy *)manager);
    *kind = newer ? &ext_data_control_manager_v1_interface : &older;
    manager = wl_registry_bind(registry, name, *kind, 1);
}
static void global_gone(void *data, struct wl_registry *registry, uint32_t name) { (void)data, (void)registry, (void)name; }
static const struct wl_registry_listener registry_events = {.global = global, .global_remove = global_gone};

static void *listen_to(void *data) {
    (void)data;
    int fd = wl_display_get_fd(display);
    pthread_mutex_lock(&lock);
    while (live) {
        while (wl_display_prepare_read(display)) wl_display_dispatch_pending(display);
        int full = wl_display_flush(display) < 0 && errno == EAGAIN;
        pthread_mutex_unlock(&lock);
        struct pollfd p = {.fd = fd, .events = (short)(full ? POLLIN | POLLOUT : POLLIN)};
        int n = poll(&p, 1, -1);
        if (n > 0 && p.revents & (POLLIN | POLLERR | POLLHUP)) wl_display_read_events(display);
        else wl_display_cancel_read(display);
        pthread_mutex_lock(&lock);
        if (wl_display_dispatch_pending(display) < 0) live = 0;
    }
    pthread_mutex_unlock(&lock);
    return NULL;
}

static void start(void) {
    struct wl_interface const *kind = NULL;
    older = ext_data_control_manager_v1_interface;
    older.name = "zwlr_data_control_manager_v1";
    display = wl_display_connect(NULL);
    if (!display) return;
    struct wl_registry *registry = wl_display_get_registry(display);
    wl_registry_add_listener(registry, &registry_events, &kind);
    wl_display_roundtrip(display);
    if (!seat || !manager) return;
    device = ext_data_control_manager_v1_get_data_device(manager, seat);
    ext_data_control_device_v1_add_listener(device, &device_events, NULL);
    if (wl_display_roundtrip(display) < 0) return;
    live = 1;
    // Writing to a program that has left would otherwise end this one. The thread gets the signals that are blocked here.
    sigset_t all, was;
    sigfillset(&all);
    pthread_sigmask(SIG_SETMASK, &all, &was);
    pthread_t thread;
    if (pthread_create(&thread, NULL, listen_to, NULL)) live = 0;
    else pthread_detach(thread);
    pthread_sigmask(SIG_SETMASK, &was, NULL);
}

// Replaces what's on the clipboard. Returns 1, or 0 if that's not possible.
int32_t native_clipboard_put(const uint8_t *png, size_t png_size, const uint8_t *dib, size_t dib_size) {
    (void)dib, (void)dib_size;
    Blob *b = png_size ? malloc(sizeof *b + png_size) : NULL;
    if (!b) return 0;
    *b = (Blob){.users = 1, .size = png_size};
    memcpy(b->bytes, png, png_size);
    pthread_once(&once, start);
    pthread_mutex_lock(&lock);
    struct ext_data_control_source_v1 *s = live ? ext_data_control_manager_v1_create_data_source(manager) : NULL;
    if (s) {
        ext_data_control_source_v1_add_listener(s, &source_events, NULL);
        ext_data_control_source_v1_offer(s, png_name);
        ext_data_control_device_v1_set_selection(device, s);
        drop(given);
        given = b;
        source = s;
        wl_display_flush(display);
    } else {
        drop(b);
    }
    pthread_mutex_unlock(&lock);
    return s != NULL;
}
