#include "InstallerService.hpp"
#include <Windows.h>
#include <fstream>
#include <iterator>
#include <utility>

namespace cygi {
using namespace cymcp;
namespace {
std::wstring Quote(const std::wstring& arg) {
    std::wstring out = L"\"";
    size_t slashes = 0;
    for (wchar_t c : arg) {
        if (c == L'\\') { ++slashes; continue; }
        out.append(c == L'"' ? slashes * 2 + 1 : slashes, L'\\');
        slashes = 0; out += c;
    }
    out.append(slashes * 2, L'\\');
    return out + L"\"";
}
}
InstallerService::InstallerService(std::filesystem::path installation) : root_(std::move(installation)) {
    const auto engine = root_ / L"_cyinstall";
    if (!std::filesystem::exists(engine)) { status_ = "Development/legacy copy: use the complete CyInstaller portable archive or setup to enable updates."; return; }
    try {
        std::ifstream file(engine / L"app-install.json", std::ios::binary);
        const std::string text((std::istreambuf_iterator<char>(file)), {});
        const auto record = parse_json(text);
        managed_ = record.value("app_id", std::string()) == "mrmybal.cygpuinspector" &&
            std::filesystem::is_regular_file(engine / L"cyinstall.exe") &&
            std::filesystem::is_regular_file(engine / L"cyinstall-ui.exe");
    } catch (...) {}
    status_ = managed_ ? "CyInstaller is ready." : "Incomplete installation: repair it with the CyInstaller setup.";
}
InstallerService::~InstallerService() {
    cancel_.cancel();
    if (pending_.valid()) pending_.wait();
    if (ui_process_) CloseHandle(static_cast<HANDLE>(ui_process_));
    if (ui_job_) CloseHandle(static_cast<HANDLE>(ui_job_)); // No kill-on-close: the engine may outlive the app.
}
Json InstallerService::ResultEvent(const std::vector<std::string>& lines) {
    Json result;
    for (const auto& line : lines) {
        auto event = Json::parse(line, nullptr, false);
        if (event.is_object() && event.value("type", Json()) == "result") result = std::move(event);
    }
    return result;
}
void InstallerService::Begin(Task task) {
    task_ = task;
    const auto root = root_;
    auto cancel = cancel_.child();
    cancel.deadline = Clock::now() + std::chrono::seconds(45);
    pending_ = std::async(std::launch::async, [root, task, cancel] {
        Reply reply;
        try {
            ProcessOptions options;
            options.executable = root / L"_cyinstall" / L"cyinstall.exe";
            options.cwd = options.executable.parent_path();
            options.arguments = {"--json", task == Task::startup ? "startup" : task == Task::confirm ? "confirm" : "check"};
            if (task == Task::automatic_check) options.arguments.push_back("--auto");
            options.max_line_bytes = 1024 * 1024; options.max_queue_bytes = 2 * 1024 * 1024;
            Process process(options); process.close_input();
            ProcessLine line;
            // Retain only result/error events, with bounded diagnostics.
            while (process.next(line, cancel)) {
                const auto event = Json::parse(line.text, nullptr, false);
                if (event.is_object() && event.value("type", Json()) == "result") reply.result = event;
                if (event.is_object() && event.value("type", Json()) == "error") reply.error = redact_error_message(event.dump()).substr(0, 4096);
                if (line.stderr_stream) reply.error = redact_error_message(line.text).substr(0, 4096);
            }
            reply.code = process.wait(cancel);
        } catch (const std::exception& error) { reply.error = redact_error_message(error.what()); }
        return reply;
    });
}
void InstallerService::Start() {
    if (started_) return;
    started_ = true;
    if (managed_) Begin(Task::startup);
}
void InstallerService::Tick(bool healthy) {
    if (pending_.valid()) {
        if (pending_.wait_for(std::chrono::seconds(0)) != std::future_status::ready) return;
        const auto reply = pending_.get();
        const bool check = task_ == Task::automatic_check || task_ == Task::manual_check;
        if (!reply.result.is_object() || (reply.code != 0 && !(check && (reply.code == 100 || reply.code == 102)) &&
                                        !(task_ == Task::startup && reply.code == 103))) {
            status_ = "CyInstaller error (" + std::to_string(reply.code) + "): " +
                (reply.error.empty() ? reply.result.dump() : reply.error);
            notice_ = status_; return;
        }
        if (task_ == Task::startup) {
            if (reply.code == 103) {
                if (LaunchWindow("startup")) exit_requested_ = true;
                else notice_ = status_ = "Cannot open CyInstaller rollback window. Repair the installation.";
                return;
            }
            startup_ok_ = true;
        } else if (task_ == Task::confirm) {
            confirmed_ = true;
        } else {
            status_ = reply.code == 102 ? "Update downloaded. Open the update window to install it." :
                      reply.code == 100 ? "An update is available. Open the update window to review it." :
                      reply.result.value("offline", false) ? "Update check used the offline cache." :
                      reply.result.value("cached", false) ? "Update check used the engine cache/settings." :
                      reply.result.value("message", std::string("CyInstaller check completed."));
            if (task_ == Task::manual_check || reply.code == 100 || reply.code == 102) notice_ = status_;
        }
    }
    if (!managed_ || !started_ || exit_requested_) return;
    if (startup_ok_ && healthy && !confirmation_started_) { confirmation_started_ = true; Begin(Task::confirm); return; }
    if (WindowActive()) return;
    if (window_requested_) { window_requested_ = false; LaunchWindow("update"); return; }
    if (manual_requested_) { manual_requested_ = false; Begin(Task::manual_check); return; }
    if (confirmed_ && !auto_started_) { auto_started_ = true; Begin(Task::automatic_check); }
}
void InstallerService::Check() {
    if (!managed_) { notice_ = status_; return; }
    if (WindowActive()) { notice_ = "Use the CyInstaller window already open."; return; }
    manual_requested_ = true; // Never overlaps the startup/confirmation or another check.
}
bool InstallerService::WindowActive() const {
    if (ui_job_) {
        JOBOBJECT_BASIC_ACCOUNTING_INFORMATION accounting{};
        return !QueryInformationJobObject(static_cast<HANDLE>(ui_job_), JobObjectBasicAccountingInformation,
            &accounting, sizeof(accounting), nullptr) || accounting.ActiveProcesses != 0;
    }
    return ui_process_ && WaitForSingleObject(static_cast<HANDLE>(ui_process_), 0) == WAIT_TIMEOUT;
}
bool InstallerService::LaunchWindow(const std::string& command) {
    if (!managed_) { notice_ = status_; return false; }
    if (WindowActive()) return true;
    if (ui_process_) {
        CloseHandle(static_cast<HANDLE>(ui_process_)); ui_process_ = nullptr;
    }
    if (ui_job_) { CloseHandle(static_cast<HANDLE>(ui_job_)); ui_job_ = nullptr; }
    const HANDLE job = CreateJobObjectW(nullptr, nullptr);
    if (!job) { notice_ = status_ = "Cannot track the CyInstaller window process."; return false; }
    const auto executable = root_ / L"_cyinstall" / L"cyinstall-ui.exe";
    std::wstring args = Quote(executable.wstring()) + (command == "startup" ? L" startup" : L" update ui") +
        L" --wait-pid " + std::to_wstring(GetCurrentProcessId()) + L" --relaunch";
    STARTUPINFOW si{sizeof(si)}; PROCESS_INFORMATION process{};
    DWORD flags = CREATE_NO_WINDOW | CREATE_NEW_PROCESS_GROUP | CREATE_BREAKAWAY_FROM_JOB | CREATE_SUSPENDED;
    auto launch = [&](DWORD f) { auto line = args; return CreateProcessW(executable.c_str(), line.data(), nullptr, nullptr, FALSE,
        f, nullptr, executable.parent_path().c_str(), &si, &process); };
    if (!launch(flags) && !launch(flags & ~CREATE_BREAKAWAY_FROM_JOB)) {
        notice_ = status_ = "Cannot launch the installed CyInstaller window (Windows error " + std::to_string(GetLastError()) + ").";
        CloseHandle(job);
        return false;
    }
    // CyInstaller relocates its UI before replacing its own files. Track the entire
    // descendant job, so that this handoff cannot enable a second update window.
    // Breakaway is deliberately disabled; the engine supports an inherited-job fallback.
    if (!AssignProcessToJobObject(job, process.hProcess) || ResumeThread(process.hThread) == static_cast<DWORD>(-1)) {
        const auto error = GetLastError();
        TerminateProcess(process.hProcess, 2); // Our own suspended helper has performed no work.
        CloseHandle(process.hThread); CloseHandle(process.hProcess); CloseHandle(job);
        notice_ = status_ = "Cannot track the CyInstaller window (Windows error " + std::to_string(error) + ").";
        return false;
    }
    ui_job_ = job;
    CloseHandle(process.hThread); ui_process_ = process.hProcess;
    status_ = "CyInstaller window opened. The application can stay open until an update is accepted.";
    return true;
}
bool InstallerService::OpenWindow() {
    if (Busy()) { notice_ = "CyInstaller is busy. Retry when the current check finishes."; return false; }
    return LaunchWindow("update");
}
std::string InstallerService::TakeNotice() { return std::exchange(notice_, {}); }
}
