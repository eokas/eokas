#ifndef _EOKAS_SOURCE_MAP_H_
#define _EOKAS_SOURCE_MAP_H_

#include <Base/Main.h>
#include <cstdarg>
#include <vector>

namespace eokas
{
    struct AstNode;

    struct SourcePos
    {
        int line = 0;
        int column = 0;

        bool isValid() const { return this->line > 0; }

        static SourcePos at(int line, int column);
    };

    struct SourceMap
    {
        String file;
        SourcePos start = {};
        SourcePos end = {};

        bool isValid() const { return this->start.isValid() && this->end.isValid(); }

        static SourceMap point(const String& file, const SourcePos& sourcePos);
        static SourceMap range(const String& file, const SourcePos& start, const SourcePos& end);
        static SourceMap merge(const SourceMap& a, const SourceMap& b);
        String location() const;
    };

    SourceMap nodeSourceMap(const AstNode* node);

    enum class ElangDiagnosticLevel
    {
        INFO,
        WARNING,
        SEVERE,
    };

    struct ElangDiagnostic
    {
        ElangDiagnosticLevel level = ElangDiagnosticLevel::SEVERE;
        SourceMap sourceMap = {};
        String message = "";
    };

    class ElangDiagnostics
    {
    public:
        ElangDiagnostics() = default;
        ~ElangDiagnostics() { this->clear(); }

        void clear();
        void error(const SourceMap& sourceMap, const char* fmt, ...);
        void errorAt(const AstNode* node, const char* fmt, ...);
        void warning(const SourceMap& sourceMap, const char* fmt, ...);
        void warningAt(const AstNode* node, const char* fmt, ...);
        void info(const SourceMap& sourceMap, const char* fmt, ...);
        void infoAt(const AstNode* node, const char* fmt, ...);

        bool hasErrors() const { return this->errorCount > 0; }
        size_t count() const { return this->diagnostics.size(); }
        const std::vector<ElangDiagnostic>& items() const { return this->diagnostics; }
        String dump() const;

    private:
        void push(ElangDiagnosticLevel level, const SourceMap& sourceMap, const String& message);

        std::vector<ElangDiagnostic> diagnostics = {};
        size_t errorCount = 0;
    };
}

#endif //_EOKAS_SOURCE_MAP_H_