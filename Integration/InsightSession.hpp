#pragma once
#include <cymcp/insight.hpp>
#if CYMCP_INSIGHT_ENABLED
#include <CyInsightLib/CyInsight.hpp>
#include <cstdlib>
#include <cstdio>
#endif

namespace cygi {
// Declare before application objects: their threads/scopes end before the session.
class InsightSession {
#if CYMCP_INSIGHT_ENABLED
    cyi::Session session_;
#endif
public:
    InsightSession() {
#if CYMCP_INSIGHT_ENABLED
        const char* file = std::getenv("CYGI_TRACE_FILE");
        if (file && *file) {
            cyi::Config config;
            config.file = file;
            config.events_per_thread = 4096; // Bounded bursts during catalogue construction.
            std::string error;
            if (!session_.Start(config, error)) std::fputs("CyGPUInspector: trace capture unavailable\n", stderr);
        }
#endif
        CYMCP_INSIGHT_THREAD_NAME("CyGPUInspector Main");
    }
};
}
