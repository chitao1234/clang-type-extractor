#include "type_extraction.h"

#include <string>

#include "type_dependency_builder.h"

#include "clang/AST/ASTConsumer.h"
#include "clang/AST/ASTContext.h"
#include "clang/AST/Decl.h"
#include "clang/AST/DeclCXX.h"
#include "clang/Frontend/CompilerInstance.h"
#include "llvm/ADT/StringRef.h"

using namespace clang;

namespace cte {

namespace {

class TypeExtractionConsumer : public ASTConsumer {
public:
  TypeExtractionConsumer(const ToolConfig &Config, ExtractionSummary &Summary,
                         std::string InputFile)
      : Config(Config), Summary(Summary), InputFile(std::move(InputFile)) {}

  void HandleTranslationUnit(ASTContext &Context) override {
    if (Summary.Success)
      return;

    const auto *TargetDecl = findTargetDecl(*Context.getTranslationUnitDecl());
    if (!TargetDecl)
      return;

    TypeDependencyBuilder Builder(Context, Config);
    if (!Builder.build(TargetDecl))
      return;

    Summary.Success = true;
    Summary.SourceFile = InputFile;
    Summary.Warnings = Builder.takeWarnings();
    Summary.Output = Builder.renderHeader(InputFile);
  }

private:
  const TypeDecl *findTargetDecl(const DeclContext &Ctx) const {
    for (const Decl *Child : Ctx.decls()) {
      if (const auto *TypeD = dyn_cast<TypeDecl>(Child)) {
        if (matchesTarget(*TypeD)) {
          if (const auto *Tag = dyn_cast<TagDecl>(TypeD)) {
            if (const TagDecl *Definition = Tag->getDefinition())
              TypeD = Definition;
          }
          return TypeD;
        }
      }

      if (const auto *InnerCtx = dyn_cast<DeclContext>(Child)) {
        if (const TypeDecl *Found = findTargetDecl(*InnerCtx))
          return Found;
      }
    }
    return nullptr;
  }

  bool matchesTarget(const TypeDecl &Decl) const {
    if (Config.MainFileOnly && !isInMainFile(Decl))
      return false;

    if (const auto *Tag = dyn_cast<TagDecl>(&Decl)) {
      if (!Tag->isCompleteDefinition())
        return false;
    }

    return Decl.getQualifiedNameAsString() == Config.TypeName;
  }

  bool isInMainFile(const Decl &Decl) const {
    SourceLocation Loc = Decl.getBeginLoc();
    if (Loc.isInvalid())
      return false;
    const SourceManager &SM = Decl.getASTContext().getSourceManager();
    return SM.isWrittenInMainFile(SM.getSpellingLoc(Loc));
  }

  const ToolConfig &Config;
  ExtractionSummary &Summary;
  std::string InputFile;
};

class TypeExtractionAction : public ASTFrontendAction {
public:
  TypeExtractionAction(const ToolConfig &Config, ExtractionSummary &Summary)
      : Config(Config), Summary(Summary) {}

  std::unique_ptr<ASTConsumer> CreateASTConsumer(CompilerInstance &CI,
                                                 llvm::StringRef InFile) override {
    return std::make_unique<TypeExtractionConsumer>(Config, Summary,
                                                    InFile.str());
  }

private:
  const ToolConfig &Config;
  ExtractionSummary &Summary;
};

} // namespace

TypeExtractionActionFactory::TypeExtractionActionFactory(
    const ToolConfig &Config, ExtractionSummary &Summary)
    : Config(Config), Summary(Summary) {}

std::unique_ptr<FrontendAction> TypeExtractionActionFactory::create() {
  return std::make_unique<TypeExtractionAction>(Config, Summary);
}

} // namespace cte
