#include "diagnostics/UserLog.h"

#include <chrono>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <sstream>

namespace kissingduck::diagnostics
{
namespace
{
std::filesystem::path logPath()
{
  if(const char* localAppData = std::getenv("LOCALAPPDATA"))
    return std::filesystem::path(localAppData) / "KissingDuck" / "Logs" / "KissingDuck.log";
  return std::filesystem::temp_directory_path() / "KissingDuck" / "Logs" / "KissingDuck.log";
}

const char* levelName(Level level) noexcept
{
  switch(level)
  {
    case Level::Info: return "INFO";
    case Level::Warning: return "WARNING";
    case Level::Error: return "ERROR";
  }
  return "INFO";
}
}

bool UserLog::Append(Level level, const std::string& message) noexcept
{
  try
  {
    const auto path = logPath();
    std::filesystem::create_directories(path.parent_path());

    const auto now = std::chrono::system_clock::now();
    const std::time_t time = std::chrono::system_clock::to_time_t(now);
    std::tm localTime {};
    localtime_s(&localTime, &time);

    std::ofstream stream(path, std::ios::app);
    if(!stream)
      return false;

    stream << std::put_time(&localTime, "%Y-%m-%d %H:%M:%S")
           << " [" << levelName(level) << "] " << message << '\n';
    return static_cast<bool>(stream);
  }
  catch(...)
  {
    return false;
  }
}

std::string UserLog::PathForDisplay() noexcept
{
  try
  {
    return logPath().u8string();
  }
  catch(...)
  {
    return "%LOCALAPPDATA%\\KissingDuck\\Logs\\KissingDuck.log";
  }
}
}
