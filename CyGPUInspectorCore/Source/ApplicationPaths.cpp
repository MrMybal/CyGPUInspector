#include <CyGPUInspectorCore/ApplicationPaths.hpp>
#include <CyGPUInspectorCore/Json.hpp>
#include <Windows.h>
#include <fstream>
#include <iterator>

namespace cygi {
ApplicationPaths ReadApplicationPaths(const std::filesystem::path& executable) {
    ApplicationPaths paths;
    paths.installation = executable.parent_path();
    if (paths.installation.filename() == L"App") paths.installation = paths.installation.parent_path();
    paths.config = paths.data = executable.parent_path();
    const auto receipt = paths.installation / L"_cyinstall" / L"app-install.json";
    std::ifstream input(receipt, std::ios::binary);
    if (!input) {
        if (std::filesystem::exists(paths.installation / L"_cyinstall"))
            throw std::runtime_error("Missing CyGPUInspector installation record; repair the installation");
        return paths;
    }
    const std::string text((std::istreambuf_iterator<char>(input)), {});
    Json metadata;
    if (!Json::Parse(text, metadata) || metadata["app_id"].AsString() != "mrmybal.cygpuinspector")
        throw std::runtime_error("Invalid CyGPUInspector installation record; repair the installation");
    if (metadata["portable"].AsBool()) {
        paths.installation = std::filesystem::weakly_canonical(paths.installation);
        const auto engine = paths.installation / L"_cyinstall";
        auto within = [&](const std::filesystem::path& path) {
            const auto relative = std::filesystem::weakly_canonical(path).lexically_relative(paths.installation);
            if (relative.empty() || relative.has_root_path()) return false;
            for (const auto& part : relative) if (part == L"..") return false;
            return true;
        };
        if (!within(engine) || !within(receipt))
            throw std::runtime_error("Portable updater paths escape the application folder");
        std::ifstream marker_file(engine / L"portable.json", std::ios::binary);
        Json marker;
        if (!Json::Parse({std::istreambuf_iterator<char>(marker_file), {}}, marker) ||
            marker["portable_format"].AsUInt() != 1 || marker["app_id"].AsString() != "mrmybal.cygpuinspector")
            throw std::runtime_error("Invalid portable application marker; extract the complete portable archive");
        for (const auto* key : {"config", "data", "cache", "logs"}) {
            const auto relative = std::filesystem::u8path(metadata["paths"][key].AsString());
            if (relative.empty() || relative.has_root_path() || !within(paths.installation / relative))
                throw std::runtime_error("Invalid portable data paths; extract the complete portable archive");
        }
        // Keep the established App/<settings and data> layout. Its individual files/directories
        // are protected by portable.preserve, without making the program's App folder mutable.
        paths.config = paths.data = paths.installation / L"App";
        if (!within(paths.config)) throw std::runtime_error("Portable application data escapes its folder");
        for (const auto* relative : {"App/CyGPUInspectorApp.settings.json", "App/CyGPUInspectorApp.ini", "App/Database", "App/Games", "App/Captures", "App/Images", "App/Mods", "App/Automation", "App/AssistantHistory"})
            if (!within(paths.installation / relative)) throw std::runtime_error("Portable user data escapes its application folder");
        paths.portable = paths.managed = true;
        return paths;
    }
    const auto config = std::filesystem::u8path(metadata["paths"]["config"].AsString());
    const auto data = std::filesystem::u8path(metadata["paths"]["data"].AsString());
    if (!config.is_absolute() || !data.is_absolute())
        throw std::runtime_error("Invalid CyGPUInspector data paths; repair the installation");
    paths.config = config; paths.data = data; paths.managed = true;
    return paths;
}
const ApplicationPaths& CurrentApplicationPaths() {
    static const auto paths = [] {
        std::wstring buffer(32768, L'\0');
        const auto count = GetModuleFileNameW(nullptr, buffer.data(), static_cast<DWORD>(buffer.size()));
        if (!count || count >= buffer.size()) throw std::runtime_error("Cannot locate application executable");
        return ReadApplicationPaths(std::filesystem::path(buffer.substr(0, count)));
    }();
    return paths;
}
}
