// Simple logging API with severity levels and pluggable sinks.
#pragma once

#include <string>

#include "llvm/ADT/StringRef.h"

namespace cte {

enum class LogLevel { Info, Warning, Error, Verbose };

struct LogMessage {
  LogLevel Level;
  std::string Category;
  std::string Message;
};

class LogSink {
public:
  virtual ~LogSink() = default;
  virtual void handle(const LogMessage &Message) = 0;
};

// Global verbose flag controlled by CLI.
void setVerboseEnabled(bool Enabled);
bool isVerboseEnabled();

void addLogSink(LogSink *Sink);
void removeLogSink(LogSink *Sink);

void logMessage(LogLevel Level, llvm::StringRef Category,
                llvm::StringRef Message);

void logInfo(llvm::StringRef Category, llvm::StringRef Message);
void logWarning(llvm::StringRef Category, llvm::StringRef Message);
void logError(llvm::StringRef Category, llvm::StringRef Message);
void logVerbose(llvm::StringRef Category, llvm::StringRef Message);

// Convenience overloads that use a default category.
void logInfo(llvm::StringRef Message);
void logWarning(llvm::StringRef Message);
void logError(llvm::StringRef Message);
void logVerbose(llvm::StringRef Message);

} // namespace cte

