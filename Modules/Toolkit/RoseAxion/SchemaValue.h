#ifndef _EOKAS_ROSE_AXION_SCHEMA_VALUE_H_
#define _EOKAS_ROSE_AXION_SCHEMA_VALUE_H_

#include "./Header.h"

#include "Rose/RoseLibrary.h"

namespace eokas::RoseAxion {

    String canonicalizeColumnType(const String& stored);
    String schemaLabel(const String& schemaName);
    const char* schemaKindLabel(RoseSchemaKind type);
    String fontWarmupText();

    String trimCopy(const String& text);
    bool validateStoredText(const RoseSchema* storage, const String& text);
    bool validateJson(const String& text);
    String canonicalStoredText(const RoseSchema* storage, const String& text);
    String displayDate(const String& stored);
    String displayTime(const String& stored);
    String displayDateTime(const String& stored);
    bool parseDate(const String& text, int& year, int& month, int& day);
    bool parseTime(const String& text, int& hour, int& minute, int& second);
    bool parseDateTime(const String& text, int& year, int& month, int& day, int& hour, int& minute, int& second);
    String formatDate(int year, int month, int day);
    String formatTime(int hour, int minute, int second);
    String formatDateTime(int year, int month, int day, int hour, int minute, int second);

    struct TemporalParts
    {
        int year = 1970;
        int month = 1;
        int day = 1;
        int hour = 0;
        int minute = 0;
        int second = 0;
    };

    bool parseInteger(const String& text, i64_t& out);
    bool parseFloat(const String& text, f64_t& out);
    bool parseBool(const String& text, bool& out);
    bool parseColor(const String& text, Color& out);
    String formatColor(const Color& value);

}

#endif