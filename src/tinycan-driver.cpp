// tinycan-driver.cpp
//
// The driver object of the VSCP Level I (CANAL) driver for Tiny-CAN
// interfaces from MHS Elektronik.
// See tinycan-driver.h.
//
// This file is part of the VSCP (https://www.vscp.org)
//
// The MIT License (MIT)
//
// Copyright (C) 2000-2026 Ake Hedman, Grodans Paradis AB <info@grodansparadis.com>
//
// Permission is hereby granted, free of charge, to any person obtaining a copy
// of this software and associated documentation files (the "Software"), to deal
// in the Software without restriction, including without limitation the rights
// to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
// copies of the Software, and to permit persons to whom the Software is
// furnished to do so, subject to the following conditions:
//
// The above copyright notice and this permission notice shall be included in all
// copies or substantial portions of the Software.
//
// THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
// IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
// FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
// AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
// LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
// OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE
// SOFTWARE.
//

#include "tinycan-driver.h"

#include <algorithm>
#include <cctype>
#include <cstdlib>
#include <cstring>
#include <sstream>
#include <vector>

///////////////////////////////////////////////////////////////////////////////
// Helpers
//

// Split "a;b;c" into its parts (empty parts kept)
static std::vector<std::string>
splitConfig(const std::string &str)
{
  std::vector<std::string> parts;
  std::string part;
  std::istringstream in(str);
  while (std::getline(in, part, ';')) {
    // Trim white space
    size_t b = part.find_first_not_of(" \t\r\n");
    size_t e = part.find_last_not_of(" \t\r\n");
    parts.push_back((std::string::npos == b) ? std::string() : part.substr(b, e - b + 1));
  }
  return parts;
}

// Parse a decimal or 0x hex number. Empty gives the default.
static bool
parseNumber(const std::string &str, uint32_t def, uint32_t max, uint32_t &value)
{
  if (str.empty()) {
    value = def;
    return true;
  }
  char *end              = nullptr;
  unsigned long long val = std::strtoull(str.c_str(), &end, 0); // 0x.. = hex
  if ((nullptr == end) || ('\0' != *end) || (val > max)) {
    return false;
  }
  value = (uint32_t) val;
  return true;
}

///////////////////////////////////////////////////////////////////////////////
// CTinycanDriver
//

CTinycanDriver::CTinycanDriver()
  : m_flags(0)
  , m_index(tinycan::INDEX_CAN_KANAL_A)
  , m_bitrate(TINYCAN_DEFAULT_BITRATE)
  , m_maxQueue(TINYCAN_DEFAULT_QUEUE_SIZE)
  , m_bOpen(false)
  , m_bRun(false)
  , m_filter(0)
  , m_mask(0)
  , m_api(nullptr)
  , m_canStatus(tinycan::CAN_STATUS_OK)
{
  std::memset(&m_stat, 0, sizeof(m_stat));
  std::memset(&m_status, 0, sizeof(m_status));
}

CTinycanDriver::~CTinycanDriver()
{
  close();
}

/*!
  A bit rate as the Tiny-CAN speed (kbit/s), 0 if Tiny-CAN does not have it.
  The bit rate is a CANAL_BAUD_* code (1-9), kbit/s (10-1000) or bit/s.
*/
static uint32_t
tinycanSpeed(uint32_t bitrate)
{
  static const uint32_t canalCodes[] = { 0, 1000, 800, 500, 250, 125, 100, 50, 20, 10 };
  if ((bitrate >= CANAL_BAUD_1000) && (bitrate <= CANAL_BAUD_10)) {
    return canalCodes[bitrate];
  }
  if (bitrate >= 10000) {
    if (bitrate % 1000) {
      return 0;
    }
    bitrate /= 1000;
  }
  static const uint32_t speeds[] = { 10, 20, 50, 100, 125, 250, 500, 800, 1000 };
  for (uint32_t speed : speeds) {
    if (speed == bitrate) {
      return speed;
    }
  }
  return 0;
}

bool
CTinycanDriver::parseConfig(const char *config)
{
  std::vector<std::string> parts = splitConfig((nullptr == config) ? "" : config);
  parts.resize(4); // Missing parts are empty, i.e. defaults

  // Channel: A/B, 0/1 or can0.0/can0.1 as in Qt
  std::string channel = parts[0];
  for (char &c : channel) {
    c = (char) std::tolower((unsigned char) c);
  }
  if (channel.empty() || ("a" == channel) || ("0" == channel) || ("can0.0" == channel)) {
    m_index = tinycan::INDEX_CAN_KANAL_A;
  }
  else if (("b" == channel) || ("1" == channel) || ("can0.1" == channel)) {
    m_index = tinycan::INDEX_CAN_KANAL_B;
  }
  else {
    setError(CANAL_ERROR_PARAMETER, "Invalid channel, A or B (part 1 of the configuration)");
    return false;
  }

  uint32_t bitrate;
  if (!parseNumber(parts[1], TINYCAN_DEFAULT_BITRATE, 0xffffffff, bitrate) || (0 == tinycanSpeed(bitrate))) {
    setError(CANAL_ERROR_PARAMETER,
             "Invalid bit rate, 10, 20, 50, 100, 125, 250, 500, 800 or 1000 kbit/s (part 2 of the configuration)");
    return false;
  }
  m_bitrate = tinycanSpeed(bitrate);

  m_library = parts[2];

  uint32_t queue;
  if (!parseNumber(parts[3], TINYCAN_DEFAULT_QUEUE_SIZE, 1000000, queue) || (0 == queue)) {
    setError(CANAL_ERROR_PARAMETER, "Invalid receive queue size (part 4 of the configuration)");
    return false;
  }
  m_maxQueue = queue;
  return true;
}

int
CTinycanDriver::open(const char *config, unsigned long flags)
{
  if (m_bOpen) {
    return CANAL_ERROR_INIT_READY;
  }

  m_flags = flags;
  if (!parseConfig(config)) {
    return CANAL_ERROR_PARAMETER;
  }

  m_start = std::chrono::steady_clock::now();
  if (!hwOpen()) {
    return CANAL_ERROR_HARDWARE; // hwOpen() set the error
  }

  m_bRun   = true;
  m_worker = std::thread(&CTinycanDriver::workerThread, this);
  m_bOpen  = true;

  std::lock_guard<std::mutex> lock(m_mutex);
  m_status.channel_status = CANAL_STATUS_ACTIVE;
  return CANAL_ERROR_SUCCESS;
}

void
CTinycanDriver::close(void)
{
  if (!m_bRun && !m_worker.joinable()) {
    return;
  }

  m_bRun = false;
  m_hwCv.notify_all();
  if (m_worker.joinable()) {
    m_worker.join();
  }
  hwClose();
  m_bOpen = false;

  // Wake blocking receivers so they can return
  {
    std::lock_guard<std::mutex> lock(m_mutex);
    m_status.channel_status = CANAL_STATUS_STOPPED;
  }
  m_cv.notify_all();
}

int
CTinycanDriver::send(const canalMsgFD &msg, uint32_t /*timeout*/)
{
  if (!m_bOpen) {
    return CANAL_ERROR_NOT_OPEN;
  }

  const bool fdFrame = (msg.flags & CANAL_IDFLAG_FD);
  if (fdFrame && !isFd()) {
    return CANAL_ERROR_FD_SUPPORT;
  }
  if (fdFrame) {
    // CAN FD has these lengths only
    static const uint8_t fdSizes[] = { 0, 1, 2, 3, 4, 5, 6, 7, 8, 12, 16, 20, 24, 32, 48, 64 };
    bool ok = false;
    for (uint8_t n : fdSizes) {
      ok = ok || (n == msg.sizeData);
    }
    if (!ok) {
      return CANAL_ERROR_MTU;
    }
  }
  else if (msg.sizeData > 8) {
    return CANAL_ERROR_MTU;
  }
  const uint32_t maxId = (msg.flags & CANAL_IDFLAG_EXTENDED) ? CAN_MAX_EXTENDED_ID : CAN_MAX_STANDARD_ID;
  if (msg.id > maxId) {
    return CANAL_ERROR_CAN_ID;
  }

  int rv = hwWrite(msg);
  if (CANAL_ERROR_SUCCESS == rv) {
    std::lock_guard<std::mutex> lock(m_mutex);
    m_stat.cntTransmitFrames++;
    m_stat.cntTransmitData += msg.sizeData;
  }
  return rv;
}

void
CTinycanDriver::addReceived(const canalMsgFD &msgIn)
{
  canalMsgFD msg = msgIn;

  // The filter is applied to the id. A mask bit set to one means that
  // bit must be equal to the filter bit. Mask 0 lets everything through.
  if ((msg.id ^ m_filter) & m_mask) {
    return;
  }

  // Time stamp in microseconds (wraps after ~71 minutes, as in CANAL)
  msg.timestamp = (uint32_t) std::chrono::duration_cast<std::chrono::microseconds>(
                    std::chrono::steady_clock::now() - m_start)
                    .count();

  {
    std::lock_guard<std::mutex> lock(m_mutex);
    if (m_queue.size() >= m_maxQueue) {
      m_stat.cntOverruns++;
      m_status.channel_status |= CANAL_STATUS_RECIVE_BUFFER_FULL;
      return;
    }
    m_status.channel_status &= ~CANAL_STATUS_RECIVE_BUFFER_FULL;
    m_queue.push_back(msg);
    m_stat.cntReceiveFrames++;
    m_stat.cntReceiveData += msg.sizeData;
  }
  m_cv.notify_one();
}

int
CTinycanDriver::receive(canalMsgFD &msg, bool fd, bool block, uint32_t timeout)
{
  std::unique_lock<std::mutex> lock(m_mutex);

  // Classic callers do not get FD frames: drop them from the head
  auto dropFd = [&]() {
    if (!fd) {
      while (!m_queue.empty() && (m_queue.front().flags & CANAL_IDFLAG_FD)) {
        m_queue.pop_front();
      }
    }
  };

  dropFd();
  if (m_queue.empty()) {
    if (!block) {
      return m_bOpen ? CANAL_ERROR_FIFO_EMPTY : CANAL_ERROR_NOT_OPEN;
    }
    auto ready = [&]() {
      dropFd();
      return !m_queue.empty() || !m_bOpen;
    };
    if (CANAL_BLOCK_FOREVER == timeout) {
      m_cv.wait(lock, ready);
    }
    else if (!m_cv.wait_for(lock, std::chrono::milliseconds(timeout), ready)) {
      return CANAL_ERROR_TIMEOUT;
    }
    if (m_queue.empty()) {
      return CANAL_ERROR_NOT_OPEN; // Closed while waiting
    }
  }

  msg = m_queue.front();
  m_queue.pop_front();
  return CANAL_ERROR_SUCCESS;
}

int
CTinycanDriver::dataAvailable(bool fd)
{
  std::lock_guard<std::mutex> lock(m_mutex);
  if (fd) {
    return (int) m_queue.size();
  }
  int count = 0;
  for (const auto &m : m_queue) {
    if (!(m.flags & CANAL_IDFLAG_FD)) {
      count++;
    }
  }
  return count;
}

void
CTinycanDriver::setFilter(uint32_t filter)
{
  m_filter = filter;
}

void
CTinycanDriver::setMask(uint32_t mask)
{
  m_mask = mask;
}

int
CTinycanDriver::setBaudrate(uint32_t baudrate)
{
  if (!m_bOpen) {
    return CANAL_ERROR_NOT_OPEN;
  }
  return hwSetBaudrate(baudrate);
}

void
CTinycanDriver::getStatus(canalStatus &status)
{
  std::lock_guard<std::mutex> lock(m_mutex);
  status = m_status;
}

void
CTinycanDriver::getStatistics(canalStatistics &statistics)
{
  std::lock_guard<std::mutex> lock(m_mutex);
  statistics = m_stat;
}

void
CTinycanDriver::setError(unsigned long code, const std::string &text)
{
  std::lock_guard<std::mutex> lock(m_mutex);
  m_status.lasterrorcode    = code;
  m_status.lasterrorsubcode = 0;
  std::strncpy(m_status.lasterrorstr, text.c_str(), sizeof(m_status.lasterrorstr) - 1);
  m_status.lasterrorstr[sizeof(m_status.lasterrorstr) - 1] = '\0';
}

void
CTinycanDriver::workerThread(void)
{
  canalMsgFD msg;
  while (m_bRun) {
    std::memset(&msg, 0, sizeof(msg));
    if (hwRead(msg, 100)) {
      addReceived(msg);
    }
  }
}

///////////////////////////////////////////////////////////////////////////////
//                                HARDWARE
//
// A channel of a Tiny-CAN interface through the Tiny-CAN library, which is
// loaded at run time (tinycan-lib.cpp). The library keeps its own receive
// FIFO per channel; hwRead() polls it.
///////////////////////////////////////////////////////////////////////////////

bool
CTinycanDriver::hwOpen(void)
{
  std::string err;
  const tinycan::Api *api = tinycan::acquire(m_library, err);
  if (nullptr == api) {
    setError(CANAL_ERROR_LIBRARY, err);
    return false;
  }

  // Connect when the interface is plugged in; do not reopen by itself
  char options[] = "AutoConnect=1;AutoReopen=0";
  api->CanSetOptions(options);

  int32_t rv = api->CanDeviceOpen(m_index, nullptr);
  if (rv < 0) {
    setError(CANAL_ERROR_HARDWARE, "Unable to open the Tiny-CAN interface: " + tinycan::errorText(rv));
    tinycan::release();
    return false;
  }

  rv = api->CanSetSpeed(m_index, (uint16_t) m_bitrate);
  if (rv < 0) {
    setError(CANAL_ERROR_BAUDRATE, "Unable to set the bit rate: " + tinycan::errorText(rv));
    api->CanDeviceClose(m_index);
    tinycan::release();
    return false;
  }

  uint8_t mode = tinycan::OP_CAN_START;
  if (m_flags & TINYCAN_FLAG_LISTEN_ONLY) {
    mode = tinycan::OP_CAN_START_LOM;
  }
  else if (m_flags & TINYCAN_FLAG_NO_RETRANS) {
    mode = tinycan::OP_CAN_START_NO_RETRANS;
  }
  rv = api->CanSetMode(m_index, mode, tinycan::CAN_CMD_ALL_CLEAR);
  if (rv < 0) {
    setError(CANAL_ERROR_HARDWARE, "Unable to start the CAN bus: " + tinycan::errorText(rv));
    api->CanDeviceClose(m_index);
    tinycan::release();
    return false;
  }

  std::lock_guard<std::mutex> lock(m_hwMutex);
  m_api        = api;
  m_canStatus  = tinycan::CAN_STATUS_OK;
  m_nextStatus = std::chrono::steady_clock::now();
  return true;
}

void
CTinycanDriver::hwClose(void)
{
  const tinycan::Api *api;
  {
    std::lock_guard<std::mutex> lock(m_hwMutex);
    api   = m_api;
    m_api = nullptr;
  }
  if (nullptr == api) {
    return;
  }
  api->CanSetMode(m_index, tinycan::OP_CAN_STOP, tinycan::CAN_CMD_ALL_CLEAR);
  api->CanDeviceClose(m_index);
  tinycan::release();
}

int
CTinycanDriver::hwWrite(const canalMsgFD &msg)
{
  if (m_flags & TINYCAN_FLAG_LISTEN_ONLY) {
    return CANAL_ERROR_NOT_SUPPORTED;
  }

  tinycan::TCanMsg tx;
  std::memset(&tx, 0, sizeof(tx));
  tx.Id    = msg.id;
  tx.Flags = (msg.sizeData & tinycan::MSG_LEN_MASK) | tinycan::MSG_TXD;
  if (msg.flags & CANAL_IDFLAG_EXTENDED) {
    tx.Flags |= tinycan::MSG_EFF;
  }
  if (msg.flags & CANAL_IDFLAG_RTR) {
    tx.Flags |= tinycan::MSG_RTR;
  }
  else {
    std::memcpy(tx.Data, msg.data, msg.sizeData);
  }

  std::lock_guard<std::mutex> lock(m_hwMutex);
  if (nullptr == m_api) {
    return CANAL_ERROR_NOT_OPEN;
  }
  const int32_t rv = m_api->CanTransmit(m_index, &tx, 1);
  if (rv < 0) {
    return CANAL_ERROR_TRM_FULL;
  }
  return CANAL_ERROR_SUCCESS;
}

// Called with m_hwMutex held
void
CTinycanDriver::hwUpdateStatus(void)
{
  tinycan::TDeviceStatus st;
  std::memset(&st, 0, sizeof(st));
  if (m_api->CanGetDeviceStatus(m_index, &st) < 0) {
    return;
  }

  unsigned long busStatus = CANAL_STATUS_ACTIVE;
  switch (st.CanStatus) {
    case tinycan::CAN_STATUS_WARNING:
      busStatus = CANAL_STATUS_BUS_WARN;
      break;
    case tinycan::CAN_STATUS_PASSIV:
      busStatus = CANAL_STATUS_PASSIVE;
      break;
    case tinycan::CAN_STATUS_BUS_OFF:
      busStatus = CANAL_STATUS_BUS_OFF;
      break;
    default:
      break;
  }
  if (st.DrvStatus < tinycan::DRV_STATUS_CAN_OPEN) {
    busStatus = CANAL_STATUS_STOPPED; // Unplugged
  }

  const uint8_t was = m_canStatus;
  m_canStatus       = st.CanStatus;
  {
    std::lock_guard<std::mutex> lock(m_mutex);
    const unsigned long keep = CANAL_STATUS_RECIVE_BUFFER_FULL | CANAL_STATUS_TRANSMIT_BUFFER_FULL;
    m_status.channel_status  = (m_status.channel_status & keep) | busStatus;
    if (was != st.CanStatus) {
      if (tinycan::CAN_STATUS_WARNING == st.CanStatus) {
        m_stat.cntBusWarnings++;
      }
      else if (tinycan::CAN_STATUS_BUS_OFF == st.CanStatus) {
        m_stat.cntBusOff++;
      }
    }
    if (tinycan::FIFO_OK != st.FifoStatus) {
      m_stat.cntOverruns++;
    }
  }

  // Leave bus off, as Qt's Tiny-CAN plugin does
  if ((tinycan::CAN_STATUS_BUS_OFF == st.CanStatus) && !(m_flags & TINYCAN_FLAG_NO_BUSOFF_RESET)) {
    m_api->CanSetMode(m_index, tinycan::OP_CAN_RESET, tinycan::CAN_CMD_NONE);
  }
}

bool
CTinycanDriver::hwRead(canalMsgFD &msg, uint32_t timeout)
{
  const auto end = std::chrono::steady_clock::now() + std::chrono::milliseconds(timeout);

  while (m_bRun) {
    {
      std::lock_guard<std::mutex> lock(m_hwMutex);
      if (nullptr == m_api) {
        return false;
      }

      const auto now = std::chrono::steady_clock::now();
      if (now >= m_nextStatus) {
        m_nextStatus = now + std::chrono::milliseconds(250);
        hwUpdateStatus();
      }

      while (m_api->CanReceiveGetCount(m_index) > 0) {
        tinycan::TCanMsg rx;
        std::memset(&rx, 0, sizeof(rx));
        if (m_api->CanReceive(m_index, &rx, 1) <= 0) {
          break;
        }
        if (rx.Flags & (tinycan::MSG_ERROR | tinycan::MSG_TXD)) {
          continue; // Bus error messages (see the status) and own frames
        }
        msg.flags = 0;
        if (rx.Flags & tinycan::MSG_EFF) {
          msg.flags |= CANAL_IDFLAG_EXTENDED;
        }
        if (rx.Flags & tinycan::MSG_RTR) {
          msg.flags |= CANAL_IDFLAG_RTR;
        }
        msg.id       = rx.Id & ((msg.flags & CANAL_IDFLAG_EXTENDED) ? CAN_MAX_EXTENDED_ID : CAN_MAX_STANDARD_ID);
        msg.sizeData = (uint8_t) (rx.Flags & tinycan::MSG_LEN_MASK);
        if (msg.sizeData > 8) {
          msg.sizeData = 8;
        }
        if (!(msg.flags & CANAL_IDFLAG_RTR)) {
          std::memcpy(msg.data, rx.Data, msg.sizeData);
        }
        return true;
      }
    }

    // Nothing there: wait a little (close() wakes us)
    const auto now = std::chrono::steady_clock::now();
    if (now >= end) {
      return false;
    }
    std::unique_lock<std::mutex> lock(m_hwMutex);
    const auto wake = std::min(end, now + std::chrono::milliseconds(2));
    m_hwCv.wait_until(lock, wake, [&]() { return !m_bRun; });
  }
  return false;
}

int
CTinycanDriver::hwSetBaudrate(uint32_t baudrate)
{
  const uint32_t speed = tinycanSpeed(baudrate);
  if (0 == speed) {
    return CANAL_ERROR_BAUDRATE;
  }
  std::lock_guard<std::mutex> lock(m_hwMutex);
  if (nullptr == m_api) {
    return CANAL_ERROR_NOT_OPEN;
  }
  if (m_api->CanSetSpeed(m_index, (uint16_t) speed) < 0) {
    return CANAL_ERROR_BAUDRATE;
  }
  m_bitrate = speed;
  return CANAL_ERROR_SUCCESS;
}
