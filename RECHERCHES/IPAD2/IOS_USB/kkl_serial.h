#ifndef KKL_SERIAL_H
#define KKL_SERIAL_H
#include <stddef.h>
#include <stdint.h>
#ifdef __cplusplus
extern "C" {
#endif
/* All returned counts are >=0; negative values are errors. Single owner
   per handle; do not use a handle concurrently. No implicit ECU commands. */
typedef struct kkl_serial kkl_serial;
enum { KKL_E_INVALID=-1000, KKL_E_AMBIGUOUS=-1001,
       KKL_E_SHORT=-1002, KKL_E_UART=-1003, KKL_E_STATE=-1004,
       KKL_E_UNSUPPORTED=-1005 };
/* CH340G/CH341 USB-UART and FT232R only; opens exactly one matching
   physical device, does not detach any OS driver or alter other devices. */
int kkl_open(kkl_serial **out);
void kkl_close(kkl_serial *s);
int kkl_set_baud(kkl_serial *s, unsigned baud);
int kkl_set_lines(kkl_serial *s, int dtr, int rts);
int kkl_set_break(kkl_serial *s, int enabled);
int kkl_read(kkl_serial *s, void *data, size_t count, unsigned timeout_ms);
int kkl_write(kkl_serial *s, const void *data, size_t count, unsigned timeout_ms);
const char *kkl_error(int code);
#ifdef __cplusplus
}
#endif
#endif
