#ifndef IPTERM_COMMON_H
#define IPTERM_COMMON_H

#include <stddef.h>
#include <stdint.h>

#define MAGIC UINT32_C(0x4950544d) /* "IPTM" */
#define VERSION UINT32_C(1)
#define MAX_PAYLOAD UINT32_C(65536)
#define MAX_ARGS 128
#define MAX_ARG 256

enum message_type {
  MSG_HELLO = 1,
  MSG_HELLO_OK = 2,
  MSG_RUN = 3,
  MSG_RESULT = 4,
  MSG_ERROR = 5
};

struct frame {
  uint32_t request_id;
  uint8_t type;
  uint32_t length;
  unsigned char payload[MAX_PAYLOAD];
};

int send_all(intptr_t fd, const void *buf, size_t len);
int recv_all(intptr_t fd, void *buf, size_t len);
int send_frame(intptr_t fd, uint8_t type, uint32_t request_id, const void *payload,
               uint32_t length);
int recv_frame(intptr_t fd, struct frame *f);

#endif
