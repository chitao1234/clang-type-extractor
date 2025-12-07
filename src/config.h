// clang-type-extractor configuration and summaries
#pragma once

#include <string>
#include <vector>

namespace cte {

struct ToolConfig {
  std::string TypeName;
  std::string OutputPath;
  bool MainFileOnly;
};

struct ExtractionSummary {
  bool Success = false;
  std::string Output;
  std::string SourceFile;
  std::vector<std::string> Warnings;
};

struct TypeListSummary {
  std::vector<std::string> TypeNames;
};

} // namespace cte



