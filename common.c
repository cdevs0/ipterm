#include "common.h"

#include <errno.h>
#include <stdint.h>
#include <string.h>

#ifdef _WIN32

#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif

#include <winsock2.h>
#include <ws2tcpip.h>

static int socket_send(intptr_t fd, const void *p, int n) {
  return send((SOCKET)(uintptr_t)fd, (const char *)p, n, 0);
}

static int socket_recv(intptr_t fd, void *p, int n) {
  return recv((SOCKET)(uintptr_t)fd, (char *)p, n, 0);
}

static int socket_interrupted(void) { return WSAGetLastError() == WSAEINTR; }

#else

#include <sys/socket.h>
#include <sys/types.h>
#include <unistd.h>

static int socket_send(intptr_t fd, const void *p, int n) {
  #ifdef MSG_NOSIGNAL
  return (int)send((int)fd, p, (size_t)n, MSG_NOSIGNAL);
#else
  return (int)send((int)fd, p, (size_t)n, 0);
#endif
}

static int socket_recv(intptr_t fd, void *p, int n) {
  return (int)recv((int)fd, p, (size_t)n, 0);
}

static int socket_interrupted(void) { return errno == EINTR; }

#endif

/*
 * Convert a 32-bit integer to/from network byte order.
 * This implementation serializes bytes explicitly and is independent
 * of host endianness.
 */
static void encode_u32(unsigned char out[4], uint32_t value) {
  out[0] = (unsigned char)(value >> 24);
  out[1] = (unsigned char)(value >> 16);
  out[2] = (unsigned char)(value >> 8);
  out[3] = (unsigned char)value;
}

static uint32_t decode_u32(const unsigned char in[4]) {
  return ((uint32_t)in[0] << 24) | ((uint32_t)in[1] << 16) |
         ((uint32_t)in[2] << 8) | (uint32_t)in[3];
}

int send_all(intptr_t fd, const void *buf, size_t len) {
  const unsigned char *p = (const unsigned char *)buf;

  while (len != 0) {
    int chunk = (int)(len > 32768u ? 32768u : len);
    int n = socket_send(fd, p, chunk);

    if (n < 0) {
      if (socket_interrupted())
        continue;
      return -1;
    }

    if (n == 0)
      return -1;

    p += (size_t)n;
    len -= (size_t)n;
  }

  return 0;
}

int recv_all(intptr_t fd, void *buf, size_t len) {
  unsigned char *p = (unsigned char *)buf;

  while (len != 0) {
    int chunk = (int)(len > 32768u ? 32768u : len);
    int n = socket_recv(fd, p, chunk);

    if (n < 0) {
      if (socket_interrupted())
        continue;
      return -1;
    }

    if (n == 0)
      return -1; /* Peer closed the connection. */

    p += (size_t)n;
    len -= (size_t)n;
  }

  return 0;
}

int send_frame(intptr_t fd, uint8_t type, uint32_t request_id, const void *payload,
               uint32_t length) {
  unsigned char header[16];

  if (length > MAX_PAYLOAD)
    return -1;

  if (length != 0 && payload == NULL)
    return -1;

  /*
   * Preserve the existing wire layout:
   *   offset 0:  magic       (u32)
   *   offset 4:  version     (u32)
   *   offset 8:  request ID  (u32)
   *   offset 12: message type (u8), 3 reserved bytes
   *   offset 16: payload length (u32)
   *   offset 20: payload
   */
  encode_u32(header + 0, MAGIC);
  encode_u32(header + 4, VERSION);
  encode_u32(header + 8, request_id);

  header[12] = type;
  header[13] = 0;
  header[14] = 0;
  header[15] = 0;

  if (send_all(fd, header, sizeof(header)) != 0)
    return -1;

  encode_u32(header, length);

  if (send_all(fd, header, 4) != 0)
    return -1;

  if (length != 0 && send_all(fd, payload, length) != 0)
    return -1;

  return 0;
}

int recv_frame(intptr_t fd, struct frame *f) {
  unsigned char header[16];
  unsigned char length_bytes[4];
  uint32_t length;

  if (f == NULL)
    return -1;

  if (recv_all(fd, header, sizeof(header)) != 0)
    return -1;

  if (decode_u32(header + 0) != MAGIC)
    return -1;

  if (decode_u32(header + 4) != VERSION)
    return -1;

  f->request_id = decode_u32(header + 8);
  f->type = header[12];

  if (recv_all(fd, length_bytes, sizeof(length_bytes)) != 0)
    return -1;

  length = decode_u32(length_bytes);

  if (length > MAX_PAYLOAD)
    return -1;

  f->length = length;

  if (length != 0 && recv_all(fd, f->payload, length) != 0)
    return -1;

  return 0;
}
