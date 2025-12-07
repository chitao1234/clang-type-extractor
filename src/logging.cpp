#include "logging.h"

#include <algorithm>
#include <vector>

#include "llvm/Support/raw_ostream.h"

namespace cte {
namespace {
bool VerboseEnabled = false;

class StderrSink final : public LogSink {
public:
  void handle(const LogMessage &Message) override {
    llvm::raw_ostream &OS = llvm::errs();
    OS << "[" << levelTag(Message.Level) << "]";
    if (!Message.Category.empty())
      OS << "[" << Message.Category << "]";
    OS << " " << Message.Message << "\n";
  }

private:
  static llvm::StringRef levelTag(LogLevel Level) {
    switch (Level) {
    case LogLevel::Info:
      return "info";
    case LogLevel::Warning:
      return "warning";
    case LogLevel::Error:
      return "error";
    case LogLevel::Verbose:
      return "verbose";
    }
    return "log";
  }
};

StderrSink DefaultSink;

std::vector<LogSink *> &getSinks() {
  static std::vector<LogSink *> Sinks = {&DefaultSink};
  return Sinks;
}

llvm::StringRef defaultCategory() { return "general"; }
} // namespace

void setVerboseEnabled(bool Enabled) { VerboseEnabled = Enabled; }

bool isVerboseEnabled() { return VerboseEnabled; }

void addLogSink(LogSink *Sink) {
  if (!Sink)
    return;
  auto &Sinks = getSinks();
  if (std::find(Sinks.begin(), Sinks.end(), Sink) == Sinks.end())
    Sinks.push_back(Sink);
}

void removeLogSink(LogSink *Sink) {
  if (!Sink)
    return;
  auto &Sinks = getSinks();
  auto It = std::find(Sinks.begin(), Sinks.end(), Sink);
  if (It != Sinks.end())
    Sinks.erase(It);
}

void logMessage(LogLevel Level, llvm::StringRef Category,
                llvm::StringRef Message) {
  if (Level == LogLevel::Verbose && !isVerboseEnabled())
    return;

  LogMessage Payload{Level, Category.str(), Message.str()};
  for (LogSink *Sink : getSinks()) {
    Sink->handle(Payload);
  }
}

void logInfo(llvm::StringRef Category, llvm::StringRef Message) {
  logMessage(LogLevel::Info, Category, Message);
}

void logWarning(llvm::StringRef Category, llvm::StringRef Message) {
  logMessage(LogLevel::Warning, Category, Message);
}

void logError(llvm::StringRef Category, llvm::StringRef Message) {
  logMessage(LogLevel::Error, Category, Message);
}

void logVerbose(llvm::StringRef Category, llvm::StringRef Message) {
  logMessage(LogLevel::Verbose, Category, Message);
}

void logInfo(llvm::StringRef Message) { logInfo(defaultCategory(), Message); }

void logWarning(llvm::StringRef Message) {
  logWarning(defaultCategory(), Message);
}

void logError(llvm::StringRef Message) { logError(defaultCategory(), Message); }

void logVerbose(llvm::StringRef Message) {
  logVerbose(defaultCategory(), Message);
}

} // namespace cte
