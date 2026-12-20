/* wb.h - C SDK for consumers of wb-daemon.
 *
 * Link with -lwb and talk to the running daemon over D-Bus; no HID knowledge
 * needed on your side.
 */
#ifndef WB_H
#define WB_H

#ifdef __cplusplus
extern "C" {
#endif

typedef struct {
    char *name;
    char *via;
    int   percent;   /* 0..100, -1 when unknown */
    int   charging;
} wb_device_t;

/* Query the daemon.  Returns a malloc'd array and sets *count, or NULL on
 * error (daemon not running, bus unavailable).  Free with wb_free(). */
wb_device_t *wb_list(int *count);
void wb_free(wb_device_t *devices, int count);

#ifdef __cplusplus
}
#endif

#endif /* WB_H */
