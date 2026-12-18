# Architecture Milestones & Repository Timeline

Because the TSAR ecosystem contains a legacy database utility alongside a modern Model Context Protocol (MCP) framework, we use hierarchical, slash-delimited Git Tags to isolate domains and provide a chronological learning path.

If you are trying to understand the architecture, do not start on the `main` branch. The `main` branch contains highly optimized, asynchronous code. Instead, clone the specific milestone tags below to learn the architecture step-by-step.

## How to Clone a Milestone

To keep your workspace clean and avoid downloading the entire repository history, use a "shallow clone" to pull down only the exact files for the milestone you want to study:

```bash
# Example: Cloning the Teaching Baseline
git clone --branch refs/tags/mcp/teaching/v1.0.0 --depth 1 https://github.com/IBM/tsar-mcp.git
```

*(Note: This places your local repository in a "detached HEAD" state, which is perfectly safe and expected for reading and compiling historical code).*

## 🌐 Model Context Protocol (`mcp/`)

These tags trace the evolution of the TSAR-MCP framework from a raw sequential baseline to a high-performance asynchronous runtime. 

| Tag | Architectural Milestone |
| :--- | :--- |
| **`mcp/teaching/v1.0.0`** | **The Sequential Baseline:** Start here. Introduces zero-dependency standard I/O bindings and the core JSON-RPC 2.0 parsing engine without any complex threading overhead. |
| **`mcp/aspects/v1.1.0`** | **The Extensibility Model:** Introduces "Aspects," demonstrating the simple, production-ready pattern for defining and loading new MCP servers into the framework. |
| **`mcp/async/v2.0.0`** | **The Modern Runtime:** Introduces advanced threading and asynchronous client communication for high-performance edge execution. |
| **`mcp/enterprise_io/v2.1.0`** | **Isolated I/O stream and JSON protocol safety:** Isolates the MCPServer/MCPClient JSON stream aspects and libraries. Unlimited or bounded JSON nesting levels. |
| **`mcp/agentic_prompts/v2.2.0`** | **Prompts as agentic services via `listPrompts` and `getPrompt` tools:** This implementation allows LLM clients to access the full prompt suite even when native `prompts/list` or `prompts/get` support is missing or limited. |
| **`mcp/stateless_rc/v2.3.0`** | **Stateless Protocol RC & Utilities:** Introduces the 2026-07-28 stateless protocol RC. Expands the CommonC foundation with cancelable cross-platform process control (`popenNT`) and a generic REST transport (`cURLRunner`) that integrates natively with the JSONParser (demonstrated via `cURLExample`), enabling external API communication independent of the main MCP protocol loop. Adds custom lifecycle hooks (`NO_MAIN_MCP`) for explicit process startup control. |
| **`mcp/aix_ibmi_port/v2.4.0`** | **Enterprise Platform Port:** Adds native 64-bit IBM XL C/C++ (`xlC`) support for AIX and IBM i (PASE). |
| **`mcp/async_core/v2.5.0`** | **Async Core & Thread Work-Item Framework:** Introduces `MCPAsyncWork`, providing structured long-running MCP request lifecycle management and cancellation handling (`AbortWork`). Builds on the raw deferred-response pattern of `v2.0.0`. Includes cancellable child-process execution (`pabortNT`, now effective on Unix) demonstrated by the `netstat` aspect, plus process-execution, queue/timer, and cURL header hardening. |
| **`mcp/sync_sampling/v2.6.0`** | **Client Transport, RPC Correlation, and Universal Sync Sampling Framework:** Introduces `mcp/client/` containing `XCPClient` (stdio pipe transport), `RPCClient` (JSON-RPC 2.0 correlation), `MCPClient`, and `ACPClient` (Agent Context Protocol). Expands `MCPSyncSamplerEx` into a 4-engine hybrid sampler capable of transparently routing blocking LLM requests across MCP client sampling, 2026-07-28 MRTR, local ACP agent sub-processes (e.g. IBM Bob), and external AI REST endpoints. |

## 🛠️ Tools (`tools/`)

Standalone utilities built on the `CommonC` and `JSONParser` foundation that operate outside the MCP protocol loop.

| Tag | Architectural Milestone |
| :--- | :--- |
| **`tools/eliza/v1.0.0`** | **`AIGoogleSteps` & ELIZA 1966 vs. 2026 CLI:** Introduces `AIGoogleSteps`, a reusable multi-turn REST conversation layer (`GoogleAI_Step0` / `GoogleAI_StepN`) built on `cURLRunner` and `JSONParser` where the in-memory `JSON_Object` serves directly as the resumable session transcript. Demonstrated by **`AI-Eliza`**, a standalone CLI with atomic JSON persistence and the reference implementation for [*ELIZA 1966 vs. 2026*](https://doi.org/10.5281/zenodo.25427555), a companion to [*Affective Persistence and Behavioral Continuity in Large Language Models*](https://doi.org/10.5281/zenodo.21816567). |

---

## 💾 Database Utilities (`db/`)

The TSAR repository also preserves the legacy high-frequency SQL processing tools that form the battle-tested bedrock of the `base/CommonC` libraries.

| Tag | Architectural Milestone |
| :--- | :--- |
| **`db/querytool/v1.0.0`** | **Legacy Provenance:** The initial clean-room import of the original 2012 SourceForge QueryTool and core C-runtime. |

*(Note: Future TSAR domains, such as Networking, will be tracked here under their respective `net/` namespaces).*