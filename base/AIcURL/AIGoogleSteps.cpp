// AIGoogleSteps.cpp - Multistep Google LLM Conversations
/*
 * TSAR (Tools Slightly Above the Runtime)
 * Filename: AIGoogleSteps.cpp
 *
 * Copyright (c) 2026 International Business Machines Corporation
 * Copyright (c) 2026 Eric Kass
 *
 * SPDX-License-Identifier: MIT
 */
//
//

#include <errno.h>
#include <stdio.h>

#ifdef _WIN32
        #include <process.h>
#else /* Unix */
        #include <unistd.h>
#endif /* Unix */

#include <ASThread.h>
#include <LevelTrace.h>
#include <MainArguments.h>
#include <MEMprintf.h>
     
#include <AIGoogleSteps.h>

#define RETAINPostFile false                    // Debug Mode.

// ***************************************************************************
// **** JSON Object builder from text ****************************************
// ************************************
//
//      Found in: \Programs\Misc\AIWatchCommandJSON.cpp
//           and: \Programs\Misc\MCPServer\MCPServerJSON.cpp
//
// ***************************************************************************

extern JSON_Object* BuildJSONObject(const char *JSONBuffer);

// ***************************************************************************
// **** WriteJSONObject to File **********************************************
// ***************************************************************************

int WriteJSONObject(FILE *out, JSON_Object &Object, bool Pretty=true)
        {
        PrintJSONDocumentFn_t PrintFn = (PrintJSONDocumentFn_t)vfprintf;
        void *PrintUserPtr = out;
        int rc = PrintJSONObject(Object,PrintFn,PrintUserPtr,true,Pretty);
        return rc;
        }

// ***************************************************************************
// **** Interactive Google LLM Session ***************************************
// ***************************************************************************

static char* GoogleAI_PlayStepN(cURLRunner &cURL,
                                const char *URLEndpoint,
                                const char *AIModel,
                                const char *APIKey,
                                JSON_Object &Conversation)
        {
        static const char *ProcName = "GoogleAI_PlayStepN";
        // ----------------------------
        // ---- Write Post Content ----
        // ----------------------------
        MemoryPrintf PostNameCanvas;
        PostNameCanvas.printf("Post_%u_%u",getpid(),(unsigned)GetThreadID());
        const char *PostContentFile = PostNameCanvas.GetBuffer();
        FILE *outPost = fopen(PostContentFile,"w");
        if (!outPost)
                {
                TERROR(("%s: fopen(\"%s\",\"w\") Failed (%d)",ProcName,
                                                              PostContentFile,
                                                              errno));
                return NULL;
                }
        int rc = WriteJSONObject(outPost,Conversation,true);
        if (rc < 0)
                {
                TERROR(("%s: Post Content WriteJSONObject() Failed (%d)",
                        ProcName,
                        errno));
                fclose(outPost);
                unlink(PostContentFile);
                return NULL;
                }
        fclose(outPost);
        // --------------------------
        // ---- Form URLEndpoint ----
        // --------------------------
        MemoryPrintf URLCanvas;
        URLCanvas.printf(URLEndpoint,AIModel);
        URLEndpoint = URLCanvas.GetBuffer();
        // -------------------------
        // ---- Request Headers ----
        // -------------------------
        MemoryPrintf HeaderCanvas;
        HeaderCanvas.printf("Content-Type: application/json\n"
                            "X-goog-api-key: %s\n",APIKey);
        // -------------------------
        // ---- cURL AI Request ----
        // -------------------------
        MemoryPrintf Options;
        Options.printf("--request POST "
                       "--data @%s",
                       PostContentFile);
        bool Status = cURL.Run(Options.GetBuffer(),
                               URLEndpoint,
                               HeaderCanvas.GetBuffer());
        if (!RETAINPostFile) unlink(PostContentFile);
        if (!Status)
                {
                TERROR(("%s: cURL.Run() Failed",ProcName));
                return NULL;
                }
        char *AIResponse = cURL.AquireBuffer();
        return AIResponse;
        }

static bool GoogleAI_StepN(cURLRunner &cURL,
                           const char *URLEndpoint,
                           const char *AIModel,
                           const char *APIKey,
                           JSON_Object &Conversation)
        {
        static const char *ProcName = "GoogleAI_StepN";
        char *AIResponse = GoogleAI_PlayStepN(cURL,
                                              URLEndpoint,
                                              AIModel,
                                              APIKey,
                                              Conversation);
        if (!AIResponse)
                {
                TERROR(("%s: GoogleAI_Step() Failed",ProcName));
                return false;
                }
        // ------------------------------------------
        // ---- Merge Response into Conversation ----
        // ------------------------------------------
        JSON_Object *JSONResponse = BuildJSONObject(AIResponse);
        cURL_FreeResponseBuffer(&AIResponse);
        if (!JSONResponse) 
                {
                TERROR(("%s: BuildJSONObject() Failed",ProcName));
                return false;
                }
        //PrintJSONObject(*JSONResponse);
        //
        // Extract Source "content" from "candidates"
        //   LLM Response: "candidates": [{
        //                     "content": {
        //                       "parts": [{
        //                          "text": "Welcome, student",
        //                          "thoughtSignature": "BINARY"}],
        //                       "role": "model"}}]
        //
        JSON_Value_Array *Candidates;
        Candidates = JSONResponse->Find_member_array("candidates");
        if (!Candidates)
                {
                TERROR(("%s: JSONResponse: Find_member_array(\"candidates\") "
                        "Failed",ProcName));
                PrintJSONObject(*JSONResponse);
                delete JSONResponse;
                return false;
                }
        JSON_Value *vCandidates0 = Candidates->nValues ? (*Candidates)[0] : NULL;
        if (!vCandidates0 || !vCandidates0->isObject())
                {
                TERROR(("%s: JSONResponse: No candidates in \"candidates\"",
                        ProcName));
                PrintJSONObject(*JSONResponse);
                delete JSONResponse;
                return false;
                }
        JSON_Object *Candidates0 = (JSON_Object *)vCandidates0;
        JSON_Value *SrcContent = Candidates0->FindMemberValue("content");
        if (!SrcContent)
                {
                TERROR(("%s: JSONResponse: No 'content' inside candidates[0]",
                        ProcName));
                PrintJSONObject(*JSONResponse);
                delete JSONResponse;
                return false;
                }        
        Candidates0->RemoveValue(SrcContent);   // Detach Content from tree.
        delete JSONResponse;                    // Delete the rest of the tree.
        JSONResponse = NULL;
        //
        // Attach "content" Value to conversation "contents" Array
        //    Conversation: "contents": [{
        //                      "role": "user",                 <<-- Existing
        //                      "parts": [{"text": "%s"} ]},
        //                     {"parts": [{                     <<--- NEW
        //                          "text": "Welcome, student",
        //                          "thoughtSignature": "EsIp"}],
        //                      "role": "model"}]
        //
        JSON_Value_Array *DestContents;
        DestContents = Conversation.Find_member_array("contents");
        if (!DestContents)
                {
                TERROR(("%s: Conversation: Find_member_array(\"contents\") "
                        "Failed",ProcName));
                delete SrcContent; 
                return false;
                }
        DestContents->AddValue(&SrcContent);
        if (SrcContent) delete SrcContent;
        return true;
        }

bool GoogleAI_StepN(cURLRunner &cURL,
                    const char *URLEndpoint,
                    const char *AIModel,
                    const char *APIKey,
                    JSON_Object &Conversation,
                    const char *UserMessage)
        {
        static const char *ProcName = "GoogleAI_StepN";
        // ------------------------------------------------------
        // ---- Add UserMessage to Conversation (Gemini 3.1) ----
        // ------------------------------------------------------
        // ------------------------------------------
        // 1. Locate the overarching "contents" array
        // ------------------------------------------
        JSON_Value_Array *Contents = Conversation.Find_member_array("contents"); 
        if (!Contents)
                {
                TERROR(("%s: Conversation missing 'contents' array", ProcName));
                return false;
                }
        // ---------------------------------------------
        // 2. Append a new Turn object `{}` to the array
        // ---------------------------------------------
        JSON_Object *NewTurn = Contents->Add_value_object(); 
        if (!NewTurn)
                {
                TERROR(("%s: Failed to add new turn object", ProcName));
                return false;
                }
        // -----------------------------
        // 3. Set the role for this turn
        // -----------------------------
        NewTurn->Add_member_string("role", "user"); 
        // --------------------------------------------------
        // 4. Create the "parts" array inside the Turn object
        // --------------------------------------------------
        JSON_Value_Array *Parts = NewTurn->Add_member_array("parts"); 
        if (!Parts)
                {
                TERROR(("%s: Failed to add 'parts' array", ProcName));
                return false;
                }
        // ------------------------------------------------
        // 5. Add the text object `{}` to the "parts" array
        // ------------------------------------------------
        JSON_Object *TextPart = Parts->Add_value_object(); 
        if (!TextPart)
                {
                TERROR(("%s: Failed to add text part object", ProcName));
                return false;
                }
        // -----------------------------------------------------
        // 6. Insert the message. Add_member_string auto-escapes
        // -----------------------------------------------------
        TextPart->Add_member_string("text", UserMessage); 
        // -------------------------
        // ---- Execute Request ----
        // -------------------------
        bool Status = GoogleAI_StepN(cURL,
                                     URLEndpoint,
                                     AIModel,
                                     APIKey,
                                     Conversation);
        if (!Status)
                {
                TERROR(("%s: GoogleAI_StepN Failed",ProcName));
                Contents->RemoveValue(NewTurn);      // Roll back the appended
                delete NewTurn;                      // user turn.
                return false;
                }
        return Status;
        }

JSON_Object* GoogleAI_Step0(cURLRunner &cURL,
                            const char *URLEndpoint,
                            const char *AIModel,
                            const char *APIKey,
                            const char *SystemMessage,
                            const char *UserMessage)   // Returns Conversation.
        {
        static const char *ProcName = "GoogleAI_Step0";
        MemoryPrintf JSONCanvas;
        char *EscSystem = EscapeJSONString(SystemMessage);
        char *EscUser = EscapeJSONString(UserMessage);
        int rc = JSONCanvas.printf(
                         "{\n"
                         "  \"system_instruction\": {\n"
                         "    \"parts\": [ {\"text\": \"%s\"} ]\n"
                         "  },\n"
                         "  \"contents\": [\n"
                         "    {\n"
                         "      \"role\": \"user\",\n"
                         "      \"parts\": [ {\"text\": \"%s\"} ]\n"
                         "    }\n"
                         "  ]\n"
                         "}\n", 
                        EscSystem ? EscSystem : "", 
                        EscUser ? EscUser : "");
        FreeEscapeJSONString(&EscSystem);
        FreeEscapeJSONString(&EscUser);
        JSON_Object *Conversation = BuildJSONObject(JSONCanvas.GetBuffer());
        if (!Conversation)
                {
                TERROR(("%s: BuildJSONObject Failed",ProcName));
                return NULL;
                }
        // -------------------------
        // ---- cURL AI Request ----
        // -------------------------
        bool Status = GoogleAI_StepN(cURL,
                                     URLEndpoint,
                                     AIModel,
                                     APIKey,
                                     *Conversation);
        if (!Status)
                {
                TERROR(("%s: GoogleAI_StepN Failed",ProcName));
                delete Conversation;
                return NULL;
                }
        return Conversation;
        }

// ***************************************************************************
// **** RetrieveLastDiscourseTurn ********************************************
// *******************************
//
//      Returns the last utterence (model or user) in the conversation.
//
//      The return points directly to the escaped string in the JSON tree.
//
//
//                                              Author: Gemini 3.5 Flash-Lite
// ***************************************************************************

const char* RetrieveLastDiscourseTurn(JSON_Object &Conversation)
        {
        static const char *ProcName = "RetrieveLastDiscourseTurn";
        // ----------------------------------------
        // 1. Find the overarching "contents" array
        // ----------------------------------------
        JSON_Value_Array *Contents = Conversation.Find_member_array("contents");
        if (!Contents || Contents->nValues == 0)
                {
                return NULL;
                }
        // ----------------------------------------------------
        // 2. Grab the very last turn object added to the array
        // ----------------------------------------------------
        JSON_Value *vLastTurn = (*Contents)[Contents->nValues - 1];
        if (!vLastTurn || !vLastTurn->isObject())
                {
                return NULL;
                }
        JSON_Object *LastTurn = (JSON_Object *)vLastTurn;
        // -------------------------------------------------
        // 3. Find the "parts" array inside that turn object
        // -------------------------------------------------
        JSON_Value_Array *Parts = LastTurn->Find_member_array("parts");
        if (!Parts || Parts->nValues == 0)
                {
                return NULL;
                }
        // ------------------------------------------
        // 4. Grab the first part object in the array
        // ------------------------------------------
        JSON_Value *vFirstPart = (*Parts)[0];
        if (!vFirstPart || !vFirstPart->isObject())
                {
                return NULL;
                }
        JSON_Object *FirstPart = (JSON_Object *)vFirstPart;
        // ----------------------------------------------
        // 5. Extract and return the "text" string member
        // ----------------------------------------------
        return FirstPart->Find_member_string("text");
        }

// ****************************************************************************
// ******************************* End of File ********************************
// ****************************************************************************
