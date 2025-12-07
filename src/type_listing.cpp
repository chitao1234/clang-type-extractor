#include "type_listing.h"

#include "logging.h"

#include "clang/AST/ASTConsumer.h"
#include "clang/AST/ASTContext.h"
#include "clang/AST/Decl.h"
#include "clang/AST/RecursiveASTVisitor.h"
#include "clang/Frontend/CompilerInstance.h"
#include "llvm/ADT/DenseSet.h"

using namespace clang;

namespace cte {

namespace {

class TypeListingVisitor : public RecursiveASTVisitor<TypeListingVisitor> {
public:
  TypeListingVisitor(ASTContext &Context, TypeListSummary &Summary,
                     bool MainFileOnly)
      : Summary(Summary), SM(Context.getSourceManager()),
        MainFileOnly(MainFileOnly) {}

  bool VisitTypeDecl(TypeDecl *Decl) {
    if (!Decl)
      return true;

    const TypeDecl *Key = Decl;
    if (const auto *Tag = dyn_cast<TagDecl>(Decl)) {
      const TagDecl *Definition = Tag->getDefinition();
      if (!Definition)
        return true;
      Key = Definition;
    }

    if (MainFileOnly && !isInMainFile(*Key))
      return true;

    if (!Visited.insert(Key).second)
      return true;

    std::string Qualified = Key->getQualifiedNameAsString();
    if (Qualified.empty() && isa<TagDecl>(Key)) {
      Qualified = cast<TagDecl>(Key)->getNameAsString();
    }

    if (!Qualified.empty())
      Summary.TypeNames.push_back(Qualified);
    return true;
  }

private:
  bool isInMainFile(const Decl &Decl) const {
    if (!MainFileOnly)
      return true;
    SourceLocation Loc = Decl.getBeginLoc();
    if (Loc.isInvalid())
      return false;
    return SM.isWrittenInMainFile(SM.getSpellingLoc(Loc));
  }

  TypeListSummary &Summary;
  const SourceManager &SM;
  bool MainFileOnly;
  llvm::DenseSet<const TypeDecl *> Visited;
};

class TypeListingConsumer : public ASTConsumer {
public:
  TypeListingConsumer(TypeListSummary &Summary, bool MainFileOnly)
      : Summary(Summary), MainFileOnly(MainFileOnly) {}

  void HandleTranslationUnit(ASTContext &Context) override {
    TypeListingVisitor Visitor(Context, Summary, MainFileOnly);
    logVerbose("Traversing translation unit for type listing.");
    Visitor.TraverseDecl(Context.getTranslationUnitDecl());
  }

private:
  TypeListSummary &Summary;
  bool MainFileOnly;
};

class TypeListingAction : public ASTFrontendAction {
public:
  TypeListingAction(TypeListSummary &Summary, bool MainFileOnly)
      : Summary(Summary), MainFileOnly(MainFileOnly) {}

  std::unique_ptr<ASTConsumer> CreateASTConsumer(CompilerInstance &,
                                                 llvm::StringRef) override {
    return std::make_unique<TypeListingConsumer>(Summary, MainFileOnly);
  }

private:
  TypeListSummary &Summary;
  bool MainFileOnly;
};

} // namespace

TypeListingActionFactory::TypeListingActionFactory(TypeListSummary &Summary,
                                                   bool MainFileOnly)
    : Summary(Summary), MainFileOnly(MainFileOnly) {}

std::unique_ptr<FrontendAction> TypeListingActionFactory::create() {
  return std::make_unique<TypeListingAction>(Summary, MainFileOnly);
}

} // namespace cte
