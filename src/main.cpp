#include <algorithm>
#include <optional>
#include <string>
#include <system_error>
#include <utility>
#include <vector>

#include "config.h"
#include "driver_utils.h"
#include "logging.h"
#include "type_extraction.h"
#include "type_listing.h"

#include "clang/Tooling/CommonOptionsParser.h"
#include "clang/Tooling/Tooling.h"
#include "llvm/Support/CommandLine.h"
#include "llvm/Support/FileSystem.h"
#include "llvm/Support/InitLLVM.h"
#include "llvm/Support/raw_ostream.h"

using namespace clang;
using namespace clang::tooling;
using namespace cte;

static llvm::cl::OptionCategory ExtractorCategory("clang-type-extractor");
static llvm::cl::opt<std::string>
    TargetType("type", llvm::cl::desc("Fully qualified name of the type to extract"),
               llvm::cl::value_desc("name"), llvm::cl::init(""),
               llvm::cl::cat(ExtractorCategory));
static llvm::cl::opt<std::string>
    OutputHeader("output",
                 llvm::cl::desc("Destination header file (or - for stdout)"),
                 llvm::cl::value_desc("file"), llvm::cl::init(""),
                 llvm::cl::cat(ExtractorCategory));
static llvm::cl::opt<bool>
    VerboseOpt("verbose", llvm::cl::desc("Emit verbose diagnostics"),
               llvm::cl::cat(ExtractorCategory));
static llvm::cl::list<std::string>
    StripCompilerArgs("strip-arg",
                      llvm::cl::desc("Strip a compiler argument from the compile "
                                     "commands (repeatable)"),
                      llvm::cl::value_desc("arg"), llvm::cl::ZeroOrMore,
                      llvm::cl::cat(ExtractorCategory));
static llvm::cl::opt<bool>
    ListTypesOpt("list-types",
                 llvm::cl::desc("List all type declarations found in the source "
                                "files instead of extracting one"),
                 llvm::cl::cat(ExtractorCategory));
static llvm::cl::opt<bool>
    MainFileOnlyOpt("main-file-only",
                    llvm::cl::desc("Only consider declarations written in the main "
                                   "source file(s)"),
                    llvm::cl::init(false), llvm::cl::cat(ExtractorCategory));

int main(int argc, const char **argv) {
  llvm::InitLLVM X(argc, argv);
  llvm::cl::HideUnrelatedOptions(ExtractorCategory);
  auto ExpectedParser =
      CommonOptionsParser::create(argc, argv, ExtractorCategory);
  if (!ExpectedParser) {
    llvm::errs() << ExpectedParser.takeError();
    return 1;
  }

  CommonOptionsParser &OptionsParser = ExpectedParser.get();
  const std::vector<std::string> &SourcePaths =
      OptionsParser.getSourcePathList();
  setVerboseEnabled(VerboseOpt);

  if (ListTypesOpt && !TargetType.empty()) {
    llvm::errs()
        << "warning: --type is ignored when --list-types is specified.\n";
  }

  if (!ListTypesOpt && TargetType.empty()) {
    llvm::errs() << "error: --type must be provided unless --list-types is "
                    "specified.\n";
    return 1;
  }

  if (!ListTypesOpt && OutputHeader.empty()) {
    llvm::errs() << "error: --output must be provided for type extraction.\n";
    return 1;
  }

  ClangTool Tool(OptionsParser.getCompilations(), SourcePaths);

  ToolConfig Config{TargetType, OutputHeader, MainFileOnlyOpt};
  ExtractionSummary Summary;
  TypeListSummary ListSummary;

  if (!StripCompilerArgs.empty()) {
    std::vector<std::string> ToStrip(StripCompilerArgs.begin(),
                                     StripCompilerArgs.end());
    logVerbose("Configured to strip arguments: " + joinCommandLine(ToStrip));
    Tool.appendArgumentsAdjuster(createStripAdjuster(std::move(ToStrip)));
  }

  if (auto TargetTriple = detectDefaultTargetTriple(
          OptionsParser.getCompilations(), SourcePaths)) {
    logVerbose("Injecting -target '" + *TargetTriple +
               "' into compile commands.");
    Tool.appendArgumentsAdjuster(createTargetInjectionAdjuster(*TargetTriple));
  }

  int Result = 0;
  if (ListTypesOpt) {
    TypeListingActionFactory Factory(ListSummary, MainFileOnlyOpt);
    Result = Tool.run(&Factory);
  } else {
    TypeExtractionActionFactory Factory(Config, Summary);
    Result = Tool.run(&Factory);
  }
  if (Result != 0)
    return Result;

  if (ListTypesOpt) {
    std::sort(ListSummary.TypeNames.begin(), ListSummary.TypeNames.end());
    for (const std::string &Name : ListSummary.TypeNames)
      llvm::outs() << Name << "\n";
    return 0;
  }

  if (!Summary.Success) {
    llvm::errs() << "error: type '" << Config.TypeName
                 << "' was not found in the provided sources\n";
    return 1;
  }

  if (Config.OutputPath == "-") {
    llvm::outs() << Summary.Output;
  } else {
    std::error_code EC;
    llvm::raw_fd_ostream OS(Config.OutputPath, EC, llvm::sys::fs::OF_Text);
    if (EC) {
      llvm::errs() << "error: failed to open '" << Config.OutputPath
                   << "': " << EC.message() << "\n";
      return 1;
    }
    OS << Summary.Output;
  }

  for (const std::string &Warning : Summary.Warnings) {
    llvm::errs() << "warning: " << Warning << "\n";
  }

  return 0;
}
