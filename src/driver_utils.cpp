// Implementation of Clang driver utilities
#include "driver_utils.h"
#include "logging.h"

#include <memory>
#include <unordered_set>

#include "clang/Basic/DiagnosticIDs.h"
#include "clang/Basic/DiagnosticOptions.h"
#include "clang/Driver/Compilation.h"
#include "clang/Driver/Driver.h"
#include "clang/Driver/ToolChain.h"
#include "clang/Frontend/TextDiagnosticBuffer.h"
#include "llvm/ADT/STLExtras.h"
#include "llvm/Support/raw_ostream.h"
#include "llvm/TargetParser/Host.h"

using namespace clang;
using namespace clang::tooling;

namespace cte {

std::string joinCommandLine(const std::vector<std::string> &Args) {
  std::string Result;
  for (size_t I = 0; I < Args.size(); ++I) {
    if (I)
      Result.push_back(' ');
    Result.append(Args[I]);
  }
  return Result;
}

bool hasExplicitTargetFlag(const tooling::CommandLineArguments &CommandLine) {
  for (size_t I = 0; I < CommandLine.size(); ++I) {
    llvm::StringRef Arg = CommandLine[I];
    if (Arg == "-target" || Arg == "--target")
      return true;

    if (Arg.starts_with("--target="))
      return true;
  }
  return false;
}

std::optional<std::string>
getExplicitTargetValue(const tooling::CommandLineArguments &CommandLine) {
  for (size_t I = 0; I < CommandLine.size(); ++I) {
    llvm::StringRef Arg = CommandLine[I];
    if (Arg == "-target" || Arg == "--target") {
      if (I + 1 < CommandLine.size())
        return CommandLine[I + 1];
      return std::nullopt;
    }

    if (Arg.consume_front("--target="))
      return Arg.str();
  }
  return std::nullopt;
}

std::optional<std::string>
inferTargetWithDriver(const tooling::CompileCommand &Command) {
  if (Command.CommandLine.empty())
    return std::nullopt;

  logVerbose("Invoking driver to infer triple from command: " +
             joinCommandLine(Command.CommandLine));

  llvm::IntrusiveRefCntPtr<clang::DiagnosticIDs> DiagIDs(
      new clang::DiagnosticIDs());
  auto DiagOpts = std::make_unique<clang::DiagnosticOptions>();
  clang::TextDiagnosticBuffer DiagBuffer;
  clang::DiagnosticsEngine Diags(DiagIDs, DiagOpts.get(), &DiagBuffer, false);

  clang::driver::Driver Driver(Command.CommandLine.front(),
                               llvm::sys::getDefaultTargetTriple(), Diags);
  Driver.setCheckInputsExist(false);

  std::vector<const char *> Argv;
  Argv.reserve(Command.CommandLine.size());
  for (const std::string &Arg : Command.CommandLine)
    Argv.push_back(Arg.c_str());

  std::unique_ptr<clang::driver::Compilation> Compilation(
      Driver.BuildCompilation(Argv));
  if (!Compilation) {
    logVerbose("Driver failed to build compilation.");
    for (auto It = DiagBuffer.err_begin(); It != DiagBuffer.err_end(); ++It)
      logVerbose("  error: " + It->second);
    for (auto It = DiagBuffer.warn_begin(); It != DiagBuffer.warn_end(); ++It)
      logVerbose("  warning: " + It->second);
    return std::nullopt;
  }

  const clang::driver::ToolChain &TC = Compilation->getDefaultToolChain();
  logVerbose("Driver reported triple '" + TC.getTriple().str() + "'.");
  return TC.getTriple().str();
}

std::optional<std::string>
detectDefaultTargetTriple(const CompilationDatabase &Compilations,
                          llvm::ArrayRef<std::string> Sources) {
  for (const std::string &Source : Sources) {
    logVerbose("Inspecting compile commands for source: " + Source);
    std::vector<tooling::CompileCommand> Commands =
        Compilations.getCompileCommands(Source);
    if (Commands.empty()) {
      logVerbose("  No compile commands for this source.");
      continue;
    }
    for (const tooling::CompileCommand &Command : Commands) {
      logVerbose("  Trying command: " + joinCommandLine(Command.CommandLine));
      if (auto Explicit = getExplicitTargetValue(Command.CommandLine)) {
        logVerbose("  Found explicit -target '" + *Explicit + "'.");
        return Explicit;
      }
      if (auto DriverTriple = inferTargetWithDriver(Command))
        return DriverTriple;
      logVerbose("  Unable to infer target triple from this command.");
    }
  }
  logVerbose("Falling back to default host target; no triple detected.");
  return std::nullopt;
}

tooling::ArgumentsAdjuster
createStripAdjuster(std::vector<std::string> ToStrip) {
  auto ToStripSet = std::make_shared<std::unordered_set<std::string>>(
      ToStrip.begin(), ToStrip.end());
  return [ToStripSet](const tooling::CommandLineArguments &CommandLine,
                      llvm::StringRef) -> tooling::CommandLineArguments {
    if (ToStripSet->empty())
      return CommandLine;
    tooling::CommandLineArguments Result;
    Result.reserve(CommandLine.size());
    for (const std::string &Arg : CommandLine) {
      if (ToStripSet->count(Arg))
        continue;
      Result.push_back(Arg);
    }
    return Result;
  };
}

tooling::ArgumentsAdjuster
createTargetInjectionAdjuster(std::string Triple) {
  auto TripleStorage = std::make_shared<std::string>(std::move(Triple));
  return [TripleStorage](const tooling::CommandLineArguments &CommandLine,
                         llvm::StringRef) -> tooling::CommandLineArguments {
    if (CommandLine.empty() || hasExplicitTargetFlag(CommandLine))
      return CommandLine;

    tooling::CommandLineArguments Result;
    Result.reserve(CommandLine.size() + 2);
    Result.push_back(CommandLine.front());
    Result.push_back("-target");
    Result.push_back(*TripleStorage);
    Result.insert(Result.end(), std::next(CommandLine.begin()),
                  CommandLine.end());
    return Result;
  };
}

} // namespace cte



