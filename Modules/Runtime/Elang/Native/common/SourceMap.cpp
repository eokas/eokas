#include "SourceMap.h"
#include "../ast/Nodes.h"

namespace eokas
{
    namespace
    {
        bool posLess(const SourcePos& a, const SourcePos& b)
        {
            if (a.line != b.line)
                return a.line < b.line;
            return a.column < b.column;
        }

        SourcePos posMin(const SourcePos& a, const SourcePos& b)
        {
            if (!a.isValid())
                return b;
            if (!b.isValid())
                return a;
            return posLess(a, b) ? a : b;
        }

        SourcePos posMax(const SourcePos& a, const SourcePos& b)
        {
            if (!a.isValid())
                return b;
            if (!b.isValid())
                return a;
            return posLess(a, b) ? b : a;
        }
    }

    SourcePos SourcePos::at(int line, int column)
    {
        SourcePos sourcePos;
        sourcePos.line = line;
        sourcePos.column = column;
        return sourcePos;
    }

    SourceMap SourceMap::point(const String& file, const SourcePos& sourcePos)
    {
        SourceMap sourceMap;
        sourceMap.file = file;
        sourceMap.start = sourcePos;
        sourceMap.end = sourcePos;
        return sourceMap;
    }

    SourceMap SourceMap::range(const String& file, const SourcePos& start, const SourcePos& end)
    {
        SourceMap sourceMap;
        sourceMap.file = file;
        sourceMap.start = start;
        sourceMap.end = end;
        return sourceMap;
    }

    SourceMap SourceMap::merge(const SourceMap& a, const SourceMap& b)
    {
        if (!a.isValid())
            return b;
        if (!b.isValid())
            return a;
        SourceMap sourceMap;
        sourceMap.file = !a.file.isEmpty() ? a.file : b.file;
        sourceMap.start = posMin(a.start, b.start);
        sourceMap.end = posMax(a.end, b.end);
        return sourceMap;
    }

    String SourceMap::location() const
    {
        if (!this->isValid())
            return "";
        if (this->file.isEmpty())
        {
            if (this->start.line == this->end.line && this->start.column == this->end.column)
                return String::format("%d:%d", this->start.line, this->start.column);
            return String::format("%d:%d-%d:%d",
                this->start.line, this->start.column, this->end.line, this->end.column);
        }
        if (this->start.line == this->end.line && this->start.column == this->end.column)
            return String::format("%s:%d:%d", this->file.cstr(), this->start.line, this->start.column);
        return String::format("%s:%d:%d-%d:%d",
            this->file.cstr(),
            this->start.line, this->start.column,
            this->end.line, this->end.column);
    }

    SourceMap nodeSourceMap(const AstNode* node)
    {
        if (node == nullptr)
            return SourceMap{};
        return node->sourceMap;
    }

    void ElangDiagnostics::clear()
    {
        this->diagnostics.clear();
        this->errorCount = 0;
    }

    void ElangDiagnostics::push(ElangDiagnosticLevel level, const SourceMap& sourceMap, const String& message)
    {
        ElangDiagnostic d;
        d.level = level;
        d.sourceMap = sourceMap;
        d.message = message;
        this->diagnostics.push_back(d);
        if (level == ElangDiagnosticLevel::SEVERE)
            this->errorCount += 1;
    }

    void ElangDiagnostics::error(const SourceMap& sourceMap, const char* fmt, ...)
    {
        String message;
        _FormatVA(message, fmt);
        this->push(ElangDiagnosticLevel::SEVERE, sourceMap, message);
    }

    void ElangDiagnostics::errorAt(const AstNode* node, const char* fmt, ...)
    {
        String message;
        _FormatVA(message, fmt);
        this->push(ElangDiagnosticLevel::SEVERE, nodeSourceMap(node), message);
    }

    void ElangDiagnostics::warning(const SourceMap& sourceMap, const char* fmt, ...)
    {
        String message;
        _FormatVA(message, fmt);
        this->push(ElangDiagnosticLevel::WARNING, sourceMap, message);
    }

    void ElangDiagnostics::warningAt(const AstNode* node, const char* fmt, ...)
    {
        String message;
        _FormatVA(message, fmt);
        this->push(ElangDiagnosticLevel::WARNING, nodeSourceMap(node), message);
    }

    void ElangDiagnostics::info(const SourceMap& sourceMap, const char* fmt, ...)
    {
        String message;
        _FormatVA(message, fmt);
        this->push(ElangDiagnosticLevel::INFO, sourceMap, message);
    }

    void ElangDiagnostics::infoAt(const AstNode* node, const char* fmt, ...)
    {
        String message;
        _FormatVA(message, fmt);
        this->push(ElangDiagnosticLevel::INFO, nodeSourceMap(node), message);
    }

    String ElangDiagnostics::dump() const
    {
        String result;
        for (const auto& d : this->diagnostics)
        {
            const char* tag = "info";
            switch (d.level)
            {
                case ElangDiagnosticLevel::SEVERE: tag = "error"; break;
                case ElangDiagnosticLevel::WARNING: tag = "warning"; break;
                case ElangDiagnosticLevel::INFO: tag = "info"; break;
            }
            String loc = d.sourceMap.location();
            if (loc.isEmpty())
                result += String::format("[%s] %s\n", tag, d.message.cstr());
            else
                result += String::format("[%s] %s: %s\n", tag, loc.cstr(), d.message.cstr());
        }
        return result;
    }
}