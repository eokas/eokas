#include "./CppBackend.h"
#include "../sema/SemaSatisfaction.h"
#include "../sema/SemaExpr.h"
#include "../sema/SemaSymbol.h"

namespace eokas
{
    static SemaType* memberParam(SemaExprObjectRef* callee, size_t index)
    {
        if (callee == nullptr || callee->type == nullptr || !callee->type->isFunc())
            return nullptr;
        auto* ft = static_cast<SemaTypeFunc*>(callee->type);
        if (index >= ft->params.size())
            return nullptr;
        return ft->params[index];
    }

    static bool schemaHasTransitiveBase(SemaTypeSchema* child, SemaTypeSchema* base)
    {
        if (child == nullptr || base == nullptr)
            return false;
        for (auto* b : child->bases)
        {
            if (b == nullptr)
                continue;
            if (SemaTypeRegistry::equals(b, base) || schemaHasTransitiveBase(b, base))
                return true;
        }
        return false;
    }

    // C++ cannot inherit the same interface twice. If Countable already follows
    // Ping, `class Dual : Ping + Countable` emits only Countable.
    static std::vector<SemaTypeSchema*> cppDirectSchemaBases(const std::vector<SemaTypeSchema*>& schemas)
    {
        std::vector<SemaTypeSchema*> out;
        for (size_t i = 0; i < schemas.size(); i++)
        {
            SemaTypeSchema* s = schemas[i];
            if (s == nullptr)
                continue;
            bool implied = false;
            for (size_t j = 0; j < schemas.size(); j++)
            {
                if (i == j || schemas[j] == nullptr)
                    continue;
                if (schemaHasTransitiveBase(schemas[j], s))
                {
                    implied = true;
                    break;
                }
            }
            if (!implied)
                out.push_back(s);
        }
        return out;
    }

    /*
    ============================================================================
    ==== output helpers
    ============================================================================
    */
    String CppBackend::indent() const
    {
        return String(' ', (size_t) mIndent * 4);
    }

    void CppBackend::line(const String& s)
    {
        if (s.isEmpty())
        {
            mOut << "\n";
            return;
        }
        mOut << this->indent().cstr() << s.cstr() << "\n";
    }

    void CppBackend::raw(const String& s)
    {
        mOut << s.cstr();
    }

    /*
    ============================================================================
    ==== entry
    ============================================================================
    */
    void CppBackend::emitPreamble()
    {
        this->line("// Target standard: C++20 (sema-driven backend)");
        this->line("#include <cstdint>");
        this->line("#include <string>");
        this->line("#include <vector>");
        this->line("#include <functional>");
        this->line("#include <utility>");
        this->line("#include <memory>");
        this->line("#include <iostream>");
        this->line("#include <cstdio>");
        this->line("#include <cstring>");
        this->line("#include <stdexcept>");
        this->line("#include <new>");
        this->line("#include <cstddef>");
        this->line("#include <cmath>");
        this->line("");
    }

    void CppBackend::emitRuntimeBegin()
    {
        this->line("namespace eokas_rt {");
        this->line("");
        mIndent++;
        this->emitRuntimeHelpers();
    }

    void CppBackend::emitRuntimeHelpers()
    {
        this->line("struct eokas_char {");
        this->line("    std::uint32_t v;");
        this->line("    eokas_char() : v(0) {}");
        this->line("    eokas_char(std::uint32_t x) : v(x) {}");
        this->line("};");
        this->line("inline bool operator==(eokas_char a, eokas_char b) { return a.v == b.v; }");
        this->line("inline bool operator!=(eokas_char a, eokas_char b) { return a.v != b.v; }");
        this->line("inline std::uint32_t eokas_char_utf8_key(std::uint32_t c) {");
        this->line("    return (c << 24)");
        this->line("        | ((c << 8) & 0x00FF0000u)");
        this->line("        | ((c >> 8) & 0x0000FF00u)");
        this->line("        | (c >> 24);");
        this->line("}");
        this->line("inline int eokas_char_compare(std::uint32_t a, std::uint32_t b) {");
        this->line("    std::uint32_t ka = eokas_char_utf8_key(a);");
        this->line("    std::uint32_t kb = eokas_char_utf8_key(b);");
        this->line("    if (ka < kb) return -1;");
        this->line("    if (ka > kb) return 1;");
        this->line("    return 0;");
        this->line("}");
        this->line("inline int eokas_float_compare(double a, double b) {");
        this->line("    bool na = std::isnan(a);");
        this->line("    bool nb = std::isnan(b);");
        this->line("    if (na && nb) return 0;");
        this->line("    if (na) return 1;");
        this->line("    if (nb) return -1;");
        this->line("    if (a < b) return -1;");
        this->line("    if (a > b) return 1;");
        this->line("    return 0;");
        this->line("}");
        this->line("inline bool eokas_val_equals(bool a, bool b) { return a == b; }");
        this->line("inline std::int32_t eokas_val_compare(bool a, bool b) { return a == b ? 0 : (a ? 1 : -1); }");
        this->line("inline bool eokas_val_equals(std::int8_t a, std::int8_t b) { return a == b; }");
        this->line("inline bool eokas_val_equals(std::int16_t a, std::int16_t b) { return a == b; }");
        this->line("inline bool eokas_val_equals(std::int32_t a, std::int32_t b) { return a == b; }");
        this->line("inline bool eokas_val_equals(std::int64_t a, std::int64_t b) { return a == b; }");
        this->line("inline bool eokas_val_equals(std::uint8_t a, std::uint8_t b) { return a == b; }");
        this->line("inline bool eokas_val_equals(std::uint16_t a, std::uint16_t b) { return a == b; }");
        this->line("inline bool eokas_val_equals(std::uint32_t a, std::uint32_t b) { return a == b; }");
        this->line("inline bool eokas_val_equals(std::uint64_t a, std::uint64_t b) { return a == b; }");
        this->line("inline std::int32_t eokas_val_compare(std::int8_t a, std::int8_t b) { return a < b ? -1 : (a > b ? 1 : 0); }");
        this->line("inline std::int32_t eokas_val_compare(std::int16_t a, std::int16_t b) { return a < b ? -1 : (a > b ? 1 : 0); }");
        this->line("inline std::int32_t eokas_val_compare(std::int32_t a, std::int32_t b) { return a < b ? -1 : (a > b ? 1 : 0); }");
        this->line("inline std::int32_t eokas_val_compare(std::int64_t a, std::int64_t b) { return a < b ? -1 : (a > b ? 1 : 0); }");
        this->line("inline std::int32_t eokas_val_compare(std::uint8_t a, std::uint8_t b) { return a < b ? -1 : (a > b ? 1 : 0); }");
        this->line("inline std::int32_t eokas_val_compare(std::uint16_t a, std::uint16_t b) { return a < b ? -1 : (a > b ? 1 : 0); }");
        this->line("inline std::int32_t eokas_val_compare(std::uint32_t a, std::uint32_t b) { return a < b ? -1 : (a > b ? 1 : 0); }");
        this->line("inline bool eokas_val_equals(eokas_char a, eokas_char b) { return a.v == b.v; }");
        this->line("inline std::int32_t eokas_val_compare(eokas_char a, eokas_char b) { return eokas_char_compare(a.v, b.v); }");
        this->line("inline std::int32_t eokas_val_compare(std::uint64_t a, std::uint64_t b) { return a < b ? -1 : (a > b ? 1 : 0); }");
        this->line("inline std::int32_t eokas_val_compare(float a, float b) { return eokas_float_compare(a, b); }");
        this->line("inline std::int32_t eokas_val_compare(double a, double b) { return eokas_float_compare(a, b); }");
        this->line("inline bool eokas_val_equals(const std::string& a, const std::string& b) { return a == b; }");
        this->line("inline std::int32_t eokas_val_compare(const std::string& a, const std::string& b) {");
        this->line("    return static_cast<std::int32_t>(a.compare(b));");
        this->line("}");
        this->line("template<typename T>");
        this->line("inline bool eokas_val_equals(const T& a, const T& b) { T x = a; return x.equals(b); }");
        this->line("template<typename T>");
        this->line("inline std::int32_t eokas_val_compare(const T& a, const T& b) { T x = a; return x.compare(b); }");
        this->line("inline bool eokas_char_is_in_range(std::uint32_t c, std::uint32_t lo, std::uint32_t hi) {");
        this->line("    return eokas_char_compare(c, lo) >= 0 && eokas_char_compare(c, hi) <= 0;");
        this->line("}");
        this->line("inline bool eokas_char_is_ascii(std::uint32_t c) { return c <= 0x7Fu; }");
        this->line("inline bool eokas_char_is_control(std::uint32_t c) {");
        this->line("    return (c >= 0x01u && c <= 0x1Fu) || c == 0x7Fu;");
        this->line("}");
        this->line("inline bool eokas_char_is_space(std::uint32_t c) { return c == 0x20u; }");
        this->line("inline bool eokas_char_is_number(std::uint32_t c) { return eokas_char_is_in_range(c, '0', '9'); }");
        this->line("inline bool eokas_char_is_upper(std::uint32_t c) { return eokas_char_is_in_range(c, 'A', 'Z'); }");
        this->line("inline bool eokas_char_is_lower(std::uint32_t c) { return eokas_char_is_in_range(c, 'a', 'z'); }");
        this->line("inline bool eokas_char_is_punct(std::uint32_t c) {");
        this->line("    return eokas_char_is_in_range(c, 0x21u, 0x2Fu) || eokas_char_is_in_range(c, 0x3Au, 0x40u)");
        this->line("        || eokas_char_is_in_range(c, 0x5Bu, 0x60u) || eokas_char_is_in_range(c, 0x7Bu, 0x7Eu);");
        this->line("}");
        this->line("inline bool eokas_char_is_alpha(std::uint32_t c) { return eokas_char_is_upper(c) || eokas_char_is_lower(c); }");
        this->line("inline bool eokas_char_is_hex(std::uint32_t c) {");
        this->line("    return eokas_char_is_number(c) || eokas_char_is_in_range(c, 'A', 'F') || eokas_char_is_in_range(c, 'a', 'f');");
        this->line("}");
        this->line("inline bool eokas_char_is_alpha_number(std::uint32_t c) { return eokas_char_is_alpha(c) || eokas_char_is_number(c); }");
        this->line("inline bool eokas_char_is_alpha_(std::uint32_t c) { return eokas_char_is_alpha(c) || c == '_'; }");
        this->line("inline bool eokas_char_is_alpha_number_(std::uint32_t c) { return eokas_char_is_alpha_number(c) || c == '_'; }");
        this->line("inline std::size_t eokas_utf8_lead_length(unsigned char lead) {");
        this->line("    if (lead <= 0x7F) return 1;");
        this->line("    if (lead >= 0xC2 && lead <= 0xDF) return 2;");
        this->line("    if (lead >= 0xE0 && lead <= 0xEF) return 3;");
        this->line("    if (lead >= 0xF0 && lead <= 0xF4) return 4;");
        this->line("    return 1;");
        this->line("}");
        this->line("inline std::string eokas_char_to_string(std::uint32_t c) {");
        this->line("    unsigned char b[4] = {");
        this->line("        static_cast<unsigned char>(c & 0xFFu),");
        this->line("        static_cast<unsigned char>((c >> 8) & 0xFFu),");
        this->line("        static_cast<unsigned char>((c >> 16) & 0xFFu),");
        this->line("        static_cast<unsigned char>((c >> 24) & 0xFFu)");
        this->line("    };");
        this->line("    std::size_t n = (c <= 0xFFu) ? 1 : eokas_utf8_lead_length(b[0]);");
        this->line("    return std::string(reinterpret_cast<char*>(b), n);");
        this->line("}");
        this->line("");
        this->line("inline std::string eokas_string_replace(std::string s, const std::string& from, const std::string& to) {");
        this->line("    if (from.empty())");
        this->line("        return s;");
        this->line("    std::size_t pos = 0;");
        this->line("    while ((pos = s.find(from, pos)) != std::string::npos) {");
        this->line("        s.replace(pos, from.size(), to);");
        this->line("        pos += to.size();");
        this->line("    }");
        this->line("    return s;");
        this->line("}");
        this->line("");
        this->line("inline std::string eokas_format_i64(std::int64_t n, std::int32_t width) {");
        this->line("    char buf[64];");
        this->line("    if (width <= 1)");
        this->line("        std::snprintf(buf, sizeof(buf), \"%lld\", static_cast<long long>(n));");
        this->line("    else");
        this->line("        std::snprintf(buf, sizeof(buf), \"%0*lld\", static_cast<int>(width), static_cast<long long>(n));");
        this->line("    return std::string(buf);");
        this->line("}");
        this->line("");
        this->line("inline std::string eokas_string_from_cstr(const char* p) {");
        this->line("    return p ? std::string(p) : std::string();");
        this->line("}");
        this->line("");
        this->line("inline std::uint32_t eokas_string_at(const std::string& s, std::uint64_t i) {");
        this->line("    if (i >= s.size())");
        this->line("        throw std::out_of_range(\"String.at index out of range\");");
        this->line("    return static_cast<unsigned char>(s[static_cast<std::size_t>(i)]);");
        this->line("}");
        this->line("");
        this->line("inline std::string eokas_string_slice(const std::string& s, std::uint64_t start, std::uint64_t n) {");
        this->line("    if (start > s.size())");
        this->line("        throw std::out_of_range(\"String.slice arguments out of range\");");
        this->line("    std::size_t st = static_cast<std::size_t>(start);");
        this->line("    std::size_t cnt = static_cast<std::size_t>(n);");
        this->line("    if (st + cnt > s.size())");
        this->line("        cnt = s.size() - st;");
        this->line("    return s.substr(st, cnt);");
        this->line("}");
        this->line("");
        this->line("inline bool eokas_string_starts_with(const std::string& s, const std::string& prefix) {");
        this->line("    return s.size() >= prefix.size() && s.compare(0, prefix.size(), prefix) == 0;");
        this->line("}");
        this->line("");
        this->line("inline float eokas_bits_to_f32(std::uint32_t u) {");
        this->line("    float f = 0.0f;");
        this->line("    std::memcpy(&f, &u, sizeof(f));");
        this->line("    return f;");
        this->line("}");
        this->line("");
        this->line("inline std::uint32_t eokas_f32_to_bits(float f) {");
        this->line("    std::uint32_t u = 0;");
        this->line("    std::memcpy(&u, &f, sizeof(u));");
        this->line("    return u;");
        this->line("}");
        this->line("");
        this->line("inline double eokas_bits_to_f64(std::uint64_t u) {");
        this->line("    double f = 0.0;");
        this->line("    std::memcpy(&f, &u, sizeof(f));");
        this->line("    return f;");
        this->line("}");
        this->line("");
        this->line("inline std::uint64_t eokas_f64_to_bits(double f) {");
        this->line("    std::uint64_t u = 0;");
        this->line("    std::memcpy(&u, &f, sizeof(u));");
        this->line("    return u;");
        this->line("}");
        this->line("");
        this->line("template<typename T>");
        this->line("struct eokas_region {");
        this->line("    struct Elem { T value{}; std::uint64_t id = 0; };");
        this->line("    Elem* data = nullptr;");
        this->line("    std::size_t count = 0;");
        this->line("    std::uint64_t next_id = 1;");
        this->line("    bool alive = true;");
        this->line("    std::uint32_t observers = 0;");
        this->line("    void make(std::size_t n) {");
        this->line("        count = n;");
        this->line("        if (n == 0) {");
        this->line("            data = nullptr;");
        this->line("            alive = true;");
        this->line("            return;");
        this->line("        }");
        this->line("        data = new Elem[n];");
        this->line("        for (std::size_t i = 0; i < n; ++i)");
        this->line("            data[i].id = next_id++;");
        this->line("        alive = true;");
        this->line("    }");
        this->line("    void drop() {");
        this->line("        delete[] data;");
        this->line("        data = nullptr;");
        this->line("        count = 0;");
        this->line("        alive = false;");
        this->line("    }");
        this->line("    void retain() { ++observers; }");
        this->line("    void release() {");
        this->line("        if (observers > 0) --observers;");
        this->line("        if (observers == 0 && !alive) delete this;");
        this->line("    }");
        this->line("};");
        this->line("");
        this->line("template<typename T>");
        this->line("struct eokas_ref {");
        this->line("    enum Kind { NONE, RAW, REGION, ELEM };");
        this->line("    Kind kind = NONE;");
        this->line("    T* raw = nullptr;");
        this->line("    eokas_region<T>* region = nullptr;");
        this->line("    std::uint64_t id = 0;");
        this->line("    eokas_ref() = default;");
        this->line("    eokas_ref(const eokas_ref& o)");
        this->line("        : kind(o.kind), raw(o.raw), region(o.region), id(o.id) {");
        this->line("        if (region != nullptr) region->retain();");
        this->line("    }");
        this->line("    eokas_ref(eokas_ref&& o) noexcept");
        this->line("        : kind(o.kind), raw(o.raw), region(o.region), id(o.id) {");
        this->line("        o.kind = NONE;");
        this->line("        o.raw = nullptr;");
        this->line("        o.region = nullptr;");
        this->line("        o.id = 0;");
        this->line("    }");
        this->line("    eokas_ref& operator=(const eokas_ref& o) {");
        this->line("        if (this == &o) return *this;");
        this->line("        if (region != nullptr) region->release();");
        this->line("        kind = o.kind;");
        this->line("        raw = o.raw;");
        this->line("        region = o.region;");
        this->line("        id = o.id;");
        this->line("        if (region != nullptr) region->retain();");
        this->line("        return *this;");
        this->line("    }");
        this->line("    eokas_ref& operator=(eokas_ref&& o) noexcept {");
        this->line("        if (this == &o) return *this;");
        this->line("        if (region != nullptr) region->release();");
        this->line("        kind = o.kind;");
        this->line("        raw = o.raw;");
        this->line("        region = o.region;");
        this->line("        id = o.id;");
        this->line("        o.kind = NONE;");
        this->line("        o.raw = nullptr;");
        this->line("        o.region = nullptr;");
        this->line("        o.id = 0;");
        this->line("        return *this;");
        this->line("    }");
        this->line("    ~eokas_ref() {");
        this->line("        if (region != nullptr) region->release();");
        this->line("    }");
        this->line("    static eokas_ref from_c(T* p) {");
        this->line("        eokas_ref r;");
        this->line("        if (p != nullptr) { r.kind = RAW; r.raw = p; }");
        this->line("        return r;");
        this->line("    }");
        this->line("    static eokas_ref from_place(T* p) { return from_c(p); }");
        this->line("    typename eokas_region<T>::Elem* find() const {");
        this->line("        if (region == nullptr || !region->alive) return nullptr;");
        this->line("        if (region->data == nullptr) return nullptr;");
        this->line("        for (std::size_t i = 0; i < region->count; ++i) {");
        this->line("            if (region->data[i].id == id) return &region->data[i];");
        this->line("        }");
        this->line("        return nullptr;");
        this->line("    }");
        this->line("    bool valid() const {");
        this->line("        if (kind == RAW) return raw != nullptr;");
        this->line("        if (kind == REGION) return region != nullptr && region->alive;");
        this->line("        if (kind == ELEM) return find() != nullptr;");
        this->line("        return false;");
        this->line("    }");
        this->line("    T* ptr() {");
        this->line("        if (kind == RAW) {");
        this->line("            if (raw == nullptr) throw std::runtime_error(\"Ref access on invalid reference\");");
        this->line("            return raw;");
        this->line("        }");
        this->line("        if (kind == REGION) {");
        this->line("            if (!valid()) throw std::runtime_error(\"Ref access on invalid reference\");");
        this->line("            if (region->count == 0 || region->data == nullptr)");
        this->line("                throw std::runtime_error(\"Ref access on empty region\");");
        this->line("            return &region->data[0].value;");
        this->line("        }");
        this->line("        if (kind == ELEM) {");
        this->line("            auto* s = find();");
        this->line("            if (s == nullptr) throw std::runtime_error(\"Ref access on invalid reference\");");
        this->line("            return &s->value;");
        this->line("        }");
        this->line("        throw std::runtime_error(\"Ref access on invalid reference\");");
        this->line("    }");
        this->line("    T get() const { return *const_cast<eokas_ref*>(this)->ptr(); }");
        this->line("    void set(const T& v) const { *const_cast<eokas_ref*>(this)->ptr() = v; }");
        this->line("    void reset() {");
        this->line("        if (region != nullptr) region->release();");
        this->line("        kind = NONE;");
        this->line("        raw = nullptr;");
        this->line("        region = nullptr;");
        this->line("        id = 0;");
        this->line("    }");
        this->line("    std::uint64_t count() const {");
        this->line("        if (!valid()) throw std::runtime_error(\"Ref.count on invalid reference\");");
        this->line("        if (kind == REGION) return static_cast<std::uint64_t>(region->count);");
        this->line("        return 1;");
        this->line("    }");
        this->line("    eokas_ref at(std::uint64_t index) const {");
        this->line("        if (!valid()) throw std::runtime_error(\"Ref.at on invalid reference\");");
        this->line("        if (kind == REGION) {");
        this->line("            if (index >= region->count)");
        this->line("                throw std::out_of_range(\"Ref.at index out of range\");");
        this->line("            eokas_ref r; r.kind = ELEM; r.region = region;");
        this->line("            r.region->retain();");
        this->line("            r.id = region->data[static_cast<std::size_t>(index)].id;");
        this->line("            return r;");
        this->line("        }");
        this->line("        if (index != 0) throw std::out_of_range(\"Ref.at index out of range\");");
        this->line("        return *this;");
        this->line("    }");
        this->line("};");
        this->line("");
        this->line("template<typename T>");
        this->line("inline eokas_ref<T> eokas_ref_make(std::uint64_t count) {");
        this->line("    auto* region = new eokas_region<T>();");
        this->line("    try {");
        this->line("        region->make(static_cast<std::size_t>(count));");
        this->line("    } catch (...) {");
        this->line("        delete region;");
        this->line("        throw;");
        this->line("    }");
        this->line("    eokas_ref<T> r;");
        this->line("    r.kind = eokas_ref<T>::REGION;");
        this->line("    r.region = region;");
        this->line("    r.region->retain();");
        this->line("    return r;");
        this->line("}");
        this->line("template<typename T>");
        this->line("inline void eokas_ref_drop(eokas_ref<T> r) {");
        this->line("    if (!r.valid()) throw std::runtime_error(\"drop on invalid Ref\");");
        this->line("    if (r.kind != eokas_ref<T>::REGION)");
        this->line("        throw std::runtime_error(\"drop requires a make-origin Ref\");");
        this->line("    r.region->drop();");
        this->line("}");
        this->line("");
    }

    void CppBackend::emitRuntimeEnd()
    {
        mIndent--;
        this->line("} // namespace eokas_rt");
        this->line("");
    }

    void CppBackend::emitHostMain()
    {
        this->line("int main(int argc, char** argv) {");
        mIndent++;
        this->line("eokas_rt::eokas_ref<std::string> args = eokas_rt::eokas_ref_make<std::string>(static_cast<std::uint64_t>(argc > 1 ? argc - 1 : 0));");
        this->line("for (int i = 1; i < argc; ++i)");
        this->line("    args.at(static_cast<std::uint64_t>(i - 1)).set(std::string(argv[i]));");
        this->line("const int rc = static_cast<int>(eokas_rt::eokas_entry(args));");
        this->line("eokas_rt::eokas_ref_drop(args);");
        this->line("return rc;");
        mIndent--;
        this->line("}");
        this->line("");
    }

    bool CppBackend::emitCPrototype(SemaFunc* func)
    {
        if (func == nullptr)
            return true;

        String ret = this->genCType(func->ret, func->retCxxOrigin);
        String params;
        for (size_t i = 0; i < func->params.size(); i++)
        {
            if (i > 0)
                params += ", ";
            params += this->genCType(func->params[i].type, func->params[i].cxxOrigin);
            params += " ";
            params += func->params[i].name;
        }
        if (func->type != nullptr && func->type->varg)
        {
            if (!params.isEmpty())
                params += ", ";
            params += "...";
        }
        String proto = String::format("%s %s(%s);", ret.cstr(), func->name.cstr(), params.cstr());
        if (func->externC)
            proto = String("extern \"C\" ") + proto;
        this->line(proto);
        return true;
    }

    bool CppBackend::emitCPrototypes(const std::vector<SemaModule*>& modules)
    {
        bool any = false;
        std::map<String, bool> opaqueFwd;
        for (SemaModule* module : modules)
        {
            if (module == nullptr || !module->isC)
                continue;
            for (const auto& kv : module->exportedTypes)
            {
                if (kv.second == nullptr || kv.second->type == nullptr)
                    continue;
                if (kv.second->type->getKind() != SemaTypeKind::CLASS
                    && kv.second->type->getKind() != SemaTypeKind::STRUCT)
                    continue;
                if (kv.second->type->getKind() == SemaTypeKind::CLASS)
                {
                    auto* st = static_cast<SemaTypeClass*>(kv.second->type);
                    if (!st->fields.empty() || !st->methods.empty())
                        continue;
                }
                else
                {
                    auto* st = static_cast<SemaTypeStruct*>(kv.second->type);
                    if (!st->fields.empty())
                        continue;
                }
                opaqueFwd[kv.second->type->getName()] = true;
            }
        }
        if (!opaqueFwd.empty())
        {
            for (const auto& kv : opaqueFwd)
            {
                this->line(String::format(
                    "struct %s { unsigned char _eokas_opaque; };",
                    kv.first.cstr()));
            }
            this->line("");
        }
        for (SemaModule* module : modules)
        {
            if (module == nullptr || !module->isC)
                continue;
            if (!any)
                any = true;
            this->line(String::format("// C++ module: %s", module->getName().cstr()));
            for (SemaDecl* decl : module->toplevels())
            {
                if (decl == nullptr || decl->kind != SemaDeclKind::FUNC)
                    continue;
                if (!this->emitCPrototype(decl->func))
                    return false;
            }
        }
        if (any)
            this->line("");
        return true;
    }

    bool CppBackend::emitModule(SemaModule* module)
    {
        if (module == nullptr)
        {
            mError = "module is null.";
            return false;
        }
        if (module->isC)
            return true;

        mModule = module;
        this->line(String::format("// Generated from eokas module: %s", module->getName().cstr()));
        for (SemaDecl* decl : module->toplevels())
        {
            if (!this->genDecl(decl))
                return false;
        }
        this->line("");
        return true;
    }

    String CppBackend::generate(SemaModule* module)
    {
        mOut.str("");
        mOut.clear();
        mIndent = 0;
        mError.clear();
        mHasEntry = false;

        if (module == nullptr)
        {
            mError = "module is null.";
            return "";
        }

        this->emitPreamble();
        this->emitRuntimeBegin();
        if (!this->emitModule(module))
            return "";
        this->emitRuntimeEnd();
        if (mHasEntry)
            this->emitHostMain();
        return String(mOut.str());
    }

    String CppBackend::generateProgram(const std::vector<SemaModule*>& modules)
    {
        mOut.str("");
        mOut.clear();
        mIndent = 0;
        mError.clear();
        mHasEntry = false;

        if (modules.empty())
        {
            mError = "no modules to generate.";
            return "";
        }

        this->emitPreamble();
        if (!this->emitCPrototypes(modules))
            return "";
        this->emitRuntimeBegin();
        for (SemaModule* module : modules)
        {
            if (!this->emitModule(module))
                return "";
        }
        this->emitRuntimeEnd();
        if (mHasEntry)
            this->emitHostMain();
        return String(mOut.str());
    }

    /*
    ============================================================================
    ==== declarations
    ============================================================================
    */
    bool CppBackend::genDecl(SemaDecl* decl)
    {
        if (decl == nullptr)
            return true;

        switch (decl->kind)
        {
            case SemaDeclKind::STRUCT:
                return this->genStruct(static_cast<SemaTypeStruct*>(decl->type));
            case SemaDeclKind::CLASS:
                return this->genClass(static_cast<SemaTypeClass*>(decl->type));
            case SemaDeclKind::ENUM:
                return this->genEnum(static_cast<SemaTypeEnum*>(decl->type));
            case SemaDeclKind::SCHEMA:
                return this->genSchema(static_cast<SemaTypeSchema*>(decl->type));
            case SemaDeclKind::META:
                return this->genMeta(decl->meta);
            case SemaDeclKind::FUNC:
                return this->genFunc(decl->func);
            case SemaDeclKind::SYMBOL:
                return this->genGlobal(decl->symbol);
            default:
                return true;
        }
    }

    bool CppBackend::genStruct(SemaTypeStruct* type)
    {
        if (type == nullptr)
            return false;

        if (!type->typeParams.empty())
        {
            String tps;
            for (size_t i = 0; i < type->typeParams.size(); i++)
            {
                if (i > 0) tps += ", ";
                tps += "typename ";
                tps += type->typeParams[i];
            }
            this->line(String::format("template<%s>", tps.cstr()));
        }

        String head = String::format("struct %s {", type->getName().cstr());
        this->line(head);
        mIndent++;

        for (auto& f : type->fields)
        {
            String decl;
            if (f.isConst)
                decl += "const ";
            decl += this->genType(f.type);
            decl += " ";
            decl += f.name;
            if (f.value != nullptr)
            {
                decl += " = ";
                decl += this->coerceExpr(f.value, f.type);
            }
            decl += ";";
            this->line(decl);
        }

        this->line(String::format("%s() = default;", type->getName().cstr()));
        if (!type->fields.empty())
        {
            String ctorParams;
            String ctorInits;
            for (size_t i = 0; i < type->fields.size(); i++)
            {
                if (i > 0)
                {
                    ctorParams += ", ";
                    ctorInits += ", ";
                }
                ctorParams += this->genType(type->fields[i].type);
                ctorParams += " ";
                ctorParams += type->fields[i].name;
                ctorParams += "_";
                ctorInits += type->fields[i].name;
                ctorInits += "(";
                ctorInits += type->fields[i].name;
                ctorInits += "_)";
            }
            this->line(String::format("%s(%s) : %s {}", type->getName().cstr(), ctorParams.cstr(), ctorInits.cstr()));
        }

        mIndent--;
        this->line("};");
        this->line("");
        return true;
    }

    bool CppBackend::genClass(SemaTypeClass* type)
    {
        if (type == nullptr)
            return false;

        if (!type->typeParams.empty())
        {
            String tps;
            for (size_t i = 0; i < type->typeParams.size(); i++)
            {
                if (i > 0) tps += ", ";
                tps += "typename ";
                tps += type->typeParams[i];
            }
            this->line(String::format("template<%s>", tps.cstr()));
        }

        String head = String::format("struct %s", type->getName().cstr());
        std::vector<SemaTypeSchema*> bases = cppDirectSchemaBases(type->schemas);
        if (!bases.empty())
        {
            head += " : ";
            for (size_t i = 0; i < bases.size(); i++)
            {
                if (i > 0) head += ", ";
                head += "public ";
                head += this->genSchemaIfaceName(bases[i]);
            }
        }
        head += " {";
        this->line(head);
        mIndent++;

        for (auto& f : type->fields)
        {
            String decl;
            if (f.isConst)
                decl += "const ";
            decl += this->genType(f.type);
            decl += " ";
            decl += f.name;
            if (f.value != nullptr)
            {
                decl += " = ";
                decl += this->coerceExpr(f.value, f.type);
            }
            decl += ";";
            this->line(decl);
        }

        this->line(String::format("%s() = default;", type->getName().cstr()));
        if (!type->fields.empty())
        {
            String ctorParams;
            String ctorInits;
            for (size_t i = 0; i < type->fields.size(); i++)
            {
                if (i > 0)
                {
                    ctorParams += ", ";
                    ctorInits += ", ";
                }
                ctorParams += this->genType(type->fields[i].type);
                ctorParams += " ";
                ctorParams += type->fields[i].name;
                ctorParams += "_";
                ctorInits += type->fields[i].name;
                ctorInits += "(";
                ctorInits += type->fields[i].name;
                ctorInits += "_)";
            }
            this->line(String::format("%s(%s) : %s {}", type->getName().cstr(), ctorParams.cstr(), ctorInits.cstr()));
        }

        for (auto* method : type->methods)
        {
            if (method == nullptr)
                continue;
            bool isOverride = false;
            for (auto* sc : type->schemas)
            {
                if (SemaSatisfaction::findEffective(sc, method->name) != nullptr)
                {
                    isOverride = true;
                    break;
                }
            }
            if (!method->typeParams.empty())
            {
                String tps;
                for (size_t i = 0; i < method->typeParams.size(); i++)
                {
                    if (i > 0) tps += ", ";
                    tps += "typename ";
                    tps += method->typeParams[i];
                }
                this->line(String::format("template<%s>", tps.cstr()));
            }
            this->line(this->genFuncSignature(method->name, method, true, isOverride));
            this->genFuncBody(method);
        }

        mIndent--;
        this->line("};");
        this->line("");
        return true;
    }

    bool CppBackend::genEnum(SemaTypeEnum* type)
    {
        if (type == nullptr)
            return false;

        this->line(String::format("enum class %s {", type->getName().cstr()));
        mIndent++;
        for (auto& m : type->members)
        {
            this->line(String::format("%s = %d,", m.first.cstr(), (int) m.second));
        }
        mIndent--;
        this->line("};");
        this->line("");
        return true;
    }

    bool CppBackend::genSchema(SemaTypeSchema* type)
    {
        if (type == nullptr)
            return false;

        this->line(String::format("// schema %s (契约); value type is std::shared_ptr<%s>",
            type->getName().cstr(), type->getName().cstr()));

        if (!type->typeParams.empty())
        {
            String tps;
            for (size_t i = 0; i < type->typeParams.size(); i++)
            {
                if (i > 0) tps += ", ";
                tps += "typename ";
                tps += type->typeParams[i];
            }
            this->line(String::format("template<%s>", tps.cstr()));
        }

        String head = String::format("struct %s", type->getName().cstr());
        std::vector<SemaTypeSchema*> bases = cppDirectSchemaBases(type->bases);
        if (!bases.empty())
        {
            head += " : ";
            for (size_t i = 0; i < bases.size(); i++)
            {
                if (i > 0) head += ", ";
                head += "public ";
                head += this->genSchemaIfaceName(bases[i]);
            }
        }
        head += " {";
        this->line(head);
        mIndent++;
        this->line(String::format("virtual ~%s() = default;", type->getName().cstr()));

        const auto& methods = !type->effective.empty() ? type->effective : type->methods;
        for (const auto& m : methods)
        {
            if (m.type == nullptr)
                continue;
            bool fromBase = false;
            for (auto* b : type->bases)
            {
                if (SemaSatisfaction::findEffective(b, m.name) != nullptr)
                {
                    fromBase = true;
                    break;
                }
            }
            if (fromBase)
                continue;

            String ret = this->genType(m.type->ret);
            String params;
            for (size_t i = 0; i < m.type->params.size(); i++)
            {
                if (i > 0) params += ", ";
                params += this->genType(m.type->params[i]);
                params += String::format(" a%d", (int) i);
            }
            this->line(String::format("virtual %s %s(%s) = 0;",
                ret.cstr(), cppIdent(m.name).cstr(), params.cstr()));
        }

        mIndent--;
        this->line("};");
        this->line("");
        return true;
    }

    bool CppBackend::genMeta(SemaMeta* meta)
    {
        if (meta == nullptr)
            return false;

        this->line(String::format("// meta %s", meta->name.cstr()));
        this->line(String::format("struct %s {", meta->name.cstr()));
        mIndent++;
        for (auto& f : meta->fields)
        {
            String decl = this->genType(f.type);
            decl += " ";
            decl += f.name;
            if (f.value != nullptr)
            {
                decl += " = ";
                decl += this->genExpr(f.value);
            }
            decl += ";";
            this->line(decl);
        }
        mIndent--;
        this->line("};");
        this->line("");
        return true;
    }

    bool CppBackend::genGlobal(SemaStmtSymbolDef* sym)
    {
        if (sym == nullptr)
            return false;

        String decl;
        if (!sym->mutability)
            decl += "const ";
        decl += this->genType(sym->type);
        decl += " ";
        decl += sym->name;
            if (sym->value != nullptr)
            {
                decl += " = ";
                decl += this->coerceExpr(sym->value, sym->type);
            }
        decl += ";";
        this->line(decl);
        this->line("");
        return true;
    }

    bool CppBackend::genFunc(SemaFunc* func)
    {
        if (func == nullptr)
            return false;
        if (func->isIntrinsic)
            return true;

        if (!func->typeParams.empty())
        {
            String tps;
            for (size_t i = 0; i < func->typeParams.size(); i++)
            {
                if (i > 0) tps += ", ";
                tps += "typename ";
                tps += func->typeParams[i];
            }
            this->line(String::format("template<%s>", tps.cstr()));
        }

        if (func->isMain)
        {
            mHasEntry = true;
            this->line("std::int32_t eokas_entry(eokas_ref<std::string> args) {");
            mIndent++;
            for (auto* stmt : func->body)
            {
                if (!this->genStmt(stmt))
                    return false;
            }
            this->line("return 0;");
            mIndent--;
            this->line("}");
            this->line("");
            return true;
        }

        this->line(this->genFuncSignature(func->name, func));
        if (!this->genFuncBody(func))
            return false;
        this->line("");
        return true;
    }

    /*
    ============================================================================
    ==== types
    ============================================================================
    */
    String CppBackend::genType(SemaType* type)
    {
        if (type == nullptr)
            return "void";

        switch (type->getKind())
        {
            case SemaTypeKind::PRIMITIVE:
            {
                auto p = static_cast<SemaTypePrimitive*>(type)->prim;
                switch (p)
                {
                    case SemaPrimitiveKind::PRIM_VOID: return "void";
                    case SemaPrimitiveKind::PRIM_BOOL: return "bool";
                    case SemaPrimitiveKind::PRIM_CHAR: return "eokas_char";
                    case SemaPrimitiveKind::PRIM_STRING: return "std::string";
                    case SemaPrimitiveKind::PRIM_I8: return "std::int8_t";
                    case SemaPrimitiveKind::PRIM_I16: return "std::int16_t";
                    case SemaPrimitiveKind::PRIM_I32: return "std::int32_t";
                    case SemaPrimitiveKind::PRIM_I64: return "std::int64_t";
                    case SemaPrimitiveKind::PRIM_U8: return "std::uint8_t";
                    case SemaPrimitiveKind::PRIM_U16: return "std::uint16_t";
                    case SemaPrimitiveKind::PRIM_U32: return "std::uint32_t";
                    case SemaPrimitiveKind::PRIM_U64: return "std::uint64_t";
                    case SemaPrimitiveKind::PRIM_F32: return "float";
                    case SemaPrimitiveKind::PRIM_F64: return "double";
                }
                return "void";
            }
            case SemaTypeKind::FUNC:
            {
                auto f = static_cast<SemaTypeFunc*>(type);
                String ret = this->genType(f->ret);
                String params;
                for (size_t i = 0; i < f->params.size(); i++)
                {
                    if (i > 0) params += ", ";
                    params += this->genType(f->params[i]);
                }
                return String::format("std::function<%s(%s)>", ret.cstr(), params.cstr());
            }
            case SemaTypeKind::REF:
            {
                auto h = static_cast<SemaTypeHandle*>(type);
                return String::format("eokas_ref<%s>", this->genType(h->element).cstr());
            }
            case SemaTypeKind::STRUCT:
            {
                auto s = static_cast<SemaTypeStruct*>(type);
                if (s->typeArgs.empty())
                    return s->getName();
                String r = s->getName();
                r += "<";
                for (size_t i = 0; i < s->typeArgs.size(); i++)
                {
                    if (i > 0) r += ", ";
                    r += this->genType(s->typeArgs[i]);
                }
                r += ">";
                return r;
            }
            case SemaTypeKind::CLASS:
            {
                auto s = static_cast<SemaTypeClass*>(type);
                if (s->typeArgs.empty())
                    return s->getName();
                String r = s->getName();
                r += "<";
                for (size_t i = 0; i < s->typeArgs.size(); i++)
                {
                    if (i > 0) r += ", ";
                    r += this->genType(s->typeArgs[i]);
                }
                r += ">";
                return r;
            }
            case SemaTypeKind::SCHEMA:
                return String::format("std::shared_ptr<%s>", this->genSchemaIfaceName(static_cast<SemaTypeSchema*>(type)).cstr());
            case SemaTypeKind::ENUM:
            case SemaTypeKind::GENERIC_PARAM:
                return type->getName();
            case SemaTypeKind::ERROR_TYPE:
                return "/*error*/ void";
            default:
                return "void";
        }
    }

    String CppBackend::genCType(SemaType* type, SemaCxxOrigin origin)
    {
        switch (origin)
        {
            case SemaCxxOrigin::CONST_CHAR_PTR: return "const char*";
            case SemaCxxOrigin::STD_STRING: return "std::string";
            case SemaCxxOrigin::CONST_STD_STRING: return "const std::string";
            case SemaCxxOrigin::CONST_STD_STRING_REF: return "const std::string&";
            case SemaCxxOrigin::C_PTR:
            case SemaCxxOrigin::C_CONST_PTR:
            {
                if (type != nullptr && type->isRef())
                {
                    auto* h = static_cast<SemaTypeHandle*>(type);
                    String inner = this->genType(h->element);
                    if (origin == SemaCxxOrigin::C_CONST_PTR)
                        return String("const ") + inner + "*";
                    return inner + "*";
                }
                return "void*";
            }
            case SemaCxxOrigin::VOID_PTR: return "void*";
            default:
                break;
        }
        if (type == nullptr)
            return "void";
        if (type->isString())
            return "const char*";
        return this->genType(type);
    }

    SemaFunc* CppBackend::nativeFuncOf(SemaExpr* callee)
    {
        if (callee == nullptr || callee->kind != SemaExprKind::SYMBOL_REF)
            return nullptr;
        auto* ref = static_cast<SemaExprSymbolRef*>(callee);
        if (ref->symbol == nullptr || !ref->symbol->nativeImport)
            return nullptr;
        return ref->symbol->func;
    }

    String CppBackend::marshalNativeCall(SemaFunc* native, const String& call)
    {
        if (native == nullptr)
            return call;
        switch (native->retCxxOrigin)
        {
            case SemaCxxOrigin::CONST_CHAR_PTR:
                return String::format("eokas_string_from_cstr(%s)", call.cstr());
            case SemaCxxOrigin::CONST_STD_STRING_REF:
                return String::format("std::string(%s)", call.cstr());
            case SemaCxxOrigin::C_PTR:
            case SemaCxxOrigin::C_CONST_PTR:
            case SemaCxxOrigin::VOID_PTR:
                if (native->ret != nullptr && native->ret->isRef())
                {
                    auto* h = static_cast<SemaTypeHandle*>(native->ret);
                    String inner = this->genType(h->element);
                    return String::format("eokas_ref<%s>::from_c(static_cast<%s*>(%s))",
                        inner.cstr(), inner.cstr(), call.cstr());
                }
                return call;
            default:
                return call;
        }
    }

    String CppBackend::marshalNativeArg(SemaExpr* arg, SemaType* expected, SemaCxxOrigin origin)
    {
        String a = this->coerceExpr(arg, expected);
        if (origin == SemaCxxOrigin::CONST_CHAR_PTR)
            return a + ".c_str()";
        if (origin == SemaCxxOrigin::C_PTR || origin == SemaCxxOrigin::C_CONST_PTR
            || origin == SemaCxxOrigin::VOID_PTR)
            return a + ".raw";
        return a;
    }

    SemaFunc* CppBackend::funcOf(SemaExpr* callee)
    {
        if (callee == nullptr || callee->kind != SemaExprKind::SYMBOL_REF)
            return nullptr;
        auto* ref = static_cast<SemaExprSymbolRef*>(callee);
        return ref->symbol != nullptr ? ref->symbol->func : nullptr;
    }

    String CppBackend::genSchemaIfaceName(SemaTypeSchema* type)
    {
        if (type == nullptr)
            return "void";
        if (type->typeArgs.empty())
            return type->getName();
        String r = type->getName();
        r += "<";
        for (size_t i = 0; i < type->typeArgs.size(); i++)
        {
            if (i > 0) r += ", ";
            r += this->genType(type->typeArgs[i]);
        }
        r += ">";
        return r;
    }

    String CppBackend::coerceExpr(SemaExpr* expr, SemaType* dest)
    {
        String e = this->genExpr(expr);
        if (expr == nullptr || dest == nullptr || expr->type == nullptr)
            return e;
        if (dest->isSchema() && expr->type->isClass())
        {
            auto* sc = static_cast<SemaTypeSchema*>(dest);
            String iface = this->genSchemaIfaceName(sc);
            String concrete = this->genType(expr->type);
            return String::format("std::static_pointer_cast<%s>(std::make_shared<%s>(%s))",
                iface.cstr(), concrete.cstr(), e.cstr());
        }
        if (SemaTypeRegistry::equals(expr->type, dest) || SemaTypeRegistry::couldCastTo(expr->type, dest))
            return e;
        if (dest->isRef() && expr->type != nullptr && !expr->type->isRef())
        {
            auto* h = static_cast<SemaTypeHandle*>(dest);
            if (h->element != nullptr && SemaTypeRegistry::equals(expr->type, h->element))
            {
                String inner = this->genType(h->element);
                return String::format("eokas_ref<%s>::from_place(const_cast<%s*>(&(%s)))",
                    inner.cstr(), inner.cstr(), e.cstr());
            }
        }
        const String& destName = dest->getName();
        bool toStar = destName == "I8" || destName == "I16" || destName == "I32" || destName == "I64"
            || destName == "U8" || destName == "U16" || destName == "U32" || destName == "U64"
            || destName == "F32" || destName == "F64" || destName == "Bool" || destName == "String";
        if (!toStar)
            return e;
        String method = String("to") + destName;
        if (expr->type->isClass())
            return String::format("(%s).%s()", e.cstr(), method.cstr());
        if (expr->type->isSchema())
            return String::format("(%s)->%s()", e.cstr(), method.cstr());
        return this->genBuiltinTo(expr->type, dest, e);
    }

    String CppBackend::genBuiltinTo(SemaType* source, SemaType* dest, const String& value)
    {
        if (source == nullptr || dest == nullptr || !dest->isPrimitive())
            return "";
        switch (static_cast<SemaTypePrimitive*>(dest)->prim)
        {
            case SemaPrimitiveKind::PRIM_I8: return source->toI8(value);
            case SemaPrimitiveKind::PRIM_I16: return source->toI16(value);
            case SemaPrimitiveKind::PRIM_I32: return source->toI32(value);
            case SemaPrimitiveKind::PRIM_I64: return source->toI64(value);
            case SemaPrimitiveKind::PRIM_U8: return source->toU8(value);
            case SemaPrimitiveKind::PRIM_U16: return source->toU16(value);
            case SemaPrimitiveKind::PRIM_U32: return source->toU32(value);
            case SemaPrimitiveKind::PRIM_U64: return source->toU64(value);
            case SemaPrimitiveKind::PRIM_F32: return source->toF32(value);
            case SemaPrimitiveKind::PRIM_F64: return source->toF64(value);
            case SemaPrimitiveKind::PRIM_BOOL: return source->toBool(value);
            case SemaPrimitiveKind::PRIM_STRING: return source->toString(value);
            default: return "";
        }
    }

    String CppBackend::genCoercedArg(SemaExpr* arg, SemaType* expected)
    {
        if (expected == nullptr)
            return this->genExpr(arg);
        return this->coerceExpr(arg, expected);
    }

    String CppBackend::genFuncSignature(const String& name, SemaFunc* func, bool isMethod, bool isOverride)
    {
        String ret = this->genType(func->ret);
        String params;
        for (size_t i = 0; i < func->params.size(); i++)
        {
            if (i > 0) params += ", ";
            params += this->genType(func->params[i].type);
            params += " ";
            params += func->params[i].name;
        }
        String ident = cppIdent(name);
        if (isMethod && isOverride)
            return String::format("%s %s(%s) override {", ret.cstr(), ident.cstr(), params.cstr());
        if (isMethod)
            return String::format("%s %s(%s) {", ret.cstr(), ident.cstr(), params.cstr());
        return String::format("%s %s(%s) {", ret.cstr(), ident.cstr(), params.cstr());
    }

    bool CppBackend::genFuncBody(SemaFunc* func)
    {
        mIndent++;
        for (auto* stmt : func->body)
        {
            if (!this->genStmt(stmt))
                return false;
        }
        mIndent--;
        this->line("}");
        return true;
    }

    /*
    ============================================================================
    ==== statements
    ============================================================================
    */
    bool CppBackend::genStmt(SemaStmt* stmt)
    {
        if (stmt == nullptr)
            return true;

        switch (stmt->kind)
        {
            case SemaStmtKind::BLOCK: return this->genBlock(static_cast<SemaStmtBlock*>(stmt));
            case SemaStmtKind::SYMBOL_DEF: return this->genSymbolDef(static_cast<SemaStmtSymbolDef*>(stmt));
            case SemaStmtKind::ASSIGN: return this->genAssign(static_cast<SemaStmtAssign*>(stmt));
            case SemaStmtKind::RETURN: return this->genReturn(static_cast<SemaStmtReturn*>(stmt));
            case SemaStmtKind::IF: return this->genIf(static_cast<SemaStmtIf*>(stmt));
            case SemaStmtKind::FOR: return this->genFor(static_cast<SemaStmtFor*>(stmt));
            case SemaStmtKind::WHILE: return this->genWhile(static_cast<SemaStmtWhile*>(stmt));
            case SemaStmtKind::SWITCH: return this->genSwitch(static_cast<SemaStmtSwitch*>(stmt));
            case SemaStmtKind::BREAK: this->line("break;"); return true;
            case SemaStmtKind::CONTINUE: this->line("continue;"); return true;
            case SemaStmtKind::INVOKE: return this->genInvoke(static_cast<SemaStmtInvoke*>(stmt));
            case SemaStmtKind::DROP: return this->genDrop(static_cast<SemaStmtDrop*>(stmt));
            default: return true;
        }
    }

    bool CppBackend::genBlock(SemaStmtBlock* stmt)
    {
        this->line("{");
        mIndent++;
        for (auto* s : stmt->stmts)
        {
            if (!this->genStmt(s))
                return false;
        }
        mIndent--;
        this->line("}");
        return true;
    }

    bool CppBackend::genSymbolDef(SemaStmtSymbolDef* stmt)
    {
        this->line(this->genStmtInline(stmt) + ";");
        return true;
    }

    bool CppBackend::genAssign(SemaStmtAssign* stmt)
    {
        this->line(this->genStmtInline(stmt) + ";");
        return true;
    }

    bool CppBackend::genReturn(SemaStmtReturn* stmt)
    {
        if (stmt->value != nullptr)
            this->line(String::format("return %s;", this->coerceExpr(stmt->value, stmt->expectedType).cstr()));
        else
            this->line("return;");
        return true;
    }

    bool CppBackend::genIf(SemaStmtIf* stmt)
    {
        this->line(String::format("if (%s)", this->genExpr(stmt->cond).cstr()));
        if (stmt->branchTrue != nullptr)
        {
            bool brace = stmt->branchTrue->kind == SemaStmtKind::BLOCK;
            if (!brace) mIndent++;
            if (!this->genStmt(stmt->branchTrue)) return false;
            if (!brace) mIndent--;
        }
        else
        {
            this->line("{}");
        }

        if (stmt->branchFalse != nullptr)
        {
            this->line("else");
            bool brace = stmt->branchFalse->kind == SemaStmtKind::BLOCK;
            if (!brace) mIndent++;
            if (!this->genStmt(stmt->branchFalse)) return false;
            if (!brace) mIndent--;
        }
        return true;
    }

    bool CppBackend::genFor(SemaStmtFor* stmt)
    {
        String init = stmt->init != nullptr ? this->genStmtInline(stmt->init) : String("");
        String cond = stmt->cond != nullptr ? this->genExpr(stmt->cond) : String("");
        String step = stmt->step != nullptr ? this->genStmtInline(stmt->step) : String("");

        this->line(String::format("for (%s; %s; %s)", init.cstr(), cond.cstr(), step.cstr()));
        if (stmt->body != nullptr)
        {
            bool brace = stmt->body->kind == SemaStmtKind::BLOCK;
            if (!brace) mIndent++;
            if (!this->genStmt(stmt->body)) return false;
            if (!brace) mIndent--;
        }
        else
        {
            this->line("{}");
        }
        return true;
    }

    bool CppBackend::genWhile(SemaStmtWhile* stmt)
    {
        this->line(String::format("while (%s)", this->genExpr(stmt->cond).cstr()));
        if (stmt->body != nullptr)
        {
            bool brace = stmt->body->kind == SemaStmtKind::BLOCK;
            if (!brace) mIndent++;
            if (!this->genStmt(stmt->body)) return false;
            if (!brace) mIndent--;
        }
        else
        {
            this->line("{}");
        }
        return true;
    }

    bool CppBackend::genSwitch(SemaStmtSwitch* stmt)
    {
        if (stmt->expr != nullptr && stmt->expr->type != nullptr && stmt->expr->type->isString())
        {
            this->line("{");
            mIndent++;
            this->line(String::format("const std::string& _eokas_sw = %s;", this->genExpr(stmt->expr).cstr()));
            bool first = true;
            for (auto& c : stmt->cases)
            {
                String head = first ? "if" : "else if";
                first = false;
                this->line(String::format("%s (_eokas_sw == %s) {", head.cstr(), this->genExpr(c.value).cstr()));
                mIndent++;
                for (auto* s : c.body)
                {
                    if (!this->genStmt(s)) return false;
                }
                mIndent--;
                this->line("}");
            }
            if (!stmt->defaultBody.empty())
            {
                this->line(first ? "{" : "else {");
                mIndent++;
                for (auto* s : stmt->defaultBody)
                {
                    if (!this->genStmt(s)) return false;
                }
                mIndent--;
                this->line("}");
            }
            mIndent--;
            this->line("}");
            return true;
        }

        String switchExpr = this->genExpr(stmt->expr);
        bool charSwitch = stmt->expr != nullptr && stmt->expr->type != nullptr && stmt->expr->type->isChar();
        if (charSwitch)
            switchExpr = String::format("(%s).v", switchExpr.cstr());
        this->line(String::format("switch (%s) {", switchExpr.cstr()));
        mIndent++;
        for (auto& c : stmt->cases)
        {
            String caseExpr = this->genExpr(c.value);
            if (charSwitch)
                caseExpr = String::format("(%s).v", caseExpr.cstr());
            if (c.body.empty())
            {
                this->line(String::format("case %s:", caseExpr.cstr()));
                continue;
            }
            this->line(String::format("case %s: {", caseExpr.cstr()));
            mIndent++;
            for (auto* s : c.body)
            {
                if (!this->genStmt(s)) return false;
            }
            this->line("break;");
            mIndent--;
            this->line("}");
        }
        if (!stmt->defaultBody.empty())
        {
            this->line("default: {");
            mIndent++;
            for (auto* s : stmt->defaultBody)
            {
                if (!this->genStmt(s)) return false;
            }
            this->line("break;");
            mIndent--;
            this->line("}");
        }
        mIndent--;
        this->line("}");
        return true;
    }

    bool CppBackend::genInvoke(SemaStmtInvoke* stmt)
    {
        if (stmt->expr == nullptr)
            return true;
        this->line(this->genFuncRef(stmt->expr) + ";");
        return true;
    }

    bool CppBackend::genDrop(SemaStmtDrop* stmt)
    {
        if (stmt == nullptr || stmt->target == nullptr)
            return true;
        this->line(String::format("eokas_ref_drop(%s);", this->genExpr(stmt->target).cstr()));
        return true;
    }

    String CppBackend::genStmtInline(SemaStmt* stmt)
    {
        if (stmt == nullptr)
            return "";

        switch (stmt->kind)
        {
            case SemaStmtKind::SYMBOL_DEF:
            {
                auto* s = static_cast<SemaStmtSymbolDef*>(stmt);
                String decl;
                if (!s->mutability)
                    decl += "const ";
                decl += this->genType(s->type);
                decl += " ";
                decl += s->name;
                if (s->value != nullptr)
                {
                    decl += " = ";
                    decl += this->coerceExpr(s->value, s->type);
                }
                return decl;
            }
            case SemaStmtKind::ASSIGN:
            {
                auto* s = static_cast<SemaStmtAssign*>(stmt);
                SemaType* dest = s->left != nullptr ? s->left->type : nullptr;
                return String::format("%s = %s", this->genExpr(s->left).cstr(), this->coerceExpr(s->right, dest).cstr());
            }
            case SemaStmtKind::INVOKE:
            {
                auto* s = static_cast<SemaStmtInvoke*>(stmt);
                return this->genFuncRef(s->expr);
            }
            case SemaStmtKind::DROP:
            {
                auto* s = static_cast<SemaStmtDrop*>(stmt);
                if (s->target == nullptr)
                    return "";
                return String::format("eokas_ref_drop(%s)", this->genExpr(s->target).cstr());
            }
            default:
                return "";
        }
    }

    /*
    ============================================================================
    ==== expressions
    ============================================================================
    */
    String CppBackend::genExpr(SemaExpr* expr)
    {
        if (expr == nullptr)
            return "";

        switch (expr->kind)
        {
            case SemaExprKind::TRINARY:
            {
                auto* n = static_cast<SemaExprTrinary*>(expr);
                return String::format("(%s ? %s : %s)",
                    this->genExpr(n->cond).cstr(),
                    this->genExpr(n->branchTrue).cstr(),
                    this->genExpr(n->branchFalse).cstr());
            }
            case SemaExprKind::BINARY:
            {
                auto* n = static_cast<SemaExprBinary*>(expr);
                if (n->dispatch == SemaOperDispatch::SCHEMA_METHOD)
                {
                return String::format("(%s).%s(%s)",
                    this->genExpr(n->left).cstr(),
                    cppIdent(n->schemaMethod).cstr(),
                    this->genExpr(n->right).cstr());
            }
            if (n->left != nullptr && n->left->type != nullptr && n->left->type->isChar()
                && n->right != nullptr && n->right->type != nullptr && n->right->type->isChar()
                && (n->op == AstBinaryOper::LT || n->op == AstBinaryOper::GT
                    || n->op == AstBinaryOper::LE || n->op == AstBinaryOper::GE))
            {
                const char* rel = "<";
                if (n->op == AstBinaryOper::GT) rel = ">";
                else if (n->op == AstBinaryOper::LE) rel = "<=";
                else if (n->op == AstBinaryOper::GE) rel = ">=";
                return String::format("(eokas_char_compare((%s).v, (%s).v) %s 0)",
                    this->genExpr(n->left).cstr(),
                    this->genExpr(n->right).cstr(),
                    rel);
            }
            return String::format("(%s %s %s)",
                this->genExpr(n->left).cstr(),
                mapBinary(n->op).cstr(),
                this->genExpr(n->right).cstr());
            }
            case SemaExprKind::UNARY:
            {
                auto* n = static_cast<SemaExprUnary*>(expr);
                if (n->dispatch == SemaOperDispatch::SCHEMA_METHOD)
                {
                    return String::format("(%s).%s()",
                        this->genExpr(n->operand).cstr(),
                        cppIdent(n->schemaMethod).cstr());
                }
                return String::format("(%s%s)",
                    mapUnary(n->op).cstr(),
                    this->genExpr(n->operand).cstr());
            }
            case SemaExprKind::LITERAL_INT:
                return String::format("%lldLL", (long long) static_cast<SemaExprLiteralInt*>(expr)->value);
            case SemaExprKind::LITERAL_FLOAT:
                return String::valueToString(static_cast<SemaExprLiteralFloat*>(expr)->value);
            case SemaExprKind::LITERAL_BOOL:
                return static_cast<SemaExprLiteralBool*>(expr)->value ? String("true") : String("false");
            case SemaExprKind::LITERAL_CHAR:
                return this->genLiteralChar(static_cast<SemaExprLiteralChar*>(expr)->value);
            case SemaExprKind::LITERAL_STRING:
                return this->genLiteralString(static_cast<SemaExprLiteralString*>(expr)->value);
            case SemaExprKind::SYMBOL_REF:
            {
                auto* n = static_cast<SemaExprSymbolRef*>(expr);
                if (n->name == "this")
                    return "(*this)";
                return n->name;
            }
            case SemaExprKind::FUNC_REF:
                return this->genFuncRef(static_cast<SemaExprFuncRef*>(expr));
            case SemaExprKind::FUNC_DEF:
                return this->genFuncLambda(static_cast<SemaExprFuncDef*>(expr)->func);
            case SemaExprKind::ARRAY_VALUE:
            case SemaExprKind::ARRAY_REF:
                return "/* removed Array/[] */";
            case SemaExprKind::OBJECT_VALUE:
                return this->genObjectValue(static_cast<SemaExprObjectValue*>(expr));
            case SemaExprKind::MAKE:
                return this->genMakeExpr(static_cast<SemaExprMake*>(expr));
            case SemaExprKind::OBJECT_REF:
            {
                auto* n = static_cast<SemaExprObjectRef*>(expr);
                // enum member access -> EnumName::VARIANT
                if (n->obj != nullptr && n->obj->type != nullptr && n->obj->type->isEnum())
                    return String::format("%s::%s", n->obj->type->getName().cstr(), n->key.cstr());
                if (n->obj != nullptr && n->obj->type != nullptr && n->obj->type->isSchema())
                    return String::format("(%s)->%s", this->genExpr(n->obj).cstr(), cppIdent(n->key).cstr());
                return String::format("%s.%s", this->genExpr(n->obj).cstr(), cppIdent(n->key).cstr());
            }
            default:
                if (this->mModule != nullptr && expr != nullptr)
                {
                    this->mModule->diagnostics().error(
                        expr->sourceMap,
                        "unsupported expression in codegen (kind=%d).",
                        (int) expr->kind);
                    this->mError = this->mModule->diagnostics().dump();
                }
                return "/* unsupported expr */";
        }
    }

    String CppBackend::genFuncLambda(SemaFunc* func)
    {
        if (func == nullptr)
            return "";

        String params;
        for (size_t i = 0; i < func->params.size(); i++)
        {
            if (i > 0) params += ", ";
            params += this->genType(func->params[i].type);
            params += " ";
            params += func->params[i].name;
        }

        String ret = this->genType(func->ret);
        String head = String::format("[=](%s) -> %s {", params.cstr(), ret.cstr());

        std::stringstream scratch;
        mOut.swap(scratch);
        mOut << head.cstr() << "\n";
        mIndent++;
        for (auto* stmt : func->body)
        {
            this->genStmt(stmt);
        }
        mIndent--;
        mOut << this->indent().cstr() << "}";

        String lambda(mOut.str());
        mOut.swap(scratch);
        return lambda;
    }

    String CppBackend::genPrimitiveMemberCall(SemaExprObjectRef* callee, SemaExprFuncRef* expr)
    {
        if (callee == nullptr || expr == nullptr || callee->obj == nullptr || callee->obj->type == nullptr)
            return "";

        SemaType* ot = callee->obj->type;
        String obj = this->genExpr(callee->obj);
        if (callee->key == "toI8" || callee->key == "toI16" || callee->key == "toI32" || callee->key == "toI64"
            || callee->key == "toU8" || callee->key == "toU16" || callee->key == "toU32" || callee->key == "toU64"
            || callee->key == "toF32" || callee->key == "toF64" || callee->key == "toBool" || callee->key == "toString")
            return this->genBuiltinTo(ot, expr->type, obj);
        if ((callee->key == "equals" || callee->key == "compare") && !expr->args.empty())
        {
            String rhs = this->genCoercedArg(expr->args[0], memberParam(callee, 0));
            if (ot->isGenericParam())
            {
                if (callee->key == "equals")
                    return String::format("eokas_val_equals(%s, %s)", obj.cstr(), rhs.cstr());
                return String::format("eokas_val_compare(%s, %s)", obj.cstr(), rhs.cstr());
            }
            if (ot->isChar())
            {
                if (callee->key == "equals")
                    return String::format("(%s == %s)", obj.cstr(), rhs.cstr());
                return String::format("eokas_char_compare((%s).v, (%s).v)", obj.cstr(), rhs.cstr());
            }
            if (ot->isString())
            {
                if (callee->key == "equals")
                    return String::format("(%s == %s)", obj.cstr(), rhs.cstr());
                return String::format("static_cast<std::int32_t>(%s.compare(%s))", obj.cstr(), rhs.cstr());
            }
            if (ot->isFloat())
            {
                if (callee->key == "equals")
                    return String::format("(%s == %s)", obj.cstr(), rhs.cstr());
                return String::format("eokas_float_compare(%s, %s)", obj.cstr(), rhs.cstr());
            }
            if (ot->isInteger() || ot->isBool())
            {
                if (callee->key == "equals")
                    return String::format("(%s == %s)", obj.cstr(), rhs.cstr());
                return String::format("((%s < %s) ? -1 : ((%s > %s) ? 1 : 0))",
                    obj.cstr(), rhs.cstr(), obj.cstr(), rhs.cstr());
            }
        }
        if (ot->isInteger())
        {
            if (callee->key == "format")
            {
                String width = expr->args.empty() ? String("0") : this->genCoercedArg(expr->args[0], memberParam(callee, 0));
                return String::format("eokas_format_i64(%s, %s)", obj.cstr(), width.cstr());
            }
            if (callee->key == "toChar")
                return String::format("std::string(1, static_cast<char>(%s))", obj.cstr());
            if (callee->key == "bitsToF32")
                return String::format("eokas_bits_to_f32(static_cast<std::uint32_t>(%s))", obj.cstr());
            if (callee->key == "bitsToF64")
                return String::format("eokas_bits_to_f64(static_cast<std::uint64_t>(%s))", obj.cstr());
        }
        else if (ot->isChar())
        {
            if (callee->key == "isInRange" && expr->args.size() == 2)
                return String::format("eokas_char_is_in_range((%s).v, (%s).v, (%s).v)",
                    obj.cstr(),
                    this->genCoercedArg(expr->args[0], memberParam(callee, 0)).cstr(),
                    this->genCoercedArg(expr->args[1], memberParam(callee, 1)).cstr());
            if (callee->key == "isAscii") return String::format("eokas_char_is_ascii((%s).v)", obj.cstr());
            if (callee->key == "isControl") return String::format("eokas_char_is_control((%s).v)", obj.cstr());
            if (callee->key == "isSpace") return String::format("eokas_char_is_space((%s).v)", obj.cstr());
            if (callee->key == "isNumber") return String::format("eokas_char_is_number((%s).v)", obj.cstr());
            if (callee->key == "isUpper") return String::format("eokas_char_is_upper((%s).v)", obj.cstr());
            if (callee->key == "isLower") return String::format("eokas_char_is_lower((%s).v)", obj.cstr());
            if (callee->key == "isPunct") return String::format("eokas_char_is_punct((%s).v)", obj.cstr());
            if (callee->key == "isAlpha") return String::format("eokas_char_is_alpha((%s).v)", obj.cstr());
            if (callee->key == "isHex") return String::format("eokas_char_is_hex((%s).v)", obj.cstr());
            if (callee->key == "isAlphaNumber") return String::format("eokas_char_is_alpha_number((%s).v)", obj.cstr());
            if (callee->key == "isAlpha_") return String::format("eokas_char_is_alpha_((%s).v)", obj.cstr());
            if (callee->key == "isAlphaNumber_") return String::format("eokas_char_is_alpha_number_((%s).v)", obj.cstr());
        }
        else if (ot->isFloat())
        {
            if (callee->key == "toBits")
            {
                auto* p = static_cast<SemaTypePrimitive*>(ot);
                if (p->prim == SemaPrimitiveKind::PRIM_F32)
                    return String::format("eokas_f32_to_bits(%s)", obj.cstr());
                return String::format("eokas_f64_to_bits(%s)", obj.cstr());
            }
        }
        else if (ot->isString())
        {
            if (callee->key == "replace" && expr->args.size() == 2)
            {
                return String::format("eokas_string_replace(%s, %s, %s)",
                    obj.cstr(),
                    this->genCoercedArg(expr->args[0], memberParam(callee, 0)).cstr(),
                    this->genCoercedArg(expr->args[1], memberParam(callee, 1)).cstr());
            }
            if (callee->key == "count")
                return String::format("static_cast<std::uint64_t>(%s.size())", obj.cstr());
            if (callee->key == "at" && expr->args.size() == 1)
                return String::format("eokas_char(eokas_string_at(%s, %s))", obj.cstr(), this->genCoercedArg(expr->args[0], memberParam(callee, 0)).cstr());
            if (callee->key == "slice" && expr->args.size() == 2)
                return String::format("eokas_string_slice(%s, %s, %s)",
                    obj.cstr(),
                    this->genCoercedArg(expr->args[0], memberParam(callee, 0)).cstr(),
                    this->genCoercedArg(expr->args[1], memberParam(callee, 1)).cstr());
            if (callee->key == "startsWith" && expr->args.size() == 1)
                return String::format("eokas_string_starts_with(%s, %s)",
                    obj.cstr(), this->genCoercedArg(expr->args[0], memberParam(callee, 0)).cstr());
            if (callee->key == "concat" && expr->args.size() == 1)
                return String::format("(%s + %s)", obj.cstr(), this->genCoercedArg(expr->args[0], memberParam(callee, 0)).cstr());
        }
        return "";
    }

    String CppBackend::genHandleMemberCall(SemaExprObjectRef* callee, SemaExprFuncRef* expr)
    {
        if (callee == nullptr || expr == nullptr || callee->obj == nullptr || callee->obj->type == nullptr)
            return "";

        SemaType* ot = callee->obj->type;
        String obj = this->genExpr(callee->obj);
        if (ot->isRef())
        {
            if (callee->key == "get")
                return String::format("%s.get()", obj.cstr());
            if (callee->key == "set" && expr->args.size() == 1)
                return String::format("%s.set(%s)", obj.cstr(), this->genCoercedArg(expr->args[0], memberParam(callee, 0)).cstr());
            if (callee->key == "valid")
                return String::format("%s.valid()", obj.cstr());
            if (callee->key == "reset")
                return String::format("%s.reset()", obj.cstr());
            if (callee->key == "count")
                return String::format("%s.count()", obj.cstr());
            if (callee->key == "at" && expr->args.size() == 1)
                return String::format("%s.at(%s)", obj.cstr(), this->genCoercedArg(expr->args[0], memberParam(callee, 0)).cstr());
        }
        return "";
    }

    String CppBackend::genFuncRef(SemaExprFuncRef* expr)
    {
        if (expr == nullptr)
            return "";

        if (expr->callee != nullptr && expr->callee->kind == SemaExprKind::OBJECT_REF)
        {
            auto* ref = static_cast<SemaExprObjectRef*>(expr->callee);
            String mapped = this->genPrimitiveMemberCall(ref, expr);
            if (mapped.isEmpty())
                mapped = this->genHandleMemberCall(ref, expr);
            if (!mapped.isEmpty())
                return mapped;
        }

        String callee = this->genExpr(expr->callee);

        String targs;
        if (!expr->typeArgs.empty())
        {
            targs += "<";
            for (size_t i = 0; i < expr->typeArgs.size(); i++)
            {
                if (i > 0) targs += ", ";
                targs += this->genType(expr->typeArgs[i]);
            }
            targs += ">";
        }

        SemaFunc* native = nativeFuncOf(expr->callee);
        SemaFunc* calleeFunc = funcOf(expr->callee);
        (void) calleeFunc;

        std::vector<String> argExprs;
        for (size_t i = 0; i < expr->args.size(); i++)
        {
            SemaType* expected = (i < expr->resolvedParams.size()) ? expr->resolvedParams[i] : nullptr;
            SemaCxxOrigin origin = (native != nullptr && i < native->params.size())
                ? native->params[i].cxxOrigin : SemaCxxOrigin::NONE;
            argExprs.push_back(this->marshalNativeArg(expr->args[i], expected, origin));
        }

        String args;
        for (size_t i = 0; i < argExprs.size(); i++)
        {
            if (i > 0) args += ", ";
            args += argExprs[i];
        }

        String call = String::format("%s%s(%s)", callee.cstr(), targs.cstr(), args.cstr());
        return this->marshalNativeCall(native, call);
    }

    String CppBackend::genObjectValue(SemaExprObjectValue* expr)
    {
        if (expr == nullptr)
            return "";

        String typeName = this->genType(expr->type);
        if (expr->type == nullptr || (!expr->type->isStruct() && !expr->type->isClass()))
            return String::format("%s{}", typeName.cstr());

        auto emitCtorArgs = [&](auto* st) -> String
        {
        String args;
        for (size_t i = 0; i < st->fields.size(); i++)
        {
            if (i > 0) args += ", ";
            SemaExpr* provided = nullptr;
            for (auto& m : expr->members)
            {
                if (m.first == st->fields[i].name)
                {
                    provided = m.second;
                    break;
                }
            }
            if (provided != nullptr)
                args += this->coerceExpr(provided, st->fields[i].type);
            else if (st->fields[i].value != nullptr)
                args += this->coerceExpr(st->fields[i].value, st->fields[i].type);
            else if (st->fields[i].type != nullptr && st->fields[i].type->isRef())
            {
                auto* h = static_cast<SemaTypeHandle*>(st->fields[i].type);
                args += String::format("%s()", this->genType(h).cstr());
            }
            else
                args += "{}";
        }
        if (expr->members.empty() && args.isEmpty())
            return String::format("%s()", typeName.cstr());
        return String::format("%s(%s)", typeName.cstr(), args.cstr());
        };

        if (expr->type->isStruct())
            return emitCtorArgs(static_cast<SemaTypeStruct*>(expr->type));
        return emitCtorArgs(static_cast<SemaTypeClass*>(expr->type));
    }

    String CppBackend::genMakeExpr(SemaExprMake* expr)
    {
        if (expr == nullptr || expr->elementType == nullptr)
            return "";

        String t = this->genType(expr->elementType);
        String count = this->genCoercedArg(expr->count, expr->count != nullptr ? expr->count->type : nullptr);
        if (expr->inits.empty())
            return String::format("eokas_ref_make<%s>(%s)", t.cstr(), count.cstr());

        String body = String::format("auto _eokas_mk = eokas_ref_make<%s>(%s);", t.cstr(), count.cstr());
        for (size_t i = 0; i < expr->inits.size(); ++i)
        {
            body += String::format("_eokas_mk.at(%lluULL).set(%s);",
                (unsigned long long) i,
                this->coerceExpr(expr->inits[i], expr->elementType).cstr());
        }
        body += "return _eokas_mk;";
        return String::format("([&]() -> eokas_ref<%s> { %s })()", t.cstr(), body.cstr());
    }

    String CppBackend::genLiteralChar(u32_t raw)
    {
        String bits;
        if (raw > 0xFFu)
            bits = String::format("std::uint32_t(0x%08Xu)", static_cast<unsigned>(raw));
        else
        {
            unsigned char c = static_cast<unsigned char>(raw);
            switch (c)
            {
                case '\'': bits = "std::uint32_t('\\'')"; break;
                case '\\': bits = "std::uint32_t('\\\\')"; break;
                case '\n': bits = "std::uint32_t('\\n')"; break;
                case '\r': bits = "std::uint32_t('\\r')"; break;
                case '\t': bits = "std::uint32_t('\\t')"; break;
                case '\a': bits = "std::uint32_t('\\a')"; break;
                case '\b': bits = "std::uint32_t('\\b')"; break;
                case '\f': bits = "std::uint32_t('\\f')"; break;
                case '\v': bits = "std::uint32_t('\\v')"; break;
                case '\0': bits = "std::uint32_t(0)"; break;
                default:
                    if (c >= 32 && c < 127)
                        bits = String::format("std::uint32_t('%c')", static_cast<char>(c));
                    else
                        bits = String::format("std::uint32_t(0x%02Xu)", (unsigned) c);
                    break;
            }
        }
        return String::format("eokas_char(%s)", bits.cstr());
    }

    String CppBackend::genLiteralString(const String& raw)
    {
        String out = "std::string(\"";
        bool hexEscape = false;
        for (size_t i = 0; i < raw.length(); i++)
        {
            unsigned char c = static_cast<unsigned char>(raw.at(i));
            switch (c)
            {
                case '\\': out += "\\\\"; hexEscape = false; break;
                case '\"': out += "\\\""; hexEscape = false; break;
                case '\n': out += "\\n"; hexEscape = false; break;
                case '\r': out += "\\r"; hexEscape = false; break;
                case '\t': out += "\\t"; hexEscape = false; break;
                case '\a': out += "\\a"; hexEscape = false; break;
                case '\b': out += "\\b"; hexEscape = false; break;
                case '\f': out += "\\f"; hexEscape = false; break;
                case '\v': out += "\\v"; hexEscape = false; break;
                default:
                    if (c >= 32 && c < 127)
                    {
                        bool hexDigit = (c >= '0' && c <= '9') ||
                            (c >= 'A' && c <= 'F') ||
                            (c >= 'a' && c <= 'f');
                        if (hexEscape && hexDigit)
                            out += "\"\"";
                        out.append(static_cast<char>(c));
                        hexEscape = false;
                    }
                    else
                    {
                        out += String::format("\\x%02X", (int) c);
                        hexEscape = true;
                    }
                    break;
            }
        }
        out += "\", ";
        out += String::format("%llu)", (unsigned long long) raw.length());
        return out;
    }

    /*
    ============================================================================
    ==== operators
    ============================================================================
    */
    String CppBackend::cppIdent(const String& name)
    {
        static const char* reserved[] = {
            "and", "and_eq", "bitand", "bitor", "compl", "not", "not_eq",
            "or", "or_eq", "xor", "xor_eq",
            "alignas", "alignof", "asm", "auto", "bool", "break", "case",
            "catch", "char", "class", "const", "consteval", "constexpr",
            "continue", "decltype", "default", "delete", "do", "double",
            "else", "enum", "explicit", "export", "extern", "false", "float",
            "for", "friend", "goto", "if", "inline", "int", "long", "mutable",
            "namespace", "new", "noexcept", "nullptr", "operator", "private",
            "protected", "public", "register", "return", "short", "signed",
            "sizeof", "static", "struct", "switch", "template", "this",
            "throw", "true", "try", "typedef", "typeid", "typename", "union",
            "unsigned", "using", "virtual", "void", "volatile", "wchar_t",
            "while",
        };
        for (const char* word : reserved)
        {
            if (name == word)
                return String("_eokas_") + name;
        }
        return name;
    }

    String CppBackend::mapBinary(AstBinaryOper op)
    {
        switch (op)
        {
            case AstBinaryOper::OR: return "||";
            case AstBinaryOper::AND: return "&&";
            case AstBinaryOper::EQ: return "==";
            case AstBinaryOper::NE: return "!=";
            case AstBinaryOper::LE: return "<=";
            case AstBinaryOper::GE: return ">=";
            case AstBinaryOper::LT: return "<";
            case AstBinaryOper::GT: return ">";
            case AstBinaryOper::ADD: return "+";
            case AstBinaryOper::SUB: return "-";
            case AstBinaryOper::MUL: return "*";
            case AstBinaryOper::DIV: return "/";
            case AstBinaryOper::MOD: return "%";
            case AstBinaryOper::BIT_AND: return "&";
            case AstBinaryOper::BIT_OR: return "|";
            case AstBinaryOper::BIT_XOR: return "^";
            case AstBinaryOper::SHIFT_L: return "<<";
            case AstBinaryOper::SHIFT_R: return ">>";
            default: return "/*?op*/";
        }
    }

    String CppBackend::mapUnary(AstUnaryOper op)
    {
        switch (op)
        {
            case AstUnaryOper::POS: return "+";
            case AstUnaryOper::NEG: return "-";
            case AstUnaryOper::FLIP: return "~";
            case AstUnaryOper::NOT: return "!";
            default: return "/*?op*/";
        }
    }
}
