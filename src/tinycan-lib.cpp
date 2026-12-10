// tinycan-lib.cpp
//
// The Tiny-CAN API loaded at run time. See tinycan-lib.h.
//
// This file is part of the VSCP (https://www.vscp.org)
// SPDX-License-Identifier: MIT
// Copyright (C) 2000-2026 Ake Hedman, Grodans Paradis AB <info@grodansparadis.com>
//

#include "tinycan-lib.h"

#include "dynlib.h"

#include <mutex>
#include <vector>

namespace tinycan {

namespace {

std::mutex g_mutex;
CDynLib g_lib;
Api g_api;
int g_users = 0;

std::vector<std::string>
defaultNames(void)
{
#if defined(_WIN32)
  return { "mhstcan.dll" };
#elif defined(__APPLE__)
  return { "libmhstcan.dylib" };
#else
  return { "libmhstcan.so" };
#endif
}

bool
resolveAll(std::string &err)
{
  bool ok = true;
#define TC_RESOLVE(f)                                                                                                  \
  if (!g_lib.resolve(#f, g_api.f)) {                                                                                   \
    err += std::string(#f) + " ";                                                                                      \
    ok = false;                                                                                                        \
  }
  TC_RESOLVE(CanInitDriver)
  TC_RESOLVE(CanDownDriver)
  TC_RESOLVE(CanSetOptions)
  TC_RESOLVE(CanDeviceOpen)
  TC_RESOLVE(CanDeviceClose)
  TC_RESOLVE(CanSetMode)
  TC_RESOLVE(CanTransmit)
  TC_RESOLVE(CanReceive)
  TC_RESOLVE(CanReceiveGetCount)
  TC_RESOLVE(CanSetSpeed)
  TC_RESOLVE(CanGetDeviceStatus)
#undef TC_RESOLVE
  if (!ok) {
    err = "The Tiny-CAN library " + g_lib.name() + " does not have: " + err;
  }
  return ok;
}

} // namespace

const Api *
acquire(const std::string &path, std::string &err)
{
  std::lock_guard<std::mutex> lock(g_mutex);
  if (0 == g_users) {
    std::vector<std::string> names = path.empty() ? defaultNames() : std::vector<std::string>{ path };
    if (!g_lib.load(names, err)) {
      err = "Unable to load the Tiny-CAN library: " + err;
      return nullptr;
    }
    if (!resolveAll(err)) {
      g_lib.unload();
      return nullptr;
    }
    const int32_t rv = g_api.CanInitDriver(nullptr);
    if (rv < 0) {
      err = "Tiny-CAN CanInitDriver: " + errorText(rv);
      g_lib.unload();
      return nullptr;
    }
  }
  g_users++;
  return &g_api;
}

void
release(void)
{
  std::lock_guard<std::mutex> lock(g_mutex);
  if ((g_users > 0) && (0 == --g_users)) {
    g_api.CanDownDriver();
    g_lib.unload();
  }
}

std::string
errorText(int32_t code)
{
  static const char *texts[] = {
    "No error",
    "Driver not initialized",
    "Invalid parameter values",
    "Invalid index value",
    "Invalid CAN channel",
    "General error",
    "The FIFO cannot be written",
    "The buffer cannot be written",
    "The FIFO cannot be read",
    "The buffer cannot be read",
    "Variable not found",
    "Reading of the variable is not permitted",
    "Reading buffer for the variable too small",
    "Writing of the variable is not permitted",
    "The string to be written is too long",
    "Value below the minimum",
    "Value above the maximum",
    "Access refused",
    "Invalid CAN speed",
    "Invalid baud rate",
    "Value not set",
    "No connection to the hardware",
    "Communication error with the hardware",
    "The hardware sent the wrong number of parameters",
    "Not enough memory",
    "The system cannot provide enough resources",
    "A system call returned an error",
    "The main thread is busy",
    "User allocated memory not found",
    "The main thread cannot be started",
  };
  const int32_t n = -code;
  if ((n >= 0) && (n < (int32_t) (sizeof(texts) / sizeof(texts[0])))) {
    return std::string(texts[n]) + " (" + std::to_string(code) + ")";
  }
  return "Error " + std::to_string(code);
}

} // namespace tinycan
