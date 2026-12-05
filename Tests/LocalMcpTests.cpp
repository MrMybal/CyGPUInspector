#include "McpAccess.hpp"
#include "Mcp/McpHttpHost.hpp"
#include <cymcp/mcp.hpp>
#include <atomic>
#include <iostream>
#include <source_location>
#include <thread>

using namespace cymcp;
Json call(McpClient& client, const std::string& name, const Json& args=Json::object()) {
    return client.call_tool("cy_tools_call",{{"name",cygi::CategorizedOperationName(name)},{"arguments",args}});
}
void check(bool value, const std::source_location& where = std::source_location::current()) {
    if (!value) throw std::runtime_error("Local MCP assertion failed at line " + std::to_string(where.line()));
}
int main(int argc, char** argv) {
 try {
    if (argc == 3 && std::string(argv[1]) == "--probe") {
        const auto found = probe_local_mcp(argv[2], {}, std::chrono::seconds(2));
        std::cout << Json{{"name",found.name},{"version",found.version},{"advertised",found.advertised},
            {"status",found.status==LocalMcpStatus::active?"active":
                found.status==LocalMcpStatus::authentication_required?"authentication_required":"unverified"}}.dump() << '\n';
        return found.status == LocalMcpStatus::unverified ? 1 : 0;
    }
    if (argc == 2) {
        // Real application acceptance path: URL only, no token and no callbacks/confirmation.
        McpClient client(argv[1]); client.connect();
        check(client.list_tools().size() >= 5 && client.list_tools().size() <= 6);
        check(client.call_tool("cy_tools_search",{{"view","categories"}})["structuredContent"]["total_functions"]==111);
        check(call(client,"get_application_state")["structuredContent"]["ok"] == true);
        check(call(client,"set_filters",{{"shaders","sdk-url-only"}})["structuredContent"]["ok"] == true);
        check(call(client,"get_application_state")["structuredContent"]["result"]["shader_filter"] == "sdk-url-only");
        std::cout << "Real application: SDK URL-only client discovers all 111 operations, reads and mutates\n";
        return 0;
    }
    Json root={{"language","fr"},{"appearance",{{"theme","navy"}}},{"mcp",{{"port",41824},{"custom","keep"}}}};
    auto config=cygi::ReadMcpAccessConfig(root);
    check(config.profile==LocalAccessProfile::free && !config.explicit_profile);
    auto saved=cygi::WriteMcpAccessConfig(root,config);
    check(saved["language"]=="fr" && saved["appearance"]==root["appearance"] && saved["mcp"]["custom"]=="keep");
    check(cygi::ReadMcpAccessConfig(saved).profile==LocalAccessProfile::free);
    for (const auto& option:cygi::kMcpAccessOptions) {
        auto explicit_root=root;explicit_root["mcp"]["access_profile"]=option.id;
        auto parsed=cygi::ReadMcpAccessConfig(explicit_root);
        check(parsed.profile==option.profile && parsed.explicit_profile);
    }
    auto legacy=cygi::ReadMcpAccessConfig({{"mcp_permission","read-only"}});
    check(legacy.profile==LocalAccessProfile::local_controlled && legacy.explicit_profile);
    bool rejected=false;try{cygi::ReadMcpAccessConfig({{"mcp",{{"access_profile","unknown"}}}});}catch(...){rejected=true;}check(rejected);
    cygi::McpHttpHost host;
    for (const auto& option:cygi::kMcpAccessOptions) {
        config.profile=option.profile;config.port=0;
        const auto access=local_access_settings(config.profile);
        const auto token=random_token(32);
        check(host.Start(config,token,[](const auto& name){return name=="get_application_state";}));
        const auto url="http://127.0.0.1:"+std::to_string(host.Port())+"/mcp";
        const auto base=url.substr(0,url.size()-4);
        HttpRequest request;request.url=base+"/.well-known/cymcp";
        const auto announcement=HttpClient().perform(request);
        check(announcement.status==200 && announcement.headers.at("cache-control")=="no-store");
        check(parse_json(announcement.body)==Json{{"protocol","mcp"},{"path","/mcp"},
            {"name","CyGPUInspector"},{"version",version},{"requiresToken",access.require_token}});
        check(announcement.body.find(token)==std::string::npos);
        const auto found=probe_local_mcp(url,{},std::chrono::seconds(2));
        check(found.name=="CyGPUInspector" && found.version==version);
        check(!access.require_token || found.advertised);
        check(found.status==(access.require_token?LocalMcpStatus::authentication_required:LocalMcpStatus::active));
        // The separate MCP handler must never turn /v1 into a tokenless endpoint.
        request.url=base+"/v1";request.method="POST";
        request.headers={{"Content-Type","application/json"}};
        request.body=Json{{"jsonrpc","2.0"},{"id",1},{"method","ping"}}.dump();
        check(HttpClient().perform(request).status==401);
        request.headers["Authorization"]="Bearer incorrect-test-token";
        check(HttpClient().perform(request).status==401);
        request.headers["Authorization"]="Bearer "+token;
        check(HttpClient().perform(request).status==200);
        request.url=url;request.body=Json{{"operation","set_filters"}}.dump();
        check(HttpClient().perform(request).status==400);
        std::atomic_bool done=false;std::exception_ptr failure;int writes=0;
        std::thread worker([&]{try{
            bool no_token_failed=false;try{McpClient open(url);open.connect();}catch(const Error&){no_token_failed=true;}
            check(no_token_failed==access.require_token);
            if(access.require_token){bool bad=false;try{McpClient wrong(url,"incorrect-test-token");wrong.connect();}catch(const Error&){bad=true;}check(bad);}
            McpClient client(url,access.require_token?token:std::string());client.connect();
            check(client.list_tools().size()>=5 && client.list_tools().size()<=6);
            check(client.call_tool("cy_tools_search",{{"view","categories"}})["structuredContent"]["total_functions"]==111);
            check(call(client,"get_application_state")["structuredContent"]["ok"]==true);
            bool denied=false;try{denied=call(client,"set_filters",{{"shaders","test"}}).value("isError",false);}catch(const Error&){denied=true;}
            check(denied==access.control_operations);
            bool invalid=false;try{invalid=call(client,"get_application_state",{{"unexpected",true}}).value("isError",false);}catch(const Error&){invalid=true;}check(invalid);
        }catch(...){failure=std::current_exception();}done=true;});
        auto deadline=Clock::now()+std::chrono::seconds(20);
        while(!done && Clock::now()<deadline){host.Pump([&](const auto& name,const auto&,const auto&){if(name=="set_filters")++writes;return Json{{"ok",true},{"result",Json::object()}};});std::this_thread::sleep_for(std::chrono::milliseconds(2));}
        if(!done)host.Stop();worker.join();host.Stop();if(failure)std::rethrow_exception(failure);
        check(done && writes==(access.control_operations?0:1));
        std::cout << "PASS profile " << option.id << ": public advertisement, probe, /v1 isolation, authentication, policy and schema\n";
    }
    std::cout << "Configuration migration preserves explicit profiles and unrelated preferences\n";return 0;
 }catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}
}
