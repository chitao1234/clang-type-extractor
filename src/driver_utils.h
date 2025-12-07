// Utilities for interacting with Clang driver and compile commands
#pragma once

#include <optional>
#include <string>
#include <vector>

#include "clang/Tooling/ArgumentsAdjusters.h"
#include "clang/Tooling/CompilationDatabase.h"
#include "clang/Tooling/Tooling.h"
#include "llvm/ADT/ArrayRef.h"
#include "llvm/ADT/StringRef.h"

namespace cte {

bool hasExplicitTargetFlag(const clang::tooling::CommandLineArguments &CommandLine);

std::optional<std::string>
getExplicitTargetValue(const clang::tooling::CommandLineArguments &CommandLine);

std::optional<std::string>
inferTargetWithDriver(const clang::tooling::CompileCommand &Command);

std::optional<std::string>
detectDefaultTargetTriple(const clang::tooling::CompilationDatabase &Compilations,
                          llvm::ArrayRef<std::string> Sources);

clang::tooling::ArgumentsAdjuster
createStripAdjuster(std::vector<std::string> ToStrip);

clang::tooling::ArgumentsAdjuster
createTargetInjectionAdjuster(std::string Triple);

std::string joinCommandLine(const std::vector<std::string> &Args);

} // namespace cte



