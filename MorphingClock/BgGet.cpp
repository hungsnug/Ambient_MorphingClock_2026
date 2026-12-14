#include "BgGet.h"
#include <Arduino.h>
#include <lwip/dns.h>
#include <lwip/tcp.h>
#include <string.h>

static const uint32_t TIMEOUT_MS = 10000;

static volatile BgState state = BG_IDLE;
static tcp_pcb* pcb = nullptr;
static char* buf = nullptr;          // first the request, then the answer (headers + body)
static size_t cap = 0, len = 0;
static uint32_t startedAt = 0;
static uintptr_t requestId = 0;      // a late DNS answer for a cancelled request is ignored

// The callbacks only store data and set the state. Closing is always done from loop().
static void onError(void*, err_t) {
  pcb = nullptr;                     // lwIP has already freed it
  if (state == BG_BUSY) state = BG_FAILED;
}

static err_t onReceive(void*, tcp_pcb* p, pbuf* b, err_t) {
  if (!b) {                          // the server closed the connection: the answer is complete
    if (state == BG_BUSY) state = BG_DONE;
    return ERR_OK;
  }
  if (state == BG_BUSY) {
    if (len + b->tot_len > cap) state = BG_FAILED;   // longer than expected
    else len += pbuf_copy_partial(b, buf + len, b->tot_len, 0);
  }
  tcp_recved(p, b->tot_len);
  pbuf_free(b);
  return ERR_OK;
}

static err_t onConnected(void*, tcp_pcb* p, err_t) {
  if (tcp_write(p, buf, strlen(buf), TCP_WRITE_FLAG_COPY) != ERR_OK) { state = BG_FAILED; return ERR_OK; }
  tcp_output(p);
  return ERR_OK;
}

static void connectTo(const ip_addr_t* ip) {
  pcb = tcp_new();
  if (!pcb) { state = BG_FAILED; return; }
  tcp_err(pcb, onError);
  tcp_recv(pcb, onReceive);
  if (tcp_connect(pcb, ip, 80, onConnected) != ERR_OK) state = BG_FAILED;
}

static void onDns(const char*, const ip_addr_t* ip, void* arg) {
  if ((uintptr_t)arg != requestId || state != BG_BUSY) return;
  if (ip) connectTo(ip);
  else state = BG_FAILED;
}

bool bgGetStart(const char* host, const char* path, size_t maxBytes) {
  bgGetStop();
  buf = (char*)malloc(maxBytes + 1);
  if (!buf) return false;
  cap = maxBytes;
  // HTTP/1.0: no chunked encoding, and the server closes the connection at the end.
  int n = snprintf(buf, cap, "GET %s HTTP/1.0\r\nHost: %s\r\nUser-Agent: MorphingClock\r\nConnection: close\r\n\r\n", path, host);
  if (n < 0 || (size_t)n >= cap) { bgGetStop(); return false; }
  startedAt = millis();
  state = BG_BUSY;
  ip_addr_t ip;
  err_t e = dns_gethostbyname(host, &ip, onDns, (void*)++requestId);
  if (e == ERR_OK) connectTo(&ip);             // the address was still known
  else if (e != ERR_INPROGRESS) state = BG_FAILED;
  return true;
}

BgState bgGetPoll() {
  if (state == BG_BUSY && millis() - startedAt > TIMEOUT_MS) state = BG_FAILED;
  return state;
}

const char* bgGetBody() {
  if (state != BG_DONE || !buf) return nullptr;
  buf[len] = 0;
  if (strncmp(buf, "HTTP/1.", 7) != 0 || strncmp(buf + 8, " 200", 4) != 0) return nullptr;
  char* body = strstr(buf, "\r\n\r\n");
  return body ? body + 4 : nullptr;
}

void bgGetStop() {
  requestId++;
  if (pcb) {
    tcp_pcb* p = pcb;
    pcb = nullptr;
    tcp_err(p, nullptr);
    tcp_recv(p, nullptr);
    if (state != BG_DONE || tcp_close(p) != ERR_OK) tcp_abort(p);
  }
  state = BG_IDLE;
  free(buf);
  buf = nullptr;
  cap = len = 0;
}
