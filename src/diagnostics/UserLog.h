#pragma once

#include <string>

namespace kissingduck::diagnostics
{
enum class Level
{
  Info,
  Warning,
  Error,
};

class UserLog final
{
public:
  static bool Append(Level level, const std::string& message) noexcept;
  static std::string PathForDisplay() noexcept;
};
}
