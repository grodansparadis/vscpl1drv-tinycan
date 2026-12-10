// fake-mhstcan.cpp
//
// A stand-in for the Tiny-CAN library (mhstcan) for the tests: the two
// channels A and B of one interface are wired together, so a frame sent on
// one is received on the other. Functions named Fake* let the test look at
// and change the state.
//
// This file is part of the VSCP (https://www.vscp.org)
// SPDX-License-Identifier: MIT
// Copyright (C) 2000-2026 Ake Hedman, Grodans Paradis AB <info@grodansparadis.com>
//

#include "../src/tinycan-lib.h"

#include <cstring>
#include <deque>
#include <mutex>

#ifdef _WIN32
#define FAKE_EXPORT extern "C" // Exported by fake-mhstcan.def
#else
#define FAKE_EXPORT extern "C" __attribute__((visibility("default")))
#endif

using namespace tinycan;

namespace {

struct Channel {
  bool open      = false;
  int speed      = 0;
  int mode       = 0;
  int resets     = 0;
  uint8_t status = CAN_STATUS_OK;
  std::deque<TCanMsg> rx;
};

std::mutex g_mutex;
int g_init = 0;
Channel g_ch[2];

Channel *
channel(uint32_t index)
{
  if (INDEX_CAN_KANAL_A == index) {
    return &g_ch[0];
  }
  if (INDEX_CAN_KANAL_B == index) {
    return &g_ch[1];
  }
  return nullptr;
}

} // namespace

FAKE_EXPORT int32_t TC_CALL
CanInitDriver(char *)
{
  std::lock_guard<std::mutex> lock(g_mutex);
  g_init++;
  return 0;
}

FAKE_EXPORT void TC_CALL
CanDownDriver(void)
{
  std::lock_guard<std::mutex> lock(g_mutex);
  g_init--;
  for (Channel &c : g_ch) {
    c = Channel();
  }
}

FAKE_EXPORT int32_t TC_CALL
CanSetOptions(char *)
{
  return g_init ? 0 : -1;
}

FAKE_EXPORT int32_t TC_CALL
CanDeviceOpen(uint32_t index, char *)
{
  std::lock_guard<std::mutex> lock(g_mutex);
  Channel *c = channel(index);
  if (!g_init) {
    return -1;
  }
  if (!c) {
    return -3;
  }
  c->open = true;
  c->rx.clear();
  return 0;
}

FAKE_EXPORT int32_t TC_CALL
CanDeviceClose(uint32_t index)
{
  std::lock_guard<std::mutex> lock(g_mutex);
  Channel *c = channel(index);
  if (!c) {
    return -3;
  }
  c->open = false;
  c->mode = 0;
  return 0;
}

FAKE_EXPORT int32_t TC_CALL
CanSetMode(uint32_t index, uint8_t mode, uint16_t)
{
  std::lock_guard<std::mutex> lock(g_mutex);
  Channel *c = channel(index);
  if (!c || !c->open) {
    return -3;
  }
  if (OP_CAN_RESET == mode) {
    c->resets++;
    c->status = CAN_STATUS_OK;
  }
  else {
    c->mode = mode;
  }
  return 0;
}

FAKE_EXPORT int32_t TC_CALL
CanSetSpeed(uint32_t index, uint16_t speed)
{
  std::lock_guard<std::mutex> lock(g_mutex);
  Channel *c = channel(index);
  if (!c || !c->open) {
    return -3;
  }
  c->speed = speed;
  return 0;
}

FAKE_EXPORT int32_t TC_CALL
CanTransmit(uint32_t index, TCanMsg *msg, int32_t count)
{
  std::lock_guard<std::mutex> lock(g_mutex);
  Channel *c = channel(index);
  if (!c || !c->open || (c->mode != OP_CAN_START)) {
    return -21;
  }
  Channel &other = (c == &g_ch[0]) ? g_ch[1] : g_ch[0];
  for (int32_t i = 0; i < count; i++) {
    if (other.open) {
      TCanMsg m = msg[i];
      m.Flags &= ~MSG_TXD;
      other.rx.push_back(m);
    }
  }
  return count;
}

FAKE_EXPORT int32_t TC_CALL
CanReceive(uint32_t index, TCanMsg *msg, int32_t count)
{
  std::lock_guard<std::mutex> lock(g_mutex);
  Channel *c = channel(index);
  if (!c || !c->open) {
    return -3;
  }
  int32_t n = 0;
  while ((n < count) && !c->rx.empty()) {
    msg[n++] = c->rx.front();
    c->rx.pop_front();
  }
  return n;
}

FAKE_EXPORT uint32_t TC_CALL
CanReceiveGetCount(uint32_t index)
{
  std::lock_guard<std::mutex> lock(g_mutex);
  Channel *c = channel(index);
  return (c && c->open) ? (uint32_t) c->rx.size() : 0;
}

FAKE_EXPORT int32_t TC_CALL
CanGetDeviceStatus(uint32_t index, TDeviceStatus *status)
{
  std::lock_guard<std::mutex> lock(g_mutex);
  Channel *c = channel(index);
  if (!c) {
    return -3;
  }
  std::memset(status, 0, sizeof(*status));
  status->DrvStatus  = c->open ? 8 : 2; // DRV_STATUS_CAN_RUN or DRV_STATUS_INIT
  status->CanStatus  = c->status;
  status->FifoStatus = FIFO_OK;
  return 0;
}

// --- For the test ---------------------------------------------------------

/// what: 0 open, 1 speed, 2 mode, 3 resets; index 2 = CanInitDriver count
FAKE_EXPORT int
FakeGet(int channelNo, int what)
{
  std::lock_guard<std::mutex> lock(g_mutex);
  if (2 == channelNo) {
    return g_init;
  }
  const Channel &c = g_ch[channelNo & 1];
  switch (what) {
    case 0:
      return c.open;
    case 1:
      return c.speed;
    case 2:
      return c.mode;
    case 3:
      return c.resets;
    default:
      return -1;
  }
}

FAKE_EXPORT void
FakeSetStatus(int channelNo, int status)
{
  std::lock_guard<std::mutex> lock(g_mutex);
  g_ch[channelNo & 1].status = (uint8_t) status;
}

/// Put a raw Tiny-CAN message in the receive FIFO of a channel
FAKE_EXPORT void
FakeInject(int channelNo, uint32_t id, uint32_t flags, const uint8_t *data)
{
  std::lock_guard<std::mutex> lock(g_mutex);
  TCanMsg m;
  std::memset(&m, 0, sizeof(m));
  m.Id    = id;
  m.Flags = flags;
  std::memcpy(m.Data, data, 8);
  g_ch[channelNo & 1].rx.push_back(m);
}
