// Builds the list of dependent type declarations
#pragma once

#include <string>
#include <vector>

#include "config.h"
#include "logging.h"
#include "llvm/ADT/DenseMap.h"
#include "llvm/ADT/DenseSet.h"
#include "llvm/ADT/StringRef.h"
#include "llvm/Support/raw_ostream.h"

namespace clang {
class ASTContext;
class Decl;
class DeclContext;
class LangOptions;
class QualType;
class SourceManager;
class TypeDecl;
class TypedefNameDecl;
class TagDecl;
class NamespaceDecl;
} // namespace clang

namespace cte {

enum class TypeUse {
  NeedsDeclaration,
  NeedsDefinition,
};

class TypeDependencyBuilder {
public:
  TypeDependencyBuilder(clang::ASTContext &Context, const ToolConfig &Config);
  ~TypeDependencyBuilder();

  bool build(const clang::TypeDecl *Root);
  std::vector<std::string> takeWarnings();
  std::string renderHeader(llvm::StringRef InputFile);

private:
  class WarningSink : public LogSink {
  public:
    void handle(const LogMessage &Message) override;
    void clear() { Messages.clear(); }
    std::vector<std::string> take() { return std::move(Messages); }

  private:
    std::vector<std::string> Messages;
  };

  struct TypeNode {
    const clang::TypeDecl *Decl = nullptr;
    std::vector<const clang::TypeDecl *> HardDeps;
    std::vector<const clang::TypeDecl *> SoftDeps;
  };

  bool isInMainFile(const clang::Decl &D) const;
  bool shouldInclude(const clang::Decl &D) const;
  void visitDecl(const clang::TypeDecl *Decl, const clang::TypeDecl *Parent,
                 TypeUse Use);
  void collectFromDecl(const clang::TypeDecl *Decl);
  void visitType(clang::QualType QT, const clang::TypeDecl *Parent,
                 TypeUse Use);
  std::string printDecl(const clang::TypeDecl &Decl);
  const clang::TagDecl *getTagDeclFromType(clang::QualType QT) const;
  const clang::TypeDecl *canonicalDecl(const clang::TypeDecl *Decl) const;
  TypeNode &getOrCreateNode(const clang::TypeDecl *Decl);
  const TypeNode *findNode(const clang::TypeDecl *Decl) const;
  void addHardDependency(const clang::TypeDecl *From,
                         const clang::TypeDecl *To);
  void addSoftDependency(const clang::TypeDecl *From,
                         const clang::TypeDecl *To);
  bool wouldCreateCycle(const clang::TypeDecl *From,
                        const clang::TypeDecl *To) const;
  void promoteSoftDependencies();
  void recordForwardDeclaration(const clang::TagDecl &Decl);
  void prepareForwardDeclarations();
  std::string renderForwardDeclaration(const clang::TagDecl &Decl);
  void computeOrdering();
  std::vector<const clang::DeclContext *>
  getNamespaceContexts(const clang::Decl &Decl) const;
  void
  printNamespaceOpen(llvm::raw_ostream &OS,
                     const std::vector<const clang::DeclContext *> &Contexts);
  void
  printNamespaceClose(llvm::raw_ostream &OS,
                      const std::vector<const clang::DeclContext *> &Contexts);
  clang::ASTContext &Context;
  const ToolConfig &Config;
  const clang::SourceManager &SM;
  const clang::LangOptions &LangOpts;
  std::vector<const clang::TypeDecl *> OrderedDecls;
  std::vector<const clang::TypeDecl *> DiscoveryOrder;
  llvm::DenseMap<const clang::TypeDecl *, TypeNode> Nodes;
  llvm::DenseSet<const clang::TypeDecl *> VisitStatus;
  std::vector<const clang::TagDecl *> ForwardDecls;
  llvm::DenseSet<const clang::TagDecl *> ForwardDeclSet;
  WarningSink WarningCollector;
};

} // namespace cte
