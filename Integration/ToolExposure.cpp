#include "ToolExposure.hpp"
#include <cymcp/insight.hpp>
#if defined(CYMCP_HAS_CODE_MODE)
#include <cymcp/code_mode.hpp>
#endif
#include <cstdlib>
#include <fstream>
#include <set>
#if defined(_WIN32)
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <Windows.h>
#endif

namespace cygi {
namespace {
std::filesystem::path ExecutableDirectory() {
#if defined(_WIN32)
    std::wstring path(32768, L'\0');
    const auto size = GetModuleFileNameW(nullptr, path.data(), static_cast<DWORD>(path.size()));
    if (!size || size >= path.size()) throw cymcp::Error("FileError", "Cannot locate application executable");
    return std::filesystem::path(path.substr(0, size)).parent_path();
#else
    std::error_code error;
    const auto path = std::filesystem::read_symlink("/proc/self/exe", error);
    if (error) throw cymcp::Error("FileError", "Cannot locate application executable");
    return path.parent_path();
#endif
}
std::vector<cymcp::DocumentationLink> DefaultDocumentation() {
    // Metadata fallback for a bare executable; packaged builds provide readable local resources.
    cymcp::DocumentationLink ai, manual;
    ai.id = "ai-guide"; ai.title = "CyGPUInspector agent guide"; ai.kind = "ai";
    ai.uri = "https://github.com/MrMybal/CyGPUInspector/blob/main/Docs/AgentGuide.md";
    ai.format = "markdown"; ai.mime_type = "text/markdown"; ai.language = "en";
    manual.id = "app-manual"; manual.title = "Complete CyGPUInspector manual";
    manual.uri = "https://mrmybal.github.io/CyGPUInspector/manual/Documentation.html#/en/mcp";
    manual.format = "cydoc"; manual.mime_type = "text/html"; manual.language = "en";
    return {ai, manual};
}
std::string FileUri(const std::filesystem::path& file) {
    const auto path = std::filesystem::absolute(file).lexically_normal().generic_u8string();
    std::string uri = "file://";
    if (path.empty() || path.front() != u8'/') uri += '/';
    constexpr char digits[] = "0123456789ABCDEF";
    for (const auto value : path) {
        const auto c = static_cast<unsigned char>(value);
        if ((c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9') ||
            c == '/' || c == ':' || c == '-' || c == '_' || c == '.' || c == '~') uri += static_cast<char>(c);
        else { uri += '%'; uri += digits[c >> 4]; uri += digits[c & 15]; }
    }
    return uri;
}
std::size_t Setting(const char* key, std::size_t fallback, std::size_t min, std::size_t max) {
    const char* value = std::getenv(key);
    if (!value || !*value) return fallback;
    const std::string text(value);
    if (text.find_first_not_of("0123456789") != std::string::npos)
        throw cymcp::Error("InvalidOptions", std::string("Invalid host setting: ") + key);
    std::size_t used = 0;
    const auto number = std::stoull(text, &used);
    if (used != text.size() || number < min || number > max)
        throw cymcp::Error("InvalidOptions", std::string("Invalid host setting: ") + key);
    return static_cast<std::size_t>(number);
}
std::string ReadFile(const std::filesystem::path& file, std::size_t limit) {
    std::ifstream stream(file, std::ios::binary);
    if (!stream) throw cymcp::Error("FileError", "Cannot open configured documentation file");
    std::string bytes;
    char buffer[8192];
    while (stream.read(buffer, sizeof(buffer)) || stream.gcount()) {
        if (bytes.size() + static_cast<std::size_t>(stream.gcount()) > limit)
            throw cymcp::Error("LimitExceeded", "Configured documentation exceeds its size limit");
        bytes.append(buffer, static_cast<std::size_t>(stream.gcount()));
    }
    if (!stream.eof()) throw cymcp::Error("FileError", "Cannot read configured documentation file");
    return bytes;
}
void RegisterDocument(const DocumentationResource& document, cymcp::ResourceRegistry& resources) {
    // Stat only at registration; neither discovery nor construction reads the body.
    const auto size = std::filesystem::file_size(document.file);
    if (size > 8 * 1024 * 1024) throw cymcp::Error("LimitExceeded", "Documentation file exceeds 8 MiB");
    struct Snapshot { std::once_flag once; std::string bytes; };
    auto snapshot = std::make_shared<Snapshot>();
    cymcp::Resource resource;
    resource.uri = document.uri; resource.name = document.name;
    resource.mime_type = document.mime_type; resource.size = static_cast<std::size_t>(size);
    resource.read = [snapshot, file = document.file, size](std::size_t offset, std::size_t length,
                                                         const cymcp::CallContext& ctx) {
        ctx.cancellation.check();
        std::call_once(snapshot->once, [&] {
            auto bytes = ReadFile(file, 8 * 1024 * 1024);
            if (bytes.size() != size) throw cymcp::Error("ResourceChanged", "Restart the gateway after changing documentation");
            snapshot->bytes = std::move(bytes);
        });
        ctx.cancellation.check();
        return offset < snapshot->bytes.size() ? snapshot->bytes.substr(offset, length) : std::string();
    };
    resources.add(std::move(resource));
}
}

std::string CategorizedOperationName(const std::string& name) {
    const auto has = [&](const char* text) { return name.find(text) != std::string::npos; };
    std::string category = "application";
    if (has("assistant") || has("conversation") || has("shader_job")) category = "assistant";
    else if (has("editor")) category = "editor";
    else if (has("preview")) category = "preview";
    else if (has("profile")) category = "profiles";
    else if (has("mod_")) category = "mods";
    else if (has("shader")) category = "shaders";
    else if (has("resource")) category = "resources";
    else if (has("capture")) category = "captures";
    else if (has("session") || name == "request_full_sync" || name == "set_tracking_level") category = "sessions";
    else if (has("panel") || has("layout") || has("workspace")) category = "layout";
    else if (has("frame") || has("pass") || has("draw") || has("dispatch") || has("timeline") || has("timing") || has("command")) category = "frames";
    return category + "." + name;
}

ToolExposureOptions ReadToolExposureOptions() {
    ToolExposureOptions result;
#if defined(CYMCP_HAS_CODE_MODE)
    result.code_mode = true;
#endif
    result.gateway.documentation = DefaultDocumentation();
    const char* config = std::getenv("CYGI_MCP_CONFIG");
    const auto path = config && *config ? std::filesystem::absolute(std::filesystem::u8path(config)) :
        ExecutableDirectory() / "MCP" / "config.json";
    if ((config && *config) || std::filesystem::is_regular_file(path)) {
        const auto root = cymcp::parse_json(ReadFile(path, 1024 * 1024));
        result.code_mode = root.value("code_mode", result.code_mode);
        const auto docs = root.value("documentation", cymcp::Json::object());
        if (root.contains("documentation")) result.gateway.documentation.clear();
        if (root.contains("documentation") && docs.value("enabled", true)) {
            const auto& entries = docs.at("entries");
            if (!entries.is_array() || entries.empty()) throw cymcp::Error("InvalidOptions", "Documentation entries are required");
            for (const auto& entry : entries) {
                cymcp::DocumentationLink link;
                link.id = entry.at("id"); link.title = entry.at("title"); link.uri = entry.at("uri");
                if (entry.contains("reader_file")) {
                    auto file = std::filesystem::u8path(entry.at("reader_file").get<std::string>());
                    if (file.is_relative()) file = path.parent_path() / file;
                    if (std::filesystem::is_regular_file(file))
                        link.uri = FileUri(file) + entry.value("reader_fragment", "");
                }
                link.kind = entry.value("kind", "app"); link.format = entry.value("format", "link");
                link.mime_type = entry.value("mime_type", "text/plain");
                link.description = entry.value("description", ""); link.language = entry.value("language", "");
                link.version = entry.value("version", "");
                if (entry.contains("resource_file")) {
                    auto file = std::filesystem::u8path(entry.at("resource_file").get<std::string>());
                    if (file.is_relative()) file = path.parent_path() / file;
                    result.documents.push_back({link.uri, link.title, link.mime_type, std::move(file)});
                }
                result.gateway.documentation.push_back(std::move(link));
            }
        }
    }
    result.code_mode = Setting("CYGI_MCP_CODE_MODE", result.code_mode ? 1 : 0, 0, 1) != 0;
    result.gateway.resources.chunk_bytes = Setting("CYGI_MCP_CHUNK_BYTES", 32768, 256, 1048576);
    result.gateway.resources.max_stored_bytes = Setting("CYGI_MCP_RESULT_BYTES", 64 * 1024 * 1024, 1024, 256 * 1024 * 1024);
    result.gateway.resources.result_ttl = std::chrono::milliseconds(Setting("CYGI_MCP_RESULT_TTL_MS", 300000, 1, 86400000));
    return result;
}

ToolExposure::ToolExposure(std::shared_ptr<const cymcp::Registry> original, ToolExposureOptions options,
                           std::shared_ptr<cymcp::ResourceRegistry> resources) {
    CYMCP_INSIGHT_SCOPE("CyGPUInspector/ToolExposure");
    if (!original) throw cymcp::Error("InvalidOptions", "An application registry is required");
    auto categorized = std::make_shared<cymcp::Registry>(cymcp::Policy::allow_all());
    for (const auto& description : original->describe()) {
        const auto name = description.at("name").get<std::string>();
        cymcp::Operation op;
        op.name = CategorizedOperationName(name); op.description = description.at("description");
        op.input_schema = description.at("inputSchema");
        op.output_schema = description.value("outputSchema", cymcp::Json::object());
        op.read_only = description.at("annotations").value("readOnlyHint", false);
        op.handler = [original, name](const auto& args, const auto& ctx) { return original->invoke(name, args, ctx); };
        categorized->add(std::move(op));
    }
    // A provider can retain the same owner-bound results across conversation turns.
    resources_ = std::move(resources);
    if (!resources_) {
        resources_ = std::make_shared<cymcp::ResourceRegistry>(cymcp::Policy::allow_all(), options.gateway.resources);
        for (const auto& document : options.documents) RegisterDocument(document, *resources_);
    }
    if (options.code_mode) {
#if defined(CYMCP_HAS_CODE_MODE)
        cymcp::CodeModeOptions code;
        code.gateway = std::move(options.gateway);
        cymcp::CodeModeGateway gateway(categorized, code, resources_);
        tools_ = gateway.tools();
#else
        throw cymcp::Error("Unsupported", "Code Mode requires CYMCP_BUILD_CODE_MODE=ON");
#endif
    } else {
        cymcp::ToolGateway gateway(categorized, std::move(options.gateway), resources_);
        tools_ = gateway.tools();
    }
}
}
