#pragma once
#include <filesystem>

namespace cygi {
struct ApplicationPaths {
    std::filesystem::path installation, config, data;
    bool managed = false;
    bool portable = false;
};
// Portable copies keep their existing paths. Managed copies use the locations
// recorded by CyInstaller; the application never manufactures installation metadata.
ApplicationPaths ReadApplicationPaths(const std::filesystem::path& executable);
const ApplicationPaths& CurrentApplicationPaths();
}
