// Otoform VST3 host bridge, GPL-3.0-or-later
#pragma once
namespace oto {
  struct HostClient {
    virtual void attachHost(void* (*api)(void*,const char*), void* (*parent)(void*,int), void* context) = 0;
    virtual ~HostClient() = default;
  };
}
