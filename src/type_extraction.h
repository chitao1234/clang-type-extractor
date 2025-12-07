// Frontend action factory that performs type extraction
#pragma once

#include <memory>

#include "config.h"
#include "clang/Frontend/FrontendActions.h"
#include "clang/Tooling/Tooling.h"

namespace cte {

class TypeExtractionActionFactory : public clang::tooling::FrontendActionFactory {
public:
  TypeExtractionActionFactory(const ToolConfig &Config,
                              ExtractionSummary &Summary);

  std::unique_ptr<clang::FrontendAction> create() override;

private:
  const ToolConfig &Config;
  ExtractionSummary &Summary;
};

} // namespace cte

