// Target standard: C++20 (sema-driven backend)
#include <cstdint>
#include <string>
#include <vector>
#include <functional>
#include <utility>
#include <memory>
#include <iostream>
#include <cstdio>
#include <cstring>
#include <stdexcept>
#include <new>
#include <cstddef>

// C++ module: eokas.base.native
extern "C" std::int64_t unixNow();
extern "C" const char* f64ToString(double v);
extern "C" double stringToF64(const char* s);

namespace eokas_rt {

    inline bool eokas_char_in_range(char c, char lo, char hi) {
        unsigned char u = static_cast<unsigned char>(c);
        return u >= static_cast<unsigned char>(lo) && u <= static_cast<unsigned char>(hi);
    }
    inline bool eokas_char_is_ascii(char c) { return eokas_char_in_range(c, 0, 0x7F); }
    inline bool eokas_char_is_control(char c) {
        unsigned char u = static_cast<unsigned char>(c);
        return (u >= 0x01 && u <= 0x1F) || u == 0x7F;
    }
    inline bool eokas_char_is_space(char c) { return static_cast<unsigned char>(c) == 0x20; }
    inline bool eokas_char_is_number(char c) { return eokas_char_in_range(c, '0', '9'); }
    inline bool eokas_char_is_upper(char c) { return eokas_char_in_range(c, 'A', 'Z'); }
    inline bool eokas_char_is_lower(char c) { return eokas_char_in_range(c, 'a', 'z'); }
    inline bool eokas_char_is_punct(char c) {
        return eokas_char_in_range(c, 0x21, 0x2F) || eokas_char_in_range(c, 0x3A, 0x40)
            || eokas_char_in_range(c, 0x5B, 0x60) || eokas_char_in_range(c, 0x7B, 0x7E);
    }
    inline bool eokas_char_is_alpha(char c) { return eokas_char_is_upper(c) || eokas_char_is_lower(c); }
    inline bool eokas_char_is_hex(char c) {
        return eokas_char_is_number(c) || eokas_char_in_range(c, 'A', 'F') || eokas_char_in_range(c, 'a', 'f');
    }
    inline bool eokas_char_is_alpha_number(char c) { return eokas_char_is_alpha(c) || eokas_char_is_number(c); }
    inline bool eokas_char_is_alpha_(char c) { return eokas_char_is_alpha(c) || c == '_'; }
    inline bool eokas_char_is_alpha_number_(char c) { return eokas_char_is_alpha_number(c) || c == '_'; }

    inline std::string eokas_string_replace(std::string s, const std::string& from, const std::string& to) {
        if (from.empty())
            return s;
        std::size_t pos = 0;
        while ((pos = s.find(from, pos)) != std::string::npos) {
            s.replace(pos, from.size(), to);
            pos += to.size();
        }
        return s;
    }

    inline std::string eokas_format_i64(std::int64_t n, std::int32_t width) {
        char buf[64];
        if (width <= 1)
            std::snprintf(buf, sizeof(buf), "%lld", static_cast<long long>(n));
        else
            std::snprintf(buf, sizeof(buf), "%0*lld", static_cast<int>(width), static_cast<long long>(n));
        return std::string(buf);
    }

    inline std::string eokas_string_from_cstr(const char* p) {
        return p ? std::string(p) : std::string();
    }

    inline char eokas_string_at(const std::string& s, std::uint32_t i) {
        if (i >= s.size())
            throw std::out_of_range("String.at index out of range");
        return s[static_cast<std::size_t>(i)];
    }

    inline std::string eokas_string_slice(const std::string& s, std::int32_t start, std::int32_t n) {
        if (start < 0 || n < 0 || start > static_cast<std::int32_t>(s.size()))
            throw std::out_of_range("String.slice arguments out of range");
        std::size_t st = static_cast<std::size_t>(start);
        std::size_t cnt = static_cast<std::size_t>(n);
        if (st + cnt > s.size())
            cnt = s.size() - st;
        return s.substr(st, cnt);
    }

    inline bool eokas_string_starts_with(const std::string& s, const std::string& prefix) {
        return s.size() >= prefix.size() && s.compare(0, prefix.size(), prefix) == 0;
    }

    inline float eokas_bits_to_f32(std::uint32_t u) {
        float f = 0.0f;
        std::memcpy(&f, &u, sizeof(f));
        return f;
    }

    inline std::uint32_t eokas_f32_to_bits(float f) {
        std::uint32_t u = 0;
        std::memcpy(&u, &f, sizeof(u));
        return u;
    }

    inline double eokas_bits_to_f64(std::uint64_t u) {
        double f = 0.0;
        std::memcpy(&f, &u, sizeof(f));
        return f;
    }

    inline std::uint64_t eokas_f64_to_bits(double f) {
        std::uint64_t u = 0;
        std::memcpy(&u, &f, sizeof(u));
        return u;
    }

    template<typename T>
    inline T eokas_array_pop(std::vector<T>& v) {
        T x = T{};
        if (!v.empty()) {
            x = v.back();
            v.pop_back();
        }
        return x;
    }

    template<typename T>
    struct eokas_heap_ctrl {
        struct Slot { T value{}; std::uint64_t id = 0; };
        std::vector<Slot> slots;
        std::uint64_t next_id = 1;
        bool alive = true;
    };

    template<typename T>
    struct eokas_heap {
        eokas_heap_ctrl<T>* ctrl = nullptr;
    };

    template<typename T>
    struct eokas_ref {
        T* raw = nullptr;
        eokas_heap_ctrl<T>* heap = nullptr;
        std::uint64_t id = 0;
        static eokas_ref from_c(T* p) { eokas_ref r; r.raw = p; return r; }
        typename eokas_heap_ctrl<T>::Slot* find() const {
            if (heap == nullptr || !heap->alive) return nullptr;
            for (auto& s : heap->slots) { if (s.id == id) return &s; }
            return nullptr;
        }
        bool valid() const {
            if (heap != nullptr) return find() != nullptr;
            return raw != nullptr;
        }
        T get() const {
            if (heap != nullptr) { auto* s = find();
                if (s == nullptr) throw std::runtime_error("Ref.get on invalid reference");
                return s->value; }
            if (raw == nullptr) throw std::runtime_error("Ref.get on invalid reference");
            return *raw;
        }
        void set(const T& v) {
            if (heap != nullptr) { auto* s = find();
                if (s == nullptr) throw std::runtime_error("Ref.set on invalid reference");
                s->value = v; return; }
            if (raw == nullptr) throw std::runtime_error("Ref.set on invalid reference");
            *raw = v;
        }
        void reset() { raw = nullptr; heap = nullptr; id = 0; }
    };

    template<typename T>
    inline void eokas_heap_require(eokas_heap<T> h) {
        if (h.ctrl == nullptr || !h.ctrl->alive)
            throw std::runtime_error("use of invalid Heap handle");
    }
    template<typename T>
    inline eokas_heap<T> eokas_heap_make(std::uint64_t count) {
        auto* ctrl = new eokas_heap_ctrl<T>();
        ctrl->slots.resize(static_cast<std::size_t>(count));
        for (auto& s : ctrl->slots) s.id = ctrl->next_id++;
        eokas_heap<T> h; h.ctrl = ctrl; return h;
    }
    template<typename T>
    inline void eokas_heap_drop(eokas_heap<T> h) {
        eokas_heap_require(h);
        h.ctrl->slots.clear();
        h.ctrl->alive = false;
    }
    template<typename T>
    inline std::uint64_t eokas_heap_count(eokas_heap<T> h) {
        eokas_heap_require(h);
        return static_cast<std::uint64_t>(h.ctrl->slots.size());
    }
    template<typename T>
    inline eokas_ref<T> eokas_heap_at(eokas_heap<T> h, std::uint64_t index) {
        eokas_heap_require(h);
        if (index >= h.ctrl->slots.size())
            throw std::out_of_range("Heap.at index out of range");
        eokas_ref<T> r; r.heap = h.ctrl; r.id = h.ctrl->slots[static_cast<std::size_t>(index)].id;
        return r;
    }
    template<typename T>
    inline T eokas_heap_get(eokas_heap<T> h, std::uint64_t index) {
        return eokas_heap_at(h, index).get();
    }
    template<typename T>
    inline void eokas_heap_push(eokas_heap<T> h, const T& item) {
        eokas_heap_require(h);
        typename eokas_heap_ctrl<T>::Slot s; s.value = item; s.id = h.ctrl->next_id++;
        h.ctrl->slots.push_back(s);
    }
    template<typename T>
    inline T eokas_heap_pop(eokas_heap<T> h) {
        eokas_heap_require(h);
        if (h.ctrl->slots.empty())
            throw std::runtime_error("Heap.pop on empty heap");
        T x = h.ctrl->slots.back().value;
        h.ctrl->slots.pop_back();
        return x;
    }
    template<typename T>
    inline void eokas_heap_insert(eokas_heap<T> h, std::uint64_t index, const T& item) {
        eokas_heap_require(h);
        if (index > h.ctrl->slots.size())
            throw std::out_of_range("Heap.insert index out of range");
        typename eokas_heap_ctrl<T>::Slot s; s.value = item; s.id = h.ctrl->next_id++;
        h.ctrl->slots.insert(h.ctrl->slots.begin() + static_cast<std::ptrdiff_t>(index), s);
    }
    template<typename T>
    inline bool eokas_heap_remove(eokas_heap<T> h, std::uint64_t index) {
        eokas_heap_require(h);
        if (index >= h.ctrl->slots.size()) return false;
        h.ctrl->slots.erase(h.ctrl->slots.begin() + static_cast<std::ptrdiff_t>(index));
        return true;
    }
    template<typename T>
    inline void eokas_heap_remove_all(eokas_heap<T> h, const std::function<bool(T)>& cond) {
        eokas_heap_require(h);
        std::vector<T> copies;
        copies.reserve(h.ctrl->slots.size());
        for (const auto& s : h.ctrl->slots) copies.push_back(s.value);
        std::vector<typename eokas_heap_ctrl<T>::Slot> kept;
        for (std::size_t i = 0; i < copies.size(); ++i) {
            if (!cond(copies[i])) kept.push_back(h.ctrl->slots[i]);
        }
        h.ctrl->slots.swap(kept);
    }

    // Generated from eokas module: eokas.kernel
    // schema Add (契约); value type is std::shared_ptr<Add>
    template<typename T>
    struct Add {
        virtual ~Add() = default;
        virtual T add(T a0) = 0;
    };

    // schema Sub (契约); value type is std::shared_ptr<Sub>
    template<typename T>
    struct Sub {
        virtual ~Sub() = default;
        virtual T sub(T a0) = 0;
    };

    // schema Mul (契约); value type is std::shared_ptr<Mul>
    template<typename T>
    struct Mul {
        virtual ~Mul() = default;
        virtual T mul(T a0) = 0;
    };

    // schema Div (契约); value type is std::shared_ptr<Div>
    template<typename T>
    struct Div {
        virtual ~Div() = default;
        virtual T div(T a0) = 0;
    };

    // schema Mod (契约); value type is std::shared_ptr<Mod>
    template<typename T>
    struct Mod {
        virtual ~Mod() = default;
        virtual T mod(T a0) = 0;
    };

    // schema Neg (契约); value type is std::shared_ptr<Neg>
    template<typename T>
    struct Neg {
        virtual ~Neg() = default;
        virtual T neg() = 0;
    };

    // schema Equals (契约); value type is std::shared_ptr<Equals>
    template<typename T>
    struct Equals {
        virtual ~Equals() = default;
        virtual bool equals(T a0) = 0;
    };

    // schema Compare (契约); value type is std::shared_ptr<Compare>
    template<typename T>
    struct Compare {
        virtual ~Compare() = default;
        virtual std::int32_t compare(T a0) = 0;
    };

    // schema Assign (契约); value type is std::shared_ptr<Assign>
    template<typename T>
    struct Assign {
        virtual ~Assign() = default;
        virtual void assign(T a0) = 0;
    };

    // schema Predicate (契约); value type is std::shared_ptr<Predicate>
    template<typename T>
    struct Predicate {
        virtual ~Predicate() = default;
        virtual T _eokas_and(T a0) = 0;
        virtual T _eokas_or(T a0) = 0;
        virtual T _eokas_not() = 0;
    };

    // schema BitOp (契约); value type is std::shared_ptr<BitOp>
    template<typename T>
    struct BitOp {
        virtual ~BitOp() = default;
        virtual T bitAnd(T a0) = 0;
        virtual T bitOr(T a0) = 0;
        virtual T bitXor(T a0) = 0;
        virtual T bitShl(T a0) = 0;
        virtual T bitShr(T a0) = 0;
        virtual T bitFlip() = 0;
    };

    // schema IndexOp (契约); value type is std::shared_ptr<IndexOp>
    template<typename Index, typename Item>
    struct IndexOp {
        virtual ~IndexOp() = default;
        virtual Item index(Index a0) = 0;
    };

    // schema Enumerable (契约); value type is std::shared_ptr<Enumerable>
    template<typename T, typename C>
    struct Enumerable {
        virtual ~Enumerable() = default;
        virtual std::int32_t count() = 0;
    };

    // schema ToI8 (契约); value type is std::shared_ptr<ToI8>
    struct ToI8 {
        virtual ~ToI8() = default;
        virtual std::int8_t toI8() = 0;
    };

    // schema ToI16 (契约); value type is std::shared_ptr<ToI16>
    struct ToI16 {
        virtual ~ToI16() = default;
        virtual std::int16_t toI16() = 0;
    };

    // schema ToI32 (契约); value type is std::shared_ptr<ToI32>
    struct ToI32 {
        virtual ~ToI32() = default;
        virtual std::int32_t toI32() = 0;
    };

    // schema ToI64 (契约); value type is std::shared_ptr<ToI64>
    struct ToI64 {
        virtual ~ToI64() = default;
        virtual std::int64_t toI64() = 0;
    };

    // schema ToU8 (契约); value type is std::shared_ptr<ToU8>
    struct ToU8 {
        virtual ~ToU8() = default;
        virtual std::uint8_t toU8() = 0;
    };

    // schema ToU16 (契约); value type is std::shared_ptr<ToU16>
    struct ToU16 {
        virtual ~ToU16() = default;
        virtual std::uint16_t toU16() = 0;
    };

    // schema ToU32 (契约); value type is std::shared_ptr<ToU32>
    struct ToU32 {
        virtual ~ToU32() = default;
        virtual std::uint32_t toU32() = 0;
    };

    // schema ToU64 (契约); value type is std::shared_ptr<ToU64>
    struct ToU64 {
        virtual ~ToU64() = default;
        virtual std::uint64_t toU64() = 0;
    };

    // schema ToF32 (契约); value type is std::shared_ptr<ToF32>
    struct ToF32 {
        virtual ~ToF32() = default;
        virtual float toF32() = 0;
    };

    // schema ToF64 (契约); value type is std::shared_ptr<ToF64>
    struct ToF64 {
        virtual ~ToF64() = default;
        virtual double toF64() = 0;
    };

    // schema ToBool (契约); value type is std::shared_ptr<ToBool>
    struct ToBool {
        virtual ~ToBool() = default;
        virtual bool toBool() = 0;
    };

    // schema ToString (契约); value type is std::shared_ptr<ToString>
    struct ToString {
        virtual ~ToString() = default;
        virtual std::string toString() = 0;
    };


    // Generated from eokas module: eokas.base.color
    const float COLOR_EPSILON = 1e-06;

    bool colorEq(float a, float b) {
        return ((a >= b) ? ((a - b) <= COLOR_EPSILON) : ((b - a) <= COLOR_EPSILON));
    }

    struct Color : public Add<Color>, public Sub<Color>, public Mul<Color>, public Neg<Color>, public Equals<Color> {
        float r = 0;
        float g = 0;
        float b = 0;
        float a = 0;
        Color() = default;
        Color(float r_, float g_, float b_, float a_) : r(r_), g(g_), b(b_), a(a_) {}
        Color neg() override {
            return Color((1 - (*this).r), (1 - (*this).g), (1 - (*this).b), (1 - (*this).a));
        }
        Color add(Color rhs) override {
            return Color(((*this).r + rhs.r), ((*this).g + rhs.g), ((*this).b + rhs.b), ((*this).a + rhs.a));
        }
        Color sub(Color rhs) override {
            return Color(((*this).r - rhs.r), ((*this).g - rhs.g), ((*this).b - rhs.b), ((*this).a - rhs.a));
        }
        Color mul(Color rhs) override {
            return Color(((*this).r * rhs.r), ((*this).g * rhs.g), ((*this).b * rhs.b), ((*this).a * rhs.a));
        }
        bool equals(Color rhs) override {
            return (((colorEq((*this).r, rhs.r) && colorEq((*this).g, rhs.g)) && colorEq((*this).b, rhs.b)) && colorEq((*this).a, rhs.a));
        }
        Color clamp() {
            return (*this).clampRange(0, 1);
        }
        Color clampRange(float min, float max) {
            (*this).r = (((*this).r < min) ? min : (*this).r);
            (*this).r = (((*this).r > max) ? max : (*this).r);
            (*this).g = (((*this).g < min) ? min : (*this).g);
            (*this).g = (((*this).g > max) ? max : (*this).g);
            (*this).b = (((*this).b < min) ? min : (*this).b);
            (*this).b = (((*this).b > max) ? max : (*this).b);
            (*this).a = (((*this).a < min) ? min : (*this).a);
            (*this).a = (((*this).a > max) ? max : (*this).a);
            return (*this);
        }
    };

    std::uint32_t minU32(std::uint32_t a, std::uint32_t b) {
        return ((a < b) ? a : b);
    }

    std::vector<std::uint8_t> allocZeros(std::int32_t count) {
        std::vector<std::uint8_t> out = std::vector<std::uint8_t>{};
        std::int32_t i = 0LL;
        while ((i < count))
        {
            out.push_back(0LL);
            i = (i + 1LL);
        }
        return out;
    }

    enum class ColorFormat {
        A8_UNORM = 1,
        B4G4R4A4_UNORM = 22,
        B5G5R5A1_UNORM = 20,
        B5G6R5_UNORM = 19,
        B8G8R8A8_TYPELESS = 47,
        B8G8R8A8_UNORM = 48,
        B8G8R8A8_UNORM_SRGB = 49,
        B8G8R8X8_TYPELESS = 50,
        B8G8R8X8_UNORM = 51,
        B8G8R8X8_UNORM_SRGB = 52,
        B8G8R8_UNORM = 24,
        D16_UNORM = 13,
        D24_UNORM_S8_UINT = 53,
        D32_FLOAT = 29,
        D32_FLOAT_S8X24_UINT = 77,
        R10G10B10A2_TYPELESS = 38,
        R10G10B10A2_UINT = 39,
        R10G10B10A2_UNORM = 40,
        R11G11B10_FLOAT = 37,
        R16G16B16A16_FLOAT = 72,
        R16G16B16A16_SINT = 74,
        R16G16B16A16_SNORM = 76,
        R16G16B16A16_TYPELESS = 71,
        R16G16B16A16_UINT = 73,
        R16G16B16A16_UNORM = 75,
        R16G16B16_FLOAT = 57,
        R16G16B16_SINT = 59,
        R16G16B16_SNORM = 61,
        R16G16B16_TYPELESS = 56,
        R16G16B16_UINT = 58,
        R16G16B16_UNORM = 60,
        R16G16_FLOAT = 32,
        R16G16_SINT = 34,
        R16G16_SNORM = 36,
        R16G16_TYPELESS = 31,
        R16G16_UINT = 33,
        R16G16_UNORM = 35,
        R16_FLOAT = 8,
        R16_SINT = 10,
        R16_SNORM = 12,
        R16_TYPELESS = 7,
        R16_UINT = 9,
        R16_UNORM = 11,
        R24G8_TYPELESS = 30,
        R24_UNORM_X8_TYPELESS = 54,
        R32G32B32A32_FLOAT = 89,
        R32G32B32A32_SINT = 91,
        R32G32B32A32_TYPELESS = 88,
        R32G32B32A32_UINT = 90,
        R32G32B32_FLOAT = 81,
        R32G32B32_SINT = 83,
        R32G32B32_TYPELESS = 80,
        R32G32B32_UINT = 82,
        R32G32_FLOAT = 67,
        R32G32_SINT = 69,
        R32G32_TYPELESS = 66,
        R32G32_UINT = 68,
        R32G8X24_TYPELESS = 70,
        R32_FLOAT = 26,
        R32_FLOAT_X8X24_TYPELESS = 78,
        R32_SINT = 28,
        R32_TYPELESS = 25,
        R32_UINT = 27,
        R4G4B4A4_UNORM = 21,
        R64B64_FLOAT = 85,
        R64B64_SINT = 87,
        R64B64_TYPELESS = 84,
        R64B64_UINT = 86,
        R64_FLOAT = 63,
        R64_SINT = 65,
        R64_TYPELESS = 62,
        R64_UINT = 64,
        R8G8B8A8_SINT = 43,
        R8G8B8A8_SNORM = 46,
        R8G8B8A8_TYPELESS = 41,
        R8G8B8A8_UINT = 42,
        R8G8B8A8_UNORM = 44,
        R8G8B8A8_UNORM_SRGB = 45,
        R8G8B8_UNORM = 23,
        R8G8_SINT = 16,
        R8G8_SNORM = 18,
        R8G8_TYPELESS = 14,
        R8G8_UINT = 15,
        R8G8_UNORM = 17,
        R8_SINT = 4,
        R8_SNORM = 6,
        R8_TYPELESS = 2,
        R8_UINT = 3,
        R8_UNORM = 5,
        Unknown = 0,
        X24_TYPELESS_G8_UINT = 55,
        X32_TYPELESS_G8X24_UINT = 79,
    };

    std::uint32_t colorFormatSize(ColorFormat format) {
        switch (format) {
            case ColorFormat::Unknown: {
                return 0LL;
                break;
            }
            case ColorFormat::A8_UNORM: {
                break;
            }
            case ColorFormat::R8_TYPELESS: {
                break;
            }
            case ColorFormat::R8_UINT: {
                break;
            }
            case ColorFormat::R8_SINT: {
                break;
            }
            case ColorFormat::R8_UNORM: {
                break;
            }
            case ColorFormat::R8_SNORM: {
                return 1LL;
                break;
            }
            case ColorFormat::R16_TYPELESS: {
                break;
            }
            case ColorFormat::R16_FLOAT: {
                break;
            }
            case ColorFormat::R16_UINT: {
                break;
            }
            case ColorFormat::R16_SINT: {
                break;
            }
            case ColorFormat::R16_UNORM: {
                break;
            }
            case ColorFormat::R16_SNORM: {
                break;
            }
            case ColorFormat::D16_UNORM: {
                break;
            }
            case ColorFormat::R8G8_TYPELESS: {
                break;
            }
            case ColorFormat::R8G8_UINT: {
                break;
            }
            case ColorFormat::R8G8_SINT: {
                break;
            }
            case ColorFormat::R8G8_UNORM: {
                break;
            }
            case ColorFormat::R8G8_SNORM: {
                break;
            }
            case ColorFormat::B5G6R5_UNORM: {
                break;
            }
            case ColorFormat::B5G5R5A1_UNORM: {
                break;
            }
            case ColorFormat::R4G4B4A4_UNORM: {
                break;
            }
            case ColorFormat::B4G4R4A4_UNORM: {
                return 2LL;
                break;
            }
            case ColorFormat::R8G8B8_UNORM: {
                break;
            }
            case ColorFormat::B8G8R8_UNORM: {
                return 3LL;
                break;
            }
            case ColorFormat::R32_TYPELESS: {
                break;
            }
            case ColorFormat::R32_FLOAT: {
                break;
            }
            case ColorFormat::R32_UINT: {
                break;
            }
            case ColorFormat::R32_SINT: {
                break;
            }
            case ColorFormat::D32_FLOAT: {
                break;
            }
            case ColorFormat::R24G8_TYPELESS: {
                break;
            }
            case ColorFormat::R16G16_TYPELESS: {
                break;
            }
            case ColorFormat::R16G16_FLOAT: {
                break;
            }
            case ColorFormat::R16G16_UINT: {
                break;
            }
            case ColorFormat::R16G16_SINT: {
                break;
            }
            case ColorFormat::R16G16_UNORM: {
                break;
            }
            case ColorFormat::R16G16_SNORM: {
                break;
            }
            case ColorFormat::R11G11B10_FLOAT: {
                break;
            }
            case ColorFormat::R10G10B10A2_TYPELESS: {
                break;
            }
            case ColorFormat::R10G10B10A2_UINT: {
                break;
            }
            case ColorFormat::R10G10B10A2_UNORM: {
                break;
            }
            case ColorFormat::R8G8B8A8_TYPELESS: {
                break;
            }
            case ColorFormat::R8G8B8A8_UINT: {
                break;
            }
            case ColorFormat::R8G8B8A8_SINT: {
                break;
            }
            case ColorFormat::R8G8B8A8_UNORM: {
                break;
            }
            case ColorFormat::R8G8B8A8_UNORM_SRGB: {
                break;
            }
            case ColorFormat::R8G8B8A8_SNORM: {
                break;
            }
            case ColorFormat::B8G8R8A8_TYPELESS: {
                break;
            }
            case ColorFormat::B8G8R8A8_UNORM: {
                break;
            }
            case ColorFormat::B8G8R8A8_UNORM_SRGB: {
                break;
            }
            case ColorFormat::B8G8R8X8_TYPELESS: {
                break;
            }
            case ColorFormat::B8G8R8X8_UNORM: {
                break;
            }
            case ColorFormat::B8G8R8X8_UNORM_SRGB: {
                break;
            }
            case ColorFormat::D24_UNORM_S8_UINT: {
                break;
            }
            case ColorFormat::R24_UNORM_X8_TYPELESS: {
                break;
            }
            case ColorFormat::X24_TYPELESS_G8_UINT: {
                return 4LL;
                break;
            }
            case ColorFormat::R16G16B16_TYPELESS: {
                break;
            }
            case ColorFormat::R16G16B16_FLOAT: {
                break;
            }
            case ColorFormat::R16G16B16_UINT: {
                break;
            }
            case ColorFormat::R16G16B16_SINT: {
                break;
            }
            case ColorFormat::R16G16B16_UNORM: {
                break;
            }
            case ColorFormat::R16G16B16_SNORM: {
                return 6LL;
                break;
            }
            case ColorFormat::R64_TYPELESS: {
                break;
            }
            case ColorFormat::R64_FLOAT: {
                break;
            }
            case ColorFormat::R64_UINT: {
                break;
            }
            case ColorFormat::R64_SINT: {
                break;
            }
            case ColorFormat::R32G32_TYPELESS: {
                break;
            }
            case ColorFormat::R32G32_FLOAT: {
                break;
            }
            case ColorFormat::R32G32_UINT: {
                break;
            }
            case ColorFormat::R32G32_SINT: {
                break;
            }
            case ColorFormat::R32G8X24_TYPELESS: {
                break;
            }
            case ColorFormat::R16G16B16A16_TYPELESS: {
                break;
            }
            case ColorFormat::R16G16B16A16_FLOAT: {
                break;
            }
            case ColorFormat::R16G16B16A16_UINT: {
                break;
            }
            case ColorFormat::R16G16B16A16_SINT: {
                break;
            }
            case ColorFormat::R16G16B16A16_UNORM: {
                break;
            }
            case ColorFormat::R16G16B16A16_SNORM: {
                break;
            }
            case ColorFormat::D32_FLOAT_S8X24_UINT: {
                break;
            }
            case ColorFormat::R32_FLOAT_X8X24_TYPELESS: {
                break;
            }
            case ColorFormat::X32_TYPELESS_G8X24_UINT: {
                return 8LL;
                break;
            }
            case ColorFormat::R32G32B32_TYPELESS: {
                break;
            }
            case ColorFormat::R32G32B32_FLOAT: {
                break;
            }
            case ColorFormat::R32G32B32_UINT: {
                break;
            }
            case ColorFormat::R32G32B32_SINT: {
                return 12LL;
                break;
            }
            case ColorFormat::R64B64_TYPELESS: {
                break;
            }
            case ColorFormat::R64B64_FLOAT: {
                break;
            }
            case ColorFormat::R64B64_UINT: {
                break;
            }
            case ColorFormat::R64B64_SINT: {
                break;
            }
            case ColorFormat::R32G32B32A32_TYPELESS: {
                break;
            }
            case ColorFormat::R32G32B32A32_FLOAT: {
                break;
            }
            case ColorFormat::R32G32B32A32_UINT: {
                break;
            }
            case ColorFormat::R32G32B32A32_SINT: {
                return 16LL;
                break;
            }
            default: {
                return 0LL;
                break;
            }
        }
    }

    std::uint32_t R4G4B4A4(std::uint32_t r, std::uint32_t g, std::uint32_t b, std::uint32_t a) {
        return (((((r & 15LL) << 12LL) | ((g & 15LL) << 8LL)) | ((b & 15LL) << 4LL)) | (a & 15LL));
    }

    std::uint32_t R4G4B4A4_R(std::uint32_t color) {
        return ((color >> 12LL) & 15LL);
    }

    std::uint32_t R4G4B4A4_G(std::uint32_t color) {
        return ((color >> 8LL) & 15LL);
    }

    std::uint32_t R4G4B4A4_B(std::uint32_t color) {
        return ((color >> 4LL) & 15LL);
    }

    std::uint32_t R4G4B4A4_A(std::uint32_t color) {
        return (color & 15LL);
    }

    std::uint32_t R5G5B5A1(std::uint32_t r, std::uint32_t g, std::uint32_t b, std::uint32_t a) {
        return (((((r & 31LL) << 11LL) | ((g & 31LL) << 6LL)) | ((b & 31LL) << 1LL)) | (a & 1LL));
    }

    std::uint32_t R5G5B5A1_R(std::uint32_t color) {
        return ((color >> 11LL) & 31LL);
    }

    std::uint32_t R5G5B5A1_G(std::uint32_t color) {
        return ((color >> 6LL) & 31LL);
    }

    std::uint32_t R5G5B5A1_B(std::uint32_t color) {
        return ((color >> 1LL) & 31LL);
    }

    std::uint32_t R5G5B5A1_A(std::uint32_t color) {
        return (color & 1LL);
    }

    std::uint32_t R5G5B5X1(std::uint32_t r, std::uint32_t g, std::uint32_t b) {
        return R5G5B5A1(r, g, b, 1LL);
    }

    std::uint32_t R5G5B5X1_R(std::uint32_t color) {
        return R5G5B5A1_R(color);
    }

    std::uint32_t R5G5B5X1_G(std::uint32_t color) {
        return R5G5B5A1_G(color);
    }

    std::uint32_t R5G5B5X1_B(std::uint32_t color) {
        return R5G5B5A1_B(color);
    }

    std::uint32_t R5G6B5(std::uint32_t r, std::uint32_t g, std::uint32_t b) {
        return ((((r & 31LL) << 11LL) | ((g & 63LL) << 5LL)) | (b & 31LL));
    }

    std::uint32_t R5G6B5_R(std::uint32_t color) {
        return ((color >> 11LL) & 31LL);
    }

    std::uint32_t R5G6B5_G(std::uint32_t color) {
        return ((color >> 5LL) & 63LL);
    }

    std::uint32_t R5G6B5_B(std::uint32_t color) {
        return (color & 31LL);
    }

    std::uint32_t R8G8B8A8(std::uint32_t r, std::uint32_t g, std::uint32_t b, std::uint32_t a) {
        return (((((r & 255LL) << 24LL) | ((g & 255LL) << 16LL)) | ((b & 255LL) << 8LL)) | (a & 255LL));
    }

    std::uint32_t R8G8B8A8_R(std::uint32_t color) {
        return ((color >> 24LL) & 255LL);
    }

    std::uint32_t R8G8B8A8_G(std::uint32_t color) {
        return ((color >> 16LL) & 255LL);
    }

    std::uint32_t R8G8B8A8_B(std::uint32_t color) {
        return ((color >> 8LL) & 255LL);
    }

    std::uint32_t R8G8B8A8_A(std::uint32_t color) {
        return (color & 255LL);
    }

    std::uint32_t R8G8B8X8(std::uint32_t r, std::uint32_t g, std::uint32_t b) {
        return R8G8B8A8(r, g, b, 255LL);
    }

    std::uint32_t R8G8B8X8_R(std::uint32_t color) {
        return R8G8B8A8_R(color);
    }

    std::uint32_t R8G8B8X8_G(std::uint32_t color) {
        return R8G8B8A8_G(color);
    }

    std::uint32_t R8G8B8X8_B(std::uint32_t color) {
        return R8G8B8A8_B(color);
    }

    std::uint64_t R16G16B16A16(std::uint64_t r, std::uint64_t g, std::uint64_t b, std::uint64_t a) {
        return (((((r & 65535LL) << 48LL) | ((g & 65535LL) << 32LL)) | ((b & 65535LL) << 16LL)) | (a & 65535LL));
    }

    std::uint64_t R16G16B16A16_R(std::uint64_t color) {
        return ((color >> 48LL) & 65535LL);
    }

    std::uint64_t R16G16B16A16_G(std::uint64_t color) {
        return ((color >> 32LL) & 65535LL);
    }

    std::uint64_t R16G16B16A16_B(std::uint64_t color) {
        return ((color >> 16LL) & 65535LL);
    }

    std::uint64_t R16G16B16A16_A(std::uint64_t color) {
        return (color & 65535LL);
    }

    struct ColorMap {
        std::uint32_t width = 0LL;
        std::uint32_t height = 0LL;
        ColorFormat format = ColorFormat::Unknown;
        std::vector<std::uint8_t> data = std::vector<std::uint8_t>{};
        ColorMap() = default;
        ColorMap(std::uint32_t width_, std::uint32_t height_, ColorFormat format_, std::vector<std::uint8_t> data_) : width(width_), height(height_), format(format_), data(data_) {}
        ColorMap getArea(std::uint32_t x, std::uint32_t y, std::uint32_t w, std::uint32_t h) {
            ColorMap out = colorMapFromFormat(w, h, (*this).format);
            if (((x < (*this).width) && (y < (*this).height)))
            {
                const std::uint32_t bpp = colorFormatSize((*this).format);
                const std::uint32_t cw = minU32(((*this).width - x), w);
                const std::uint32_t ch = minU32(((*this).height - y), h);
                const std::int32_t row = static_cast<std::int32_t>((cw * bpp));
                std::uint32_t i = 0LL;
                while ((i < ch))
                {
                    const std::int32_t srcStart = static_cast<std::int32_t>(((((y + i) * (*this).width) + x) * bpp));
                    const std::int32_t dstStart = static_cast<std::int32_t>(((i * w) * bpp));
                    std::int32_t b = 0LL;
                    while ((b < row))
                    {
                        out.data[(dstStart + b)] = (*this).data[(srcStart + b)];
                        b = (b + 1LL);
                    }
                    i = (i + 1LL);
                }
            }
            return out;
        }
        void setArea(std::uint32_t x, std::uint32_t y, ColorMap src) {
            if ((((x >= (*this).width) || (y >= (*this).height)) || (src.format != (*this).format)))
            {
                return;
            }
            const std::uint32_t bpp = colorFormatSize((*this).format);
            const std::uint32_t cw = minU32(((*this).width - x), src.width);
            const std::uint32_t ch = minU32(((*this).height - y), src.height);
            const std::int32_t row = static_cast<std::int32_t>((cw * bpp));
            std::uint32_t i = 0LL;
            while ((i < ch))
            {
                const std::int32_t dstStart = static_cast<std::int32_t>(((((y + i) * (*this).width) + x) * bpp));
                const std::int32_t srcStart = static_cast<std::int32_t>(((i * src.width) * bpp));
                std::int32_t b = 0LL;
                while ((b < row))
                {
                    (*this).data[(dstStart + b)] = src.data[(srcStart + b)];
                    b = (b + 1LL);
                }
                i = (i + 1LL);
            }
        }
        void clear() {
            (*this).data.clear();
            (*this).width = 0LL;
            (*this).height = 0LL;
            (*this).format = ColorFormat::Unknown;
        }
    };

    ColorMap colorMapFromFormat(std::uint32_t width, std::uint32_t height, ColorFormat format) {
        const std::uint32_t bytes = ((width * height) * colorFormatSize(format));
        return ColorMap(width, height, format, allocZeros(static_cast<std::int32_t>(bytes)));
    }

    ColorMap colorMapFromData(std::uint32_t width, std::uint32_t height, ColorFormat format, std::vector<std::uint8_t> data) {
        ColorMap out = colorMapFromFormat(width, height, format);
        const std::int32_t n = static_cast<std::int32_t>(out.data.size());
        const std::int32_t m = ((static_cast<std::int32_t>(data.size()) < n) ? static_cast<std::int32_t>(data.size()) : n);
        std::int32_t i = 0LL;
        while ((i < m))
        {
            out.data[i] = data[i];
            i = (i + 1LL);
        }
        return out;
    }


    // Generated from eokas module: eokas.base.hom
    enum class HomType {
        Array = 4,
        Boolean = 2,
        Null = 0,
        Number = 1,
        Object = 5,
        String = 3,
    };

    struct HomNode {
        HomType kind = HomType::Null;
        double number = 0;
        bool boolean = false;
        std::string text = std::string("", 0);
        std::vector<HomNode> items = std::vector<HomNode>{};
        std::vector<std::string> memberKeys = std::vector<std::string>{};
        std::vector<HomNode> memberValues = std::vector<HomNode>{};
        HomNode() = default;
        HomNode(HomType kind_, double number_, bool boolean_, std::string text_, std::vector<HomNode> items_, std::vector<std::string> memberKeys_, std::vector<HomNode> memberValues_) : kind(kind_), number(number_), boolean(boolean_), text(text_), items(items_), memberKeys(memberKeys_), memberValues(memberValues_) {}
        HomType type() {
            return (*this).kind;
        }
        bool isNull() {
            return ((*this).kind == HomType::Null);
        }
        bool isNumber() {
            return ((*this).kind == HomType::Number);
        }
        bool isBoolean() {
            return ((*this).kind == HomType::Boolean);
        }
        bool isString() {
            return ((*this).kind == HomType::String);
        }
        bool isArray() {
            return ((*this).kind == HomType::Array);
        }
        bool isObject() {
            return ((*this).kind == HomType::Object);
        }
        double asNumber() {
            if (((*this).kind != HomType::Number))
            {
                return 0;
            }
            return (*this).number;
        }
        bool asBoolean() {
            return (((*this).kind == HomType::Boolean) && (*this).boolean);
        }
        std::string asString() {
            if (((*this).kind != HomType::String))
            {
                return std::string("", 0);
            }
            return (*this).text;
        }
        HomNode getAt(std::int32_t index) {
            if (((*this).kind != HomType::Array))
            {
                return HomNode(HomType::Null, 0, false, std::string("", 0), std::vector<HomNode>{}, std::vector<std::string>{}, std::vector<HomNode>{});
            }
            if (((index < 0LL) || (index >= static_cast<std::int32_t>((*this).items.size()))))
            {
                return HomNode(HomType::Null, 0, false, std::string("", 0), std::vector<HomNode>{}, std::vector<std::string>{}, std::vector<HomNode>{});
            }
            return (*this).items[index];
        }
        void setAt(std::int32_t index, HomNode item) {
            if (((*this).kind != HomType::Array))
            {
                return;
            }
            if (((index < 0LL) || (index >= static_cast<std::int32_t>((*this).items.size()))))
            {
                return;
            }
            (*this).items[index] = item;
        }
        void add(HomNode item) {
            if (((*this).kind != HomType::Array))
            {
                return;
            }
            (*this).items.push_back(item);
        }
        HomNode get(std::string key) {
            if (((*this).kind != HomType::Object))
            {
                return HomNode(HomType::Null, 0, false, std::string("", 0), std::vector<HomNode>{}, std::vector<std::string>{}, std::vector<HomNode>{});
            }
            std::int32_t i = 0LL;
            const std::int32_t n = static_cast<std::int32_t>((*this).memberKeys.size());
            while ((i < n))
            {
                if (((*this).memberKeys[i] == key))
                {
                    return (*this).memberValues[i];
                }
                i = (i + 1LL);
            }
            return HomNode(HomType::Null, 0, false, std::string("", 0), std::vector<HomNode>{}, std::vector<std::string>{}, std::vector<HomNode>{});
        }
        void set(std::string key, HomNode item) {
            if (((*this).kind != HomType::Object))
            {
                return;
            }
            std::int32_t i = 0LL;
            const std::int32_t n = static_cast<std::int32_t>((*this).memberKeys.size());
            while ((i < n))
            {
                if (((*this).memberKeys[i] == key))
                {
                    (*this).memberValues[i] = item;
                    return;
                }
                i = (i + 1LL);
            }
            (*this).memberKeys.push_back(key);
            (*this).memberValues.push_back(item);
        }
    };

    HomNode homNull() {
        return HomNode(HomType::Null, 0, false, std::string("", 0), std::vector<HomNode>{}, std::vector<std::string>{}, std::vector<HomNode>{});
    }

    HomNode homNumber(double n) {
        return HomNode(HomType::Number, n, false, std::string("", 0), std::vector<HomNode>{}, std::vector<std::string>{}, std::vector<HomNode>{});
    }

    HomNode homBoolean(bool flag) {
        return HomNode(HomType::Boolean, 0, flag, std::string("", 0), std::vector<HomNode>{}, std::vector<std::string>{}, std::vector<HomNode>{});
    }

    HomNode homString(std::string s) {
        return HomNode(HomType::String, 0, false, s, std::vector<HomNode>{}, std::vector<std::string>{}, std::vector<HomNode>{});
    }

    HomNode homArray() {
        return HomNode(HomType::Array, 0, false, std::string("", 0), std::vector<HomNode>{}, std::vector<std::string>{}, std::vector<HomNode>{});
    }

    HomNode homObject() {
        return HomNode(HomType::Object, 0, false, std::string("", 0), std::vector<HomNode>{}, std::vector<std::string>{}, std::vector<HomNode>{});
    }


    // Generated from eokas module: eokas.base.json
    std::int32_t findCommentEnd(std::string source, std::int32_t from) {
        const std::int32_t n = static_cast<std::int32_t>(source.size());
        std::int32_t i = from;
        while (((i + 1LL) < n))
        {
            if (((eokas_string_at(source, static_cast<std::uint32_t>(i)) == '*') && (eokas_string_at(source, static_cast<std::uint32_t>((i + 1LL))) == '/')))
            {
                return i;
            }
            i = (i + 1LL);
        }
        return (0LL - 1LL);
    }

    struct JsonParser {
        std::string source = std::string("", 0);
        std::int32_t position = 0LL;
        JsonParser() = default;
        JsonParser(std::string source_, std::int32_t position_) : source(source_), position(position_) {}
        char nextChar() {
            if (((*this).position >= static_cast<std::int32_t>((*this).source.size())))
            {
                (*this).position = ((*this).position + 1LL);
                return '\0';
            }
            const char c = eokas_string_at((*this).source, static_cast<std::uint32_t>((*this).position));
            (*this).position = ((*this).position + 1LL);
            return c;
        }
        void skipToEndOfLine() {
            char c = (*this).nextChar();
            while ((c != '\0'))
            {
                if (((c == '\r') || (c == '\n')))
                {
                    return;
                }
                c = (*this).nextChar();
            }
        }
        char nextCleanChar() {
            char c = (*this).nextChar();
            while ((c != '\0'))
            {
                switch (c) {
                    case ' ': {
                        break;
                        break;
                    }
                    case '\t': {
                        break;
                        break;
                    }
                    case '\n': {
                        break;
                        break;
                    }
                    case '\r': {
                        break;
                        break;
                    }
                    case '#': {
                        (*this).skipToEndOfLine();
                        break;
                        break;
                    }
                    case '/': {
                        {
                            const char next = (*this).nextChar();
                            if ((next == '*'))
                            {
                                const std::int32_t commentEnd = findCommentEnd((*this).source, (*this).position);
                                if ((commentEnd < 0LL))
                                {
                                    return '\0';
                                }
                                (*this).position = (commentEnd + 2LL);
                            }
                            else
                            {
                                if ((next == '/'))
                                {
                                    (*this).skipToEndOfLine();
                                }
                                else
                                {
                                    return c;
                                }
                            }
                        }
                        break;
                        break;
                    }
                    default: {
                        return c;
                        break;
                    }
                }
                c = (*this).nextChar();
            }
            return '\0';
        }
        char escapeChar() {
            const char c = (*this).nextChar();
            if ((c == 'u'))
            {
                if ((((*this).position + 4LL) >= static_cast<std::int32_t>((*this).source.size())))
                {
                    return ' ';
                }
                (*this).position = ((*this).position + 4LL);
                return ' ';
            }
            if ((c == 'a'))
            {
                return '\a';
            }
            if ((c == 'b'))
            {
                return '\b';
            }
            if ((c == 'f'))
            {
                return '\f';
            }
            if ((c == 't'))
            {
                return '\t';
            }
            if ((c == 'n'))
            {
                return '\n';
            }
            if ((c == 'r'))
            {
                return '\r';
            }
            if ((c == 'v'))
            {
                return '\v';
            }
            return c;
        }
        std::string nextIdentifier(char first) {
            std::string str = std::string(1, first);
            char c = (*this).nextChar();
            while (eokas_char_is_alpha_number(c))
            {
                str = (str + std::string(1, c));
                c = (*this).nextChar();
            }
            (*this).position = ((*this).position - 1LL);
            return str;
        }
        HomNode nextString(char quote) {
            std::string str = std::string("", 0);
            std::int32_t start = (*this).position;
            char c = (*this).nextChar();
            while ((c != '\0'))
            {
                if ((c == quote))
                {
                    str = (str + eokas_string_slice((*this).source, start, (((*this).position - start) - 1LL)));
                    return homString(str);
                }
                if ((c == '\\'))
                {
                    str = (str + eokas_string_slice((*this).source, start, (((*this).position - start) - 1LL)));
                    str = (str + std::string(1, (*this).escapeChar()));
                    start = (*this).position;
                }
                c = (*this).nextChar();
            }
            return HomNode(HomType::Null, 0, false, std::string("", 0), std::vector<HomNode>{}, std::vector<std::string>{}, std::vector<HomNode>{});
        }
        HomNode nextNumber(char first) {
            std::string str = std::string(1, first);
            if (((first != '+') && (first != '-')))
            {
                char c = (*this).nextChar();
                if ((c == '.'))
                {
                    str = (str + std::string(1, c));
                    c = (*this).nextChar();
                    while (eokas_char_is_number(c))
                    {
                        str = (str + std::string(1, c));
                        c = (*this).nextChar();
                    }
                }
                else
                {
                    while (eokas_char_is_number(c))
                    {
                        str = (str + std::string(1, c));
                        c = (*this).nextChar();
                    }
                    if ((c == '.'))
                    {
                        str = (str + std::string(1, c));
                        c = (*this).nextChar();
                    }
                    while (eokas_char_is_number(c))
                    {
                        str = (str + std::string(1, c));
                        c = (*this).nextChar();
                    }
                }
            }
            else
            {
                char c = (*this).nextChar();
                while (eokas_char_is_number(c))
                {
                    str = (str + std::string(1, c));
                    c = (*this).nextChar();
                }
                if ((c == '.'))
                {
                    str = (str + std::string(1, c));
                    c = (*this).nextChar();
                }
                while (eokas_char_is_number(c))
                {
                    str = (str + std::string(1, c));
                    c = (*this).nextChar();
                }
            }
            (*this).position = ((*this).position - 1LL);
            return homNumber(stringToF64(str.c_str()));
        }
        std::string nextName() {
            const char c = (*this).nextCleanChar();
            if ((c == '\0'))
            {
                return std::string("", 0);
            }
            if (((c == '\'') || (c == '"')))
            {
                return (*this).nextString(c).asString();
            }
            if (eokas_char_is_alpha_(c))
            {
                return (*this).nextIdentifier(c);
            }
            return std::string("", 0);
        }
        HomNode nextArray() {
            HomNode list = homArray();
            const char first = (*this).nextCleanChar();
            if ((first == ']'))
            {
                return list;
            }
            (*this).position = ((*this).position - 1LL);
            while (true)
            {
                const HomNode value = (*this).nextValue();
                list.add(value);
                const char c = (*this).nextCleanChar();
                if ((c == ']'))
                {
                    return list;
                }
                if ((c == ','))
                {
                    continue;
                }
                return HomNode(HomType::Null, 0, false, std::string("", 0), std::vector<HomNode>{}, std::vector<std::string>{}, std::vector<HomNode>{});
            }
            return HomNode(HomType::Null, 0, false, std::string("", 0), std::vector<HomNode>{}, std::vector<std::string>{}, std::vector<HomNode>{});
        }
        HomNode nextObject() {
            HomNode object = homObject();
            const char first = (*this).nextCleanChar();
            if ((first == '}'))
            {
                return object;
            }
            else
            {
                if ((first != '\0'))
                {
                    (*this).position = ((*this).position - 1LL);
                }
            }
            while (true)
            {
                const std::string name = (*this).nextName();
                const char separator = (*this).nextCleanChar();
                if (((separator != ':') && (separator != '=')))
                {
                    return HomNode(HomType::Null, 0, false, std::string("", 0), std::vector<HomNode>{}, std::vector<std::string>{}, std::vector<HomNode>{});
                }
                if ((((*this).position < static_cast<std::int32_t>((*this).source.size())) && (eokas_string_at((*this).source, static_cast<std::uint32_t>((*this).position)) == '>')))
                {
                    (*this).position = ((*this).position + 1LL);
                }
                const HomNode node = (*this).nextValue();
                object.set(name, node);
                const char c = (*this).nextCleanChar();
                if ((c == '}'))
                {
                    return object;
                }
                if (((c == ';') || (c == ',')))
                {
                    continue;
                }
                return HomNode(HomType::Null, 0, false, std::string("", 0), std::vector<HomNode>{}, std::vector<std::string>{}, std::vector<HomNode>{});
            }
            return HomNode(HomType::Null, 0, false, std::string("", 0), std::vector<HomNode>{}, std::vector<std::string>{}, std::vector<HomNode>{});
        }
        HomNode nextValue() {
            const char c = (*this).nextCleanChar();
            switch (c) {
                case '[': {
                    return (*this).nextArray();
                    break;
                }
                case '{': {
                    return (*this).nextObject();
                    break;
                }
                case '\'': {
                    return (*this).nextString(c);
                    break;
                }
                case '"': {
                    return (*this).nextString(c);
                    break;
                }
                default: {
                    break;
                    break;
                }
            }
            if (((eokas_char_is_number(c) || (c == '+')) || (c == '-')))
            {
                return (*this).nextNumber(c);
            }
            if (eokas_char_is_alpha_(c))
            {
                const std::int32_t start = (*this).position;
                const std::string identifier = (*this).nextIdentifier(c);
                if ((identifier == std::string("true", 4)))
                {
                    return homBoolean(true);
                }
                if ((identifier == std::string("false", 5)))
                {
                    return homBoolean(false);
                }
                if ((identifier == std::string("null", 4)))
                {
                    return HomNode(HomType::Null, 0, false, std::string("", 0), std::vector<HomNode>{}, std::vector<std::string>{}, std::vector<HomNode>{});
                }
                (*this).position = start;
            }
            return HomNode(HomType::Null, 0, false, std::string("", 0), std::vector<HomNode>{}, std::vector<std::string>{}, std::vector<HomNode>{});
        }
    };

    struct JsonChecker {
        std::string source = std::string("", 0);
        std::int32_t position = 0LL;
        bool ok = true;
        JsonChecker() = default;
        JsonChecker(std::string source_, std::int32_t position_, bool ok_) : source(source_), position(position_), ok(ok_) {}
        void fail() {
            (*this).ok = false;
        }
        char nextChar() {
            if (((*this).position >= static_cast<std::int32_t>((*this).source.size())))
            {
                (*this).position = ((*this).position + 1LL);
                return '\0';
            }
            const char c = eokas_string_at((*this).source, static_cast<std::uint32_t>((*this).position));
            (*this).position = ((*this).position + 1LL);
            return c;
        }
        void skipToEndOfLine() {
            char c = (*this).nextChar();
            while ((c != '\0'))
            {
                if (((c == '\r') || (c == '\n')))
                {
                    return;
                }
                c = (*this).nextChar();
            }
        }
        char nextCleanChar() {
            char c = (*this).nextChar();
            while ((c != '\0'))
            {
                switch (c) {
                    case ' ': {
                        break;
                        break;
                    }
                    case '\t': {
                        break;
                        break;
                    }
                    case '\n': {
                        break;
                        break;
                    }
                    case '\r': {
                        break;
                        break;
                    }
                    case '#': {
                        (*this).skipToEndOfLine();
                        break;
                        break;
                    }
                    case '/': {
                        {
                            const char next = (*this).nextChar();
                            if ((next == '*'))
                            {
                                const std::int32_t commentEnd = findCommentEnd((*this).source, (*this).position);
                                if ((commentEnd < 0LL))
                                {
                                    (*this).fail();
                                    return '\0';
                                }
                                (*this).position = (commentEnd + 2LL);
                            }
                            else
                            {
                                if ((next == '/'))
                                {
                                    (*this).skipToEndOfLine();
                                }
                                else
                                {
                                    return c;
                                }
                            }
                        }
                        break;
                        break;
                    }
                    default: {
                        return c;
                        break;
                    }
                }
                c = (*this).nextChar();
            }
            return '\0';
        }
        char escapeChar() {
            const char c = (*this).nextChar();
            if ((c == 'u'))
            {
                if ((((*this).position + 4LL) >= static_cast<std::int32_t>((*this).source.size())))
                {
                    (*this).fail();
                    return ' ';
                }
                (*this).position = ((*this).position + 4LL);
                return ' ';
            }
            if ((c == 'a'))
            {
                return '\a';
            }
            if ((c == 'b'))
            {
                return '\b';
            }
            if ((c == 'f'))
            {
                return '\f';
            }
            if ((c == 't'))
            {
                return '\t';
            }
            if ((c == 'n'))
            {
                return '\n';
            }
            if ((c == 'r'))
            {
                return '\r';
            }
            if ((c == 'v'))
            {
                return '\v';
            }
            return c;
        }
        void consumeString(char quote) {
            char c = (*this).nextChar();
            while ((c != '\0'))
            {
                if ((c == quote))
                {
                    return;
                }
                if ((c == '\\'))
                {
                    (*this).escapeChar();
                }
                c = (*this).nextChar();
            }
            (*this).fail();
        }
        std::string nextIdentifier(char first) {
            std::string str = std::string(1, first);
            char c = (*this).nextChar();
            while (eokas_char_is_alpha_number(c))
            {
                str = (str + std::string(1, c));
                c = (*this).nextChar();
            }
            (*this).position = ((*this).position - 1LL);
            return str;
        }
        void consumeNumber(char first) {
            if (((first != '+') && (first != '-')))
            {
                char c = (*this).nextChar();
                if ((c == '.'))
                {
                    c = (*this).nextChar();
                    while (eokas_char_is_number(c))
                    {
                        c = (*this).nextChar();
                    }
                }
                else
                {
                    while (eokas_char_is_number(c))
                    {
                        c = (*this).nextChar();
                    }
                    if ((c == '.'))
                    {
                        c = (*this).nextChar();
                    }
                    while (eokas_char_is_number(c))
                    {
                        c = (*this).nextChar();
                    }
                }
            }
            else
            {
                char c = (*this).nextChar();
                while (eokas_char_is_number(c))
                {
                    c = (*this).nextChar();
                }
                if ((c == '.'))
                {
                    c = (*this).nextChar();
                }
                while (eokas_char_is_number(c))
                {
                    c = (*this).nextChar();
                }
            }
            (*this).position = ((*this).position - 1LL);
        }
        void consumeName() {
            const char c = (*this).nextCleanChar();
            if ((c == '\0'))
            {
                (*this).fail();
                return;
            }
            if (((c == '\'') || (c == '"')))
            {
                (*this).consumeString(c);
                return;
            }
            if (eokas_char_is_alpha_(c))
            {
                (*this).nextIdentifier(c);
                return;
            }
            (*this).fail();
        }
        void consumeValue() {
            if ((!(*this).ok))
            {
                return;
            }
            const char c = (*this).nextChar();
            switch (c) {
                case '[': {
                    (*this).consumeArray();
                    break;
                    break;
                }
                case '{': {
                    (*this).consumeObject();
                    break;
                    break;
                }
                case '\'': {
                    (*this).consumeString(c);
                    break;
                    break;
                }
                case '"': {
                    (*this).consumeString(c);
                    break;
                    break;
                }
                default: {
                    if (((eokas_char_is_number(c) || (c == '+')) || (c == '-')))
                    {
                        (*this).consumeNumber(c);
                    }
                    else
                    {
                        if (eokas_char_is_alpha_(c))
                        {
                            const std::int32_t start = ((*this).position - 1LL);
                            const std::string identifier = (*this).nextIdentifier(c);
                            if ((((identifier == std::string("true", 4)) || (identifier == std::string("false", 5))) || (identifier == std::string("null", 4))))
                            {
                                return;
                            }
                            (*this).position = start;
                            (*this).fail();
                        }
                        else
                        {
                            (*this).position = ((*this).position - 1LL);
                            (*this).fail();
                        }
                    }
                    break;
                    break;
                }
            }
        }
        void consumeArray() {
            if ((!(*this).ok))
            {
                return;
            }
            const char first = (*this).nextCleanChar();
            if ((first == ']'))
            {
                return;
            }
            if ((first == '\0'))
            {
                (*this).fail();
                return;
            }
            (*this).position = ((*this).position - 1LL);
            while ((*this).ok)
            {
                (*this).consumeValue();
                if ((!(*this).ok))
                {
                    return;
                }
                const char c = (*this).nextCleanChar();
                if ((c == ']'))
                {
                    return;
                }
                if ((c == ','))
                {
                    continue;
                }
                (*this).fail();
                return;
            }
        }
        void consumeObject() {
            if ((!(*this).ok))
            {
                return;
            }
            const char first = (*this).nextCleanChar();
            if ((first == '}'))
            {
                return;
            }
            else
            {
                if ((first != '\0'))
                {
                    (*this).position = ((*this).position - 1LL);
                }
            }
            while ((*this).ok)
            {
                (*this).consumeName();
                if ((!(*this).ok))
                {
                    return;
                }
                const char separator = (*this).nextCleanChar();
                if (((separator != ':') && (separator != '=')))
                {
                    (*this).fail();
                    return;
                }
                if ((((*this).position < static_cast<std::int32_t>((*this).source.size())) && (eokas_string_at((*this).source, static_cast<std::uint32_t>((*this).position)) == '>')))
                {
                    (*this).position = ((*this).position + 1LL);
                }
                (*this).consumeValue();
                if ((!(*this).ok))
                {
                    return;
                }
                const char c = (*this).nextCleanChar();
                if ((c == '}'))
                {
                    return;
                }
                if (((c == ';') || (c == ',')))
                {
                    continue;
                }
                (*this).fail();
                return;
            }
        }
    };

    std::string jsonStringify(HomNode json) {
        const std::string quote = std::string("\"", 1);
        switch (json.kind) {
            case HomType::Null: {
                return std::string("null", 4);
                break;
            }
            case HomType::Number: {
                return eokas_string_from_cstr(f64ToString(json.asNumber()));
                break;
            }
            case HomType::Boolean: {
                if (json.asBoolean())
                {
                    return std::string("true", 4);
                }
                return std::string("false", 5);
                break;
            }
            case HomType::String: {
                return ((quote + json.asString()) + quote);
                break;
            }
            case HomType::Array: {
                {
                    std::string str = std::string("[", 1);
                    bool first = true;
                    std::int32_t i = 0LL;
                    const std::int32_t n = static_cast<std::int32_t>(json.items.size());
                    while ((i < n))
                    {
                        if ((!first))
                        {
                            str = (str + std::string(", ", 2));
                        }
                        first = false;
                        str = (str + jsonStringify(json.items[i]));
                        i = (i + 1LL);
                    }
                    return (str + std::string("]", 1));
                }
                break;
            }
            case HomType::Object: {
                {
                    std::string str = std::string("{", 1);
                    bool first = true;
                    std::int32_t i = 0LL;
                    const std::int32_t n = static_cast<std::int32_t>(json.memberKeys.size());
                    while ((i < n))
                    {
                        if ((!first))
                        {
                            str = (str + std::string(", ", 2));
                        }
                        first = false;
                        str = ((((str + quote) + json.memberKeys[i]) + std::string("\":", 2)) + jsonStringify(json.memberValues[i]));
                        i = (i + 1LL);
                    }
                    return (str + std::string("}", 1));
                }
                break;
            }
            default: {
                return std::string("", 0);
                break;
            }
        }
    }

    HomNode jsonParse(std::string source) {
        JsonParser parser = JsonParser(source, 0LL);
        return parser.nextValue();
    }

    bool jsonIsValid(std::string source) {
        if ((static_cast<std::int32_t>(source.size()) == 0LL))
        {
            return true;
        }
        JsonChecker checker = JsonChecker(source, 0LL, true);
        checker.consumeValue();
        if ((!checker.ok))
        {
            return false;
        }
        const char c = checker.nextCleanChar();
        return (c == '\0');
    }


    // Generated from eokas module: eokas.base.time
    const std::int64_t US_COUNT_PER_MS = 1000LL;

    const std::int64_t US_COUNT_PER_SECOND = 1000000LL;

    const std::int64_t US_COUNT_PER_MINUTE = 60000000LL;

    const std::int64_t US_COUNT_PER_HOUR = 3600000000LL;

    const std::int64_t US_COUNT_PER_DAY = 86400000000LL;

    const std::int64_t I64_MAX = 9223372036854775807LL;

    const std::int64_t DAY_SECS = 86400LL;

    struct CivilTime {
        std::int64_t year = 1970LL;
        std::int64_t month = 1LL;
        std::int64_t date = 1LL;
        std::int64_t day = 4LL;
        std::int64_t hours = 0LL;
        std::int64_t minutes = 0LL;
        std::int64_t seconds = 0LL;
        CivilTime() = default;
        CivilTime(std::int64_t year_, std::int64_t month_, std::int64_t date_, std::int64_t day_, std::int64_t hours_, std::int64_t minutes_, std::int64_t seconds_) : year(year_), month(month_), date(date_), day(day_), hours(hours_), minutes(minutes_), seconds(seconds_) {}
    };

    std::int64_t daysFromCivilTime(std::int64_t year, std::int64_t month, std::int64_t date) {
        const std::int64_t y = ((month <= 2LL) ? (year - 1LL) : year);
        const std::int64_t era = ((y >= 0LL) ? (y / 400LL) : ((y - 399LL) / 400LL));
        const std::int64_t yoe = (y - (era * 400LL));
        const std::int64_t doy = (((((153LL * (month + ((month > 2LL) ? (0LL - 3LL) : 9LL))) + 2LL) / 5LL) + date) - 1LL);
        const std::int64_t doe = ((((yoe * 365LL) + (yoe / 4LL)) - (yoe / 100LL)) + doy);
        return (((era * 146097LL) + doe) - 719468LL);
    }

    std::int64_t daysSinceEpoch(std::int64_t unix) {
        const std::int64_t q = (unix / DAY_SECS);
        const std::int64_t r = (unix % DAY_SECS);
        if ((r < 0LL))
        {
            return (q - 1LL);
        }
        return q;
    }

    std::int64_t secondsInDay(std::int64_t unix) {
        std::int64_t rem = (unix % DAY_SECS);
        if ((rem < 0LL))
        {
            rem = (rem + DAY_SECS);
        }
        return rem;
    }

    CivilTime civilTimeFromTimestamp(std::int64_t unix) {
        const std::int64_t z = (daysSinceEpoch(unix) + 719468LL);
        const std::int64_t era = ((z >= 0LL) ? (z / 146097LL) : ((z - 146096LL) / 146097LL));
        const std::int64_t doe = (z - (era * 146097LL));
        const std::int64_t yoe = ((((doe - (doe / 1460LL)) + (doe / 36524LL)) - (doe / 146096LL)) / 365LL);
        const std::int64_t y = (yoe + (era * 400LL));
        const std::int64_t doy = (doe - (((365LL * yoe) + (yoe / 4LL)) - (yoe / 100LL)));
        const std::int64_t mp = (((5LL * doy) + 2LL) / 153LL);
        const std::int64_t d = ((doy - (((153LL * mp) + 2LL) / 5LL)) + 1LL);
        const std::int64_t m = ((mp < 10LL) ? (mp + 3LL) : (mp - 9LL));
        const std::int64_t yy = ((m <= 2LL) ? (y + 1LL) : y);
        const std::int64_t secondsOfDay = secondsInDay(unix);
        std::int64_t weekday = ((daysSinceEpoch(unix) + 4LL) % 7LL);
        if ((weekday < 0LL))
        {
            weekday = (weekday + 7LL);
        }
        return CivilTime(yy, m, d, weekday, (secondsOfDay / 3600LL), ((secondsOfDay % 3600LL) / 60LL), (secondsOfDay % 60LL));
    }

    struct TimeSpan : public Add<TimeSpan>, public Sub<TimeSpan>, public Equals<TimeSpan>, public Compare<TimeSpan> {
        std::int64_t usecs = 0LL;
        TimeSpan() = default;
        TimeSpan(std::int64_t usecs_) : usecs(usecs_) {}
        TimeSpan add(TimeSpan rhs) override {
            return TimeSpan(((*this).usecs + rhs.usecs));
        }
        TimeSpan sub(TimeSpan rhs) override {
            return TimeSpan(((*this).usecs - rhs.usecs));
        }
        bool equals(TimeSpan rhs) override {
            return ((*this).usecs == rhs.usecs);
        }
        std::int32_t compare(TimeSpan rhs) override {
            if (((*this).usecs < rhs.usecs))
            {
                return (0LL - 1LL);
            }
            if (((*this).usecs > rhs.usecs))
            {
                return 1LL;
            }
            return 0LL;
        }
        std::int64_t dayPart() {
            return ((*this).usecs / US_COUNT_PER_DAY);
        }
        std::int64_t hourPart() {
            return (((*this).usecs % US_COUNT_PER_DAY) / US_COUNT_PER_HOUR);
        }
        std::int64_t minutePart() {
            return ((((*this).usecs % US_COUNT_PER_DAY) % US_COUNT_PER_HOUR) / US_COUNT_PER_MINUTE);
        }
        std::int64_t secondPart() {
            return (((((*this).usecs % US_COUNT_PER_DAY) % US_COUNT_PER_HOUR) % US_COUNT_PER_MINUTE) / US_COUNT_PER_SECOND);
        }
        std::int64_t millisecondPart() {
            return ((((((*this).usecs % US_COUNT_PER_DAY) % US_COUNT_PER_HOUR) % US_COUNT_PER_MINUTE) % US_COUNT_PER_SECOND) / US_COUNT_PER_MS);
        }
        std::int64_t microsecondPart() {
            return ((*this).usecs % US_COUNT_PER_MS);
        }
        std::int64_t totalDays() {
            std::int64_t result = ((*this).usecs / US_COUNT_PER_DAY);
            if ((((*this).usecs % US_COUNT_PER_DAY) > 0LL))
            {
                result = (result + 1LL);
            }
            return result;
        }
        std::int64_t totalHours() {
            std::int64_t result = ((*this).usecs / US_COUNT_PER_HOUR);
            if ((((*this).usecs % US_COUNT_PER_HOUR) > 0LL))
            {
                result = (result + 1LL);
            }
            return result;
        }
        std::int64_t totalMinutes() {
            std::int64_t result = ((*this).usecs / US_COUNT_PER_MINUTE);
            if ((((*this).usecs % US_COUNT_PER_MINUTE) > 0LL))
            {
                result = (result + 1LL);
            }
            return result;
        }
        std::int64_t totalSeconds() {
            std::int64_t result = ((*this).usecs / US_COUNT_PER_SECOND);
            if ((((*this).usecs % US_COUNT_PER_SECOND) > 0LL))
            {
                result = (result + 1LL);
            }
            return result;
        }
        std::int64_t totalMilliseconds() {
            std::int64_t result = ((*this).usecs / US_COUNT_PER_MS);
            if ((((*this).usecs % US_COUNT_PER_MS) > 0LL))
            {
                result = (result + 1LL);
            }
            return result;
        }
        double exactDays() {
            return (static_cast<double>((*this).usecs) / static_cast<double>(US_COUNT_PER_DAY));
        }
        double exactHours() {
            return (static_cast<double>((*this).usecs) / static_cast<double>(US_COUNT_PER_HOUR));
        }
        double exactMinutes() {
            return (static_cast<double>((*this).usecs) / static_cast<double>(US_COUNT_PER_MINUTE));
        }
        double exactSeconds() {
            return (static_cast<double>((*this).usecs) / static_cast<double>(US_COUNT_PER_SECOND));
        }
        double exactMilliseconds() {
            return (static_cast<double>((*this).usecs) / static_cast<double>(US_COUNT_PER_MS));
        }
    };

    const TimeSpan TIME_SPAN_MAX = TimeSpan(I64_MAX);

    const TimeSpan TIME_SPAN_MIN = TimeSpan(((0LL - I64_MAX) - 1LL));

    TimeSpan timeSpanMaxValue() {
        return TIME_SPAN_MAX;
    }

    TimeSpan timeSpanMinValue() {
        return TIME_SPAN_MIN;
    }

    TimeSpan timeSpanFromMicroseconds(std::int64_t microseconds) {
        return TimeSpan(microseconds);
    }

    TimeSpan timeSpanOf(std::int32_t days, std::int32_t hours, std::int32_t minutes, std::int32_t seconds, std::int32_t milliseconds, std::int32_t microseconds) {
        const std::int64_t span = ((((((US_COUNT_PER_DAY * days) + (US_COUNT_PER_HOUR * hours)) + (US_COUNT_PER_MINUTE * minutes)) + (US_COUNT_PER_SECOND * seconds)) + (US_COUNT_PER_MS * milliseconds)) + microseconds);
        return TimeSpan(span);
    }

    struct TimePoint : public Equals<TimePoint>, public Compare<TimePoint> {
        std::int64_t unix = 0LL;
        TimePoint() = default;
        TimePoint(std::int64_t unix_) : unix(unix_) {}
        std::int64_t timestamp() {
            return (*this).unix;
        }
        std::int64_t year() {
            return civilTimeFromTimestamp((*this).unix).year;
        }
        std::int64_t month() {
            return civilTimeFromTimestamp((*this).unix).month;
        }
        std::int64_t date() {
            return civilTimeFromTimestamp((*this).unix).date;
        }
        std::int64_t hour() {
            return civilTimeFromTimestamp((*this).unix).hours;
        }
        std::int64_t minute() {
            return civilTimeFromTimestamp((*this).unix).minutes;
        }
        std::int64_t second() {
            return civilTimeFromTimestamp((*this).unix).seconds;
        }
        std::int64_t dayOfWeek() {
            return civilTimeFromTimestamp((*this).unix).day;
        }
        std::int64_t dayOfYear() {
            const std::int64_t y = (*this).year();
            return (daysSinceEpoch((*this).unix) - daysFromCivilTime(y, 1LL, 1LL));
        }
        bool isLeapYear() {
            const std::int64_t y = (*this).year();
            return (((y % 4LL) == 0LL) || ((y % 400LL) == 0LL));
        }
        std::string toString() {
            return (*this).toStringWithFormat(std::string("YYYY-MM-DD hh:mm:ss", 19));
        }
        std::string toStringWithFormat(std::string fmt) {
            std::string result = fmt;
            result = eokas_string_replace(result, std::string("YYYY", 4), eokas_format_i64((*this).year(), 4LL));
            result = eokas_string_replace(result, std::string("YYY", 3), eokas_format_i64(((*this).year() % 1000LL), 3LL));
            result = eokas_string_replace(result, std::string("YY", 2), eokas_format_i64(((*this).year() % 100LL), 2LL));
            result = eokas_string_replace(result, std::string("Y", 1), eokas_format_i64((*this).year(), 0LL));
            result = eokas_string_replace(result, std::string("MM", 2), eokas_format_i64((*this).month(), 2LL));
            result = eokas_string_replace(result, std::string("M", 1), eokas_format_i64((*this).month(), 0LL));
            result = eokas_string_replace(result, std::string("DD", 2), eokas_format_i64((*this).date(), 2LL));
            result = eokas_string_replace(result, std::string("D", 1), eokas_format_i64((*this).date(), 0LL));
            result = eokas_string_replace(result, std::string("hh", 2), eokas_format_i64((*this).hour(), 2LL));
            result = eokas_string_replace(result, std::string("h", 1), eokas_format_i64((*this).hour(), 0LL));
            result = eokas_string_replace(result, std::string("mm", 2), eokas_format_i64((*this).minute(), 2LL));
            result = eokas_string_replace(result, std::string("m", 1), eokas_format_i64((*this).minute(), 0LL));
            result = eokas_string_replace(result, std::string("ss", 2), eokas_format_i64((*this).second(), 2LL));
            result = eokas_string_replace(result, std::string("s", 1), eokas_format_i64((*this).second(), 0LL));
            return result;
        }
        TimePoint addTimeSpan(TimeSpan span) {
            return TimePoint(((*this).unix + span.totalSeconds()));
        }
        TimePoint subtractTimeSpan(TimeSpan span) {
            return TimePoint(((*this).unix - span.totalSeconds()));
        }
        TimeSpan delta(TimePoint other) {
            return TimeSpan((((*this).unix - other.unix) * US_COUNT_PER_SECOND));
        }
        bool equals(TimePoint rhs) override {
            return ((*this).unix == rhs.unix);
        }
        std::int32_t compare(TimePoint rhs) override {
            if (((*this).unix < rhs.unix))
            {
                return (0LL - 1LL);
            }
            if (((*this).unix > rhs.unix))
            {
                return 1LL;
            }
            return 0LL;
        }
    };

    TimePoint timePointNow() {
        return TimePoint(unixNow());
    }

    TimePoint timePointFromTimestamp(std::int64_t timestamp) {
        return TimePoint(timestamp);
    }

    TimePoint timePointOf(std::int32_t year, std::int32_t month, std::int32_t date, std::int32_t hour, std::int32_t minute, std::int32_t second) {
        const std::int64_t days = daysFromCivilTime(year, month, date);
        const std::int64_t unix = ((((days * DAY_SECS) + (hour * 3600LL)) + (minute * 60LL)) + second);
        return TimePoint(unix);
    }


} // namespace eokas_rt

