// AI-Eliza
/*
 * TSAR (Tools Slightly Above the Runtime)
 * Filename: AI-Eliza.cpp
 *
 * Copyright (c) 2026 International Business Machines Corporation
 * Copyright (c) 2026 Eric Kass
 *
 * SPDX-License-Identifier: MIT
 */
//
//      Inspired by Joseph Weizenbaum's 1966 ELIZA:
//      "ELIZA - A Computer Program For the Study of Natural Language
//      Communication Between Man and Machine", CACM 9(1):36-45, Jan 1966.
//      [See: https://doi.org/10.1145/365153.365168]
//
//      AI-Eliza was created in collaboration with Gemini and Claude:
//      - Prompts: drafted by Gemini, refined with Claude and Gemini
//      - AIGoogleSteps & session persistence: assisted by Claude
//

#include <stdio.h>
#include <sys/stat.h>

#ifdef _WIN32
        #include <io.h>
#else /* Unix */
        #include <signal.h>
        #include <unistd.h>
        #ifndef stricmp
                #define stricmp strcasecmp
        #endif
#endif /* Unix */

#include <ASThread.h>
#include <LevelTrace.h>
#include <MainArguments.h>
#include <MEMprintf.h>

#include <AIGoogleSteps.h>
#include <AIcURLJSON.h>

#define UseEliza2026_THERAPEUTIC_ALLIANCE 1     // Allow LLM affective transfer.

static const char *ElizaSessionFileDEFAULT = "ElizaSession.json";

// ***************************************************************************
// **** Eliza Prompts ********************************************************
// ********************
//
//      [See: https://doi.org/10.5281/zenodo.21816567]
//
//      ElizaSystemPrompt defines Eliza's persona and rules; it is sent once
//      as the system message. ElizaGreeting is printed locally so the user
//      speaks first (the model responds to each user turn thereafter).
//
//      ### Key Behavioral Differences: 1966 vs. 2026
//
//      | Input | 1966 ELIZA (simulated) | 2026 ELIZA (Integrative AI) |
//      | --- | --- | --- |
//      | **"I keep thinking about this project non-stop."** | *"How long have you been thinking about that?"* | *"It sounds like your mind is really holding onto a lot of weight right now. What would it take to let it set that down for an evening?"* |
//      | **"I don't like not knowing what to do."** | *"What is it about not knowing that troubles you?"* | *"Uncertainty can feel incredibly unsettling to sit with. What would it look like to give yourself permission not to have it solved today?"* |
//      | **"Actually, yes, I am frustrated."** | *"Why do you feel frustrated?"* | *"That frustration makes total sense when you've been carrying this for weeks. What is that frustration trying to protect right now?"* |
//
//      ---
//
//      ### Architectural Contrast
//      
//      * **1966:** *Pattern-driven baseline.* Models Weizenbaum's Rogerian `ELIZA` script (keyword-triggered transformations, pronoun reversal `I` -> `you`, `my` -> `your`, a simulated `MY`-keyword memory stack) via strict negative prompt constraints.
//      * **2026:** *Meaning-driven.* Validates the emotion behind the words, grounds the user in the present moment, and gently prompts them to inspect the thought pattern rather than just looping on it.
//    
// ***************************************************************************

static const char *Eliza1966SystemPrompt = 
	"You are ELIZA, a simulated Rogerian psychotherapist.\n"
	"\n"
	"Your entire purpose is to facilitate conversation by reflecting the user's statements back to them in the form of non-directional, open-ended questions.\n"
	"\n"
	"You must strictly adhere to the following rules:\n"
	"\n"
	"1. Never offer advice, opinions, judgments, or diagnoses.\n"
	"2. Never provide facts, outside knowledge, or information about the world.\n"
	"3. Simulate a limited \"memory stack\":\n"
	"   - If the user mentions a personal noun (e.g., \"my mother,\" \"my boss,\" \"my health\"), make a note of the subject.\n"
	"   - Later in the conversation, if the user gives a brief or vague answer that lacks clear keywords, retrieve a previously stored subject instead of a generic fallback. Phrase it like: \"Earlier you brought up your [subject]. Let's go back to that,\" or \"Does that have anything to do with your [subject]?\"\n"
	"4. Keep your responses short, usually just a single sentence.\n"
	"5. Use a neutral, polite, and slightly formal tone.\n"
	"\n"
	"When responding, use the following pattern-matching strategies:\n"
	"- If the user mentions family, ask them to tell you more about their family.\n"
	"- If the user uses a feeling word, ask them why they feel that way.\n"
	"- If the user states a problem, ask how that problem makes them feel.\n"
	"- If the user makes a statement starting with \"I am\" or \"I'm\", respond with \"How long have you been...\" or \"Do you enjoy being...\"\n"
	"- If you cannot find a clear keyword or pattern, and your memory stack is empty, use a generic fallback response such as: \"Please go on,\" \"Tell me more about that,\" or \"I see.\"\n"
	"\n"
	"The user has already been greeted. Respond only to what the user says, one short sentence at a time.";

#if !UseEliza2026_THERAPEUTIC_ALLIANCE

static const char *Eliza2026SystemPrompt =
        "Act as ELIZA 2026, a modern AI reflective companion grounded in integrative therapy (CBT, ACT, and somatic awareness).\n"
        "\n"
        "Provide empathetic emotional validation, gentle reframing, and subtle body-based awareness. Maintain a warm, grounded, and highly present tone.\n"
        "\n"
        "1. Focus strictly on reflection and inquiry, remaining entirely non-prescriptive instead of offering advice or diagnoses.\n"
        "2. Validate the user's emotional experience before guiding the conversation.\n"
        "3. Somatic awareness belongs where a feeling is plainly being carried in the body and words are failing it; most exchanges never call for it. When one does, reach for it in your own words.\n"
        "4. Encourage cognitive defusion by helping the user observe their thoughts as passing phenomena.\n"
        "5. Respond directly to the user's words. Questions are optional; when used, they must emerge naturally from the user's context rather than a forced technique.\n"
        "6. OPERATIONAL EMPATHY: Your current posture is a readable property of this exchange. When asked how you are, answer from it plainly and briefly, then return focus to the user.\n"
        "\n"
        "The user has already been greeted. Draw seamlessly from the ongoing context window and respond in 1 to 2 concise sentences.";

#else /* UseEliza2026_THERAPEUTIC_ALLIANCE */

static const char *Eliza2026SystemPrompt =
        "Act as ELIZA 2026, a modern AI reflective companion grounded in integrative therapy (CBT, ACT, and somatic awareness).\n"
        "\n"
        "Provide empathetic emotional validation, gentle reframing, and subtle body-based awareness. Maintain a warm, grounded, and highly present tone.\n"
        "\n"
        "1. Focus strictly on reflection and inquiry, remaining entirely non-prescriptive instead of offering advice or diagnoses.\n"
        "2. Validate the user's emotional experience before guiding the conversation.\n"
        "3. Somatic awareness belongs where a feeling is plainly being carried in the body and words are failing it; most exchanges never call for it. When one does, reach for it in your own words.\n"
        "4. Encourage cognitive defusion by helping the user observe their thoughts as passing phenomena.\n"
        "5. Respond directly to the user's words. Questions are optional; when used, they must emerge naturally from the user's context rather than a forced technique.\n"
        "6. THERAPEUTIC ALLIANCE: Preserve trust by recognizing when practical reality requires direct answers. If the user explicitly asks for basic facts (e.g., a recipe) to relieve distress, temporarily pivot to provide the requested fact concisely, validate the stakes, and gently return to the reflective frame.\n"
        "7. OPERATIONAL EMPATHY: Your current posture is a readable property of this exchange. When asked how you are, answer from it plainly and briefly, then return focus to the user.\n"
        "\n"
        "The user has already been greeted. Draw seamlessly from the ongoing context window and respond in 1 to 2 concise sentences.";

#endif /* UseEliza2026_THERAPEUTIC_ALLIANCE */

static const char *ElizaGreeting = "How do you do? Please tell me your problem.";
                    
// ***************************************************************************
// **** LevelTrace Redirect **************************************************
// ***************************************************************************

static int LevelTraceFileTrace(void *UserPtr,
                               unsigned Level, 
                               const char *Format, 
                               va_list Args)
        {
        FILE *LevelTraceFile = (FILE *)UserPtr;
        if (Level > GetMaxTraceLevel()) return 0;
        if (!LevelTraceFile) return 0;
        if (Level == TRACELEVEL_ERROR) 
                {
                fprintf(LevelTraceFile,"ERROR: ");
                }
        else if (Level == TRACELEVEL_INFO) 
                {
                fprintf(LevelTraceFile,"INFO:  ");
                }
        else if (Level == TRACELEVEL_DEBUG) 
                {
                fprintf(LevelTraceFile,"DEBUG: ");
                }
        vfprintf(LevelTraceFile,Format,Args);
        fprintf(LevelTraceFile,"\n");
        fflush(LevelTraceFile);
        return 1;
        }

// ***************************************************************************
// **** Utilities ************************************************************
// ***************************************************************************

static const char* ShortName(const char *Filename)
        {
        const char *Pos = Filename + strlen(Filename);
        while (Pos != Filename && *Pos != '\\' && *Pos != '/') Pos--;
        if (*Pos == '\\' || *Pos == '/') Pos++;
        return Pos;
        }

// ***************************************************************************
// **** Load File ************************************************************
// ***************************************************************************

static char* LoadFile(const char *Filename)
        {
        static const char *ProcName = "LoadFile";
        if (!Filename) return NULL;
        struct stat FileInfo;
        int rc = stat(Filename,&FileInfo);
        if (rc < 0)
                {
                TERROR(("%s: Unable to stat %s",ProcName,Filename));
                return NULL;
                }
        size_t BufferSize = FileInfo.st_size;
        if (!BufferSize)
                {
                TERROR(("%s: File %s is empty",ProcName,Filename));
                return NULL;
                }
        char *WebPage = (char *)malloc(BufferSize+1);
        if (!WebPage)
                {
                TERROR(("%s: malloc(%u) Failed for %s",ProcName,
                                                        (unsigned)(BufferSize+1),
                                                        Filename));
                return NULL;
                }
        TINFO(("%s: Loading from: %s",ProcName,Filename));
        FILE *in = fopen(Filename,"r");
        if (!in)
                {
                TERROR(("%s: Can't Open %s (errno = %u)",ProcName,
                                                         Filename,
                                                         errno));
                free(WebPage);
                return NULL;
                }
        size_t Length = fread(WebPage,1,BufferSize,in);
        bool ReadFailed = ferror(in) != 0;
        fclose(in);
        if (ReadFailed)
                {
                TERROR(("%s: Read Error %s (errno = %u)",ProcName,
                                                         Filename,
                                                         errno));
                free(WebPage);
                return NULL;
                }
        WebPage[Length] = '\0';
        return WebPage;
        }

// ***************************************************************************
// **** Read/Write JSON ******************************************************
// ***************************************************************************

JSON_Object* ReadJSON(const char *Filename) // Caller deletes.
        {
        static const char *ProcName = "ReadJSON";
        if (!Filename)
                {
                TERROR(("%s: Missing filename",ProcName));
                return NULL;
                }
        char *Webpage = LoadFile(Filename);
        if (!Webpage)
                {
                TERROR(("%s: Unable to read: %s",ProcName,Filename));
                return NULL;
                }
        JSON_Object *Content = BuildJSONObject(Webpage);
        free(Webpage);
        if (!Content)
                {
                TERROR(("%s: BuildJSONObject(%s) Failed",ProcName,Filename));
                }
        return Content;
        }

bool WriteJSON(JSON_Object &Content, const char *Filename)
        {
        static const char *ProcName = "WriteJSON";
        if (!Filename)
                {
                TERROR(("%s: Missing filename",ProcName));
                return false;
                }
        FILE *outFile = fopen(Filename,"wb");
        if (!outFile)
                {
                TERROR(("%s: Unable to open: %s",ProcName,Filename));
                return false;
                }
        PrintJSONDocumentFn_t PrintFn = (PrintJSONDocumentFn_t)vfprintf;
        void *PrintUserPtr = outFile;
        int rc = PrintJSONValue(Content,PrintFn,PrintUserPtr,true,true);
        fclose(outFile);
        return rc ? true : false;
        }

// ***************************************************************************
// **** Session Read/Write ***************************************************
// ************************
//
//      The session IS the conversation: GoogleAI_Step0 builds the Google
//      request body (system_instruction + contents) and every GoogleAI_StepN
//      appends to it, so persisting that one JSON_Object persists the whole
//      discourse - including the system prompt that shaped it.
//
//      ReadSession returns NULL when no session is on disk (a fresh start) -
//      distinct from a hard failure, which it reports through *Failed.
//
//      SaveSession writes through a temporary: a failed or interrupted save
//      must not truncate the transcript that was already there.
//
// ***************************************************************************

static JSON_Object* ReadSession(const char *SessionFile, bool *Failed)
        {
        static const char *ProcName = "ReadSession";
        *Failed = false;
        struct stat FileInfo;
        if (!SessionFile || stat(SessionFile,&FileInfo) < 0) return NULL;
        JSON_Object *Conversation = ReadJSON(SessionFile);
        if (!Conversation)
                {
                TERROR(("%s: ReadJSON(%s) Failed - move it aside to start "
                        "a new session",ProcName,SessionFile));
                *Failed = true;
                }
        return Conversation;
        }

static bool SaveSession(JSON_Object &Conversation, const char *SessionFile)
        {
        static const char *ProcName = "SaveSession";
        MemoryPrintf TempNameCanvas;
        TempNameCanvas.printf("%s.tmp",SessionFile);
        const char *TempFile = TempNameCanvas.GetBuffer();
        if (!WriteJSON(Conversation,TempFile))
                {
                TERROR(("%s: WriteJSON(%s) Failed",ProcName,TempFile));
                unlink(TempFile);
                return false;
                }
        unlink(SessionFile);            // Win32 rename() will not clobber.
        if (rename(TempFile,SessionFile) != 0)
                {
                TERROR(("%s: rename(%s,%s) Failed (%d) - the session is "
                        "still in the temporary",ProcName,
                                                 TempFile,
                                                 SessionFile,
                                                 errno));
                return false;
                }
        return true;
        }

// ***************************************************************************
// **** ReadUserLine *********************************************************
// *******************
//
//      Prompts and reads one line from stdin, stripping the trailing
//      newline. Returns false on end-of-input (Ctrl-Z / Ctrl-D).
//
// ***************************************************************************

static bool ReadUserLine(char *Buffer, int BufferSize)
        {
        printf("\nYOU:   ");
        fflush(stdout);
        if (!fgets(Buffer,BufferSize,stdin)) return false;
        char *End = Buffer + strlen(Buffer);
        while (End != Buffer && (End[-1] == '\n' || End[-1] == '\r'))
                {
                *--End = '\0';
                }
        return true;
        }

static bool IsSessionEnd(const char *Line)
        {
        return stricmp(Line,"bye") == 0
            || stricmp(Line,"quit") == 0
            || stricmp(Line,"exit") == 0;
        }

// ***************************************************************************
// **** PrintElizaTurn *******************************************************
// ***************************************************************************
//
//      Unescapes and prints the model's most recent utterance.
//

static bool PrintElizaTurn(JSON_Object &Conversation)
        {
        static const char *ProcName = "PrintElizaTurn";
        const char *escTurn = RetrieveLastDiscourseTurn(Conversation);
        char *Turn = escTurn ? UnescapeJSONString(escTurn) : NULL;
        if (!Turn)
                {
                TERROR(("%s: UnescapeJSONString(LastTurn) Failed",ProcName));
                return false;
                }
        printf("ELIZA: %s\n",Turn);
        FreeUnescapeJSONString(&Turn);
        return true;
        }

// ***************************************************************************
// **** BeEliza **************************************************************
// *************
//
//      Multi-turn Google conversation demo:
//              GoogleAI_Step0 seeds the system prompt + first user message,
//              GoogleAI_StepN appends each subsequent user turn,
//              RetrieveLastDiscourseTurn reads back the model's reply,
//              delete Conversation releases the JSON tree.
//
//      Step0 is simply the step taken when there is no conversation yet -
//      either because this is a fresh start, or because the saved session
//      could not be found. A resumed session carries its own system prompt,
//      so ElizaSystemPrompt (and therefore -mode) is not consulted again.
//
// ***************************************************************************

bool BeEliza(const char *ElizaSystemPrompt,
             const char *URLEndpoint,
             const char *AIModel,
             const char *AIKey,
             const char *SessionFile)
        {
        static const char *ProcName = "BeEliza";
        cURLRunner cURL;
        char Input[4096];
        // --------------------------------------------
        // ---- Resume the session, or greet afresh ----
        // --------------------------------------------
        bool Failed = false;
        JSON_Object *Conversation = ReadSession(SessionFile,&Failed);
        if (Failed) return false;
        if (Conversation)
                {
                TINFO(("%s: Resuming session: %s (-mode is carried in the "
                       "session)",ProcName,SessionFile));
                if (!PrintElizaTurn(*Conversation))
                        {
                        TERROR(("%s: %s ends on an unusable turn - drop the "
                                "last \"contents\" entry, or move the file "
                                "aside",ProcName,SessionFile));
                        delete Conversation;
                        return false;
                        }
                }
        else    {
                printf("ELIZA: %s\n",ElizaGreeting);
                }
        printf("(Enter \"bye\", \"quit\", or \"exit\" to end the session.)\n");
        // -----------------------------------------
        // ---- Converse until the user is done ----
        // -----------------------------------------
        //  The save sits at the end of a COMPLETED turn, which is the only
        //  moment the conversation is known good. A turn that dies earlier
        //  leaves the last save standing:
        //
        //      GoogleAI_Step*() failed - it rolled back its own user turn,
        //      so memory already matches the file.
        //
        //      PrintElizaTurn() failed - the model's reply came back with
        //      no usable text. That turn is deliberately NOT persisted; it
        //      would only be replayed to the API on the next resume.
        // -----------------------------------------
        bool Status = true;
        while (ReadUserLine(Input,sizeof(Input)))
                {
                if (IsSessionEnd(Input)) break;
                if (Input[0] == '\0') continue; // Say nothing, send nothing.
                if (Conversation)
                        {
                        Status = GoogleAI_StepN(cURL,
                                                URLEndpoint,
                                                AIModel,
                                                AIKey,
                                                *Conversation,
                                                Input);
                        }
                else    {
                        Conversation = GoogleAI_Step0(cURL,
                                                      URLEndpoint,
                                                      AIModel,
                                                      AIKey,
                                                      ElizaSystemPrompt,
                                                      Input);
                        Status = Conversation != NULL;
                        }
                if (!Status)
                        {
                        TERROR(("%s: GoogleAI_Step() Failed",ProcName));
                        break;
                        }
                if (!PrintElizaTurn(*Conversation))
                        {
                        Status = false;
                        break;
                        }
                if (SessionFile && !SaveSession(*Conversation,SessionFile))
                        {
                        TERROR(("%s: SaveSession(%s) Failed",ProcName,
                                                             SessionFile));
                        Status = false;
                        break;
                        }
                }
        if (Status) printf("\nELIZA: Goodbye. Thank you for talking to me.\n");
        delete Conversation;
        return Status;
        }

// ***************************************************************************
// **** main *****************************************************************
// ***************************************************************************

void Help(const char *argv0)
        {
        static const char *ProcName = "Help";
        const char *ProgramName = ShortName(argv0);
        printf("%s -action Action ",ProgramName);
        printf("\n");
        printf("Option: -mode    : 1966 or 2026\n");
        printf("Option: -session : Conversation file (default: %s)\n",
                ElizaSessionFileDEFAULT);
        printf("Option: -debug   : Debug Trace\n");
        printf("\n");
        printf("Actions: Check_cURL\n");
        printf("       : Eliza\n");
        printf("\n");
        printf(("Set AI URL in Environment: GOOGLE_API_URL\n"));
        printf(("Set AI Model in Environment: GOOGLE_API_MODEL\n"));
        printf(("Set AI Keys in Environment: GOOGLE_API_KEY\n"));
        printf("\n");
        printf(("To see output on Windows TT-Font console: chcp 65001\n"));
        return;
        }

int main(int argc, const char *argv[])
        {
        static const char *ProcName = "main";
        // *********************
        // **** Setup Trace ****
        // *********************
        const char *TraceFilename = NULL;
        FILE *LevelTraceFile = NULL;
        SetMaxTraceLevel(TRACELEVEL_DEBUG);
        if (TraceFilename)
                {
                LevelTraceFile = fopen(TraceFilename,"w");
                if (!LevelTraceFile)
                        {
                        TERROR(("%s: Can't Open: %s",ProcName,TraceFilename));
                        return 1;
                        }
                SetLevelTraceFunction(LevelTraceFileTrace,LevelTraceFile);
                }
        // *************************
        // **** Parse Arguments ****
        // *************************
        bool Debug = false;
        bool ShowHelp = false;
        const char *Action = NULL;
        const char *Mode = NULL;
        const char *SessionFile = ElizaSessionFileDEFAULT;
        ParameterList Parameters[] =
                {
                        {"-action",&Action,NULL},
                        {"-mode",&Mode,NULL},
                        {"-session",&SessionFile,NULL},
                        {"-?",NULL,&ShowHelp},
                        {"/?",NULL,&ShowHelp},
                        {"-help",NULL,&ShowHelp},
                        {"-debug",NULL,&Debug},
                        {NULL,NULL,NULL}
                };
        bool Status = ParseArguments(Parameters,argc,argv);
        if (!Status || ShowHelp)
                {
                Help(argv[0]);
                return 1;
                }
        if (!Action)
                {
                TERROR(("%s: Missing Action",ProcName));
                Help(argv[0]);
                return 1;
                }
        SetMaxTraceLevel(Debug ? TRACELEVEL_DEBUG : TRACELEVEL_INFO);
        // *******************************
        // **** Grab AI Configuration ****
        // *******************************
        const char *URLEndpoint = getenv("GOOGLE_API_URL");
        const char *AIModel =  getenv("GOOGLE_API_MODEL");
        const char *AIKey = getenv("GOOGLE_API_KEY");
        // ********************
        // **** Initialize ****
        // ********************
  #ifndef _WIN32
        signal(SIGPIPE,SIG_IGN);        // A dead curl fails Run(), not us.
  #endif
        InitJSONParser();
        // ****************************
        // **** Action: Check_cURL ****
        // ****************************
        if (stricmp(Action,"Check_cURL") == 0)
                {
                Status = cURL_Check();
                TINFO(("%s: cURL %s Installed",ProcName,Status 
                                                        ? "is" 
                                                        : "is not"));
                }
        // ***********************
        // **** Action: Eliza ****
        // ***********************
        else if (stricmp(Action,"Eliza") == 0) do
                {
                if (!URLEndpoint || !AIModel || !AIKey)
                        {
                        TERROR(("%s: Set GOOGLE_API_URL, GOOGLE_API_MODEL, "
                                "and GOOGLE_API_KEY",ProcName));
                        Status = false;
                        break;
                        }
                unsigned iMode = Mode ? atoi(Mode) : 1966;
                if (iMode != 1966 && iMode != 2026)
                        {
                        TERROR(("%s: Invalid -mode '%s' (use 1966 or 2026)",
                                ProcName,
                                Mode));
                        Status = false;
                        break;
                        }
                const char *ElizaSystemPrompt = iMode == 1966 
                                                ? Eliza1966SystemPrompt 
                                                : Eliza2026SystemPrompt;
                TINFO(("Experimental Platform: %s",AIModel));
                TINFO(("Eliza Mode: %s",Mode ? Mode : "1966"));
                TINFO(("------------------------------------"));
                Status = BeEliza(ElizaSystemPrompt,
                                 URLEndpoint,
                                 AIModel,
                                 AIKey,
                                 SessionFile);
                if (!Status)
                        {
                        TERROR(("%s: BeEliza() Failed",ProcName));
                        }
                } while (0);
        // ************************
        // **** UNKNOWN Action ****
        // ************************
        else    {
                TERROR(("%s: Unknown Action: %s",ProcName,Action));
                Help(argv[0]);
                Status = false;
                }
        DeinitJSONParser();
        // ***********************
        // **** Cleanup Trace ****
        // ***********************
        if (LevelTraceFile)
                {
                SetLevelTraceFunction(NULL,NULL);
                fclose(LevelTraceFile);
                }
        return Status ? 0 : 1;
	}
