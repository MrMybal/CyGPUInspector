#pragma once
#include "Operations.hpp"
#include <cymcp/resources.hpp>

namespace cygi {
struct DocumentationResource {
    std::string uri, name, mime_type;
    std::filesystem::path file;
};
struct ToolExposureOptions {
    bool code_mode = false;
    cymcp::ToolGatewayOptions gateway;
    std::vector<DocumentationResource> documents;
};
// Host configuration only; never supplied by an operation or script.
ToolExposureOptions ReadToolExposureOptions();
std::string CategorizedOperationName(const std::string&);

// Owns the exposed registry and its shared resources for the transport lifetime.
// Aliases delegate to the original registry, including its policy and schemas.
class ToolExposure {
    std::shared_ptr<const cymcp::Registry> tools_;
    std::shared_ptr<cymcp::ResourceRegistry> resources_;
public:
    explicit ToolExposure(std::shared_ptr<const cymcp::Registry>,
                          ToolExposureOptions = ReadToolExposureOptions(),
                          std::shared_ptr<cymcp::ResourceRegistry> = {});
    std::shared_ptr<const cymcp::Registry> tools() const { return tools_; }
    std::shared_ptr<cymcp::ResourceRegistry> resources() const { return resources_; }
};
}
