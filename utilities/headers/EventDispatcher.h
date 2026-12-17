#pragma once
#include <sstream>
#include <string>
#include "IEventObserver.h"
class EventDispatcher {
  template <typename T> static std::string ToText(const T& value) { std::ostringstream out; out << value; return out.str(); }
 public:
  template <typename... Args> static void Publish(const IEventObserver* observer, GameEvent event, const Args&... args) {
    if (observer) observer->OnEvent(event, {ToText(args)...});
  }
};
