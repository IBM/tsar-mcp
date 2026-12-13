// JSON Parsed Objects: JSONObject.h
/*
 * TSAR (Tools Slightly Above the Runtime)
 * Filename: JSONObject.h
 *
 * Copyright (c) 2026 International Business Machines Corporation
 * Copyright (c) 2016 Eric Kass
 *
 * SPDX-License-Identifier: MIT
 */
//

#ifndef __JSON_Parsed_Objects

        #define __JSON_Parsed_Objects

#include <math.h>

#include <Errors.h>
#include <newCommonC.h>
#include <JSONParser.h>

#ifdef _WIN32
        typedef __int64 longlong_t;
        #define atoll _atoi64
#else
        typedef long long longlong_t;
#endif

// ***************************************************************************
// **** JSON Object Structures ***********************************************
// ***************************************************************************

class JSON_Object_Error : public ErrorBase 
        {
        public:
                JSON_Object_Error() : ErrorBase() {}
                JSON_Object_Error(const char *error) : ErrorBase(error) {}
        };

struct JSON_Value 
        {
        public: CommonC_newOperatorBLOCK // NULL returning new() operators.
        private:
                JSON_Value *Parent;
                unsigned IndexInParent;
                friend struct JSON_Object;
                friend struct JSON_Value_Array;
        public:
                JSON_Value() {Parent = NULL; IndexInParent = 0;}
                JSON_Value(const JSON_Value&) {Parent = NULL; IndexInParent = 0;}
                JSON_Value& operator =(const JSON_Value&) {return *this;}
                virtual ~JSON_Value() {Clear();}
                void Clear();
                unsigned GetIndexInParent() {return IndexInParent;}
                JSON_Value* GetParent() {return Parent;}
                // ------------------
                // ---- Identity ----
                // ------------------
                virtual bool isArray() {return false;}
                virtual bool isBoolean() {return false;}
                virtual bool isNumber() {return false;}
                virtual bool isNull() {return false;}
                virtual bool isObject() {return false;}
                virtual bool isString() {return false;}
        };

struct JSON_Member
        {
        CommonC_newOperatorBLOCK // NULL returning new() operators.
        char *Key;
        struct JSON_Value *Value;
        // ----------------
        JSON_Member() {Key = NULL; Value = NULL;}
        JSON_Member(JSON_Member &Source);
        ~JSON_Member() {Clear();}
        void Clear();
        bool SetKey(const char *Source, size_t Length);
        JSON_Member& operator =(JSON_Member &Source);
        };

struct JSON_Object : public JSON_Value
        {
        unsigned maxMembers;
        unsigned nMembers;
        JSON_Member* *Members;
        // ----------------        
        JSON_Object() {Members = NULL; maxMembers = nMembers = 0;}
        JSON_Object(JSON_Object &Source);
        ~JSON_Object();
        bool AddMember(JSON_Member **MemberToAdd);
        bool AddValue(const char *Key, JSON_Value **ValueToAdd);
        bool InsertMember(JSON_Member **MemberToAdd, unsigned Position);
        virtual bool isObject() {return true;}
        JSON_Member* RemoveMember(JSON_Member *MemberToRemove);
        JSON_Value* RemoveValue(JSON_Value *ValueToRemove);
        JSON_Member& operator [] (unsigned i);
        JSON_Object& operator =(JSON_Object &Source);
        // ----------=====--------------
        // ---- Find Member Helpers ----
        // ----------=====--------------
        struct JSON_Member* FindMember(const char *Key);
        struct JSON_Value* FindMemberValue(const char *Key);
        // ------------------------
        struct JSON_Value_Array* Find_member_array(const char *Key);
        struct JSON_Object* Find_member_object(const char *Key);
        const char* Find_member_string(const char *Key);
        struct JSON_Value_Number* Find_member_number(const char *Key);
        struct JSON_Value_Boolean* Find_member_bool(const char *Key);
        // ----------------------------
        // ---- Add Member Helpers ----
        // ----------------------------
        struct JSON_Value_Array* Add_member_array(const char *Key);
        struct JSON_Object* Add_member_object(const char *Key);
        bool Add_member_value(const char *Key, struct JSON_Value &Value);
        bool Add_member_string(const char *Key, const char *String);
        bool Add_member_string(const char *Key, const wchar_t *String);
        bool Add_member_escString(const char *Key, const char *escString);
        bool Add_member_int(const char *Key, int Number);
        bool Add_member_long(const char *Key, longlong_t Number);
        bool Add_member_double(const char *Key, double Number);
        bool Add_member_bool(const char *Key, bool Boolean);
        bool Add_member_null(const char *Key);
        };

typedef JSON_Object JSON_Value_Object;

struct JSON_Value_Array : public JSON_Value
        {
        unsigned maxValues;
        unsigned nValues;
        JSON_Value* *Values;
        // ----------------
        JSON_Value_Array() {Values = NULL; maxValues = nValues = 0;}
        JSON_Value_Array(JSON_Value_Array &Source);
        ~JSON_Value_Array();
        bool AddValue(JSON_Value **ValueToAdd);
        bool InsertValue(JSON_Value **ValueToAdd, unsigned Position);
        virtual bool isArray() {return true;}
        JSON_Value* RemoveValue(JSON_Value *ValueToRemove);
        JSON_Value* operator [] (unsigned i);
        JSON_Value_Array& operator =(JSON_Value_Array &Source);
        // ---------------------------
        // ---- Add Value Helpers ----
        // ---------------------------
        struct JSON_Value_Array* Add_value_array();
        struct JSON_Object* Add_value_object();
        bool Add_value_string(const char *String);
        bool Add_value_string(const wchar_t *String);
        bool Add_value_escString(const char *escString);
        bool Add_value_int(int Number);
        bool Add_value_long(longlong_t Number);
        bool Add_value_double(double Number);
        bool Add_value_bool(bool Boolean);
        bool Add_value_null();
        };

struct JSON_Value_String : public JSON_Value
        {
	char *string;
        // ----------------
        JSON_Value_String() {string = NULL;}
        JSON_Value_String(JSON_Value_String &Source);
        ~JSON_Value_String() {if (string) free(string);}
        bool SetString(const char *Source, size_t Length);
        virtual bool isString() {return true;}
        JSON_Value_String& operator =(JSON_Value_String &Source);
        };

struct JSON_Value_Number : public JSON_Value
        {
        longlong_t long_number;                 // All values are filled.
        double double_number;                   
        int int_number;
        int dec2_number;                        // Value*100 (eg. "cents").
        // ----------------
        virtual bool isNumber() {return true;}
        bool isLong() {return !isDouble();}
        bool isInt() {return long_number == int_number && !isDouble();}
        bool isDouble() {return double_number != floor(double_number);}
        bool isDEC2() {return !isInt() &&
                              (double)dec2_number/100 == double_number;}
        };

struct JSON_Value_Boolean : public JSON_Value
        {
        bool boolean;
        // ----------
        virtual bool isBoolean() {return true;}
        };

struct JSON_Value_Null : public JSON_Value
        {
        virtual bool isNull() {return true;}
        };

// ***************************************************************************
// **** JSON Object Functions ************************************************
// ***************************************************************************

JSON_Object* BuildJSONObject(Node* JSONExpression);

int PrintJSONValue(JSON_Value &Value,                   // Returns number of
                   PrintJSONDocumentFn_t PrintFn,       // bytes output.
                   void *PrintUserPtr,
                   bool asJSON,
                   bool Pretty);

#define PrintJSONObject PrintJSONValue 

// -------------------
// ---- To stdout ----
// -------------------

int PrintJSONValue(JSON_Object &Object,                 // To stdout.
                    bool asJSON=false,
                    bool Pretty=true);

// ***************************************************************************
// **** EscapeJSONString / UnescapeJSONString ********************************
// ***************************************************************************

char* EscapeJSONString(const char *Source, size_t SourceLen);
char* EscapeJSONString(const char *Source);
char* EscapeJSONString(const wchar_t *Source, size_t SourceLen);
char* EscapeJSONString(const wchar_t *Source);

void FreeEscapeJSONString(char **Buffer);

char* UnescapeJSONString(const char *JSONText,
                         size_t Length,
                         bool FilterU=false,
                         bool FilterSurrogate=false,
                         bool FilterCR=true);

char* UnescapeJSONString(const char *Source);

#define FreeUnescapeJSONString FreeEscapeJSONString

// ---------------------------------------------------------------------------
// ---- UnescapedJSON / EscapedJSON (destructor frees; see Notes IV) --------
// ---------------------------------------------------------------------------

class UnescapedJSON
        {
        private:
                char *RawString;
                UnescapedJSON(const UnescapedJSON&);            // No copy:
                UnescapedJSON& operator=(const UnescapedJSON&); // owns buffer.
        public:
                UnescapedJSON(const char *JSONText)
                        {
                        RawString = JSONText ? UnescapeJSONString(JSONText)
                                             : NULL;
                        }
                ~UnescapedJSON() {FreeUnescapeJSONString(&RawString);}
                operator const char* () const {return RawString;}
        };

class EscapedJSON
        {
        private:
                char *JSONText;
                EscapedJSON(const EscapedJSON&);                // No copy:
                EscapedJSON& operator=(const EscapedJSON&);     // owns buffer.
        public:
                EscapedJSON(const char *RawString)
                        {
                        JSONText = RawString ? EscapeJSONString(RawString)
                                             : NULL;
                        }
                ~EscapedJSON() {FreeEscapeJSONString(&JSONText);}
                operator const char* () const {return JSONText;}
        };

/* **************************************************************************
 ****************************************************************************
 Notes:

   I. Extracting Members from a JSON_Object
 
       1. Strings: returns NULL if key missing or not a string.
                        
            const char *Host = obj.Find_member_string("host");
            if (!Host) 
                { 
                // Error: missing required param 
                }
      
       2. Numbers: returns NULL if key missing or not a number.

            JSON_Value_Number *val = obj.Find_member_number("port");
            
            a. For optional parameters with defaults:
            
                 int Port = val ? val->int_number : -1; 

            b. For required parameters:

                 if (!val)
                     { 
                     // Error: missing required param 
                     }
                 int Port = val->int_number;
      
       3. Booleans: returns NULL if key missing or not a boolean.

            JSON_Value_Boolean *flag = obj.Find_member_bool("verbose");
            bool Verbose = flag ? flag->boolean : false; // optional w/default
      
       4. Nested objects: returns NULL if key missing or not an object.
         
            JSON_Object *db = obj.Find_member_object("database");
            if (db) const char *dbHost = db->Find_member_string("host");
      
       5. Arrays: returns NULL if key missing or not an array.
         
            JSON_Value_Array *items = obj.Find_member_array("items");
            if (items) 
                {
                for (unsigned i = 0; i < items->nValues; i++) 
                    {
                    JSON_Value *elem = (*items)[i];
                    // use elem->isString(), isNumber(), etc. to dispatch
                    }
                }

  II. Building a JSON_Object

       1. Simple members:

            JSON_Object Response;
            Response.Add_member_string("name", "example");
            Response.Add_member_int("count", 42);
            Response.Add_member_double("ratio", 3.14);
            Response.Add_member_bool("enabled", true);
            Response.Add_member_null("optional");
     
       2. Nested object:

            JSON_Object *child = Response.Add_member_object("details");
            child->Add_member_string("status", "ok");
     
       3. Array:

            JSON_Value_Array *arr = Response.Add_member_array("ports");
            arr->Add_value_int(8080);
            arr->Add_value_int(8443);
            arr->Add_value_string("named-port");

 III. JSON_Value_Number Fields:

        JSON_Value_Number has four pre-computed fields:

          long_number    - 64-bit integer (use for large IDs, timestamps)
          int_number     - 32-bit integer truncation (use for ports, counts)
          double_number  - full precision floating point
          dec2_number    - value*100 (eg. dollars->cents)
     
        bool isInt()    - true if fits in 32 bits and no fractional part
        bool isLong()   - true if no fractional part (superset of isInt)
        bool isDouble() - true if value has a fractional part
        bool isDEC2()   - true if exactly representable as cents

  IV. String Escaping

        Add_member_string() auto-escapes on insertion.
        Add_member_escString() stores the provided escaped JSON text as-is.

        Add_value_string() auto-escapes on insertion.
        Add_value_escString() stores the provided escaped JSON text as-is.
        
        Find_member_string() returns the escaped (stored) form.

        Use UnescapeJSONString() when you need the raw value.
        Use EscapeJSONString() when building strings for manual JSON output.

        UnescapedJSON / EscapedJSON wrap the two calls; the destructor
        frees. A NULL source (e.g. a missing member) yields NULL. Hold
        the object in a named local; pass a const char* to variadic
        (printf-style) functions, which do not apply the conversion:

                UnescapedJSON RawName(Obj.Find_member_string("name"));
                const char *Name = RawName;     // Valid while RawName lives.

        DO NOT DO:

                const char *Name = UnescapedJSON(Obj.Find_member_string("name"));
                // The temporary is destroyed at ';' - Name dangles.

        Note: Keys are stored as provided; no escaping is applied 
              automatically. If a key contains special characters, 
              use EscapeJSONString() before inserting it.

   V. The non-NULL Value Invariant

        Every member of a JSON_Object and every element of a
        JSON_Value_Array holds a non-NULL JSON_Value.

        JSON null is represented by a JSON_Value_Null object - NEVER by a
        NULL pointer. That was the original representation, before
        JSON_Value_Null existed, and the two are no longer interchangeable.

        AddMember(), InsertMember(), AddValue() and InsertValue() refuse a
        NULL Value: they trace the error and return false.

        Use Add_member_null() / Add_value_null() for a JSON null.

  VI. Positional Insertion

        AddMember()/AddValue() append. InsertMember()/InsertValue() place
        at a chosen Position; a Position beyond the end clamps to an
        append, which is exactly how the Add forms are expressed.

 VII. Assignment and Copy Constructor Throws

        Copying a JSON_Object, JSON_Member, JSON_Value_Array or
        JSON_Value_String (copy constructor or operator =) throws
        JSON_Object_Error if an allocation fails. A copy is never
        silently short: no dropped members or elements, no NULL Key,
        no NULL string.

        After a throw:

          JSON_Object, JSON_Member,
          JSON_Value_Array    - the target is EMPTY (what was copied so
                                far is released).
          JSON_Value_String   - the target is UNCHANGED.

        Where a copy constructor throws, no object exists, so nothing
        leaks; the partial copy is released before the throw.

        The functions that report errors by return value do NOT throw:

          BuildJSONObject()     - returns NULL.
          Add_member_value()    - returns false (it copies through the
                                  iterative CloneJSONValue(), which
                                  returns NULL on failure).
          Add_member_*(), Add_value_*(), AddMember(), AddValue(),
          InsertMember(), InsertValue() - return false / NULL.

        Nothing in the library catches this throw. A caller that copies
        under memory pressure and cannot tolerate termination should
        catch JSON_Object_Error around the copy:

            try     { JSON_Object Copy = Source; ... }
            catch (JSON_Object_Error &) { ... }

        Ownership on failure: AddValue(Key,&Value) and AddMember(&Member)
        set the caller's pointer to NULL only on success. On failure the
        caller still owns the Value or Member and must delete it.

        --------------------

        Overlap is undefined - like memcpy, not memmove. Assignment
        Clear()s the target before copying, so the Source must not lie
        inside the target, nor the target inside the Source:

            Obj = *Obj.Find_member_object("X");     // UNDEFINED.

        Only this == &Source is guarded. To keep a sub-tree, copy it to
        a temporary first, then assign the temporary.

******************************************************************************
**** End Usage Patterns ******************************************************
*****************************************************************************/

#endif /* __JSON_Parsed_Objects */
