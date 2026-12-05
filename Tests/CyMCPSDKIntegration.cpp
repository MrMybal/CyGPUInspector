#include "ToolExposure.hpp"
#include "InsightSession.hpp"
#include <fstream>
#include <iostream>
#include <source_location>
#include <thread>
#include <set>
using namespace cymcp;
void check(bool value, const std::source_location& loc=std::source_location::current()) {
 if(!value)throw std::runtime_error("SDK integration assertion at line "+std::to_string(loc.line()));
}
template<class F> void rejects(F&& f){bool denied=false;try{f();}catch(const Error&){denied=true;}check(denied);}
struct Scratch {
 std::filesystem::path path=std::filesystem::temp_directory_path()/("cygi-sdk-"+random_token(16));
 Scratch(){std::filesystem::create_directories(path);}
 ~Scratch(){std::error_code ec;std::filesystem::remove_all(path,ec);}
};
void exercise(bool code_mode){
 int calls=0,writes=0;
 auto original=cygi::CreateOperations([&](const std::string& name,const Json& args,const CallContext& ctx){
  ctx.cancellation.check();check(ctx.principal=="alice");++calls;if(name=="disable_shader")++writes;
  Json result={{"a","ERROR first"},{"b","error second"},{"c","ERROR third"}};
  if(name=="list_shaders")result={{"ids",{7}}};
  if(name=="inspect_shader")result={{"id",args.at("shader_id")},{"stage","ps"}};
  return Json{{"ok",true},{"result",result}};
 },Policy([](const auto&,const std::string& name,const auto&){return name=="replace_shader"?Decision::deny:Decision::allow;}));
 check(original->size()==111);Scratch scratch;const auto guide=scratch.path/"guide.md";
 {std::ofstream f(guide);f<<"old guide";}
 cygi::ToolExposureOptions opts;opts.code_mode=code_mode;opts.gateway.page_size=2;opts.gateway.resources.chunk_bytes=512;
 DocumentationLink ai;ai.id="ai-guide";ai.title="AI guide";ai.uri="cygi://docs/ai";ai.kind="ai";ai.format="markdown";ai.mime_type="text/markdown";
 DocumentationLink manual;manual.id="manual";manual.title="Full manual";manual.uri="file:///manual/Documentation.html#/fr/mcp";manual.format="cydoc";
 DocumentationLink pdf;pdf.id="pdf";pdf.title="PDF";pdf.uri="https://example.test/manual.pdf";pdf.format="pdf";
 opts.gateway.documentation={ai,manual,pdf};opts.documents.push_back({ai.uri,ai.title,ai.mime_type,guide});
 cygi::ToolExposure exposure(original,opts);auto tools=exposure.tools();check(tools->size()==(code_mode?6:5));
 const auto bootstrap=tools->describe().dump();check(bootstrap.find("old guide")==std::string::npos&&bootstrap.find(ai.uri)==std::string::npos);
 CallContext ctx;ctx.principal="alice";ctx.request_id="host-test";
 std::string cursor;std::size_t sum=0;std::set<std::string> groups,names;
 do{Json args={{"view","categories"}};if(!cursor.empty())args["cursor"]=cursor;
  auto page=tools->invoke("cy_tools_search",args,ctx);check(page["total_functions"]==111);
  for(const auto& g:page["categories"]){groups.insert(g["name"]);sum+=g["functions"].get<std::size_t>();}
  cursor=page.value("nextCursor","");
 }while(!cursor.empty());check(sum==111&&groups.size()>8&&!groups.count("general")&&calls==0);
 do{Json args=Json::object();if(!cursor.empty())args["cursor"]=cursor;
  auto page=tools->invoke("cy_tools_search",args,ctx);
  for(const auto& t:page["tools"]){check(!t["description"].get<std::string>().empty());names.insert(t["name"]);}
  cursor=page.value("nextCursor","");
 }while(!cursor.empty());check(names.size()==111);
 auto shaders=tools->invoke("cy_tools_search",{{"category","shaders"},{"query","disassembly"}},ctx);
 check(shaders["tools"].size()==1&&shaders["tools"][0]["name"]=="shaders.get_shader_disassembly");
 auto schema=tools->invoke("cy_tools_describe",{{"name","shaders.inspect_shader"}},ctx);check(schema.dump().find("shader_id")!=std::string::npos&&calls==0);
 rejects([&]{tools->invoke("cy_tools_call",{{"name","shaders.inspect_shader"}},ctx);});
 rejects([&]{tools->invoke("cy_tools_call",{{"name","shaders.replace_shader"},{"arguments",{{"shader_id",7},{"hlsl","private"}}}},ctx);});check(calls==0);
 check(tools->invoke("cy_tools_call",{{"name","sessions.get_session"}},ctx)["ok"]==true&&calls==1);
 Json filter={{"text","error"},{"ignore_case",true},{"limit",1},{"context_lines",1}};
 auto page=tools->invoke("cy_tools_call",{{"name","shaders.disable_shader"},{"arguments",{{"shader_id",7}}},{"grep",filter}},ctx);
 check(calls==2&&writes==1&&page["matches"].size()==1);
 check(!page["matches"][0]["before"].empty()&&!page["matches"][0]["after"].empty());
 const auto uri=page["resource"]["uri"].get<std::string>();std::size_t matches=1;
 while(!page.value("complete",false)){auto args=filter;args["uri"]=uri;args["cursor"]=page.at("nextCursor");page=tools->invoke("cy_resources_grep",args,ctx);matches+=page["matches"].size();}
 check(matches==3&&calls==2&&writes==1);
 // Rebuilding a turn's tool registry must not discard the provider's retained results.
 cygi::ToolExposure next_turn(original,opts,exposure.resources());
 check(!next_turn.tools()->invoke("cy_resources_read",{{"uri",uri}},ctx).empty()&&calls==2);
 CallContext other;other.principal="bob";rejects([&]{tools->invoke("cy_resources_read",{{"uri",uri}},other);});
 rejects([&]{auto args=filter;args["uri"]=uri;tools->invoke("cy_resources_grep",args,other);});
 rejects([&]{tools->invoke("cy_tools_call",{{"name","shaders.disable_shader"},{"arguments",{{"shader_id",7}}},{"grep",{{"text","error"},{"limit",0}}}},ctx);});check(calls==2);
 {std::ofstream f(guide);f<<"new guide";} // No body read at registration/discovery.
 auto docs=tools->invoke("cy_tools_search",{{"view","documentation"},{"kind","ai"}},ctx);
 check(docs["total_documents"]==1&&docs["documentation"][0]["readable"]==true);
 check(tools->invoke("cy_resources_read",{{"uri",ai.uri}},ctx)["contents"][0]["text"]=="new guide");
 {std::ofstream f(guide);f<<"bad guide";} // Immutable after first read.
 check(tools->invoke("cy_resources_read",{{"uri",ai.uri}},ctx)["contents"][0]["text"]=="new guide");
 docs=tools->invoke("cy_tools_search",{{"view","documentation"},{"query","cydoc"}},ctx);
 check(docs["documentation"][0]["format"]=="cydoc"&&docs["documentation"][0]["readable"]==false);
 docs=tools->invoke("cy_tools_search",{{"view","documentation"}},ctx);check(docs["total_documents"]==3&&docs.contains("nextCursor"));
 check(tools->invoke("cy_tools_search",{{"view","documentation"},{"cursor",docs["nextCursor"]}},ctx)["documentation"].size()==1);
 if(code_mode){
  auto chain=tools->invoke("cy_tools_execute",{{"code",R"(const list=await tools.call('shaders.list_shaders',{});const shader=await tools.call('shaders.inspect_shader',{shader_id:list.result.ids[0]});return {stage:shader.result.stage};)"}},ctx);
  check(chain["calls"]==2&&chain["result"]==Json{{"stage","ps"}}&&calls==4);
  auto filtered=tools->invoke("cy_tools_execute",{{"code",R"(const page=await tools.call('sessions.get_session',{},{grep:{text:'error',ignore_case:true,limit:1,context_lines:1}});return page.matches.length;)"}},ctx);
  check(filtered["result"]==1&&calls==5);
  rejects([&]{tools->invoke("cy_tools_execute",{{"code","await tools.call('shaders.disable_shader',{shader_id:7});throw new Error('test');"}},ctx);});check(writes==2&&calls==6);
  check(tools->invoke("cy_tools_execute",{{"code","return [typeof process,typeof require,typeof fetch];"}},ctx)["result"]==Json::array({"undefined","undefined","undefined"}));
 }
 if(!code_mode){
  const auto listed=tools->invoke("cy_tools_call",{{"name","shaders.list_shaders"}},ctx);
  const auto inspected=tools->invoke("cy_tools_call",{{"name","shaders.inspect_shader"},{"arguments",{{"shader_id",listed["result"]["ids"][0]}}}},ctx);
  check(inspected["result"]["stage"]=="ps"&&calls==4);
 }
 const int before=calls;auto cancelled=ctx;cancelled.cancellation.cancel();rejects([&]{tools->invoke("cy_tools_call",{{"name","sessions.get_session"}},cancelled);});check(calls==before);
 if(code_mode)rejects([&]{tools->invoke("cy_tools_execute",{{"code","return await tools.call('sessions.get_session',{});"}},cancelled);});
 std::cout<<"PASS "<<(code_mode?"CodeMode":"ToolGateway")<<": discovery/categories, schemas/policy, paged grep without replay, ownership, lazy documentation, cancellation\n";
}
void retained_results(){
 int calls=0;const std::string payload(100000,'x');
 auto original=cygi::CreateOperations([&](const auto&,const auto&,const auto&){++calls;return Json{{"ok",true},{"result",{{"text",payload}}}};});
 cygi::ToolExposureOptions opts;opts.gateway.inline_bytes=512;opts.gateway.resources.chunk_bytes=4096;opts.gateway.resources.result_ttl=std::chrono::milliseconds(500);
 cygi::ToolExposure gateway(original,opts);auto tools=gateway.tools();
 const auto uri=tools->invoke("cy_tools_call",{{"name","sessions.get_session"}}).at("resource").at("uri").get<std::string>();
 const auto manifest=tools->invoke("cy_resources_read",{{"uri",uri}});
 auto next=parse_json(manifest["contents"][0]["text"]).at("firstUri").get<std::string>();std::string all;
 while(!next.empty()){auto page=tools->invoke("cy_resources_read",{{"uri",next}});all+=page["contents"][0]["text"].get<std::string>();next=page["_meta"]["com.cymcp/chunk"].value("nextUri","");}
 check(parse_json(all)["result"]["text"]==payload&&calls==1);std::this_thread::sleep_for(std::chrono::milliseconds(600));
 rejects([&]{tools->invoke("cy_resources_read",{{"uri",uri}});});check(calls==1);
 cygi::ToolExposureOptions disabled;cygi::ToolExposure plain(original,disabled);rejects([&]{plain.tools()->invoke("cy_tools_search",{{"view","documentation"}});});
#ifndef CYMCP_HAS_CODE_MODE
 disabled.code_mode=true;rejects([&]{cygi::ToolExposure unsupported(original,disabled);});
#endif
}
int main(){cygi::InsightSession insight;CYMCP_INSIGHT_SCOPE("CyGPUInspector/IntegrationTest");try{exercise(false);
#ifdef CYMCP_HAS_CODE_MODE
 exercise(true);
#endif
 retained_results();std::cout<<"PASS complete chunk recovery and expiry without replay\n";return 0;}catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}}
