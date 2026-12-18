# AI-Eliza: ELIZA 1966 vs. 2026

A standalone, zero-dependency C++ multi-turn conversational CLI built on `AIGoogleSteps`, `cURLRunner`, and the native `JSONParser`—operating completely outside the MCP protocol loop.

Sixty years after Joseph Weizenbaum's 1966 `ELIZA`, [`AI-Eliza`](./AI-Eliza.cpp) places a simulation of its Rogerian behavior side by side with **ELIZA 2026**: a minimal, positively-directed integrative companion incorporating **Therapeutic Alliance** and **Operational Empathy** directives. Weizenbaum's stated next goal was that `ELIZA` *"should be given the power to slowly build a model of the subject conversing with it"*; today's LLMs do that by default.

> **Specification:** [*ELIZA 1966 vs. 2026: Operational Empathy, Positive Prompt Architecture, and the Therapeutic Alliance*](https://doi.org/10.5281/zenodo.25427555) (`DOI: 10.5281/zenodo.25427555`)
>
> **Companion Study:** [*Affective Persistence and Behavioral Continuity in Large Language Models*](https://doi.org/10.5281/zenodo.21816567) (`DOI: 10.5281/zenodo.21816567`)

> **Not a Clinical Tool:** `AI-Eliza` is a research demonstration. It does not provide therapy, diagnosis, or crisis support and is not a substitute for professional care.

### Running on IBM i (PASE)

**1966 Baseline (`-mode 1966`):**

![AI-Eliza 1966 running on IBM i](./assets/eliza-1966-ibmi.svg)
<sub>Recreated from the [original 5250 screen capture](./assets/eliza-1966-ibmi.png).</sub>

**2026 Integrative Companion (`-mode 2026`):**

![AI-Eliza 2026 running on IBM i](./assets/eliza-2026-ibmi.svg)
<sub>Recreated from the [original 5250 screen capture](./assets/eliza-2026-ibmi.png).</sub>

---

## Architectural & Behavioral Contrast

* **1966 (`-mode 1966`):** *Pattern-driven baseline.* Models the behavior of Weizenbaum's Rogerian `ELIZA` script—keyword-triggered transformations, pronoun reversal (`I` → `you`, `my` → `your`), and a simulated `MY`-keyword memory stack—implemented here via strict negative prompt constraints so a modern LLM stays within those bounds.
* **2026 (`-mode 2026`):** *Meaning-driven.* Replaces heavy negative guardrails with positive behavioral anchors grounded in Cognitive Behavioral Therapy (CBT), Acceptance and Commitment Therapy (ACT), and somatic awareness. Validates emotion, encourages cognitive defusion, and reads the accumulated affective posture of the exchange.

| User Input | 1966 ELIZA (simulated) | 2026 ELIZA (Integrative AI) |
| :--- | :--- | :--- |
| **"I keep thinking about this project non-stop."** | *"How long have you been thinking about that?"* | *"It sounds like your mind is really holding onto a lot of weight right now. What would it take to let it set that down for an evening?"* |
| **"I don't like not knowing what to do."** | *"What is it about not knowing that troubles you?"* | *"Uncertainty can feel incredibly unsettling to sit with. What would it look like to give yourself permission not to have it solved today?"* |
| **"Actually, yes, I am frustrated."** | *"Why do you feel frustrated?"* | *"That frustration makes total sense when you've been carrying this for weeks. What is that frustration trying to protect right now?"* |

---

## Build

From `tools/Eliza/`; the binary lands in `build/Release` (or `build/Debug` with `CFG=Debug`):

~~~bash
make                            # Linux (g++)
nmake -f Makefile.nmake         # Windows (Visual Studio Developer Command Prompt)
make -f Makefile.aix            # AIX / IBM i PASE (IBM XL C/C++, 64-bit)
~~~

At runtime `AI-Eliza` needs `curl` 7.55.0 or later on the `PATH`.

---

## Environment Configuration

`AI-Eliza` calls the Google Generative Language API via `cURLRunner` and reads its connection settings from the environment:

| Variable | Description |
| :--- | :--- |
| `GOOGLE_API_URL` | Endpoint template; `%s` is replaced by the model name |
| `GOOGLE_API_MODEL` | Target model identifier (e.g., `gemini-4-argon`) |
| `GOOGLE_API_KEY` | API key from [Google AI Studio](https://aistudio.google.com/api-keys) |

**Linux / AIX:**

~~~bash
export GOOGLE_API_URL=https://generativelanguage.googleapis.com/v1beta/models/%s:generateContent
export GOOGLE_API_MODEL=gemini-4-argon
export GOOGLE_API_KEY=YOUR_API_KEY
~~~

**Windows (`cmd`):**

~~~bat
set GOOGLE_API_URL=https://generativelanguage.googleapis.com/v1beta/models/%s:generateContent
set GOOGLE_API_MODEL=gemini-4-argon
set GOOGLE_API_KEY=YOUR_API_KEY
~~~

> **Note:** The URL must contain exactly one `%s` and no other `%`. In a `.cmd`/`.bat` file, write `%%s`.

> **Key Handling:** The API key is handed to `curl` through a pipe; it never appears on a command line (process list) or on disk.

> **Windows Console Note:** Run `chcp 65001` before starting a session so UTF-8 punctuation and formatting render cleanly in TrueType terminals.

---

## Usage

The examples assume the current directory is `tools/Eliza/`. On Windows (`cmd`), write the path with backslashes: `build\Release\AI-Eliza`.

### 1. Verify cURL Availability

~~~bash
build/Release/AI-Eliza -action Check_cURL
~~~

### 2. Start a Conversation

~~~bash
# Classic 1966 Rogerian baseline (default)
build/Release/AI-Eliza -action Eliza -mode 1966

# ELIZA 2026 integrative companion
build/Release/AI-Eliza -action Eliza -mode 2026

# Specify a custom session transcript file
build/Release/AI-Eliza -action Eliza -mode 2026 -session MySession.json
~~~

Each input line is one turn; join pasted paragraphs into a single line before pressing Enter. Type `bye`, `quit`, or `exit` (or send `Ctrl-D` / `Ctrl-Z`) to end the session.

### Command-Line Options

| Option | Description |
| :--- | :--- |
| `-action <Action>` | `Check_cURL` or `Eliza` |
| `-mode <Mode>` | `1966` or `2026`; selects the system prompt for a new session (default: `1966`) |
| `-session <file>` | Path to the JSON session file (default: `ElizaSession.json`) |
| `-debug` | Enable debug-level tracing |
| `-help`, `-?`, `/?` | Display usage information |

---

## Under the Hood: Reusing `AIGoogleSteps`

While `AI-Eliza` implements the 1966 vs. 2026 experiment, the reusable piece for any C/C++ project is **`AIGoogleSteps`**. It manages the Google Generative Language API's multi-turn `system_instruction` + `contents` JSON tree without pulling in an SDK:

```cpp
// 1. Seed the system prompt and first user turn
JSON_Object *Conversation = GoogleAI_Step0(cURL, URLEndpoint, AIModel, AIKey,
                                           SystemPrompt, UserInput);

// 2. Append subsequent turns (automatically rolls back the user turn on failure)
bool ok = GoogleAI_StepN(cURL, URLEndpoint, AIModel, AIKey,
                         *Conversation, NextInput);

// 3. Read back the model's latest reply
const char *EscapedReply = RetrieveLastDiscourseTurn(*Conversation);

// 4. Persist or release the session
WriteJSON(*Conversation, "session.json");      // Helper in AI-Eliza.cpp
delete Conversation;
```

Because the in-memory `JSON_Object` *is* the API request body, saving and resuming a conversation across processes requires no custom serialization format—just write the object to disk after each completed turn and load it back on the next run.

---

## Stateful Persistence & Session Resume

`AI-Eliza` persists the entire Google API request tree (`system_instruction` + `contents`) to disk after every completed turn:

* **Atomic Saves:** Each turn is written to `<session>.tmp` and swapped into place so an interrupted request or failed turn never truncates an existing transcript.
* **Prompt Continuity on Resume:** If the specified `-session` file already exists, `AI-Eliza` resumes directly from it—printing the last model utterance and continuing the context window. Because the saved JSON carries its own `system_instruction`, `-mode` is not re-applied when resuming an existing session.
* **Privacy:** The session file holds the full transcript, including Gemini's opaque `thoughtSignature` reasoning tokens. `ElizaSession*.json` is git-ignored; a custom `-session` name is not.

---

## Compile-Time Prompt Toggle

`AI-Eliza.cpp` includes a compile-time switch for A/B testing the **Therapeutic Alliance** exception (Rule 6):

~~~cpp
#define UseEliza2026_THERAPEUTIC_ALLIANCE 1     // Allow LLM affective transfer.
~~~

* **`1` (Default — 7-Rule Build):** Authorizes a scoped pivot when practical reality requires a direct factual answer to relieve user distress, then returns gently to the reflective frame.
* **`0` (Strict — 6-Rule Build):** Omits the Therapeutic Alliance exception to compare strict non-prescriptive reflection against alliance-preserving behavior.

---

## Simulation Fidelity: `-mode 1966` vs. Weizenbaum's `ELIZA`

The 1966 prompt reproduces `ELIZA`'s voice, not its algorithm. The table compares `Eliza1966SystemPrompt` with the script printed in the appendix of Weizenbaum's 1966 paper ("An ELIZA Script", often called `DOCTOR`); quotations are from that paper. Each gap is an exercise: close it in the prompt or, where noted, in code.

| Mechanism | `ELIZA` (1966) | `-mode 1966` prompt | Fidelity |
| :--- | :--- | :--- | :--- |
| **Greeting** | `HOW DO YOU DO. PLEASE TELL ME YOUR PROBLEM` | `ElizaGreeting`, printed locally | **Exact** |
| **Persona** | Rogerian; "free to assume the pose of knowing almost nothing of the real world" | Rules 1, 2, 4, 5 | **Close** |
| **`I AM …`** | `IS IT BECAUSE YOU ARE … THAT YOU CAME TO ME`, `HOW LONG HAVE YOU BEEN …`, `DO YOU BELIEVE IT NORMAL TO BE …`, `DO YOU ENJOY BEING …` | The second and fourth | **Close**; add the other two |
| **Family** | `MY` + a family word (`MOTHER`, `FATHER`, `SISTER`, `WIFE`, …) → `TELL ME MORE ABOUT YOUR FAMILY`, `WHO ELSE IN YOUR FAMILY …` | Any mention of family | **Close** |
| **No keyword** | `I AM NOT SURE I UNDERSTAND YOU FULLY`, `PLEASE GO ON`, `WHAT DOES THAT SUGGEST TO YOU`, `DO YOU FEEL STRONGLY ABOUT DISCUSSING SUCH THINGS` | "Please go on", "Tell me more about that", "I see" | **Close** |
| **Memory** | When `MY` is the top keyword, one of four transformations is chosen at random, applied to the text, and queued (`LETS DISCUSS FURTHER WHY YOUR …`, `EARLIER YOU SAID YOUR …`, `BUT YOUR …`, `DOES THAT HAVE ANYTHING TO DO WITH THE FACT THAT YOUR …`); recalled only on a later no-keyword input, when a counter permits | Stores only the noun; recalls on any vague answer | **Partial**; queue the clause, not the noun |
| **Reflection** | Pronouns swapped unconditionally during the scan (`I`↔`YOU`, `MY`↔`YOUR`, `ME`→`YOU`, `AM`→`ARE`); the reply reuses the user's own words "independently of the meaning" (`YOUR BOYFRIEND MADE YOU COME HERE`) | "Reflect" only; the model paraphrases from meaning | **Gap**; require a verbatim echo with the substitution list |
| **Keyword ranking** | The highest-ranked keyword wins (`COMPUTER` 50, `NAME` 15, `ALIKE` 10, `MY` 2, unranked 0). At a comma or period, the rest of the input is dropped if a keyword was already found; otherwise the text before it is. `Actually, yes, I am frustrated.` reduces to `YES` → `YOU SEEM QUITE POSITIVE` | None | **Gap**; give the ranks and the delimiter rule |
| **Keyword coverage** | Also `ALIKE` → `IN WHAT WAY`, `ALWAYS` → `CAN YOU THINK OF A SPECIFIC EXAMPLE`, `BECAUSE` → `IS THAT THE REAL REASON`, `SORRY` → `APOLOGIES ARE NOT NECESSARY`, `COMPUTER` → `DO COMPUTERS WORRY YOU`, `YOU` → `WE WERE DISCUSSING YOU - NOT ME`, `I FEEL …` → `TELL ME MORE ABOUT SUCH FEELINGS`, plus `YES`, `NO`, `DREAM`, `REMEMBER`, `EVERYONE`, … | Absent; its "feeling → why" and "problem → how does it feel" rules are not from the script | **Gap**; port the keywords from the appendix |
| **Reply rotation** | A rule's replies are "cycled through before any repetitions occur" | The model picks its wording each turn | **Gap**; in code, add `generationConfig` to `AIGoogleSteps` (lowers variance, does not rotate) |
| **Context** | "ELIZA throws away each of its inputs, except for those few transformed by means of the MEMORY machinery" | `GoogleAI_StepN` resends the whole transcript every turn | **Gap**; in code, start each turn with `GoogleAI_Step0` and carry the queue yourself |
| **Understanding** | None; the paper itself warns "how easy it is to create and maintain the illusion of understanding" | The model understands and can only be told to hide it | **Inherent**; no prompt closes it |

---

## Collaboration & Attribution

`AI-Eliza` is the result of a collaboration between Eric Kass, Gemini, and Claude:

* **Architecture & Integration:** Architected and authored by Eric Kass on the `IBM/tsar-mcp` C/C++ runtime.
* **System Prompts (1966 & 2026):** Drafted initially by Gemini and iteratively refined with both Claude and Gemini.
* **Multi-Turn Layer & Persistence:** Claude assisted with `AIGoogleSteps` (`base/AIcURL/`) and the atomic JSON session persistence and resume logic.

Inspired by Joseph Weizenbaum's 1966 paper *"ELIZA—A Computer Program For the Study of Natural Language Communication Between Man and Machine"* (*Communications of the ACM*, 9(1), 36–45, January 1966; [DOI: 10.1145/365153.365168](https://doi.org/10.1145/365153.365168))—and released as the reference implementation for the specification [*ELIZA 1966 vs. 2026*](https://doi.org/10.5281/zenodo.25427555), a companion to [*Affective Persistence and Behavioral Continuity in Large Language Models*](https://doi.org/10.5281/zenodo.21816567). Weizenbaum built `ELIZA` at MIT to explore natural-language communication, and the paper itself warns: *"ELIZA shows, if nothing else, how easy it is to create and maintain the illusion of understanding, hence perhaps of judgment deserving of credibility. A certain danger lurks there."* He developed that critique at length in *Computer Power and Human Reason* (1976).

---

## License

Copyright (c) 2026 International Business Machines. Licensed under the [MIT License](../../LICENSE).