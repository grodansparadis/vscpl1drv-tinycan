// tinycan-lib.h
//
// The Tiny-CAN API of MHS Elektronik (mhstcan.dll / libmhstcan.so), loaded
// at run time. Only the parts this driver uses. The types and values are
// those of the Tiny-CAN API (can_types.h and can_drv.h of the Tiny-CAN
// software).
//
// This file is part of the VSCP (https://www.vscp.org)
// SPDX-License-Identifier: MIT
// Copyright (C) 2000-2026 Ake Hedman, Grodans Paradis AB <info@grodansparadis.com>
//

#ifndef TINYCAN_LIB_H
#define TINYCAN_LIB_H

#include <cstdint>
#include <string>

#ifdef _WIN32
#define TC_CALL __stdcall
#else
#define TC_CALL
#endif

namespace tinycan {

// Channel index of CanDeviceOpen and the other functions
const uint32_t INDEX_CAN_KANAL_A = 0x00000000;
const uint32_t INDEX_CAN_KANAL_B = 0x00010000;

#pragma pack(push, 1)

/// A CAN frame (TCanMsg)
struct TCanMsg {
  uint32_t Id;
  uint32_t Flags; // See MSG_* below
  uint8_t Data[8];
  uint32_t Sec;   // Time stamp
  uint32_t USec;
};

/// TDeviceStatus
struct TDeviceStatus {
  uint32_t DrvStatus;
  uint8_t CanStatus;  // CAN_STATUS_*
  uint8_t FifoStatus; // FIFO_*
};

#pragma pack(pop)

// Bits of TCanMsg.Flags
const uint32_t MSG_LEN_MASK = 0x0000000f; // Data length 0-8
const uint32_t MSG_TXD      = 0x00000010; // A frame this channel sent
const uint32_t MSG_ERROR    = 0x00000020; // A bus error message
const uint32_t MSG_RTR      = 0x00000040; // Remote request
const uint32_t MSG_EFF      = 0x00000080; // Extended (29-bit) id

// CanSetMode operations
const uint8_t OP_CAN_START            = 1;
const uint8_t OP_CAN_STOP             = 2;
const uint8_t OP_CAN_RESET            = 3; // Also leaves bus off
const uint8_t OP_CAN_START_LOM        = 4; // Listen only
const uint8_t OP_CAN_START_NO_RETRANS = 5; // No automatic retransmission

// CanSetMode commands
const uint16_t CAN_CMD_NONE      = 0x0000;
const uint16_t CAN_CMD_ALL_CLEAR = 0x0fff;

// TDeviceStatus.CanStatus
const uint8_t CAN_STATUS_OK      = 0;
const uint8_t CAN_STATUS_ERROR   = 1;
const uint8_t CAN_STATUS_WARNING = 2;
const uint8_t CAN_STATUS_PASSIV  = 3;
const uint8_t CAN_STATUS_BUS_OFF = 4;

// TDeviceStatus.FifoStatus
const uint8_t FIFO_OK = 0;

// TDeviceStatus.DrvStatus
const uint32_t DRV_STATUS_CAN_OPEN = 6; // Lower: no device

typedef int32_t(TC_CALL *fnCanInitDriver)(char *options);
typedef void(TC_CALL *fnCanDownDriver)(void);
typedef int32_t(TC_CALL *fnCanSetOptions)(char *options);
typedef int32_t(TC_CALL *fnCanDeviceOpen)(uint32_t index, char *parameter);
typedef int32_t(TC_CALL *fnCanDeviceClose)(uint32_t index);
typedef int32_t(TC_CALL *fnCanSetMode)(uint32_t index, uint8_t mode, uint16_t command);
typedef int32_t(TC_CALL *fnCanTransmit)(uint32_t index, TCanMsg *msg, int32_t count);
typedef int32_t(TC_CALL *fnCanReceive)(uint32_t index, TCanMsg *msg, int32_t count);
typedef uint32_t(TC_CALL *fnCanReceiveGetCount)(uint32_t index);
typedef int32_t(TC_CALL *fnCanSetSpeed)(uint32_t index, uint16_t speed);
typedef int32_t(TC_CALL *fnCanGetDeviceStatus)(uint32_t index, TDeviceStatus *status);

/// The functions of the loaded library
struct Api {
  fnCanInitDriver CanInitDriver;
  fnCanDownDriver CanDownDriver;
  fnCanSetOptions CanSetOptions;
  fnCanDeviceOpen CanDeviceOpen;
  fnCanDeviceClose CanDeviceClose;
  fnCanSetMode CanSetMode;
  fnCanTransmit CanTransmit;
  fnCanReceive CanReceive;
  fnCanReceiveGetCount CanReceiveGetCount;
  fnCanSetSpeed CanSetSpeed;
  fnCanGetDeviceStatus CanGetDeviceStatus;
};

/*!
  Load the Tiny-CAN library and start its driver (CanInitDriver), once for
  the process. Every successful call needs a release().
  @param path The library to load, empty for the default name
  @param err Why it failed
  @return The functions, or nullptr
*/
const Api *
acquire(const std::string &path, std::string &err);

/// Stop the driver and unload the library after the last user
void
release(void);

/// Text for a Tiny-CAN error code (< 0)
std::string
errorText(int32_t code);

} // namespace tinycan

#endif
