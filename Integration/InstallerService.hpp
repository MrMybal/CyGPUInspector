#pragma once
#include <cymcp/process.hpp>
#include <future>

namespace cygi {
// One process adapter for every update entry point. Version selection, signatures,
// downloads, replacement and rollback belong exclusively to the installed engine.
class InstallerService {
public:
    explicit InstallerService(std::filesystem::path installation);
    ~InstallerService();
    void Start();
    void Tick(bool application_healthy);
    void Check();
    bool OpenWindow();
    void RequestWindow() { window_requested_ = true; }
    bool Managed() const { return managed_; }
    bool Busy() const { return pending_.valid() || WindowActive(); }
    bool ExitRequested() const { return exit_requested_; }
    const std::string& Status() const { return status_; }
    std::string TakeNotice();
    static cymcp::Json ResultEvent(const std::vector<std::string>& lines);
private:
    enum class Task { startup, confirm, automatic_check, manual_check };
    struct Reply { int code = -1; cymcp::Json result; std::string error; };
    std::filesystem::path root_;
    bool managed_ = false, startup_ok_ = false, confirmed_ = false, auto_started_ = false;
    bool started_ = false, manual_requested_ = false, exit_requested_ = false, confirmation_started_ = false, window_requested_ = false;
    void* ui_process_ = nullptr;
    void* ui_job_ = nullptr;
    Task task_ = Task::startup;
    cymcp::Cancellation cancel_;
    std::future<Reply> pending_;
    std::string status_, notice_;
    void Begin(Task);
    bool LaunchWindow(const std::string& command);
    bool WindowActive() const;
};
}
