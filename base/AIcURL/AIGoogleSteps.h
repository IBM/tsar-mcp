// AIGoogleSteps.h- Multistep Google LLM Conversations
/*
 * TSAR (Tools Slightly Above the Runtime)
 * Filename: AIGoogleSteps.h
 *
 * Copyright (c) 2026 International Business Machines Corporation
 * Copyright (c) 2026 Eric Kass
 *
 * SPDX-License-Identifier: MIT
 */
//
// Note: Conversation returned by GoogleAI_Step0() must be deleted.

#ifndef __AI_Google_Steps_H

        #define __AI_Google_Steps_H

#include <cURLRunner.h>
#include <JSONObject.h>

// ***************************************************************************
// **** Google Conversation **************************************************
// **************************
//
//      First: GoogleAI_Step0
//      Itterate: GoogleAI_StepN
//      Delete: delete Conversation
//
// ***************************************************************************

JSON_Object* GoogleAI_Step0(cURLRunner &cURL,
                            const char *URLEndpoint,
                            const char *AIModel,
                            const char *APIKey,
                            const char *SystemMessage,
                            const char *UserMessage); // Returns Conversation.
                                                        
bool GoogleAI_StepN(cURLRunner &cURL,
                    const char *URLEndpoint,
                    const char *AIModel,
                    const char *APIKey,
                    JSON_Object &Conversation,
                    const char *UserMessage);

// ***************************************************************************
// **** RetrieveLastDiscourseTurn ********************************************
// *******************************
//
//      Returns the last utterence (model or user) in the conversation.
//
//      The return points directly to the escaped string in the JSON tree;
//      use the following functions to make (and discard) a raw copy:
//
//              UnescapeJSONString(const char *Source)
//              FreeUnescapeJSONString()
//
// ***************************************************************************

const char* RetrieveLastDiscourseTurn(JSON_Object &Conversation);

#endif /* __AI_Google_Steps_H */
