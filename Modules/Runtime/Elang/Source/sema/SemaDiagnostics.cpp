#include "SemaDiagnostics.h"
#include <cstdarg>

namespace eokas
{
    void SemaDiagnostics::error(const String& context, const char* fmt, ...)
    {
        String message;
        _FormatVA(message, fmt);
        this->push(SemaDiagnosticLevel::SEVERE, context, message);
    }

    void SemaDiagnostics::warning(const String& context, const char* fmt, ...)
    {
        String message;
        _FormatVA(message, fmt);
        this->push(SemaDiagnosticLevel::WARNING, context, message);
    }

    void SemaDiagnostics::info(const String& context, const char* fmt, ...)
    {
        String message;
        _FormatVA(message, fmt);
        this->push(SemaDiagnosticLevel::INFO, context, message);
    }

    void SemaDiagnostics::push(SemaDiagnosticLevel level, const String& context, const String& message)
    {
        SemaDiagnostic d;
        d.level = level;
        d.context = context;
        d.message = message;
        this->diagnostics.push_back(d);
        if (level == SemaDiagnosticLevel::SEVERE)
            this->errorCount += 1;
    }

    String SemaDiagnostics::dump() const
    {
        String result;
        for (const auto& d : this->diagnostics)
        {
            const char* tag = "info";
            switch (d.level)
            {
                case SemaDiagnosticLevel::SEVERE: tag = "error"; break;
                case SemaDiagnosticLevel::WARNING: tag = "warning"; break;
                case SemaDiagnosticLevel::INFO: tag = "info"; break;
            }

            if (d.context.isEmpty())
                result += String::format("[%s] %s\n", tag, d.message.cstr());
            else
                result += String::format("[%s] (%s) %s\n", tag, d.context.cstr(), d.message.cstr());
        }
        return result;
    }
}
