// Frontend action factory for listing declarations
#pragma once

#include <memory>

#include "config.h"
#include "clang/Frontend/FrontendActions.h"
#include "clang/Tooling/Tooling.h"

namespace cte {

class TypeListingActionFactory : public clang::tooling::FrontendActionFactory {
public:
  TypeListingActionFactory(TypeListSummary &Summary, bool MainFileOnly);

  std::unique_ptr<clang::FrontendAction> create() override;

private:
  TypeListSummary &Summary;
  bool MainFileOnly;
};

} // namespace cte

