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
extern "C" const char* osGetSystemName();
extern "C" const char* osGetSystemVersion();
extern "C" const char* osGetDeviceName();
extern "C" const char* osGetDeviceModel();
extern "C" const char* osGetEndianness();
extern "C" std::uint32_t osGetCpuCount();
extern "C" const char* osGetCpuArch();
extern "C" std::uint64_t osGetUptime();
extern "C" void osQueryMemory();
extern "C" std::uint64_t osMemoryTotal();
extern "C" std::uint64_t osMemoryAvailable();
extern "C" std::uint64_t osMemoryProcess();
extern "C" const char* osGetEnv(const char* name);
extern "C" std::int32_t osSetEnv(const char* name, const char* value);
extern "C" std::int32_t osUnsetEnv(const char* name);
extern "C" const char* osGetCurrentUser();
extern "C" const char* osGetHomeDir();
extern "C" const char* osGetTempDir();
extern "C" std::int32_t osUserUid();
extern "C" std::int32_t osUserGid();
extern "C" const char* osUserShell();
extern "C" std::int64_t osCpuListOpen();
extern "C" std::int32_t osCpuListCount(std::int64_t list);
extern "C" const char* osCpuListModel(std::int64_t list, std::int32_t i);
extern "C" std::uint32_t osCpuListSpeed(std::int64_t list, std::int32_t i);
extern "C" std::uint64_t osCpuListUser(std::int64_t list, std::int32_t i);
extern "C" std::uint64_t osCpuListNice(std::int64_t list, std::int32_t i);
extern "C" std::uint64_t osCpuListSys(std::int64_t list, std::int32_t i);
extern "C" std::uint64_t osCpuListIdle(std::int64_t list, std::int32_t i);
extern "C" std::uint64_t osCpuListIrq(std::int64_t list, std::int32_t i);
extern "C" void osCpuListClose(std::int64_t list);
extern "C" std::int64_t osEnvListOpen();
extern "C" std::int32_t osEnvListCount(std::int64_t list);
extern "C" const char* osEnvListKey(std::int64_t list, std::int32_t i);
extern "C" const char* osEnvListValue(std::int64_t list, std::int32_t i);
extern "C" void osEnvListClose(std::int64_t list);
extern "C" std::int64_t osNicListOpen();
extern "C" std::int32_t osNicListCount(std::int64_t list);
extern "C" const char* osNicListName(std::int64_t list, std::int32_t i);
extern "C" const char* osNicListAddress(std::int64_t list, std::int32_t i);
extern "C" const char* osNicListNetmask(std::int64_t list, std::int32_t i);
extern "C" const char* osNicListFamily(std::int64_t list, std::int32_t i);
extern "C" const char* osNicListMac(std::int64_t list, std::int32_t i);
extern "C" std::int32_t osNicListInternal(std::int64_t list, std::int32_t i);
extern "C" void osNicListClose(std::int64_t list);
// C++ module: eokas.io.native
extern "C" std::int64_t ioFileOpen(const char* path, const char* mode);
extern "C" void ioFileClose(std::int64_t h);
extern "C" std::int32_t ioFileEos(std::int64_t h);
extern "C" std::int64_t ioFilePos(std::int64_t h);
extern "C" std::int64_t ioFileSize(std::int64_t h);
extern "C" std::int32_t ioFileReadToBuf(std::int64_t h, std::int32_t size);
extern "C" std::uint8_t ioFileBufAt(std::int32_t i);
extern "C" void ioFileBufSet(std::int32_t i, std::uint8_t b);
extern "C" std::int32_t ioFileWriteBuf(std::int64_t h, std::int32_t count);
extern "C" std::int32_t ioFileSeek(std::int64_t h, std::int32_t offset, std::int32_t origin);
extern "C" void ioFileFlush(std::int64_t h);
extern "C" std::int32_t ioFileExists(const char* path);
extern "C" std::int32_t ioFileIsFile(const char* path);
extern "C" std::int32_t ioFileIsFolder(const char* path);
extern "C" std::int32_t ioFileMkdir(const char* path);
extern "C" const char* ioFileAbsolutePath(const char* path);
extern "C" std::int64_t ioInfoListOpen(const char* path);
extern "C" std::int32_t ioInfoListCount(std::int64_t list);
extern "C" const char* ioInfoListName(std::int64_t list, std::int32_t i);
extern "C" std::uint64_t ioInfoListSize(std::int64_t list, std::int32_t i);
extern "C" std::int32_t ioInfoListIsFile(std::int64_t list, std::int32_t i);
extern "C" std::int32_t ioInfoListIsHidden(std::int64_t list, std::int32_t i);
extern "C" std::int64_t ioInfoListAtime(std::int64_t list, std::int32_t i);
extern "C" std::int64_t ioInfoListMtime(std::int64_t list, std::int32_t i);
extern "C" std::int64_t ioInfoListCtime(std::int64_t list, std::int32_t i);
extern "C" void ioInfoListClose(std::int64_t list);
extern "C" std::int64_t ioNameListOpen(const char* path);
extern "C" std::int64_t ioFolderListOpen(const char* path);
extern "C" std::int32_t ioNameListCount(std::int64_t list);
extern "C" const char* ioNameListAt(std::int64_t list, std::int32_t i);
extern "C" void ioNameListClose(std::int64_t list);
extern "C" std::int64_t ioProcessPopen(const char* command, const char* mode);
extern "C" void ioProcessPclose(std::int64_t h);
extern "C" std::uint32_t ioProcessGetPID();
extern "C" const char* ioProcessExecutingPath();
extern "C" const char* ioProcessWorkingPath();
extern "C" std::int32_t ioProcessRunCommand(const char* command);
extern "C" std::int32_t ioProcessRunFile(const char* file, const char* cmdline);
extern "C" void ioConsoleWrite(const char* str);
extern "C" void ioConsoleWriteLine(const char* str);
extern "C" const char* ioConsoleReadLine();
extern "C" std::uint32_t ioConsoleReadKey();
// C++ module: eokas.math.native
extern "C" float mathSin(float x);
extern "C" float mathCos(float x);
extern "C" float mathTan(float x);
extern "C" float mathAcos(float x);
extern "C" float mathAsin(float x);
extern "C" float mathAtan2(float y, float x);
extern "C" float mathSqrt(float x);
extern "C" float mathRandom();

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
            const std::uint32_t bytes = ((w * h) * colorFormatSize((*this).format));
            ColorMap out = ColorMap(w, h, (*this).format, allocZeros(static_cast<std::int32_t>(bytes)));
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


    // Generated from eokas module: eokas.base.os
    struct MemoryState {
        std::uint64_t total = 0LL;
        std::uint64_t available = 0LL;
        std::uint64_t process = 0LL;
        MemoryState() = default;
        MemoryState(std::uint64_t total_, std::uint64_t available_, std::uint64_t process_) : total(total_), available(available_), process(process_) {}
    };

    struct CpuTimes {
        std::uint64_t user = 0LL;
        std::uint64_t nice = 0LL;
        std::uint64_t sys = 0LL;
        std::uint64_t idle = 0LL;
        std::uint64_t irq = 0LL;
        CpuTimes() = default;
        CpuTimes(std::uint64_t user_, std::uint64_t nice_, std::uint64_t sys_, std::uint64_t idle_, std::uint64_t irq_) : user(user_), nice(nice_), sys(sys_), idle(idle_), irq(irq_) {}
    };

    struct CpuInfo {
        std::string model = std::string("", 0);
        std::uint32_t speed = 0LL;
        CpuTimes times = CpuTimes(0LL, 0LL, 0LL, 0LL, 0LL);
        CpuInfo() = default;
        CpuInfo(std::string model_, std::uint32_t speed_, CpuTimes times_) : model(model_), speed(speed_), times(times_) {}
    };

    struct UserInfo {
        std::string name = std::string("", 0);
        std::int32_t uid = (0LL - 1LL);
        std::int32_t gid = (0LL - 1LL);
        std::string home = std::string("", 0);
        std::string shell = std::string("", 0);
        UserInfo() = default;
        UserInfo(std::string name_, std::int32_t uid_, std::int32_t gid_, std::string home_, std::string shell_) : name(name_), uid(uid_), gid(gid_), home(home_), shell(shell_) {}
    };

    struct NetInterface {
        std::string name = std::string("", 0);
        std::string address = std::string("", 0);
        std::string netmask = std::string("", 0);
        std::string family = std::string("", 0);
        std::string mac = std::string("", 0);
        bool internal = false;
        NetInterface() = default;
        NetInterface(std::string name_, std::string address_, std::string netmask_, std::string family_, std::string mac_, bool internal_) : name(name_), address(address_), netmask(netmask_), family(family_), mac(mac_), internal(internal_) {}
    };

    struct EnvEntry {
        std::string name = std::string("", 0);
        std::string value = std::string("", 0);
        EnvEntry() = default;
        EnvEntry(std::string name_, std::string value_) : name(name_), value(value_) {}
    };

    std::string getSystemName() {
        return eokas_string_from_cstr(osGetSystemName());
    }

    std::string lineSep() {
        if ((getSystemName() == std::string("Windows", 7)))
        {
            char cr = '\r';
            char lf = '\n';
            return (std::string(1, cr) + std::string(1, lf));
        }
        return std::string("\n", 1);
    }

    std::string pathSep() {
        if ((getSystemName() == std::string("Windows", 7)))
        {
            return std::string("\\", 1);
        }
        return std::string("/", 1);
    }

    std::string pathDelim() {
        if ((getSystemName() == std::string("Windows", 7)))
        {
            return std::string(";", 1);
        }
        return std::string(":", 1);
    }

    std::string devNull() {
        if ((getSystemName() == std::string("Windows", 7)))
        {
            return std::string("NUL", 3);
        }
        return std::string("/dev/null", 9);
    }

    std::string getSystemVersion() {
        return eokas_string_from_cstr(osGetSystemVersion());
    }

    std::string getDeviceName() {
        return eokas_string_from_cstr(osGetDeviceName());
    }

    std::string getDeviceModel() {
        return eokas_string_from_cstr(osGetDeviceModel());
    }

    std::string getEndianness() {
        return eokas_string_from_cstr(osGetEndianness());
    }

    std::uint32_t getCpuCount() {
        return osGetCpuCount();
    }

    std::string getCpuArch() {
        return eokas_string_from_cstr(osGetCpuArch());
    }

    std::vector<CpuInfo> getCpus() {
        std::vector<CpuInfo> out = std::vector<CpuInfo>{};
        const std::int64_t list = osCpuListOpen();
        const std::int32_t n = osCpuListCount(list);
        std::int32_t i = 0LL;
        while ((i < n))
        {
            out.push_back(CpuInfo(eokas_string_from_cstr(osCpuListModel(list, i)), osCpuListSpeed(list, i), CpuTimes(osCpuListUser(list, i), osCpuListNice(list, i), osCpuListSys(list, i), osCpuListIdle(list, i), osCpuListIrq(list, i))));
            i = (i + 1LL);
        }
        osCpuListClose(list);
        return out;
    }

    MemoryState getMemoryState() {
        osQueryMemory();
        return MemoryState(osMemoryTotal(), osMemoryAvailable(), osMemoryProcess());
    }

    std::uint64_t getUptime() {
        return osGetUptime();
    }

    std::string getEnv(std::string name) {
        return eokas_string_from_cstr(osGetEnv(name.c_str()));
    }

    bool setEnv(std::string name, std::string value) {
        return (osSetEnv(name.c_str(), value.c_str()) != 0LL);
    }

    bool unsetEnv(std::string name) {
        return (osUnsetEnv(name.c_str()) != 0LL);
    }

    std::vector<EnvEntry> getEnvs() {
        std::vector<EnvEntry> out = std::vector<EnvEntry>{};
        const std::int64_t list = osEnvListOpen();
        const std::int32_t n = osEnvListCount(list);
        std::int32_t i = 0LL;
        while ((i < n))
        {
            out.push_back(EnvEntry(eokas_string_from_cstr(osEnvListKey(list, i)), eokas_string_from_cstr(osEnvListValue(list, i))));
            i = (i + 1LL);
        }
        osEnvListClose(list);
        return out;
    }

    std::string getCurrentUser() {
        return eokas_string_from_cstr(osGetCurrentUser());
    }

    std::string getHomeDir() {
        return eokas_string_from_cstr(osGetHomeDir());
    }

    std::string getTempDir() {
        return eokas_string_from_cstr(osGetTempDir());
    }

    UserInfo getUserInfo() {
        return UserInfo(getCurrentUser(), osUserUid(), osUserGid(), getHomeDir(), eokas_string_from_cstr(osUserShell()));
    }

    std::vector<NetInterface> getNetInterfaces() {
        std::vector<NetInterface> out = std::vector<NetInterface>{};
        const std::int64_t list = osNicListOpen();
        const std::int32_t n = osNicListCount(list);
        std::int32_t i = 0LL;
        while ((i < n))
        {
            out.push_back(NetInterface(eokas_string_from_cstr(osNicListName(list, i)), eokas_string_from_cstr(osNicListAddress(list, i)), eokas_string_from_cstr(osNicListNetmask(list, i)), eokas_string_from_cstr(osNicListFamily(list, i)), eokas_string_from_cstr(osNicListMac(list, i)), (osNicListInternal(list, i) != 0LL)));
            i = (i + 1LL);
        }
        osNicListClose(list);
        return out;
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


    // Generated from eokas module: eokas.io.console
    void write(std::string str) {
        ioConsoleWrite(str.c_str());
    }

    void writeLine(std::string str) {
        ioConsoleWriteLine(str.c_str());
    }

    std::string readLine() {
        return eokas_string_from_cstr(ioConsoleReadLine());
    }

    std::uint32_t readKey() {
        return ioConsoleReadKey();
    }


    // Generated from eokas module: eokas.io.streams
    enum class SeekOrigin {
        Beg = 0,
        Cur = 1,
        End = 2,
    };

    // schema Stream (契约); value type is std::shared_ptr<Stream>
    struct Stream {
        virtual ~Stream() = default;
        virtual bool open() = 0;
        virtual void close() = 0;
        virtual bool isOpen() = 0;
        virtual bool readable() = 0;
        virtual bool writable() = 0;
        virtual bool eos() = 0;
        virtual std::int64_t pos() = 0;
        virtual std::int64_t size() = 0;
        virtual std::vector<std::uint8_t> read(std::int32_t a0) = 0;
        virtual std::int32_t write(std::vector<std::uint8_t> a0) = 0;
        virtual bool seek(std::int32_t a0, SeekOrigin a1) = 0;
        virtual void flush() = 0;
    };

    void streamReadFrom(std::shared_ptr<Stream> src, std::shared_ptr<Stream> dest) {
        while ((!(src)->eos()))
        {
            const std::vector<std::uint8_t> chunk = (src)->read(1024LL);
            const std::int32_t isize = static_cast<std::int32_t>(chunk.size());
            if ((isize == 0LL))
            {
                break;
            }
            const std::int32_t osize = (dest)->write(chunk);
            if (((isize < 1024LL) || (osize < isize)))
            {
                break;
            }
        }
    }

    void streamWriteTo(std::shared_ptr<Stream> dest, std::shared_ptr<Stream> src) {
        streamReadFrom(src, dest);
    }

    struct DataStream : public Stream {
        std::shared_ptr<Stream> bound;
        DataStream() = default;
        DataStream(std::shared_ptr<Stream> bound_) : bound(bound_) {}
        bool open() override {
            return ((*this).bound)->open();
        }
        void close() override {
            ((*this).bound)->close();
        }
        bool isOpen() override {
            return ((*this).bound)->isOpen();
        }
        bool readable() override {
            return ((*this).bound)->readable();
        }
        bool writable() override {
            return ((*this).bound)->writable();
        }
        bool eos() override {
            return ((*this).bound)->eos();
        }
        std::int64_t pos() override {
            return ((*this).bound)->pos();
        }
        std::int64_t size() override {
            return ((*this).bound)->size();
        }
        std::vector<std::uint8_t> read(std::int32_t size) override {
            return ((*this).bound)->read(size);
        }
        std::int32_t write(std::vector<std::uint8_t> data) override {
            return ((*this).bound)->write(data);
        }
        bool seek(std::int32_t offset, SeekOrigin origin) override {
            return ((*this).bound)->seek(offset, origin);
        }
        void flush() override {
            ((*this).bound)->flush();
        }
        std::shared_ptr<Stream> target() {
            return (*this).bound;
        }
        void bind(std::shared_ptr<Stream> s) {
            (*this).bound = s;
        }
    };

    DataStream dataStreamOf(std::shared_ptr<Stream> s) {
        return DataStream(s);
    }

    struct BinaryStream : public Stream {
        DataStream base;
        BinaryStream() = default;
        BinaryStream(DataStream base_) : base(base_) {}
        bool open() override {
            return (*this).base.open();
        }
        void close() override {
            (*this).base.close();
        }
        bool isOpen() override {
            return (*this).base.isOpen();
        }
        bool readable() override {
            return (*this).base.readable();
        }
        bool writable() override {
            return (*this).base.writable();
        }
        bool eos() override {
            return (*this).base.eos();
        }
        std::int64_t pos() override {
            return (*this).base.pos();
        }
        std::int64_t size() override {
            return (*this).base.size();
        }
        std::vector<std::uint8_t> read(std::int32_t size) override {
            return (*this).base.read(size);
        }
        std::int32_t write(std::vector<std::uint8_t> data) override {
            return (*this).base.write(data);
        }
        bool seek(std::int32_t offset, SeekOrigin origin) override {
            return (*this).base.seek(offset, origin);
        }
        void flush() override {
            (*this).base.flush();
        }
        std::shared_ptr<Stream> target() {
            return (*this).base.target();
        }
        void bind(std::shared_ptr<Stream> s) {
            (*this).base.bind(s);
        }
        bool readU8(std::uint8_t value) {
            const std::vector<std::uint8_t> b = (*this).read(1LL);
            if ((static_cast<std::int32_t>(b.size()) != 1LL))
            {
                return false;
            }
            value = b[0LL];
            return true;
        }
        bool writeU8(std::uint8_t value) {
            return ((*this).write(std::vector<std::uint8_t>{value}) == 1LL);
        }
        bool readI8(std::int8_t value) {
            std::uint8_t u = 0LL;
            if ((!(*this).readU8(u)))
            {
                return false;
            }
            value = static_cast<std::int8_t>(u);
            return true;
        }
        bool writeI8(std::int8_t value) {
            return (*this).writeU8(static_cast<std::uint8_t>(value));
        }
        bool readU16(std::uint16_t value) {
            const std::vector<std::uint8_t> b = (*this).read(2LL);
            if ((static_cast<std::int32_t>(b.size()) != 2LL))
            {
                return false;
            }
            const std::uint32_t b0 = b[0LL];
            const std::uint32_t b1 = b[1LL];
            value = static_cast<std::uint16_t>((b0 | (b1 << 8LL)));
            return true;
        }
        bool writeU16(std::uint16_t value) {
            const std::uint32_t u = value;
            return ((*this).write(std::vector<std::uint8_t>{static_cast<std::uint8_t>(u), static_cast<std::uint8_t>((u >> 8LL))}) == 2LL);
        }
        bool readI16(std::int16_t value) {
            std::uint16_t u = 0LL;
            if ((!(*this).readU16(u)))
            {
                return false;
            }
            value = static_cast<std::int16_t>(u);
            return true;
        }
        bool writeI16(std::int16_t value) {
            return (*this).writeU16(static_cast<std::uint16_t>(value));
        }
        bool readU32(std::uint32_t value) {
            const std::vector<std::uint8_t> b = (*this).read(4LL);
            if ((static_cast<std::int32_t>(b.size()) != 4LL))
            {
                return false;
            }
            const std::uint32_t b0 = b[0LL];
            const std::uint32_t b1 = b[1LL];
            const std::uint32_t b2 = b[2LL];
            const std::uint32_t b3 = b[3LL];
            value = (((b0 | (b1 << 8LL)) | (b2 << 16LL)) | (b3 << 24LL));
            return true;
        }
        bool writeU32(std::uint32_t value) {
            return ((*this).write(std::vector<std::uint8_t>{static_cast<std::uint8_t>(value), static_cast<std::uint8_t>((value >> 8LL)), static_cast<std::uint8_t>((value >> 16LL)), static_cast<std::uint8_t>((value >> 24LL))}) == 4LL);
        }
        bool readI32(std::int32_t value) {
            std::uint32_t u = 0LL;
            if ((!(*this).readU32(u)))
            {
                return false;
            }
            value = static_cast<std::int32_t>(u);
            return true;
        }
        bool writeI32(std::int32_t value) {
            return (*this).writeU32(static_cast<std::uint32_t>(value));
        }
        bool readU64(std::uint64_t value) {
            const std::vector<std::uint8_t> b = (*this).read(8LL);
            if ((static_cast<std::int32_t>(b.size()) != 8LL))
            {
                return false;
            }
            const std::uint64_t b0 = b[0LL];
            const std::uint64_t b1 = b[1LL];
            const std::uint64_t b2 = b[2LL];
            const std::uint64_t b3 = b[3LL];
            const std::uint64_t b4 = b[4LL];
            const std::uint64_t b5 = b[5LL];
            const std::uint64_t b6 = b[6LL];
            const std::uint64_t b7 = b[7LL];
            value = (((((((b0 | (b1 << 8LL)) | (b2 << 16LL)) | (b3 << 24LL)) | (b4 << 32LL)) | (b5 << 40LL)) | (b6 << 48LL)) | (b7 << 56LL));
            return true;
        }
        bool writeU64(std::uint64_t value) {
            return ((*this).write(std::vector<std::uint8_t>{static_cast<std::uint8_t>(value), static_cast<std::uint8_t>((value >> 8LL)), static_cast<std::uint8_t>((value >> 16LL)), static_cast<std::uint8_t>((value >> 24LL)), static_cast<std::uint8_t>((value >> 32LL)), static_cast<std::uint8_t>((value >> 40LL)), static_cast<std::uint8_t>((value >> 48LL)), static_cast<std::uint8_t>((value >> 56LL))}) == 8LL);
        }
        bool readI64(std::int64_t value) {
            std::uint64_t u = 0LL;
            if ((!(*this).readU64(u)))
            {
                return false;
            }
            value = static_cast<std::int64_t>(u);
            return true;
        }
        bool writeI64(std::int64_t value) {
            return (*this).writeU64(static_cast<std::uint64_t>(value));
        }
        bool readF32(float value) {
            std::uint32_t bits = 0LL;
            if ((!(*this).readU32(bits)))
            {
                return false;
            }
            value = eokas_bits_to_f32(static_cast<std::uint32_t>(bits));
            return true;
        }
        bool writeF32(float value) {
            return (*this).writeU32(eokas_f32_to_bits(value));
        }
        bool readF64(double value) {
            std::uint64_t bits = 0LL;
            if ((!(*this).readU64(bits)))
            {
                return false;
            }
            value = eokas_bits_to_f64(static_cast<std::uint64_t>(bits));
            return true;
        }
        bool writeF64(double value) {
            return (*this).writeU64(eokas_f64_to_bits(value));
        }
        bool readBool(bool value) {
            std::uint8_t u = 0LL;
            if ((!(*this).readU8(u)))
            {
                return false;
            }
            value = (u != 0LL);
            return true;
        }
        bool writeBool(bool value) {
            std::uint8_t u = 0LL;
            if (value)
            {
                u = 1LL;
            }
            return (*this).writeU8(u);
        }
        bool readLenString(std::string value) {
            std::uint16_t size = 0LL;
            if ((!(*this).readU16(size)))
            {
                return false;
            }
            const std::int32_t n = static_cast<std::int32_t>(size);
            const std::vector<std::uint8_t> b = (*this).read(n);
            if ((static_cast<std::int32_t>(b.size()) != n))
            {
                return false;
            }
            std::int32_t i = 0LL;
            while ((i < n))
            {
                value = (value + std::string(1, static_cast<char>(b[i])));
                i = (i + 1LL);
            }
            return true;
        }
        bool writeLenString(std::string value) {
            const std::int32_t n = static_cast<std::int32_t>(value.size());
            if ((!(*this).writeU16(static_cast<std::uint16_t>(n))))
            {
                return false;
            }
            std::int32_t i = 0LL;
            std::vector<std::uint8_t> bytes = std::vector<std::uint8_t>{};
            while ((i < n))
            {
                bytes.push_back(static_cast<std::uint8_t>(eokas_string_at(value, static_cast<std::uint32_t>(i))));
                i = (i + 1LL);
            }
            return ((*this).write(bytes) == n);
        }
    };

    BinaryStream binaryStreamOf(std::shared_ptr<Stream> s) {
        return BinaryStream(DataStream(s));
    }

    struct TextStream : public Stream {
        DataStream base;
        TextStream() = default;
        TextStream(DataStream base_) : base(base_) {}
        bool open() override {
            return (*this).base.open();
        }
        void close() override {
            (*this).base.close();
        }
        bool isOpen() override {
            return (*this).base.isOpen();
        }
        bool readable() override {
            return (*this).base.readable();
        }
        bool writable() override {
            return (*this).base.writable();
        }
        bool eos() override {
            return (*this).base.eos();
        }
        std::int64_t pos() override {
            return (*this).base.pos();
        }
        std::int64_t size() override {
            return (*this).base.size();
        }
        std::vector<std::uint8_t> read(std::int32_t size) override {
            return (*this).base.read(size);
        }
        std::int32_t write(std::vector<std::uint8_t> data) override {
            return (*this).base.write(data);
        }
        bool seek(std::int32_t offset, SeekOrigin origin) override {
            return (*this).base.seek(offset, origin);
        }
        void flush() override {
            (*this).base.flush();
        }
        std::shared_ptr<Stream> target() {
            return (*this).base.target();
        }
        void bind(std::shared_ptr<Stream> s) {
            (*this).base.bind(s);
        }
        bool readChar(std::uint8_t value) {
            const std::vector<std::uint8_t> b = (*this).read(1LL);
            if ((static_cast<std::int32_t>(b.size()) != 1LL))
            {
                return false;
            }
            value = b[0LL];
            return true;
        }
        bool writeChar(std::uint8_t value) {
            return ((*this).write(std::vector<std::uint8_t>{value}) == 1LL);
        }
        bool readCString(std::string value) {
            std::uint8_t c = 0LL;
            if ((!(*this).readChar(c)))
            {
                return false;
            }
            while ((c != 0LL))
            {
                value = (value + std::string(1, static_cast<char>(c)));
                if ((!(*this).readChar(c)))
                {
                    return false;
                }
            }
            return true;
        }
        bool readLine(std::string value) {
            std::uint8_t c = 0LL;
            if ((!(*this).readChar(c)))
            {
                return false;
            }
            while (((c != 0LL) && (c != 10LL)))
            {
                value = (value + std::string(1, static_cast<char>(c)));
                if ((!(*this).readChar(c)))
                {
                    return false;
                }
            }
            return true;
        }
        bool writeText(std::string value) {
            const std::int32_t n = static_cast<std::int32_t>(value.size());
            std::vector<std::uint8_t> bytes = std::vector<std::uint8_t>{};
            std::int32_t i = 0LL;
            while ((i < n))
            {
                bytes.push_back(static_cast<std::uint8_t>(eokas_string_at(value, static_cast<std::uint32_t>(i))));
                i = (i + 1LL);
            }
            return ((*this).write(bytes) == n);
        }
        bool writeLine(std::string value) {
            if ((!(*this).writeText(value)))
            {
                return false;
            }
            return (*this).writeChar(10LL);
        }
    };

    TextStream textStreamOf(std::shared_ptr<Stream> s) {
        return TextStream(DataStream(s));
    }


    // Generated from eokas module: eokas.io.files
    struct FileStream : public Stream {
        std::int64_t handle = 0LL;
        std::string path = std::string("", 0);
        std::string mode = std::string("", 0);
        bool popened = false;
        FileStream() = default;
        FileStream(std::int64_t handle_, std::string path_, std::string mode_, bool popened_) : handle(handle_), path(path_), mode(mode_), popened(popened_) {}
        bool open() override {
            if (((*this).handle != 0LL))
            {
                return (*this).seek(0LL, SeekOrigin::Beg);
            }
            (*this).handle = ioFileOpen((*this).path.c_str(), (*this).mode.c_str());
            return ((*this).handle != 0LL);
        }
        void close() override {
            if (((*this).handle == 0LL))
            {
                return;
            }
            if ((*this).popened)
            {
                ioProcessPclose((*this).handle);
            }
            else
            {
                ioFileClose((*this).handle);
            }
            (*this).handle = 0LL;
        }
        bool isOpen() override {
            return ((*this).handle != 0LL);
        }
        bool readable() override {
            return eokas_string_starts_with((*this).mode, std::string("r", 1));
        }
        bool writable() override {
            if (eokas_string_starts_with((*this).mode, std::string("w", 1)))
            {
                return true;
            }
            return eokas_string_starts_with((*this).mode, std::string("a", 1));
        }
        bool eos() override {
            return (ioFileEos((*this).handle) != 0LL);
        }
        std::int64_t pos() override {
            return ioFilePos((*this).handle);
        }
        std::int64_t size() override {
            return ioFileSize((*this).handle);
        }
        std::vector<std::uint8_t> read(std::int32_t size) override {
            std::vector<std::uint8_t> out = std::vector<std::uint8_t>{};
            const std::int32_t n = ioFileReadToBuf((*this).handle, size);
            std::int32_t i = 0LL;
            while ((i < n))
            {
                out.push_back(ioFileBufAt(i));
                i = (i + 1LL);
            }
            return out;
        }
        std::int32_t write(std::vector<std::uint8_t> data) override {
            const std::int32_t n = static_cast<std::int32_t>(data.size());
            std::int32_t i = 0LL;
            while ((i < n))
            {
                ioFileBufSet(i, data[i]);
                i = (i + 1LL);
            }
            return ioFileWriteBuf((*this).handle, n);
        }
        bool seek(std::int32_t offset, SeekOrigin origin) override {
            std::int32_t code = 1LL;
            switch (origin) {
                case SeekOrigin::Beg: {
                    code = 0LL;
                    break;
                    break;
                }
                case SeekOrigin::Cur: {
                    code = 1LL;
                    break;
                    break;
                }
                case SeekOrigin::End: {
                    code = 2LL;
                    break;
                    break;
                }
            }
            return (ioFileSeek((*this).handle, offset, code) != 0LL);
        }
        void flush() override {
            ioFileFlush((*this).handle);
        }
        std::int64_t nativeHandle() {
            return (*this).handle;
        }
    };

    FileStream fileStreamOf(std::string path, std::string mode) {
        return FileStream(0LL, path, mode, false);
    }

    FileStream fileStreamFromHandle(std::int64_t handle, std::string mode, bool popened) {
        return FileStream(handle, std::string("", 0), mode, popened);
    }

    FileStream fileOpen(std::string path, std::string mode) {
        const std::int64_t h = ioFileOpen(path.c_str(), mode.c_str());
        return FileStream(h, path, mode, false);
    }

    std::string bytesToString(std::vector<std::uint8_t> bytes) {
        std::string s = std::string("", 0);
        std::int32_t i = 0LL;
        const std::int32_t n = static_cast<std::int32_t>(bytes.size());
        while ((i < n))
        {
            s = (s + std::string(1, static_cast<char>(bytes[i])));
            i = (i + 1LL);
        }
        return s;
    }

    std::vector<std::uint8_t> stringToBytes(std::string s) {
        std::vector<std::uint8_t> bytes = std::vector<std::uint8_t>{};
        std::int32_t i = 0LL;
        const std::int32_t n = static_cast<std::int32_t>(s.size());
        while ((i < n))
        {
            bytes.push_back(static_cast<std::uint8_t>(eokas_string_at(s, static_cast<std::uint32_t>(i))));
            i = (i + 1LL);
        }
        return bytes;
    }

    bool fileReadText(std::string path, std::string content) {
        FileStream stream = FileStream(0LL, path, std::string("r", 1), false);
        if ((!stream.open()))
        {
            return false;
        }
        const std::vector<std::uint8_t> bytes = stream.read(static_cast<std::int32_t>(stream.size()));
        stream.close();
        content = bytesToString(bytes);
        return true;
    }

    bool fileReadData(std::string path, std::vector<std::uint8_t> data, std::int32_t size) {
        FileStream stream = FileStream(0LL, path, std::string("rb", 2), false);
        if ((!stream.open()))
        {
            return false;
        }
        std::int32_t n = size;
        const std::int32_t sz = static_cast<std::int32_t>(stream.size());
        if ((n > sz))
        {
            n = sz;
        }
        data = stream.read(n);
        stream.close();
        return true;
    }

    bool fileWriteText(std::string path, std::string content) {
        FileStream stream = FileStream(0LL, path, std::string("w", 1), false);
        if ((!stream.open()))
        {
            return false;
        }
        stream.write(stringToBytes(content));
        stream.close();
        return true;
    }

    bool fileWriteData(std::string path, std::vector<std::uint8_t> data, std::int32_t size) {
        FileStream stream = FileStream(0LL, path, std::string("wb", 2), false);
        if ((!stream.open()))
        {
            return false;
        }
        std::int32_t n = size;
        const std::int32_t have = static_cast<std::int32_t>(data.size());
        if ((n > have))
        {
            n = have;
        }
        std::vector<std::uint8_t> slice = std::vector<std::uint8_t>{};
        std::int32_t i = 0LL;
        while ((i < n))
        {
            slice.push_back(data[i]);
            i = (i + 1LL);
        }
        stream.write(slice);
        stream.close();
        return true;
    }

    bool fileExists(std::string path) {
        return (ioFileExists(path.c_str()) != 0LL);
    }

    bool fileIsFile(std::string path) {
        return (ioFileIsFile(path.c_str()) != 0LL);
    }

    bool fileIsFolder(std::string path) {
        return (ioFileIsFolder(path.c_str()) != 0LL);
    }

    struct FileInfo {
        std::string name = std::string("", 0);
        std::uint64_t size = 0LL;
        bool isFile = false;
        bool isHidden = false;
        std::int64_t atime = 0LL;
        std::int64_t mtime = 0LL;
        std::int64_t ctime = 0LL;
        FileInfo() = default;
        FileInfo(std::string name_, std::uint64_t size_, bool isFile_, bool isHidden_, std::int64_t atime_, std::int64_t mtime_, std::int64_t ctime_) : name(name_), size(size_), isFile(isFile_), isHidden(isHidden_), atime(atime_), mtime(mtime_), ctime(ctime_) {}
    };

    std::vector<FileInfo> fileListFileInfosWhere(std::string path, std::function<bool(FileInfo)> pred) {
        std::vector<FileInfo> out = std::vector<FileInfo>{};
        const std::int64_t list = ioInfoListOpen(path.c_str());
        const std::int32_t n = ioInfoListCount(list);
        std::int32_t i = 0LL;
        while ((i < n))
        {
            FileInfo info = FileInfo(eokas_string_from_cstr(ioInfoListName(list, i)), ioInfoListSize(list, i), (ioInfoListIsFile(list, i) != 0LL), (ioInfoListIsHidden(list, i) != 0LL), ioInfoListAtime(list, i), ioInfoListMtime(list, i), ioInfoListCtime(list, i));
            if (pred(info))
            {
                out.push_back(info);
            }
            i = (i + 1LL);
        }
        ioInfoListClose(list);
        return out;
    }

    std::vector<FileInfo> fileListFileInfos(std::string path) {
        return fileListFileInfosWhere(path, [=](FileInfo info) -> bool {
            return true;
        });
    }

    std::vector<std::string> collectNames(std::int64_t list, std::function<bool(std::string)> pred) {
        std::vector<std::string> out = std::vector<std::string>{};
        const std::int32_t n = ioNameListCount(list);
        std::int32_t i = 0LL;
        while ((i < n))
        {
            const std::string name = eokas_string_from_cstr(ioNameListAt(list, i));
            if (pred(name))
            {
                out.push_back(name);
            }
            i = (i + 1LL);
        }
        ioNameListClose(list);
        return out;
    }

    std::vector<std::string> fileListFileNamesWhere(std::string path, std::function<bool(std::string)> pred) {
        return collectNames(ioNameListOpen(path.c_str()), pred);
    }

    std::vector<std::string> fileListFileNames(std::string path) {
        return fileListFileNamesWhere(path, [=](std::string name) -> bool {
            return true;
        });
    }

    std::vector<std::string> fileListFolderNamesWhere(std::string path, std::function<bool(std::string)> pred) {
        return collectNames(ioFolderListOpen(path.c_str()), pred);
    }

    std::vector<std::string> fileListFolderNames(std::string path) {
        return fileListFolderNamesWhere(path, [=](std::string name) -> bool {
            return true;
        });
    }

    char asciiLower(char c) {
        switch (c) {
            case 'A': {
                return 'a';
                break;
            }
            case 'B': {
                return 'b';
                break;
            }
            case 'C': {
                return 'c';
                break;
            }
            case 'D': {
                return 'd';
                break;
            }
            case 'E': {
                return 'e';
                break;
            }
            case 'F': {
                return 'f';
                break;
            }
            case 'G': {
                return 'g';
                break;
            }
            case 'H': {
                return 'h';
                break;
            }
            case 'I': {
                return 'i';
                break;
            }
            case 'J': {
                return 'j';
                break;
            }
            case 'K': {
                return 'k';
                break;
            }
            case 'L': {
                return 'l';
                break;
            }
            case 'M': {
                return 'm';
                break;
            }
            case 'N': {
                return 'n';
                break;
            }
            case 'O': {
                return 'o';
                break;
            }
            case 'P': {
                return 'p';
                break;
            }
            case 'Q': {
                return 'q';
                break;
            }
            case 'R': {
                return 'r';
                break;
            }
            case 'S': {
                return 's';
                break;
            }
            case 'T': {
                return 't';
                break;
            }
            case 'U': {
                return 'u';
                break;
            }
            case 'V': {
                return 'v';
                break;
            }
            case 'W': {
                return 'w';
                break;
            }
            case 'X': {
                return 'x';
                break;
            }
            case 'Y': {
                return 'y';
                break;
            }
            case 'Z': {
                return 'z';
                break;
            }
            default: {
                return c;
                break;
            }
        }
    }

    bool globMatchAt(std::string name, std::int32_t ni, std::string pat, std::int32_t pi) {
        const std::int32_t nn = static_cast<std::int32_t>(name.size());
        const std::int32_t pn = static_cast<std::int32_t>(pat.size());
        if ((pi >= pn))
        {
            return (ni >= nn);
        }
        const char pc = eokas_string_at(pat, static_cast<std::uint32_t>(pi));
        if ((pc == '*'))
        {
            std::int32_t k = ni;
            while ((k <= nn))
            {
                if (globMatchAt(name, k, pat, (pi + 1LL)))
                {
                    return true;
                }
                k = (k + 1LL);
            }
            return false;
        }
        if ((ni >= nn))
        {
            return false;
        }
        const char nc = eokas_string_at(name, static_cast<std::uint32_t>(ni));
        if ((pc == '?'))
        {
            return globMatchAt(name, (ni + 1LL), pat, (pi + 1LL));
        }
        if ((asciiLower(pc) == asciiLower(nc)))
        {
            return globMatchAt(name, (ni + 1LL), pat, (pi + 1LL));
        }
        return false;
    }

    std::vector<FileInfo> fileGlob(std::string path, std::string pattern) {
        std::vector<FileInfo> out = std::vector<FileInfo>{};
        const std::int64_t list = ioInfoListOpen(path.c_str());
        const std::int32_t n = ioInfoListCount(list);
        std::int32_t i = 0LL;
        while ((i < n))
        {
            FileInfo info = FileInfo(eokas_string_from_cstr(ioInfoListName(list, i)), ioInfoListSize(list, i), (ioInfoListIsFile(list, i) != 0LL), (ioInfoListIsHidden(list, i) != 0LL), ioInfoListAtime(list, i), ioInfoListMtime(list, i), ioInfoListCtime(list, i));
            if (globMatchAt(info.name, 0LL, pattern, 0LL))
            {
                out.push_back(info);
            }
            i = (i + 1LL);
        }
        ioInfoListClose(list);
        return out;
    }

    std::int32_t lastPathSeparator(std::string path) {
        std::int32_t last = (0LL - 1LL);
        std::int32_t i = 0LL;
        const std::int32_t n = static_cast<std::int32_t>(path.size());
        while ((i < n))
        {
            const char c = eokas_string_at(path, static_cast<std::uint32_t>(i));
            if (((c == '/') || (c == '\\')))
            {
                last = i;
            }
            i = (i + 1LL);
        }
        return last;
    }

    std::string fileAbsolutePath(std::string path) {
        return eokas_string_from_cstr(ioFileAbsolutePath(path.c_str()));
    }

    std::string fileBasePath(std::string path) {
        const std::int32_t index = lastPathSeparator(path);
        if ((index < 0LL))
        {
            return std::string("./", 2);
        }
        return eokas_string_slice(path, 0LL, index);
    }

    std::string fileNameOf(std::string path) {
        const std::int32_t index = lastPathSeparator(path);
        if ((index < 0LL))
        {
            return path;
        }
        return eokas_string_slice(path, (index + 1LL), (static_cast<std::int32_t>(path.size()) - (index + 1LL)));
    }

    std::string fileNameWithoutExtension(std::string path) {
        const std::string name = fileNameOf(path);
        std::int32_t dot = (0LL - 1LL);
        std::int32_t i = 0LL;
        const std::int32_t n = static_cast<std::int32_t>(name.size());
        while ((i < n))
        {
            if ((eokas_string_at(name, static_cast<std::uint32_t>(i)) == '.'))
            {
                dot = i;
            }
            i = (i + 1LL);
        }
        if ((dot < 0LL))
        {
            return name;
        }
        return eokas_string_slice(name, 0LL, dot);
    }

    std::string fileExtension(std::string path) {
        const std::string name = fileNameOf(path);
        std::int32_t dot = (0LL - 1LL);
        std::int32_t i = 0LL;
        const std::int32_t n = static_cast<std::int32_t>(name.size());
        while ((i < n))
        {
            if ((eokas_string_at(name, static_cast<std::uint32_t>(i)) == '.'))
            {
                dot = i;
            }
            i = (i + 1LL);
        }
        if ((dot < 0LL))
        {
            return std::string("", 0);
        }
        return eokas_string_slice(name, dot, (n - dot));
    }

    std::string fileCombinePath(std::string path1, std::string path2) {
        if ((static_cast<std::int32_t>(path1.size()) == 0LL))
        {
            return path2;
        }
        if ((static_cast<std::int32_t>(path2.size()) == 0LL))
        {
            return path1;
        }
        const char end = eokas_string_at(path1, static_cast<std::uint32_t>((static_cast<std::int32_t>(path1.size()) - 1LL)));
        if (((end == '/') || (end == '\\')))
        {
            return (path1 + path2);
        }
        return ((path1 + std::string("/", 1)) + path2);
    }

    bool fileEnsureDir(std::string path) {
        if ((static_cast<std::int32_t>(path.size()) == 0LL))
        {
            return false;
        }
        if (fileIsFolder(path))
        {
            return true;
        }
        const std::string parent = fileBasePath(path);
        if (((static_cast<std::int32_t>(parent.size()) != 0LL) && (parent != path)))
        {
            if (((!fileIsFolder(parent)) && (!fileEnsureDir(parent))))
            {
                return false;
            }
        }
        return (ioFileMkdir(path.c_str()) != 0LL);
    }


    // Generated from eokas module: eokas.io.process
    FileStream processOpen(std::string command, std::string mode) {
        const std::int64_t h = ioProcessPopen(command.c_str(), mode.c_str());
        return fileStreamFromHandle(h, mode, true);
    }

    std::uint32_t processGetPID() {
        return ioProcessGetPID();
    }

    std::string processExecutingPath() {
        return eokas_string_from_cstr(ioProcessExecutingPath());
    }

    std::string processWorkingPath() {
        return eokas_string_from_cstr(ioProcessWorkingPath());
    }

    std::int32_t processRun(std::string command) {
        if ((static_cast<std::int32_t>(command.size()) == 0LL))
        {
            return (0LL - 1LL);
        }
        return ioProcessRunCommand(command.c_str());
    }

    std::string processQuote(std::string value) {
        std::string escaped = std::string("\"", 1);
        std::int32_t i = 0LL;
        const std::int32_t n = static_cast<std::int32_t>(value.size());
        while ((i < n))
        {
            const char c = eokas_string_at(value, static_cast<std::uint32_t>(i));
            if ((c == '"'))
            {
                escaped = (escaped + std::string("\\\"", 2));
            }
            else
            {
                escaped = (escaped + std::string(1, c));
            }
            i = (i + 1LL);
        }
        return (escaped + std::string("\"", 1));
    }

    std::int32_t processRunFile(std::string file, std::vector<std::string> args) {
        if ((static_cast<std::int32_t>(file.size()) == 0LL))
        {
            return (0LL - 1LL);
        }
        std::string cmd = processQuote(file);
        std::int32_t i = 0LL;
        const std::int32_t n = static_cast<std::int32_t>(args.size());
        while ((i < n))
        {
            cmd = ((cmd + std::string(" ", 1)) + processQuote(args[i]));
            i = (i + 1LL);
        }
        return ioProcessRunFile(file.c_str(), cmd.c_str());
    }


    // Generated from eokas module: eokas.math
    const float EPSILON_4 = 0.0001;

    const float EPSILON_5 = 1e-05;

    const float EPSILON_6 = 1e-06;

    const float PI = 3.14159;

    const float PI_MUL_2 = 6.28319;

    const float PI_DIV_2 = 1.5708;

    const float INV_PI = 0.31831;

    const float SQRT_2 = 1.41421;

    const float SQRT_3 = 1.73205;

    const float DEGREES_PER_RADIAN = 57.2958;

    const float RADIANS_PER_DEGREE = 0.0174533;

    float abs(float x) {
        return ((x < 0) ? (0 - x) : x);
    }

    float min(float a, float b) {
        return ((a < b) ? a : b);
    }

    float max(float a, float b) {
        return ((a > b) ? a : b);
    }

    float clamp(float x, float a, float b) {
        const float lo = ((a < b) ? a : b);
        const float hi = ((a > b) ? a : b);
        float r = ((x < lo) ? lo : x);
        r = ((r > hi) ? hi : r);
        return r;
    }

    float lerp(float a, float b, float t) {
        return (a + ((b - a) * t));
    }

    bool between(float x, float a, float b) {
        return (((x >= a) && (x <= b)) || ((x >= b) && (x <= a)));
    }

    float radianToAngle(float radian) {
        return (radian * DEGREES_PER_RADIAN);
    }

    float angleToRadian(float degree) {
        return (degree * RADIANS_PER_DEGREE);
    }

    float sin(float x) {
        return mathSin(x);
    }

    float cos(float x) {
        return mathCos(x);
    }

    float tan(float x) {
        return mathTan(x);
    }

    float acos(float x) {
        return mathAcos(x);
    }

    float asin(float x) {
        return mathAsin(x);
    }

    float atan2(float y, float x) {
        return mathAtan2(y, x);
    }

    float sqrt(float x) {
        return mathSqrt(x);
    }

    float random() {
        return mathRandom();
    }

    float sampleSinCurve(float a, float w, float q, float k, float minX, float maxX, float t) {
        const float x = lerp(minX, maxX, t);
        return ((a * sin(((w * x) + q))) + k);
    }

    float sampleCosCurve(float a, float w, float q, float k, float minX, float maxX, float t) {
        const float x = lerp(minX, maxX, t);
        return ((a * cos(((w * x) + q))) + k);
    }


    // Generated from eokas module: eokas.math.vector
    struct Vector2 : public Add<Vector2>, public Sub<Vector2>, public Mul<Vector2>, public Neg<Vector2>, public Equals<Vector2> {
        float x = 0;
        float y = 0;
        Vector2() = default;
        Vector2(float x_, float y_) : x(x_), y(y_) {}
        Vector2 neg() override {
            return Vector2((0 - (*this).x), (0 - (*this).y));
        }
        Vector2 add(Vector2 rhs) override {
            return Vector2(((*this).x + rhs.x), ((*this).y + rhs.y));
        }
        Vector2 sub(Vector2 rhs) override {
            return Vector2(((*this).x - rhs.x), ((*this).y - rhs.y));
        }
        Vector2 mul(Vector2 rhs) override {
            return Vector2(((*this).x * rhs.x), ((*this).y * rhs.y));
        }
        Vector2 scale(float t) {
            return Vector2(((*this).x * t), ((*this).y * t));
        }
        bool equals(Vector2 rhs) override {
            return ((abs(((*this).x - rhs.x)) <= EPSILON_6) && (abs(((*this).y - rhs.y)) <= EPSILON_6));
        }
        float sqrmagnitude() {
            return (((*this).x * (*this).x) + ((*this).y * (*this).y));
        }
        float magnitude() {
            return sqrt((((*this).x * (*this).x) + ((*this).y * (*this).y)));
        }
        Vector2 normalized() {
            float len = sqrt((((*this).x * (*this).x) + ((*this).y * (*this).y)));
            if ((abs(len) <= EPSILON_6))
            {
                len = EPSILON_4;
            }
            return Vector2(((*this).x / len), ((*this).y / len));
        }
        Vector2 normalize() {
            float len = sqrt((((*this).x * (*this).x) + ((*this).y * (*this).y)));
            if ((abs(len) <= EPSILON_6))
            {
                len = EPSILON_4;
            }
            (*this).x = ((*this).x / len);
            (*this).y = ((*this).y / len);
            return (*this);
        }
    };

    struct Vector3 : public Add<Vector3>, public Sub<Vector3>, public Mul<Vector3>, public Neg<Vector3>, public Equals<Vector3> {
        float x = 0;
        float y = 0;
        float z = 0;
        Vector3() = default;
        Vector3(float x_, float y_, float z_) : x(x_), y(y_), z(z_) {}
        Vector3 neg() override {
            return Vector3((0 - (*this).x), (0 - (*this).y), (0 - (*this).z));
        }
        Vector3 add(Vector3 rhs) override {
            return Vector3(((*this).x + rhs.x), ((*this).y + rhs.y), ((*this).z + rhs.z));
        }
        Vector3 sub(Vector3 rhs) override {
            return Vector3(((*this).x - rhs.x), ((*this).y - rhs.y), ((*this).z - rhs.z));
        }
        Vector3 mul(Vector3 rhs) override {
            return Vector3(((*this).x * rhs.x), ((*this).y * rhs.y), ((*this).z * rhs.z));
        }
        Vector3 scale(float t) {
            return Vector3(((*this).x * t), ((*this).y * t), ((*this).z * t));
        }
        bool equals(Vector3 rhs) override {
            return (((abs(((*this).x - rhs.x)) <= EPSILON_6) && (abs(((*this).y - rhs.y)) <= EPSILON_6)) && (abs(((*this).z - rhs.z)) <= EPSILON_6));
        }
        float sqrmagnitude() {
            return ((((*this).x * (*this).x) + ((*this).y * (*this).y)) + ((*this).z * (*this).z));
        }
        float magnitude() {
            return sqrt(((((*this).x * (*this).x) + ((*this).y * (*this).y)) + ((*this).z * (*this).z)));
        }
        Vector3 normalized() {
            float len = sqrt(((((*this).x * (*this).x) + ((*this).y * (*this).y)) + ((*this).z * (*this).z)));
            if ((abs(len) <= EPSILON_6))
            {
                len = EPSILON_4;
            }
            return Vector3(((*this).x / len), ((*this).y / len), ((*this).z / len));
        }
        Vector3 normalize() {
            float len = sqrt(((((*this).x * (*this).x) + ((*this).y * (*this).y)) + ((*this).z * (*this).z)));
            if ((abs(len) <= EPSILON_6))
            {
                len = EPSILON_4;
            }
            (*this).x = ((*this).x / len);
            (*this).y = ((*this).y / len);
            (*this).z = ((*this).z / len);
            return (*this);
        }
    };

    struct Vector4 : public Add<Vector4>, public Sub<Vector4>, public Mul<Vector4>, public Neg<Vector4>, public Equals<Vector4> {
        float x = 0;
        float y = 0;
        float z = 0;
        float w = 0;
        Vector4() = default;
        Vector4(float x_, float y_, float z_, float w_) : x(x_), y(y_), z(z_), w(w_) {}
        Vector4 neg() override {
            return Vector4((0 - (*this).x), (0 - (*this).y), (0 - (*this).z), (0 - (*this).w));
        }
        Vector4 add(Vector4 rhs) override {
            return Vector4(((*this).x + rhs.x), ((*this).y + rhs.y), ((*this).z + rhs.z), ((*this).w + rhs.w));
        }
        Vector4 sub(Vector4 rhs) override {
            return Vector4(((*this).x - rhs.x), ((*this).y - rhs.y), ((*this).z - rhs.z), ((*this).w - rhs.w));
        }
        Vector4 mul(Vector4 rhs) override {
            return Vector4(((*this).x * rhs.x), ((*this).y * rhs.y), ((*this).z * rhs.z), ((*this).w * rhs.w));
        }
        Vector4 scale(float t) {
            return Vector4(((*this).x * t), ((*this).y * t), ((*this).z * t), ((*this).w * t));
        }
        bool equals(Vector4 rhs) override {
            return ((((abs(((*this).x - rhs.x)) <= EPSILON_6) && (abs(((*this).y - rhs.y)) <= EPSILON_6)) && (abs(((*this).z - rhs.z)) <= EPSILON_6)) && (abs(((*this).w - rhs.w)) <= EPSILON_6));
        }
        float sqrmagnitude() {
            return (((((*this).x * (*this).x) + ((*this).y * (*this).y)) + ((*this).z * (*this).z)) + ((*this).w * (*this).w));
        }
        float magnitude() {
            return sqrt((((((*this).x * (*this).x) + ((*this).y * (*this).y)) + ((*this).z * (*this).z)) + ((*this).w * (*this).w)));
        }
        Vector4 normalized() {
            float len = sqrt((((((*this).x * (*this).x) + ((*this).y * (*this).y)) + ((*this).z * (*this).z)) + ((*this).w * (*this).w)));
            if ((abs(len) <= EPSILON_6))
            {
                len = EPSILON_4;
            }
            return Vector4(((*this).x / len), ((*this).y / len), ((*this).z / len), ((*this).w / len));
        }
        Vector4 normalize() {
            float len = sqrt((((((*this).x * (*this).x) + ((*this).y * (*this).y)) + ((*this).z * (*this).z)) + ((*this).w * (*this).w)));
            if ((abs(len) <= EPSILON_6))
            {
                len = EPSILON_4;
            }
            (*this).x = ((*this).x / len);
            (*this).y = ((*this).y / len);
            (*this).z = ((*this).z / len);
            (*this).w = ((*this).w / len);
            return (*this);
        }
    };

    const Vector2 VECTOR2_ZERO = Vector2(0, 0);

    const Vector2 VECTOR2_ONE = Vector2(1, 1);

    const Vector2 VECTOR2_UP = Vector2(0, 1);

    const Vector2 VECTOR2_DOWN = Vector2(0, (-1));

    const Vector2 VECTOR2_RIGHT = Vector2(1, 0);

    const Vector2 VECTOR2_LEFT = Vector2((-1), 0);

    const Vector3 VECTOR3_ZERO = Vector3(0, 0, 0);

    const Vector3 VECTOR3_ONE = Vector3(1, 1, 1);

    const Vector3 VECTOR3_UP = Vector3(0, 1, 0);

    const Vector3 VECTOR3_DOWN = Vector3(0, (-1), 0);

    const Vector3 VECTOR3_RIGHT = Vector3(1, 0, 0);

    const Vector3 VECTOR3_LEFT = Vector3((-1), 0, 0);

    const Vector3 VECTOR3_FORWARD = Vector3(0, 0, 1);

    const Vector3 VECTOR3_BACK = Vector3(0, 0, (-1));

    const Vector4 VECTOR4_ZERO = Vector4(0, 0, 0, 0);

    const Vector4 VECTOR4_ONE = Vector4(1, 1, 1, 1);

    Vector2 vector2Random(float scale) {
        const float angle = (random() * PI_MUL_2);
        return Vector2((cos(angle) * scale), (sin(angle) * scale));
    }

    float vector2Dot(Vector2 v1, Vector2 v2) {
        return ((v1.x * v2.x) + (v1.y * v2.y));
    }

    float vector2CosA(Vector2 v1, Vector2 v2) {
        return (vector2Dot(v1, v2) / (v1.magnitude() * v2.magnitude()));
    }

    float vector2Radians(Vector2 v1, Vector2 v2) {
        return acos(vector2CosA(v1, v2));
    }

    float vector2Angles(Vector2 v1, Vector2 v2) {
        return radianToAngle(vector2Radians(v1, v2));
    }

    Vector3 vector3FromVector2(Vector2 v) {
        return Vector3(v.x, v.y, 1);
    }

    Vector3 vector3Random(float scale) {
        const float angle = (random() * PI_MUL_2);
        const float z = ((-1) + (random() * 2));
        const float xyScale = (sqrt((1 - (z * z))) * scale);
        return Vector3((cos(angle) * xyScale), (sin(angle) * xyScale), (z * scale));
    }

    Vector3 vector3Cross(Vector3 v1, Vector3 v2) {
        return Vector3(((v1.y * v2.z) - (v1.z * v2.y)), ((v1.z * v2.x) - (v1.x * v2.z)), ((v1.x * v2.y) - (v1.y * v2.x)));
    }

    float vector3Dot(Vector3 v1, Vector3 v2) {
        return (((v1.x * v2.x) + (v1.y * v2.y)) + (v1.z * v2.z));
    }

    float vector3CosA(Vector3 v1, Vector3 v2) {
        return (vector3Dot(v1, v2) / (v1.magnitude() * v2.magnitude()));
    }

    float vector3Radians(Vector3 v1, Vector3 v2) {
        return acos(vector3CosA(v1, v2));
    }

    float vector3Angles(Vector3 v1, Vector3 v2) {
        return radianToAngle(vector3Radians(v1, v2));
    }

    Vector4 vector4FromVector3(Vector3 v) {
        return Vector4(v.x, v.y, v.z, 1);
    }

    float vector4Dot(Vector4 v1, Vector4 v2) {
        return ((((v1.x * v2.x) + (v1.y * v2.y)) + (v1.z * v2.z)) + (v1.w * v2.w));
    }

    bool betweenVector2(Vector2 x, Vector2 a, Vector2 b) {
        return (between(x.x, a.x, b.x) && between(x.y, a.y, b.y));
    }

    bool betweenVector3(Vector3 x, Vector3 a, Vector3 b) {
        return ((between(x.x, a.x, b.x) && between(x.y, a.y, b.y)) && between(x.z, a.z, b.z));
    }

    Vector2 clampVector2(Vector2 x, Vector2 a, Vector2 b) {
        return Vector2(clamp(x.x, a.x, b.x), clamp(x.y, a.y, b.y));
    }

    Vector3 clampVector3(Vector3 x, Vector3 a, Vector3 b) {
        return Vector3(clamp(x.x, a.x, b.x), clamp(x.y, a.y, b.y), clamp(x.z, a.z, b.z));
    }

    Vector2 lerpVector2(Vector2 a, Vector2 b, float t) {
        return Vector2(lerp(a.x, b.x, t), lerp(a.y, b.y, t));
    }

    Vector3 lerpVector3(Vector3 a, Vector3 b, float t) {
        return Vector3(lerp(a.x, b.x, t), lerp(a.y, b.y, t), lerp(a.z, b.z, t));
    }

    Vector2 lerpVector2Comp(Vector2 a, Vector2 b, Vector2 t) {
        return Vector2(lerp(a.x, b.x, t.x), lerp(a.y, b.y, t.y));
    }

    Vector3 lerpVector3Comp(Vector3 a, Vector3 b, Vector3 t) {
        return Vector3(lerp(a.x, b.x, t.x), lerp(a.y, b.y, t.y), lerp(a.z, b.z, t.z));
    }

    Vector3 slerpVector3(Vector3 a, Vector3 b, float t) {
        const float ma = a.magnitude();
        const float mb = b.magnitude();
        if (((ma <= 0) || (mb <= 0)))
        {
            return lerpVector3(a, b, t);
        }
        Vector3 na = a.scale((1 / ma));
        Vector3 nb = b.scale((1 / mb));
        const float d = clamp(vector3Dot(na, nb), (-1), 1);
        Vector3 relRaw = nb.sub(na.scale(d));
        const float relMag = relRaw.magnitude();
        if ((relMag <= 0))
        {
            return lerpVector3(a, b, t);
        }
        Vector3 rel = relRaw.scale((1 / relMag));
        const float theta = (acos(d) * t);
        const float length = lerp(ma, mb, t);
        return na.scale(cos(theta)).add(rel.scale(sin(theta))).scale(length);
    }

    Vector3 sampleBezierCurve(Vector3 p0, Vector3 p1, Vector3 p2, float t) {
        const float s = (1 - t);
        return p0.scale((s * s)).add(p1.scale(((2 * t) * s))).add(p2.scale((t * t)));
    }

    Vector3 sampleBezierCurveCubic(Vector3 p0, Vector3 p1, Vector3 p2, Vector3 p3, float t) {
        const float s = (1 - t);
        return p0.scale(((s * s) * s)).add(p1.scale((((3 * t) * s) * s))).add(p2.scale((((3 * t) * t) * s))).add(p3.scale(((t * t) * t)));
    }


    // Generated from eokas module: eokas.math.geometry
    const float FLOAT32_MAX = 3.40282e+38;

    struct Spherical {
        float radius = 0;
        float phi = 0;
        float theta = 0;
        Spherical() = default;
        Spherical(float radius_, float phi_, float theta_) : radius(radius_), phi(phi_), theta(theta_) {}
    };

    Spherical sphericalFromVector3(Vector3 point) {
        const float radius = point.magnitude();
        if ((radius > 0))
        {
            return Spherical(radius, acos(clamp((point.y / radius), (-1), 1)), atan2(point.x, point.z));
        }
        return Spherical(radius, 0, 0);
    }

    Vector3 sphericalToVector3(Spherical s) {
        const float sinPhi = sin(s.phi);
        return Vector3(((s.radius * sinPhi) * sin(s.theta)), (s.radius * cos(s.phi)), ((s.radius * sinPhi) * cos(s.theta)));
    }

    struct Ray {
        Vector3 origin = Vector3(0, 0, 0);
        Vector3 direction = Vector3(0, 1, 0);
        Ray() = default;
        Ray(Vector3 origin_, Vector3 direction_) : origin(origin_), direction(direction_) {}
        Vector3 point(float t) {
            return (*this).origin.add((*this).direction.normalized().scale(t));
        }
    };

    struct Plane {
        Vector3 normal = Vector3(0, 1, 0);
        float distance = 0;
        Plane() = default;
        Plane(Vector3 normal_, float distance_) : normal(normal_), distance(distance_) {}
        float side(Vector3 p) {
            Vector3 n = (*this).normal.normalized();
            Vector3 o = n.scale((*this).distance);
            Vector3 m = p.sub(o);
            return vector3CosA(n, m);
        }
    };

    Plane planeFromNormalPosition(Vector3 normal, Vector3 position) {
        Vector3 n = normal.normalized();
        return Plane(normal, vector3Dot(n, position));
    }

    Plane planeFromPoints(Vector3 p1, Vector3 p2, Vector3 p3) {
        Vector3 a = p2.sub(p1);
        Vector3 b = p3.sub(p1);
        Vector3 n = vector3Cross(a, b);
        n.normalize();
        return Plane(n, vector3Dot(n, p1));
    }

    struct Sphere {
        Vector3 origin = Vector3(0, 0, 0);
        float radius = 1;
        Sphere() = default;
        Sphere(Vector3 origin_, float radius_) : origin(origin_), radius(radius_) {}
        float side(Vector3 p) {
            return (p.sub((*this).origin).magnitude() - (*this).radius);
        }
        bool include(Vector3 p) {
            return ((*this).side(p) <= 0);
        }
        Sphere expand(Vector3 p) {
            Vector3 dir = (*this).origin.sub(p);
            const float dis = dir.magnitude();
            if ((dis <= (*this).radius))
            {
                return (*this);
            }
            const float radius = ((dis + (*this).radius) * 0.5);
            dir.normalize();
            (*this).origin = p.add(dir.scale(radius));
            (*this).radius = radius;
            return (*this);
        }
    };

    struct Rect {
        Vector2 origin = Vector2(0, 0);
        Vector2 size = Vector2(0, 0);
        Rect() = default;
        Rect(Vector2 origin_, Vector2 size_) : origin(origin_), size(size_) {}
        bool contains(Vector2 point) {
            Vector2 end = (*this).origin.add((*this).size);
            return ((((point.x >= (*this).origin.x) && (point.x <= end.x)) && (point.y >= (*this).origin.y)) && (point.y <= end.y));
        }
    };

    struct Bounds2 {
        Vector2 min = Vector2(0, 0);
        Vector2 max = Vector2(0, 0);
        Bounds2() = default;
        Bounds2(Vector2 min_, Vector2 max_) : min(min_), max(max_) {}
        float width() {
            return ((*this).max.x - (*this).min.x);
        }
        void setWidth(float value) {
            const float c = (((*this).min.x + (*this).max.x) * 0.5);
            (*this).min.x = (c - (value * 0.5));
            (*this).max.x = (c + (value * 0.5));
        }
        float height() {
            return ((*this).max.y - (*this).min.y);
        }
        void setHeight(float value) {
            const float c = (((*this).min.y + (*this).max.y) * 0.5);
            (*this).min.y = (c - (value * 0.5));
            (*this).max.y = (c + (value * 0.5));
        }
        Vector2 size() {
            return (*this).max.sub((*this).min);
        }
        void setSize(Vector2 value) {
            Vector2 c = (*this).center();
            (*this).min = c.sub(value.scale(0.5));
            (*this).max = c.add(value.scale(0.5));
        }
        Vector2 center() {
            return (*this).min.add((*this).max).scale(0.5);
        }
        void setCenter(Vector2 value) {
            Vector2 d = value.sub((*this).center());
            (*this).min = (*this).min.add(d);
            (*this).max = (*this).max.add(d);
        }
        Vector2 extent() {
            return (*this).max.sub((*this).min).scale(0.5);
        }
        void setExtent(Vector2 value) {
            Vector2 c = (*this).center();
            (*this).min = c.sub(value);
            (*this).max = c.add(value);
        }
        bool contains(Vector2 p) {
            return betweenVector2(p, (*this).min, (*this).max);
        }
        Bounds2 expand(Vector2 p) {
            if (((*this).min.x > p.x))
            {
                (*this).min.x = p.x;
            }
            if (((*this).min.y > p.y))
            {
                (*this).min.y = p.y;
            }
            if (((*this).max.x < p.x))
            {
                (*this).max.x = p.x;
            }
            if (((*this).max.y < p.y))
            {
                (*this).max.y = p.y;
            }
            return (*this);
        }
        Bounds2 expandBounds(Bounds2 b) {
            (*this).expand(b.min);
            (*this).expand(b.max);
            return (*this);
        }
    };

    struct Bounds3 {
        Vector3 min = Vector3(0, 0, 0);
        Vector3 max = Vector3(0, 0, 0);
        Bounds3() = default;
        Bounds3(Vector3 min_, Vector3 max_) : min(min_), max(max_) {}
        float width() {
            return ((*this).max.x - (*this).min.x);
        }
        void setWidth(float value) {
            const float c = (((*this).min.x + (*this).max.x) * 0.5);
            (*this).min.x = (c - (value * 0.5));
            (*this).max.x = (c + (value * 0.5));
        }
        float height() {
            return ((*this).max.y - (*this).min.y);
        }
        void setHeight(float value) {
            const float c = (((*this).min.y + (*this).max.y) * 0.5);
            (*this).min.y = (c - (value * 0.5));
            (*this).max.y = (c + (value * 0.5));
        }
        float depth() {
            return ((*this).max.z - (*this).min.z);
        }
        void setDepth(float value) {
            const float c = (((*this).min.z + (*this).max.z) * 0.5);
            (*this).min.z = (c - (value * 0.5));
            (*this).max.z = (c + (value * 0.5));
        }
        Vector3 size() {
            return (*this).max.sub((*this).min);
        }
        Vector3 center() {
            return (*this).min.add((*this).max).scale(0.5);
        }
        void setCenter(Vector3 value) {
            Vector3 d = value.sub((*this).center());
            (*this).min = (*this).min.add(d);
            (*this).max = (*this).max.add(d);
        }
        Vector3 extent() {
            return (*this).max.sub((*this).min).scale(0.5);
        }
        void setExtent(Vector3 value) {
            Vector3 c = (*this).center();
            (*this).min = c.sub(value);
            (*this).max = c.add(value);
        }
        bool contains(Vector3 p) {
            return betweenVector3(p, (*this).min, (*this).max);
        }
        Bounds3 expand(Vector3 p) {
            if (((*this).min.x > p.x))
            {
                (*this).min.x = p.x;
            }
            if (((*this).min.y > p.y))
            {
                (*this).min.y = p.y;
            }
            if (((*this).min.z > p.z))
            {
                (*this).min.z = p.z;
            }
            if (((*this).max.x < p.x))
            {
                (*this).max.x = p.x;
            }
            if (((*this).max.y < p.y))
            {
                (*this).max.y = p.y;
            }
            if (((*this).max.z < p.z))
            {
                (*this).max.z = p.z;
            }
            return (*this);
        }
        Bounds3 expandBounds(Bounds3 b) {
            (*this).expand(b.min);
            (*this).expand(b.max);
            return (*this);
        }
    };

    bool intersectsRayPlaneHit(float t, Ray ray, Plane plane) {
        const float a = vector3Dot(plane.normal, ray.direction);
        if ((abs(a) <= EPSILON_6))
        {
            return false;
        }
        const float b = vector3Dot(plane.normal, plane.normal.scale(plane.distance));
        const float c = vector3Dot(plane.normal, ray.origin);
        t = ((b - c) / a);
        return (t >= 0);
    }

    bool intersectsRaySphereHit(float t, Ray ray, Sphere sphere) {
        Vector3 d = sphere.origin.sub(ray.origin);
        if ((d.sqrmagnitude() < (sphere.radius * sphere.radius)))
        {
            return false;
        }
        Vector3 ao = sphere.origin.sub(ray.origin);
        const float hv = vector3Dot(ao, ray.direction);
        Vector3 ap = ray.direction.scale(hv);
        const float el = ((sphere.radius * sphere.radius) - ao.sub(ap).sqrmagnitude());
        if ((el < 0))
        {
            return false;
        }
        t = (hv - el);
        return (t >= 0);
    }

    bool intersectsRayBounds3Hit(float t, Ray ray, Bounds3 bounds) {
        const Vector3 bmin = bounds.min;
        const Vector3 bmax = bounds.max;
        if (((((ray.origin.x > bmin.x) || (ray.origin.y > bmin.y)) || (ray.origin.z > bmin.z)) && (((ray.origin.x < bmax.x) || (ray.origin.y < bmax.y)) || (ray.origin.z < bmax.z))))
        {
            return false;
        }
        if (((ray.origin.x <= bmin.x) && (ray.direction.x <= 0)))
        {
            return false;
        }
        if (((ray.origin.x >= bmax.x) && (ray.direction.x >= 0)))
        {
            return false;
        }
        if (((ray.origin.y <= bmin.y) && (ray.direction.y <= 0)))
        {
            return false;
        }
        if (((ray.origin.y >= bmax.y) && (ray.direction.y >= 0)))
        {
            return false;
        }
        if (((ray.origin.z <= bmin.z) && (ray.direction.z <= 0)))
        {
            return false;
        }
        if (((ray.origin.z >= bmax.z) && (ray.direction.z >= 0)))
        {
            return false;
        }
        Vector3 ext = bounds.extent();
        const Plane p0 = Plane(Vector3((-1), 0, 0), ext.x);
        const Plane p1 = Plane(Vector3(1, 0, 0), ext.x);
        const Plane p2 = Plane(Vector3(0, (-1), 0), ext.y);
        const Plane p3 = Plane(Vector3(0, 1, 0), ext.y);
        const Plane p4 = Plane(Vector3(0, 0, (-1)), ext.z);
        const Plane p5 = Plane(Vector3(0, 0, 1), ext.z);
        float t0 = FLOAT32_MAX;
        float t1 = 0;
        float t2 = 0;
        float t3 = 0;
        float t4 = 0;
        float t5 = 0;
        intersectsRayPlaneHit(t0, ray, p0);
        intersectsRayPlaneHit(t1, ray, p1);
        intersectsRayPlaneHit(t2, ray, p2);
        intersectsRayPlaneHit(t3, ray, p3);
        intersectsRayPlaneHit(t4, ray, p4);
        intersectsRayPlaneHit(t5, ray, p5);
        float minT = t0;
        if ((t1 < minT))
        {
            minT = t1;
        }
        if ((t2 < minT))
        {
            minT = t2;
        }
        if ((t3 < minT))
        {
            minT = t3;
        }
        if ((t4 < minT))
        {
            minT = t4;
        }
        if ((t5 < minT))
        {
            minT = t5;
        }
        t = minT;
        return (t >= 0);
    }

    bool intersectsRayTriangle(float t, Ray ray, Vector3 v0, Vector3 v1, Vector3 v2) {
        t = 0;
        Vector3 e1 = v1.sub(v0);
        Vector3 e2 = v2.sub(v0);
        const Vector3 p = vector3Cross(ray.direction, e2);
        float det = vector3Dot(e1, p);
        Vector3 Tvec = Vector3(0, 0, 0);
        if ((det > 0))
        {
            Tvec = ray.origin.sub(v0);
        }
        else
        {
            Tvec = v0.sub(ray.origin);
            det = (0 - det);
        }
        if ((det < EPSILON_4))
        {
            return false;
        }
        const Vector3 Q = vector3Cross(Tvec, e1);
        const float u = vector3Dot(Tvec, p);
        if (((u < 0) || (u > det)))
        {
            return false;
        }
        const float v = vector3Dot(ray.direction, Q);
        if (((v < 0) || ((u + v) > det)))
        {
            return false;
        }
        t = vector3Dot(e2, Q);
        const float invdet = (1 / det);
        t = (t * invdet);
        return true;
    }

    bool intersectsRayPlane(Ray ray, Plane plane) {
        float t = FLOAT32_MAX;
        return intersectsRayPlaneHit(t, ray, plane);
    }

    bool intersectsRaySphere(Ray ray, Sphere sphere) {
        float t = FLOAT32_MAX;
        return intersectsRaySphereHit(t, ray, sphere);
    }

    bool intersectsRayBounds3(Ray ray, Bounds3 bounds) {
        float t = FLOAT32_MAX;
        return intersectsRayBounds3Hit(t, ray, bounds);
    }


    // Generated from eokas module: eokas.math.matrix
    struct Matrix2 : public Add<Matrix2>, public Sub<Matrix2>, public Mul<Matrix2>, public Neg<Matrix2>, public Equals<Matrix2> {
        float m00 = 0;
        float m01 = 0;
        float m10 = 0;
        float m11 = 0;
        Matrix2() = default;
        Matrix2(float m00_, float m01_, float m10_, float m11_) : m00(m00_), m01(m01_), m10(m10_), m11(m11_) {}
        float at(std::int32_t row, std::int32_t col) {
            if ((row == 0LL))
            {
                if ((col == 0LL))
                {
                    return (*this).m00;
                }
                return (*this).m01;
            }
            if ((col == 0LL))
            {
                return (*this).m10;
            }
            return (*this).m11;
        }
        void setAt(std::int32_t row, std::int32_t col, float v) {
            if ((row == 0LL))
            {
                if ((col == 0LL))
                {
                    (*this).m00 = v;
                }
                else
                {
                    (*this).m01 = v;
                }
            }
            else
            {
                if ((col == 0LL))
                {
                    (*this).m10 = v;
                }
                else
                {
                    (*this).m11 = v;
                }
            }
        }
        Matrix2 neg() override {
            return Matrix2((0 - (*this).m00), (0 - (*this).m01), (0 - (*this).m10), (0 - (*this).m11));
        }
        Matrix2 add(Matrix2 rhs) override {
            return Matrix2(((*this).m00 + rhs.m00), ((*this).m01 + rhs.m01), ((*this).m10 + rhs.m10), ((*this).m11 + rhs.m11));
        }
        Matrix2 sub(Matrix2 rhs) override {
            return Matrix2(((*this).m00 - rhs.m00), ((*this).m01 - rhs.m01), ((*this).m10 - rhs.m10), ((*this).m11 - rhs.m11));
        }
        Matrix2 mul(Matrix2 rhs) override {
            return Matrix2((((*this).m00 * rhs.m00) + ((*this).m01 * rhs.m10)), (((*this).m00 * rhs.m01) + ((*this).m01 * rhs.m11)), (((*this).m10 * rhs.m00) + ((*this).m11 * rhs.m10)), (((*this).m10 * rhs.m01) + ((*this).m11 * rhs.m11)));
        }
        Matrix2 scale(float t) {
            return Matrix2(((*this).m00 * t), ((*this).m01 * t), ((*this).m10 * t), ((*this).m11 * t));
        }
        bool equals(Matrix2 rhs) override {
            return ((((abs(((*this).m00 - rhs.m00)) <= EPSILON_6) && (abs(((*this).m01 - rhs.m01)) <= EPSILON_6)) && (abs(((*this).m10 - rhs.m10)) <= EPSILON_6)) && (abs(((*this).m11 - rhs.m11)) <= EPSILON_6));
        }
        float confactor(std::int32_t i, std::int32_t j) {
            float sign = 1;
            if ((((i + j) % 2LL) != 0LL))
            {
                sign = (-1);
            }
            const std::int32_t row = (1LL - i);
            const std::int32_t col = (1LL - i);
            return ((*this).at(row, col) * sign);
        }
        float determinant() {
            return (((*this).m00 * (*this).m11) - ((*this).m01 * (*this).m10));
        }
        Matrix2 transposed() {
            return Matrix2((*this).m00, (*this).m10, (*this).m01, (*this).m11);
        }
        Matrix2 transpose() {
            const float temp = (*this).m01;
            (*this).m01 = (*this).m10;
            (*this).m10 = temp;
            return (*this);
        }
        Matrix2 adjoint() {
            return Matrix2((*this).m11, (0 - (*this).m01), (0 - (*this).m10), (*this).m00);
        }
        Matrix2 inverse() {
            const float det = (*this).determinant();
            if ((abs(det) <= EPSILON_6))
            {
                return Matrix2(0, 0, 0, 0);
            }
            return (*this).adjoint().scale((1 / det));
        }
    };

    struct Matrix3 : public Add<Matrix3>, public Sub<Matrix3>, public Mul<Matrix3>, public Neg<Matrix3>, public Equals<Matrix3> {
        float m00 = 0;
        float m01 = 0;
        float m02 = 0;
        float m10 = 0;
        float m11 = 0;
        float m12 = 0;
        float m20 = 0;
        float m21 = 0;
        float m22 = 0;
        Matrix3() = default;
        Matrix3(float m00_, float m01_, float m02_, float m10_, float m11_, float m12_, float m20_, float m21_, float m22_) : m00(m00_), m01(m01_), m02(m02_), m10(m10_), m11(m11_), m12(m12_), m20(m20_), m21(m21_), m22(m22_) {}
        float at(std::int32_t row, std::int32_t col) {
            if ((row == 0LL))
            {
                if ((col == 0LL))
                {
                    return (*this).m00;
                }
                if ((col == 1LL))
                {
                    return (*this).m01;
                }
                return (*this).m02;
            }
            if ((row == 1LL))
            {
                if ((col == 0LL))
                {
                    return (*this).m10;
                }
                if ((col == 1LL))
                {
                    return (*this).m11;
                }
                return (*this).m12;
            }
            if ((col == 0LL))
            {
                return (*this).m20;
            }
            if ((col == 1LL))
            {
                return (*this).m21;
            }
            return (*this).m22;
        }
        void setAt(std::int32_t row, std::int32_t col, float v) {
            if ((row == 0LL))
            {
                if ((col == 0LL))
                {
                    (*this).m00 = v;
                }
                else
                {
                    if ((col == 1LL))
                    {
                        (*this).m01 = v;
                    }
                    else
                    {
                        (*this).m02 = v;
                    }
                }
            }
            else
            {
                if ((row == 1LL))
                {
                    if ((col == 0LL))
                    {
                        (*this).m10 = v;
                    }
                    else
                    {
                        if ((col == 1LL))
                        {
                            (*this).m11 = v;
                        }
                        else
                        {
                            (*this).m12 = v;
                        }
                    }
                }
                else
                {
                    if ((col == 0LL))
                    {
                        (*this).m20 = v;
                    }
                    else
                    {
                        if ((col == 1LL))
                        {
                            (*this).m21 = v;
                        }
                        else
                        {
                            (*this).m22 = v;
                        }
                    }
                }
            }
        }
        Matrix3 neg() override {
            return Matrix3((0 - (*this).m00), (0 - (*this).m01), (0 - (*this).m02), (0 - (*this).m10), (0 - (*this).m11), (0 - (*this).m12), (0 - (*this).m20), (0 - (*this).m21), (0 - (*this).m22));
        }
        Matrix3 add(Matrix3 rhs) override {
            return Matrix3(((*this).m00 + rhs.m00), ((*this).m01 + rhs.m01), ((*this).m02 + rhs.m02), ((*this).m10 + rhs.m10), ((*this).m11 + rhs.m11), ((*this).m12 + rhs.m12), ((*this).m20 + rhs.m20), ((*this).m21 + rhs.m21), ((*this).m22 + rhs.m22));
        }
        Matrix3 sub(Matrix3 rhs) override {
            return Matrix3(((*this).m00 - rhs.m00), ((*this).m01 - rhs.m01), ((*this).m02 - rhs.m02), ((*this).m10 - rhs.m10), ((*this).m11 - rhs.m11), ((*this).m12 - rhs.m12), ((*this).m20 - rhs.m20), ((*this).m21 - rhs.m21), ((*this).m22 - rhs.m22));
        }
        Matrix3 mul(Matrix3 rhs) override {
            return Matrix3(((*this).m00 * rhs.m00), ((*this).m01 * rhs.m01), ((*this).m02 * rhs.m02), ((*this).m10 * rhs.m10), ((*this).m11 * rhs.m11), ((*this).m12 * rhs.m12), ((*this).m20 * rhs.m20), ((*this).m21 * rhs.m21), ((*this).m22 * rhs.m22));
        }
        Matrix3 scale(float t) {
            return Matrix3(((*this).m00 * t), ((*this).m01 * t), ((*this).m02 * t), ((*this).m10 * t), ((*this).m11 * t), ((*this).m12 * t), ((*this).m20 * t), ((*this).m21 * t), ((*this).m22 * t));
        }
        bool equals(Matrix3 rhs) override {
            return (((((((((abs(((*this).m00 - rhs.m00)) <= EPSILON_6) && (abs(((*this).m01 - rhs.m01)) <= EPSILON_6)) && (abs(((*this).m02 - rhs.m02)) <= EPSILON_6)) && (abs(((*this).m10 - rhs.m10)) <= EPSILON_6)) && (abs(((*this).m11 - rhs.m11)) <= EPSILON_6)) && (abs(((*this).m12 - rhs.m12)) <= EPSILON_6)) && (abs(((*this).m20 - rhs.m20)) <= EPSILON_6)) && (abs(((*this).m21 - rhs.m21)) <= EPSILON_6)) && (abs(((*this).m22 - rhs.m22)) <= EPSILON_6));
        }
        float confactor(std::int32_t i, std::int32_t j) {
            Matrix2 cm = Matrix2(0, 0, 0, 0);
            std::int32_t row = 0LL;
            while ((row < 3LL))
            {
                std::int32_t col = 0LL;
                while ((col < 3LL))
                {
                    if (((row != i) && (col != j)))
                    {
                        const std::int32_t r = ((row < i) ? row : (row - 1LL));
                        const std::int32_t c = ((col < j) ? col : (col - 1LL));
                        cm.setAt(r, c, (*this).at(row, col));
                    }
                    col = (col + 1LL);
                }
                row = (row + 1LL);
            }
            float sign = 1;
            if ((((i + j) % 2LL) != 0LL))
            {
                sign = (-1);
            }
            return (sign * cm.determinant());
        }
        float determinant() {
            return ((((((((*this).m00 * (*this).m11) * (*this).m22) + (((*this).m01 * (*this).m12) * (*this).m20)) + (((*this).m02 * (*this).m10) * (*this).m21)) - (((*this).m02 * (*this).m11) * (*this).m20)) - (((*this).m00 * (*this).m12) * (*this).m21)) - (((*this).m01 * (*this).m10) * (*this).m22));
        }
        Matrix3 transposed() {
            return Matrix3((*this).m00, (*this).m10, (*this).m20, (*this).m01, (*this).m11, (*this).m21, (*this).m02, (*this).m12, (*this).m22);
        }
        Matrix3 transpose() {
            const Matrix3 t = (*this).transposed();
            (*this).m00 = t.m00;
            (*this).m01 = t.m01;
            (*this).m02 = t.m02;
            (*this).m10 = t.m10;
            (*this).m11 = t.m11;
            (*this).m12 = t.m12;
            (*this).m20 = t.m20;
            (*this).m21 = t.m21;
            (*this).m22 = t.m22;
            return (*this);
        }
        Matrix3 adjoint() {
            Matrix3 adj = Matrix3(0, 0, 0, 0, 0, 0, 0, 0, 0);
            adj.m00 = (*this).confactor(0LL, 0LL);
            adj.m01 = (*this).confactor(0LL, 1LL);
            adj.m02 = (*this).confactor(0LL, 2LL);
            adj.m10 = (*this).confactor(1LL, 0LL);
            adj.m11 = (*this).confactor(1LL, 1LL);
            adj.m12 = (*this).confactor(1LL, 2LL);
            adj.m20 = (*this).confactor(2LL, 0LL);
            adj.m21 = (*this).confactor(2LL, 1LL);
            adj.m22 = (*this).confactor(2LL, 2LL);
            adj.transpose();
            return adj;
        }
        Matrix3 inverse() {
            const float det = (*this).determinant();
            if ((abs(det) <= EPSILON_6))
            {
                return Matrix3(0, 0, 0, 0, 0, 0, 0, 0, 0);
            }
            return (*this).adjoint().scale((1 / det));
        }
    };

    struct Matrix4 : public Add<Matrix4>, public Sub<Matrix4>, public Mul<Matrix4>, public Neg<Matrix4>, public Equals<Matrix4> {
        float m00 = 0;
        float m01 = 0;
        float m02 = 0;
        float m03 = 0;
        float m10 = 0;
        float m11 = 0;
        float m12 = 0;
        float m13 = 0;
        float m20 = 0;
        float m21 = 0;
        float m22 = 0;
        float m23 = 0;
        float m30 = 0;
        float m31 = 0;
        float m32 = 0;
        float m33 = 0;
        Matrix4() = default;
        Matrix4(float m00_, float m01_, float m02_, float m03_, float m10_, float m11_, float m12_, float m13_, float m20_, float m21_, float m22_, float m23_, float m30_, float m31_, float m32_, float m33_) : m00(m00_), m01(m01_), m02(m02_), m03(m03_), m10(m10_), m11(m11_), m12(m12_), m13(m13_), m20(m20_), m21(m21_), m22(m22_), m23(m23_), m30(m30_), m31(m31_), m32(m32_), m33(m33_) {}
        float at(std::int32_t row, std::int32_t col) {
            if ((row == 0LL))
            {
                if ((col == 0LL))
                {
                    return (*this).m00;
                }
                if ((col == 1LL))
                {
                    return (*this).m01;
                }
                if ((col == 2LL))
                {
                    return (*this).m02;
                }
                return (*this).m03;
            }
            if ((row == 1LL))
            {
                if ((col == 0LL))
                {
                    return (*this).m10;
                }
                if ((col == 1LL))
                {
                    return (*this).m11;
                }
                if ((col == 2LL))
                {
                    return (*this).m12;
                }
                return (*this).m13;
            }
            if ((row == 2LL))
            {
                if ((col == 0LL))
                {
                    return (*this).m20;
                }
                if ((col == 1LL))
                {
                    return (*this).m21;
                }
                if ((col == 2LL))
                {
                    return (*this).m22;
                }
                return (*this).m23;
            }
            if ((col == 0LL))
            {
                return (*this).m30;
            }
            if ((col == 1LL))
            {
                return (*this).m31;
            }
            if ((col == 2LL))
            {
                return (*this).m32;
            }
            return (*this).m33;
        }
        void setAt(std::int32_t row, std::int32_t col, float v) {
            if ((row == 0LL))
            {
                if ((col == 0LL))
                {
                    (*this).m00 = v;
                }
                else
                {
                    if ((col == 1LL))
                    {
                        (*this).m01 = v;
                    }
                    else
                    {
                        if ((col == 2LL))
                        {
                            (*this).m02 = v;
                        }
                        else
                        {
                            (*this).m03 = v;
                        }
                    }
                }
            }
            else
            {
                if ((row == 1LL))
                {
                    if ((col == 0LL))
                    {
                        (*this).m10 = v;
                    }
                    else
                    {
                        if ((col == 1LL))
                        {
                            (*this).m11 = v;
                        }
                        else
                        {
                            if ((col == 2LL))
                            {
                                (*this).m12 = v;
                            }
                            else
                            {
                                (*this).m13 = v;
                            }
                        }
                    }
                }
                else
                {
                    if ((row == 2LL))
                    {
                        if ((col == 0LL))
                        {
                            (*this).m20 = v;
                        }
                        else
                        {
                            if ((col == 1LL))
                            {
                                (*this).m21 = v;
                            }
                            else
                            {
                                if ((col == 2LL))
                                {
                                    (*this).m22 = v;
                                }
                                else
                                {
                                    (*this).m23 = v;
                                }
                            }
                        }
                    }
                    else
                    {
                        if ((col == 0LL))
                        {
                            (*this).m30 = v;
                        }
                        else
                        {
                            if ((col == 1LL))
                            {
                                (*this).m31 = v;
                            }
                            else
                            {
                                if ((col == 2LL))
                                {
                                    (*this).m32 = v;
                                }
                                else
                                {
                                    (*this).m33 = v;
                                }
                            }
                        }
                    }
                }
            }
        }
        Matrix4 neg() override {
            return Matrix4((0 - (*this).m00), (0 - (*this).m01), (0 - (*this).m02), (0 - (*this).m03), (0 - (*this).m10), (0 - (*this).m11), (0 - (*this).m12), (0 - (*this).m13), (0 - (*this).m20), (0 - (*this).m21), (0 - (*this).m22), (0 - (*this).m23), (0 - (*this).m30), (0 - (*this).m31), (0 - (*this).m32), (0 - (*this).m33));
        }
        Matrix4 add(Matrix4 rhs) override {
            return Matrix4(((*this).m00 + rhs.m00), ((*this).m01 + rhs.m01), ((*this).m02 + rhs.m02), ((*this).m03 + rhs.m03), ((*this).m10 + rhs.m10), ((*this).m11 + rhs.m11), ((*this).m12 + rhs.m12), ((*this).m13 + rhs.m13), ((*this).m20 + rhs.m20), ((*this).m21 + rhs.m21), ((*this).m22 + rhs.m22), ((*this).m23 + rhs.m23), ((*this).m30 + rhs.m30), ((*this).m31 + rhs.m31), ((*this).m32 + rhs.m32), ((*this).m33 + rhs.m33));
        }
        Matrix4 sub(Matrix4 rhs) override {
            return Matrix4(((*this).m00 - rhs.m00), ((*this).m01 - rhs.m01), ((*this).m02 - rhs.m02), ((*this).m03 - rhs.m03), ((*this).m10 - rhs.m10), ((*this).m11 - rhs.m11), ((*this).m12 - rhs.m12), ((*this).m13 - rhs.m13), ((*this).m20 - rhs.m20), ((*this).m21 - rhs.m21), ((*this).m22 - rhs.m22), ((*this).m23 - rhs.m23), ((*this).m30 - rhs.m30), ((*this).m31 - rhs.m31), ((*this).m32 - rhs.m32), ((*this).m33 - rhs.m33));
        }
        Matrix4 mul(Matrix4 rhs) override {
            return Matrix4(((*this).m00 * rhs.m00), ((*this).m01 * rhs.m01), ((*this).m02 * rhs.m02), ((*this).m03 * rhs.m03), ((*this).m10 * rhs.m10), ((*this).m11 * rhs.m11), ((*this).m12 * rhs.m12), ((*this).m13 * rhs.m13), ((*this).m20 * rhs.m20), ((*this).m21 * rhs.m21), ((*this).m22 * rhs.m22), ((*this).m23 * rhs.m23), ((*this).m30 * rhs.m30), ((*this).m31 * rhs.m31), ((*this).m32 * rhs.m32), ((*this).m33 * rhs.m33));
        }
        Matrix4 scale(float t) {
            return Matrix4(((*this).m00 * t), ((*this).m01 * t), ((*this).m02 * t), ((*this).m03 * t), ((*this).m10 * t), ((*this).m11 * t), ((*this).m12 * t), ((*this).m13 * t), ((*this).m20 * t), ((*this).m21 * t), ((*this).m22 * t), ((*this).m23 * t), ((*this).m30 * t), ((*this).m31 * t), ((*this).m32 * t), ((*this).m33 * t));
        }
        bool equals(Matrix4 rhs) override {
            return ((((((((((((((((abs(((*this).m00 - rhs.m00)) <= EPSILON_6) && (abs(((*this).m01 - rhs.m01)) <= EPSILON_6)) && (abs(((*this).m02 - rhs.m02)) <= EPSILON_6)) && (abs(((*this).m03 - rhs.m03)) <= EPSILON_6)) && (abs(((*this).m10 - rhs.m10)) <= EPSILON_6)) && (abs(((*this).m11 - rhs.m11)) <= EPSILON_6)) && (abs(((*this).m12 - rhs.m12)) <= EPSILON_6)) && (abs(((*this).m13 - rhs.m13)) <= EPSILON_6)) && (abs(((*this).m20 - rhs.m20)) <= EPSILON_6)) && (abs(((*this).m21 - rhs.m21)) <= EPSILON_6)) && (abs(((*this).m22 - rhs.m22)) <= EPSILON_6)) && (abs(((*this).m23 - rhs.m23)) <= EPSILON_6)) && (abs(((*this).m30 - rhs.m30)) <= EPSILON_6)) && (abs(((*this).m31 - rhs.m31)) <= EPSILON_6)) && (abs(((*this).m32 - rhs.m32)) <= EPSILON_6)) && (abs(((*this).m33 - rhs.m33)) <= EPSILON_6));
        }
        float confactor(std::int32_t i, std::int32_t j) {
            Matrix3 cm = Matrix3(0, 0, 0, 0, 0, 0, 0, 0, 0);
            std::int32_t row = 0LL;
            while ((row < 4LL))
            {
                std::int32_t col = 0LL;
                while ((col < 4LL))
                {
                    if (((row != i) && (col != j)))
                    {
                        const std::int32_t r = ((row < i) ? row : (row - 1LL));
                        const std::int32_t c = ((col < j) ? col : (col - 1LL));
                        cm.setAt(r, c, (*this).at(row, col));
                    }
                    col = (col + 1LL);
                }
                row = (row + 1LL);
            }
            float sign = 1;
            if ((((i + j) % 2LL) != 0LL))
            {
                sign = (-1);
            }
            return (sign * cm.determinant());
        }
        float determinant() {
            return (((((((((((*this).m00 * (*this).m11) * (*this).m22) * (*this).m33) + ((((*this).m01 * (*this).m12) * (*this).m23) * (*this).m30)) + ((((*this).m02 * (*this).m13) * (*this).m20) * (*this).m31)) + ((((*this).m03 * (*this).m10) * (*this).m21) * (*this).m32)) - ((((*this).m03 * (*this).m12) * (*this).m21) * (*this).m30)) - ((((*this).m00 * (*this).m13) * (*this).m22) * (*this).m31)) - ((((*this).m01 * (*this).m10) * (*this).m23) * (*this).m32)) - ((((*this).m02 * (*this).m11) * (*this).m20) * (*this).m33));
        }
        Matrix4 transposed() {
            return Matrix4((*this).m00, (*this).m10, (*this).m20, (*this).m30, (*this).m01, (*this).m11, (*this).m21, (*this).m31, (*this).m02, (*this).m12, (*this).m22, (*this).m32, (*this).m03, (*this).m13, (*this).m23, (*this).m33);
        }
        Matrix4 transpose() {
            const Matrix4 t = (*this).transposed();
            (*this).m00 = t.m00;
            (*this).m01 = t.m01;
            (*this).m02 = t.m02;
            (*this).m03 = t.m03;
            (*this).m10 = t.m10;
            (*this).m11 = t.m11;
            (*this).m12 = t.m12;
            (*this).m13 = t.m13;
            (*this).m20 = t.m20;
            (*this).m21 = t.m21;
            (*this).m22 = t.m22;
            (*this).m23 = t.m23;
            (*this).m30 = t.m30;
            (*this).m31 = t.m31;
            (*this).m32 = t.m32;
            (*this).m33 = t.m33;
            return (*this);
        }
        Matrix4 adjoint() {
            Matrix4 adj = Matrix4(0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0);
            adj.m00 = (*this).confactor(0LL, 0LL);
            adj.m01 = (*this).confactor(0LL, 1LL);
            adj.m02 = (*this).confactor(0LL, 2LL);
            adj.m03 = (*this).confactor(0LL, 3LL);
            adj.m10 = (*this).confactor(1LL, 0LL);
            adj.m11 = (*this).confactor(1LL, 1LL);
            adj.m12 = (*this).confactor(1LL, 2LL);
            adj.m13 = (*this).confactor(1LL, 3LL);
            adj.m20 = (*this).confactor(2LL, 0LL);
            adj.m21 = (*this).confactor(2LL, 1LL);
            adj.m22 = (*this).confactor(2LL, 2LL);
            adj.m23 = (*this).confactor(2LL, 3LL);
            adj.m30 = (*this).confactor(3LL, 0LL);
            adj.m31 = (*this).confactor(3LL, 1LL);
            adj.m32 = (*this).confactor(3LL, 2LL);
            adj.m33 = (*this).confactor(3LL, 3LL);
            adj.transpose();
            return adj;
        }
        Matrix4 inverse() {
            const float det = (*this).determinant();
            if ((abs(det) <= EPSILON_6))
            {
                return Matrix4(0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0);
            }
            return (*this).adjoint().scale((1 / det));
        }
    };

    const Matrix2 MATRIX2_ZERO = Matrix2(0, 0, 0, 0);

    const Matrix2 MATRIX2_IDENTITY = Matrix2(1, 0, 0, 1);

    const Matrix3 MATRIX3_ZERO = Matrix3(0, 0, 0, 0, 0, 0, 0, 0, 0);

    const Matrix3 MATRIX3_IDENTITY = Matrix3(1, 0, 0, 0, 1, 0, 0, 0, 1);

    const Matrix4 MATRIX4_ZERO = Matrix4(0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0);

    const Matrix4 MATRIX4_IDENTITY = Matrix4(1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1);

    Matrix3 matrix3Translation(Vector2 dir) {
        Matrix3 m = MATRIX3_IDENTITY;
        m.m20 = dir.x;
        m.m21 = dir.y;
        return m;
    }

    Matrix3 matrix3Rotation(Vector2 axis, float angle) {
        const float sinAngle = sin(angle);
        const float cosAngle = cos(angle);
        const float x = axis.x;
        const float y = axis.y;
        Matrix3 m = MATRIX3_IDENTITY;
        m.m00 = cosAngle;
        m.m01 = sinAngle;
        m.m02 = 0;
        m.m10 = (0 - sinAngle);
        m.m11 = cosAngle;
        m.m12 = 0;
        m.m20 = ((x * (1 - cosAngle)) + (y * sinAngle));
        m.m21 = ((y * (1 - cosAngle)) - (x * cosAngle));
        m.m22 = 1;
        return m;
    }

    Matrix3 matrix3Scaling(Vector2 scale) {
        Matrix3 m = MATRIX3_IDENTITY;
        m.m00 = scale.x;
        m.m11 = scale.y;
        return m;
    }

    Vector3 matrix3TransformVec(Vector3 v, Matrix3 t) {
        return Vector3((((v.x * t.m00) + (v.y * t.m10)) + (v.z * t.m20)), (((v.x * t.m01) + (v.y * t.m11)) + (v.z * t.m21)), (((v.x * t.m02) + (v.y * t.m12)) + (v.z * t.m22)));
    }

    Matrix3 matrix3Transform(Matrix3 m, Matrix3 t) {
        return Matrix3((((m.m00 * t.m00) + (m.m01 * t.m10)) + (m.m02 * t.m20)), (((m.m00 * t.m01) + (m.m01 * t.m11)) + (m.m02 * t.m21)), (((m.m00 * t.m02) + (m.m01 * t.m12)) + (m.m02 * t.m22)), (((m.m10 * t.m00) + (m.m11 * t.m10)) + (m.m12 * t.m20)), (((m.m10 * t.m01) + (m.m11 * t.m11)) + (m.m12 * t.m21)), (((m.m10 * t.m02) + (m.m11 * t.m12)) + (m.m12 * t.m22)), (((m.m20 * t.m00) + (m.m21 * t.m10)) + (m.m22 * t.m20)), (((m.m20 * t.m01) + (m.m21 * t.m11)) + (m.m22 * t.m21)), (((m.m20 * t.m02) + (m.m21 * t.m12)) + (m.m22 * t.m22)));
    }

    Matrix4 matrix4Translate(Vector3 dir) {
        Matrix4 m = MATRIX4_IDENTITY;
        m.m30 = dir.x;
        m.m31 = dir.y;
        m.m32 = dir.z;
        return m;
    }

    Matrix4 matrix4Rotate(Vector3 axis, float angle) {
        const float x = axis.x;
        const float y = axis.y;
        const float z = axis.z;
        const float sinAngle = sin(angle);
        const float cosAngle = cos(angle);
        const float t = (1 - cosAngle);
        Matrix4 m = MATRIX4_IDENTITY;
        m.m00 = (((x * x) * t) + cosAngle);
        m.m10 = (((x * y) * t) - (z * sinAngle));
        m.m20 = (((x * z) * t) + (y * sinAngle));
        m.m01 = (((y * x) * t) + (z * sinAngle));
        m.m11 = (((y * y) * t) + cosAngle);
        m.m21 = (((y * z) * t) - (x * sinAngle));
        m.m02 = (((z * x) * t) - (y * sinAngle));
        m.m12 = (((z * y) * t) + (x * sinAngle));
        m.m22 = (((z * z) * t) + cosAngle);
        return m;
    }

    Matrix4 matrix4Scale(Vector3 scale) {
        Matrix4 m = MATRIX4_IDENTITY;
        m.m00 = scale.x;
        m.m11 = scale.y;
        m.m22 = scale.z;
        return m;
    }

    Matrix4 matrix4LookToLH(Vector3 pos, Vector3 forward, Vector3 up) {
        Vector3 r2 = forward.normalized();
        Vector3 r0 = vector3Cross(up, r2);
        r0.normalize();
        Vector3 r1 = vector3Cross(r2, r0);
        Vector3 negpos = pos.neg();
        const float d0 = vector3Dot(r0, negpos);
        const float d1 = vector3Dot(r1, negpos);
        const float d2 = vector3Dot(r2, negpos);
        Matrix4 m = Matrix4(r0.x, r0.y, r0.z, d0, r1.x, r1.y, r1.z, d1, r2.x, r2.y, r2.z, d2, 0, 0, 0, 1);
        m.transpose();
        return m;
    }

    Matrix4 matrix4LookAtLH(Vector3 pos, Vector3 focus, Vector3 up) {
        return matrix4LookToLH(pos, focus.sub(pos), up);
    }

    Matrix4 matrix4LookToRH(Vector3 pos, Vector3 forward, Vector3 up) {
        return matrix4LookToLH(pos, forward.neg(), up);
    }

    Matrix4 matrix4LookAtRH(Vector3 pos, Vector3 focus, Vector3 up) {
        return matrix4LookToLH(pos, pos.sub(focus), up);
    }

    Matrix4 matrix4OrthographicLH(float width, float height, float near, float far) {
        const float range = (1 / (far - near));
        return Matrix4((2 / width), 0, 0, 0, 0, (2 / height), 0, 0, 0, 0, range, 0, 0, 0, (0 - (range * near)), 1);
    }

    Matrix4 matrix4OrthographicRH(float width, float height, float near, float far) {
        const float range = (1 / (near - far));
        return Matrix4((2 / width), 0, 0, 0, 0, (2 / height), 0, 0, 0, 0, range, 0, 0, 0, (range * near), 1);
    }

    Matrix4 matrix4OrthographicOffCenterLH(float left, float right, float top, float bottom, float near, float far) {
        const float reciprocalWidth = (1 / (right - left));
        const float reciprocalHeight = (1 / (top - bottom));
        const float range = (1 / (far - near));
        return Matrix4((reciprocalHeight + reciprocalWidth), 0, 0, 0, 0, (reciprocalHeight + reciprocalHeight), 0, 0, 0, 0, range, 0, (0 - ((left + right) * reciprocalWidth)), (0 - ((top + bottom) * reciprocalHeight)), (0 - (range * near)), 1);
    }

    Matrix4 matrix4OrthographicOffCenterRH(float left, float right, float top, float bottom, float near, float far) {
        const float reciprocalWidth = (1 / (right - left));
        const float reciprocalHeight = (1 / (top - bottom));
        const float range = (1 / (near - far));
        return Matrix4((reciprocalHeight + reciprocalWidth), 0, 0, 0, 0, (reciprocalHeight + reciprocalHeight), 0, 0, 0, 0, range, 0, (0 - ((left + right) * reciprocalWidth)), (0 - ((top + bottom) * reciprocalHeight)), (range * near), 1);
    }

    Matrix4 matrix4PerspectiveLH(float width, float height, float near, float far) {
        const float twoNear = (near + near);
        const float range = (far / (far - near));
        return Matrix4((twoNear / width), 0, 0, 0, 0, (twoNear / height), 0, 0, 0, 0, range, 1, 0, 0, (0 - (range * near)), 0);
    }

    Matrix4 matrix4PerspectiveRH(float width, float height, float near, float far) {
        const float twoNear = (near + near);
        const float range = (far / (near - far));
        return Matrix4((twoNear / width), 0, 0, 0, 0, (twoNear / height), 0, 0, 0, 0, range, (-1), 0, 0, (range * near), 0);
    }

    Matrix4 matrix4PerspectiveFovLH(float fov, float aspect, float near, float far) {
        const float sinFov = sin((fov * 0.5));
        const float cosFov = cos((fov * 0.5));
        const float height = (cosFov / sinFov);
        const float width = (height / aspect);
        const float range = (far / (far - near));
        return Matrix4(width, 0, 0, 0, 0, height, 0, 0, 0, 0, range, 1, 0, 0, (0 - (range * near)), 0);
    }

    Matrix4 matrix4PerspectiveFovRH(float fov, float aspect, float near, float far) {
        const float sinFov = sin((fov * 0.5));
        const float cosFov = cos((fov * 0.5));
        const float height = (cosFov / sinFov);
        const float width = (height / aspect);
        const float range = (far / (near - far));
        return Matrix4(width, 0, 0, 0, 0, height, 0, 0, 0, 0, range, 1, 0, 0, (range * near), 0);
    }

    Matrix4 matrix4PerspectiveOffCenterLH(float left, float right, float top, float bottom, float near, float far) {
        const float twoNear = (near + near);
        const float reciprocalWidth = (1 / (right - left));
        const float reciprocalHeight = (1 / (top - bottom));
        const float range = (far / (far - near));
        return Matrix4((twoNear * reciprocalWidth), 0, 0, 0, 0, (twoNear * reciprocalHeight), 0, 0, (0 - ((left + right) * reciprocalWidth)), (0 - ((top + bottom) * reciprocalHeight)), range, 1, 0, 0, (0 - (range * near)), 0);
    }

    Matrix4 matrix4PerspectiveOffCenterRH(float left, float right, float top, float bottom, float near, float far) {
        const float twoNear = (near + near);
        const float reciprocalWidth = (1 / (right - left));
        const float reciprocalHeight = (1 / (top - bottom));
        const float range = (far / (near - far));
        return Matrix4((twoNear * reciprocalWidth), 0, 0, 0, 0, (twoNear * reciprocalHeight), 0, 0, ((left + right) * reciprocalWidth), ((top + bottom) * reciprocalHeight), range, (-1), 0, 0, (range * near), 0);
    }

    Vector4 matrix4TransformVec(Vector4 v, Matrix4 t) {
        return Vector4(((((v.x * t.m00) + (v.y * t.m10)) + (v.z * t.m20)) + (v.w * t.m30)), ((((v.x * t.m01) + (v.y * t.m11)) + (v.z * t.m21)) + (v.w * t.m31)), ((((v.x * t.m02) + (v.y * t.m12)) + (v.z * t.m22)) + (v.w * t.m32)), ((((v.x * t.m03) + (v.y * t.m13)) + (v.z * t.m23)) + (v.w * t.m33)));
    }

    Matrix4 matrix4Transform(Matrix4 m, Matrix4 t) {
        return Matrix4(((((m.m00 * t.m00) + (m.m01 * t.m10)) + (m.m02 * t.m20)) + (m.m03 * t.m30)), ((((m.m00 * t.m01) + (m.m01 * t.m11)) + (m.m02 * t.m21)) + (m.m03 * t.m31)), ((((m.m00 * t.m02) + (m.m01 * t.m12)) + (m.m02 * t.m22)) + (m.m03 * t.m32)), ((((m.m00 * t.m03) + (m.m01 * t.m13)) + (m.m02 * t.m23)) + (m.m03 * t.m33)), ((((m.m10 * t.m00) + (m.m11 * t.m10)) + (m.m12 * t.m20)) + (m.m13 * t.m30)), ((((m.m10 * t.m01) + (m.m11 * t.m11)) + (m.m12 * t.m21)) + (m.m13 * t.m31)), ((((m.m10 * t.m02) + (m.m11 * t.m12)) + (m.m12 * t.m22)) + (m.m13 * t.m32)), ((((m.m10 * t.m03) + (m.m11 * t.m13)) + (m.m12 * t.m23)) + (m.m13 * t.m33)), ((((m.m20 * t.m00) + (m.m21 * t.m10)) + (m.m22 * t.m20)) + (m.m23 * t.m30)), ((((m.m20 * t.m01) + (m.m21 * t.m11)) + (m.m22 * t.m21)) + (m.m23 * t.m31)), ((((m.m20 * t.m02) + (m.m21 * t.m12)) + (m.m22 * t.m22)) + (m.m23 * t.m32)), ((((m.m20 * t.m03) + (m.m21 * t.m13)) + (m.m22 * t.m23)) + (m.m23 * t.m33)), ((((m.m30 * t.m00) + (m.m31 * t.m10)) + (m.m32 * t.m20)) + (m.m33 * t.m30)), ((((m.m30 * t.m01) + (m.m31 * t.m11)) + (m.m32 * t.m21)) + (m.m33 * t.m31)), ((((m.m30 * t.m02) + (m.m31 * t.m12)) + (m.m32 * t.m22)) + (m.m33 * t.m32)), ((((m.m30 * t.m03) + (m.m31 * t.m13)) + (m.m32 * t.m23)) + (m.m33 * t.m33)));
    }

    Matrix4 matrix4FromMatrix3(Matrix3 m) {
        return Matrix4(m.m00, m.m01, m.m02, 0, m.m10, m.m11, m.m12, 0, m.m20, m.m21, m.m22, 0, 0, 0, 0, 1);
    }


    // Generated from eokas module: eokas.math.quat
    struct Quaternion : public Add<Quaternion>, public Sub<Quaternion>, public Mul<Quaternion>, public Neg<Quaternion>, public Equals<Quaternion> {
        float x = 0;
        float y = 0;
        float z = 0;
        float w = 0;
        Quaternion() = default;
        Quaternion(float x_, float y_, float z_, float w_) : x(x_), y(y_), z(z_), w(w_) {}
        Quaternion neg() override {
            return Quaternion((0 - (*this).x), (0 - (*this).y), (0 - (*this).z), (0 - (*this).w));
        }
        Quaternion add(Quaternion rhs) override {
            return Quaternion(((*this).x + rhs.x), ((*this).y + rhs.y), ((*this).z + rhs.z), ((*this).w + rhs.w));
        }
        Quaternion sub(Quaternion rhs) override {
            return Quaternion(((*this).x - rhs.x), ((*this).y - rhs.y), ((*this).z - rhs.z), ((*this).w - rhs.w));
        }
        Quaternion mul(Quaternion rhs) override {
            return Quaternion((((((*this).w * rhs.x) + ((*this).x * rhs.w)) + ((*this).y * rhs.z)) - ((*this).z * rhs.y)), (((((*this).w * rhs.y) - ((*this).x * rhs.z)) + ((*this).y * rhs.w)) + ((*this).z * rhs.x)), (((((*this).w * rhs.z) + ((*this).x * rhs.y)) - ((*this).y * rhs.x)) + ((*this).z * rhs.w)), (((((*this).w * rhs.w) - ((*this).x * rhs.x)) - ((*this).y * rhs.y)) - ((*this).z * rhs.z)));
        }
        bool equals(Quaternion rhs) override {
            return ((((abs(((*this).x - rhs.x)) <= EPSILON_6) && (abs(((*this).y - rhs.y)) <= EPSILON_6)) && (abs(((*this).z - rhs.z)) <= EPSILON_6)) && (abs(((*this).w - rhs.w)) <= EPSILON_6));
        }
        float sqrmagnitude() {
            return (((((*this).x * (*this).x) + ((*this).y * (*this).y)) + ((*this).z * (*this).z)) + ((*this).w * (*this).w));
        }
        float magnitude() {
            return sqrt((((((*this).x * (*this).x) + ((*this).y * (*this).y)) + ((*this).z * (*this).z)) + ((*this).w * (*this).w)));
        }
        Quaternion conjugate() {
            return Quaternion((0 - (*this).x), (0 - (*this).y), (0 - (*this).z), (*this).w);
        }
        Quaternion inverse() {
            float mag = sqrt((((((*this).x * (*this).x) + ((*this).y * (*this).y)) + ((*this).z * (*this).z)) + ((*this).w * (*this).w)));
            if ((abs(mag) <= EPSILON_6))
            {
                mag = EPSILON_4;
            }
            return Quaternion(((0 - (*this).x) / mag), ((0 - (*this).y) / mag), ((0 - (*this).z) / mag), ((*this).w / mag));
        }
    };

    const Quaternion QUATERNION_IDENTITY = Quaternion(0, 0, 0, 1);

    Quaternion quaternionRotateAxisAngle(Vector3 axis, float angle) {
        Vector3 n = axis.normalized();
        const float a = angleToRadian(angle);
        const float half = (a * 0.5);
        const float s = sin(half);
        return Quaternion((n.x * s), (n.y * s), (n.z * s), cos(half));
    }

    Quaternion quaternionRotateEulerAngles(float x, float y, float z) {
        Quaternion qx = quaternionRotateAxisAngle(VECTOR3_RIGHT, x);
        Quaternion qy = quaternionRotateAxisAngle(VECTOR3_UP, y);
        Quaternion qz = quaternionRotateAxisAngle(VECTOR3_FORWARD, z);
        return qx.mul(qy).mul(qz);
    }

    Quaternion quaternionRotateBetweenVec(Vector3 a, Vector3 b) {
        Vector3 na = a.normalized();
        Vector3 nb = b.normalized();
        const float d = vector3Dot(na, nb);
        if ((d >= (1 - EPSILON_6)))
        {
            return QUATERNION_IDENTITY;
        }
        if ((d <= ((-1) + EPSILON_6)))
        {
            Vector3 axis = vector3Cross(VECTOR3_RIGHT, na);
            if ((axis.sqrmagnitude() <= EPSILON_6))
            {
                axis = vector3Cross(VECTOR3_UP, na);
            }
            return quaternionRotateAxisAngle(axis, 180);
        }
        Vector3 c = vector3Cross(na, nb);
        Quaternion q = Quaternion(c.x, c.y, c.z, (1 + d));
        const float mag = q.magnitude();
        if ((mag > 0))
        {
            q.x = (q.x / mag);
            q.y = (q.y / mag);
            q.z = (q.z / mag);
            q.w = (q.w / mag);
        }
        return q;
    }

    Quaternion quaternionRotateBetweenQuat(Quaternion a, Quaternion b) {
        return a.inverse().mul(b);
    }

    Quaternion lerpQuaternion(Quaternion a, Quaternion b, float t) {
        Quaternion result = Quaternion(lerp(a.x, b.x, t), lerp(a.y, b.y, t), lerp(a.z, b.z, t), lerp(a.w, b.w, t));
        const float mag = result.magnitude();
        if ((mag > 0))
        {
            result.x = (result.x / mag);
            result.y = (result.y / mag);
            result.z = (result.z / mag);
            result.w = (result.w / mag);
        }
        return result;
    }

    Quaternion slerpQuaternion(Quaternion a, Quaternion b, float t) {
        float d = ((((a.x * b.x) + (a.y * b.y)) + (a.z * b.z)) + (a.w * b.w));
        Quaternion end = b;
        if ((d < 0))
        {
            d = (0 - d);
            end = b.neg();
        }
        if ((d > 0.9995))
        {
            return lerpQuaternion(a, end, t);
        }
        d = clamp(d, (-1), 1);
        const float theta = acos(d);
        const float sinTheta = sin(theta);
        if ((sinTheta == 0))
        {
            return a;
        }
        const float w1 = (sin(((1 - t) * theta)) / sinTheta);
        const float w2 = (sin((t * theta)) / sinTheta);
        return Quaternion(((a.x * w1) + (end.x * w2)), ((a.y * w1) + (end.y * w2)), ((a.z * w1) + (end.z * w2)), ((a.w * w1) + (end.w * w2)));
    }


    // Generated from eokas module: eokas.test
    struct CaseState {
        std::string name = std::string("", 0);
        bool active = false;
        bool failed = false;
        bool skipped = false;
        std::int32_t checks = 0LL;
        std::int32_t fails = 0LL;
        CaseState() = default;
        CaseState(std::string name_, bool active_, bool failed_, bool skipped_, std::int32_t checks_, std::int32_t fails_) : name(name_), active(active_), failed(failed_), skipped(skipped_), checks(checks_), fails(fails_) {}
    };

    std::string gPrefix = std::string("", 0);

    std::string gFilter = std::string("", 0);

    CaseState gCurrent = CaseState(std::string("", 0), false, false, false, 0LL, 0LL);

    std::vector<std::string> gMessages = std::vector<std::string>{};

    std::int32_t gMatched = 0LL;

    std::int32_t gPassed = 0LL;

    std::int32_t gFailed = 0LL;

    std::int32_t gSkipped = 0LL;

    std::string join2(std::string a, std::string b) {
        return (a + b);
    }

    std::string join3(std::string a, std::string b, std::string c) {
        return ((a + b) + c);
    }

    bool nameHasFilter(std::string full, std::string filter) {
        if ((static_cast<std::int32_t>(filter.size()) == 0LL))
        {
            return true;
        }
        const std::int32_t fcount = static_cast<std::int32_t>(filter.size());
        const std::int32_t n = (static_cast<std::int32_t>(full.size()) - fcount);
        if ((n < 0LL))
        {
            return false;
        }
        std::int32_t i = 0LL;
        while ((i <= n))
        {
            if ((eokas_string_slice(full, i, fcount) == filter))
            {
                return true;
            }
            i = (i + 1LL);
        }
        return false;
    }

    std::string caseName(std::string leaf) {
        if ((static_cast<std::int32_t>(gPrefix.size()) == 0LL))
        {
            return leaf;
        }
        return join3(gPrefix, std::string("/", 1), leaf);
    }

    void recordFail(std::string msg) {
        if ((!gCurrent.active))
        {
            writeLine(join2(std::string("eokas.test: assertion outside test: ", 36), msg));
            gFailed = (gFailed + 1LL);
            return;
        }
        gCurrent.failed = true;
        gCurrent.fails = (gCurrent.fails + 1LL);
        gMessages.push_back(msg);
    }

    void recordPass() {
        if ((!gCurrent.active))
        {
            return;
        }
        gCurrent.checks = (gCurrent.checks + 1LL);
    }

    template<typename T>
    struct Expect {
        T actual;
        Expect() = default;
        Expect(T actual_) : actual(actual_) {}
        bool toBe(T expected) {
            recordPass();
            if (((*this).actual == expected))
            {
                return true;
            }
            recordFail(std::string("expect.toBe failed", 18));
            return false;
        }
        bool notToBe(T expected) {
            recordPass();
            if (((*this).actual != expected))
            {
                return true;
            }
            recordFail(std::string("expect.notToBe failed", 21));
            return false;
        }
    };

    template<typename T>
    Expect<T> expect(T actual) {
        return Expect<T>(actual);
    }

    bool assert(bool cond, std::string msg) {
        recordPass();
        if (cond)
        {
            return true;
        }
        recordFail(join2(std::string("assert failed: ", 15), msg));
        return false;
    }

    void fail(std::string msg) {
        recordFail(msg);
    }

    void skip(std::string msg) {
        if ((!gCurrent.active))
        {
            writeLine(join2(std::string("eokas.test: skip outside test: ", 31), msg));
            return;
        }
        gCurrent.skipped = true;
        if ((static_cast<std::int32_t>(msg.size()) > 0LL))
        {
            gMessages.push_back(join2(std::string("skipped: ", 9), msg));
        }
    }

    void describe(std::string name, std::function<void()> body) {
        const std::string saved = gPrefix;
        if ((static_cast<std::int32_t>(gPrefix.size()) == 0LL))
        {
            gPrefix = name;
        }
        else
        {
            gPrefix = join3(gPrefix, std::string("/", 1), name);
        }
        body();
        gPrefix = saved;
    }

    void test(std::string name, std::function<void()> body) {
        const std::string full = caseName(name);
        if ((!nameHasFilter(full, gFilter)))
        {
            return;
        }
        gMatched = (gMatched + 1LL);
        gCurrent.name = full;
        gCurrent.active = true;
        gCurrent.failed = false;
        gCurrent.skipped = false;
        gCurrent.checks = 0LL;
        gCurrent.fails = 0LL;
        gMessages.clear();
        body();
        gCurrent.active = false;
        if (gCurrent.skipped)
        {
            gSkipped = (gSkipped + 1LL);
            writeLine(join3(std::string("  ", 2), full, std::string(" ... skipped", 12)));
        }
        else
        {
            if (gCurrent.failed)
            {
                gFailed = (gFailed + 1LL);
                writeLine(join3(std::string("  ", 2), full, std::string(" ... failed", 11)));
            }
            else
            {
                gPassed = (gPassed + 1LL);
                writeLine(join3(std::string("  ", 2), full, std::string(" ... ok", 7)));
            }
        }
        std::int32_t i = 0LL;
        while ((i < static_cast<std::int32_t>(gMessages.size())))
        {
            writeLine(join2(std::string("    ", 4), gMessages[i]));
            i = (i + 1LL);
        }
        gMessages.clear();
    }

    std::int32_t suite(std::vector<std::string> args, std::function<void()> body) {
        gFilter = std::string("", 0);
        if ((static_cast<std::int32_t>(args.size()) > 0LL))
        {
            gFilter = args[0LL];
        }
        gPrefix = std::string("", 0);
        gMatched = 0LL;
        gPassed = 0LL;
        gFailed = 0LL;
        gSkipped = 0LL;
        gCurrent = CaseState(std::string("", 0), false, false, false, 0LL, 0LL);
        gMessages.clear();
        writeLine(std::string("eokas.test", 10));
        body();
        if (((static_cast<std::int32_t>(gFilter.size()) > 0LL) && (gMatched == 0LL)))
        {
            writeLine(join2(std::string("unknown unit case: ", 19), gFilter));
            return 2LL;
        }
        const std::string summary = join2(std::string("eokas.test: ", 12), std::to_string(static_cast<long long>(gFailed)));
        const std::string summary2 = join2(summary, std::string(" failed, ", 9));
        const std::string summary3 = join2(summary2, std::to_string(static_cast<long long>(gSkipped)));
        const std::string summary4 = join2(summary3, std::string(" skipped, ", 10));
        const std::string summary5 = join2(summary4, std::to_string(static_cast<long long>(gPassed)));
        writeLine(join2(summary5, std::string(" passed", 7)));
        if ((gFailed == 0LL))
        {
            return 0LL;
        }
        return 1LL;
    }


    // Generated from eokas module: eokas.utests.builtins
    void runBuiltins() {
        describe(std::string("builtins", 8), [=]() -> void {
            test(std::string("scalar type annotations", 23), [=]() -> void {
                std::int8_t a = 1LL;
                std::int16_t b = 2LL;
                std::int32_t c = 3LL;
                std::int64_t d = 4LL;
                std::uint8_t e = 5LL;
                std::uint16_t u16v = 6LL;
                std::uint32_t g = 7LL;
                std::uint64_t h = 8LL;
                float x = 1.5;
                double y = 2.5;
                bool ok = true;
                std::string s = std::string("hi", 2);
                expect((a == 1LL)).toBe(true);
                expect((b == 2LL)).toBe(true);
                expect(c).toBe(3LL);
                expect((d == 4LL)).toBe(true);
                expect((e == 5LL)).toBe(true);
                expect((u16v == 6LL)).toBe(true);
                expect((g == 7LL)).toBe(true);
                expect((h == 8LL)).toBe(true);
                expect(x).toBe(1.5);
                expect(y).toBe(2.5);
                expect(ok).toBe(true);
                expect(s).toBe(std::string("hi", 2));
            });
            test(std::string("array value, count, index read and write", 40), [=]() -> void {
                std::vector<std::int32_t> xs = std::vector<std::int32_t>{1LL, 2LL, 3LL, 4LL, 5LL};
                expect(static_cast<std::int32_t>(xs.size())).toBe(5LL);
                expect(xs[0LL]).toBe(1LL);
                xs[0LL] = (xs[0LL] + 1LL);
                expect(xs[0LL]).toBe(2LL);
                std::vector<std::int32_t> empty = std::vector<std::int32_t>{};
                expect(static_cast<std::int32_t>(empty.size())).toBe(0LL);
                std::vector<std::int32_t> mixed = std::vector<std::int32_t>{0LL, (1LL + 2LL), 3LL};
                expect(mixed[1LL]).toBe(3LL);
            });
            test(std::string("array push pop insert remove clear", 34), [=]() -> void {
                std::vector<std::int32_t> xs = std::vector<std::int32_t>{1LL, 2LL, 3LL};
                xs.push_back(6LL);
                expect(static_cast<std::int32_t>(xs.size())).toBe(4LL);
                expect(eokas_array_pop(xs)).toBe(6LL);
                expect(static_cast<std::int32_t>(xs.size())).toBe(3LL);
                xs.insert(xs.begin() + 0LL, 9LL);
                expect(xs[0LL]).toBe(9LL);
                expect(xs[1LL]).toBe(1LL);
                xs.erase(xs.begin() + 0LL);
                expect(xs[0LL]).toBe(1LL);
                expect(static_cast<std::int32_t>(xs.size())).toBe(3LL);
                xs.clear();
                expect(static_cast<std::int32_t>(xs.size())).toBe(0LL);
            });
            test(std::string("val array is readable but holds its own object", 46), [=]() -> void {
                const std::vector<std::int32_t> xs = std::vector<std::int32_t>{1LL, 2LL, 3LL};
                expect(static_cast<std::int32_t>(xs.size())).toBe(3LL);
                expect(xs[1LL]).toBe(2LL);
            });
            test(std::string("string count at concat slice replace startsWith", 47), [=]() -> void {
                std::string s = std::string("abc", 3);
                expect(static_cast<std::int32_t>(s.size())).toBe(3LL);
                expect((eokas_string_at(s, 0LL) == 'a')).toBe(true);
                expect((s + std::string("d", 1))).toBe(std::string("abcd", 4));
                std::string cat = (s + std::string("d", 1));
                expect(eokas_string_slice(cat, 1LL, 2LL)).toBe(std::string("bc", 2));
                std::string src = std::string("abcabc", 6);
                expect(eokas_string_replace(src, std::string("bc", 2), std::string("X", 1))).toBe(std::string("aXaX", 4));
                expect(eokas_string_starts_with(s, std::string("ab", 2))).toBe(true);
                expect(eokas_string_starts_with(s, std::string("x", 1))).toBe(false);
            });
            test(std::string("string default is empty and comparison is byte order", 52), [=]() -> void {
                std::string s;
                expect(s).toBe(std::string("", 0));
                expect(static_cast<std::int32_t>(s.size())).toBe(0LL);
                expect((std::string("abc", 3) == std::string("abc", 3))).toBe(true);
                expect((std::string("abc", 3) != std::string("abd", 3))).toBe(true);
                expect((std::string("a", 1) < std::string("b", 1))).toBe(true);
                expect((std::string("b", 1) > std::string("a", 1))).toBe(true);
            });
        });
    }


    // Generated from eokas module: eokas.utests.color
    void runColor() {
        describe(std::string("color", 5), [=]() -> void {
            test(std::string("add sub invert clamp and equals", 31), [=]() -> void {
                Color c = Color(0.2, 0.4, 0.6, 1);
                Color d = Color(0.2, 0.1, 0.1, 0);
                expect(c.add(d).equals(Color(0.4, 0.5, 0.7, 1))).toBe(true);
                expect(c.sub(d).equals(Color(0, 0.3, 0.5, 1))).toBe(true);
                expect(Color(0, 0, 0, 0).neg().equals(Color(1, 1, 1, 1))).toBe(true);
                Color overflow = Color(1.5, (-0.2), 0.5, 2);
                overflow.clamp();
                expect(overflow.equals(Color(1, 0, 0.5, 1))).toBe(true);
                expect(Color(0.1, 0.2, 0.3, 0.4).equals(Color(0.1, 0.2, 0.3, 0.5))).toBe(false);
            });
            test(std::string("mul and clampRange", 18), [=]() -> void {
                Color c = Color(0.5, 0.5, 0.5, 1);
                expect(c.mul(Color(0.5, 1, 2, 1)).equals(Color(0.25, 0.5, 1, 1))).toBe(true);
                Color wide = Color((-1), 2, 0.5, 0.5);
                wide.clampRange(0, 1);
                expect(wide.equals(Color(0, 1, 0.5, 0.5))).toBe(true);
            });
        });
        describe(std::string("pixels", 6), [=]() -> void {
            test(std::string("format size and pack unpack", 27), [=]() -> void {
                expect((colorFormatSize(ColorFormat::A8_UNORM) == 1LL)).toBe(true);
                expect((colorFormatSize(ColorFormat::R8G8B8A8_UNORM) == 4LL)).toBe(true);
                expect((colorFormatSize(ColorFormat::R16G16B16A16_FLOAT) == 8LL)).toBe(true);
                const std::uint32_t packed = R8G8B8A8(1LL, 2LL, 3LL, 4LL);
                expect((R8G8B8A8_R(packed) == 1LL)).toBe(true);
                expect((R8G8B8A8_A(packed) == 4LL)).toBe(true);
            });
            test(std::string("colorMap of r8 getArea", 22), [=]() -> void {
                ColorMap image = colorMapFromFormat(2LL, 3LL, ColorFormat::R8_UNORM);
                expect((image.width == 2LL)).toBe(true);
                expect((image.height == 3LL)).toBe(true);
                expect((image.format == ColorFormat::R8_UNORM)).toBe(true);
                expect((static_cast<std::int32_t>(image.data.size()) == 6LL)).toBe(true);
                image.data[0LL] = 9LL;
                const ColorMap filled = colorMapFromData(1LL, 1LL, ColorFormat::R8_UNORM, std::vector<std::uint8_t>{7LL});
                expect((filled.data[0LL] == 7LL)).toBe(true);
                const ColorMap area = image.getArea(0LL, 0LL, 1LL, 1LL);
                expect((area.width == 1LL)).toBe(true);
                expect((area.height == 1LL)).toBe(true);
                expect((area.data[0LL] == 9LL)).toBe(true);
            });
            test(std::string("rgba stride getArea setArea and clear", 37), [=]() -> void {
                ColorMap image = colorMapFromFormat(2LL, 2LL, ColorFormat::R8G8B8A8_UNORM);
                expect((static_cast<std::int32_t>(image.data.size()) == 16LL)).toBe(true);
                image.data[4LL] = 11LL;
                image.data[5LL] = 22LL;
                image.data[6LL] = 33LL;
                image.data[7LL] = 44LL;
                const ColorMap area = image.getArea(1LL, 0LL, 1LL, 1LL);
                expect((static_cast<std::int32_t>(area.data.size()) == 4LL)).toBe(true);
                expect((area.data[0LL] == 11LL)).toBe(true);
                expect((area.data[3LL] == 44LL)).toBe(true);
                ColorMap dest = colorMapFromFormat(2LL, 2LL, ColorFormat::R8G8B8A8_UNORM);
                dest.setArea(0LL, 1LL, area);
                expect((dest.data[8LL] == 11LL)).toBe(true);
                expect((dest.data[11LL] == 44LL)).toBe(true);
                ColorMap other = colorMapFromFormat(1LL, 1LL, ColorFormat::R8_UNORM);
                other.data[0LL] = 99LL;
                dest.setArea(0LL, 0LL, other);
                expect((dest.data[0LL] == 0LL)).toBe(true);
                dest.clear();
                expect((dest.width == 0LL)).toBe(true);
                expect((dest.height == 0LL)).toBe(true);
                expect((dest.format == ColorFormat::Unknown)).toBe(true);
                expect((static_cast<std::int32_t>(dest.data.size()) == 0LL)).toBe(true);
            });
        });
    }


    // Generated from eokas module: eokas.utests.compat
    // schema Named (契约); value type is std::shared_ptr<Named>
    struct Named {
        virtual ~Named() = default;
        virtual std::string name() = 0;
    };

    struct Person : public Named {
        std::string label = std::string("", 0);
        Person() = default;
        Person(std::string label_) : label(label_) {}
        std::string name() override {
            return (*this).label;
        }
    };

    void runCompat() {
        describe(std::string("compat", 6), [=]() -> void {
            test(std::string("signed integer family widens narrow to wide", 43), [=]() -> void {
                std::int8_t a = 3LL;
                std::int16_t b = a;
                std::int32_t c = b;
                std::int64_t d = c;
                expect((b == 3LL)).toBe(true);
                expect(c).toBe(3LL);
                expect((d == 3LL)).toBe(true);
            });
            test(std::string("unsigned integer family widens narrow to wide", 45), [=]() -> void {
                std::uint8_t u = 3LL;
                std::uint16_t v = u;
                std::uint32_t w = v;
                std::uint64_t x = w;
                expect((v == 3LL)).toBe(true);
                expect((w == 3LL)).toBe(true);
                expect((x == 3LL)).toBe(true);
            });
            test(std::string("float family widens F32 to F64", 30), [=]() -> void {
                float x = 1;
                double y = x;
                expect(y).toBe(1);
            });
            test(std::string("integer literals adapt to annotated integer types", 49), [=]() -> void {
                std::int16_t n = 3LL;
                std::uint32_t u = 5LL;
                expect((n == 3LL)).toBe(true);
                expect((u == 5LL)).toBe(true);
            });
            test(std::string("struct value is compatible with schema it satisfies", 51), [=]() -> void {
                std::shared_ptr<Named> boxed = std::static_pointer_cast<Named>(std::make_shared<Person>(Person(std::string("ada", 3))));
                expect((boxed)->name()).toBe(std::string("ada", 3));
                boxed = std::static_pointer_cast<Named>(std::make_shared<Person>(Person(std::string("bob", 3))));
                expect((boxed)->name()).toBe(std::string("bob", 3));
            });
        });
    }


    // Generated from eokas module: eokas.utests.control
    enum class Kind {
        A = 0,
        B = 1,
    };

    void runControl() {
        describe(std::string("control", 7), [=]() -> void {
            test(std::string("block scope shadows outer bindings", 34), [=]() -> void {
                std::int32_t x = 0LL;
                {
                    std::int32_t x = 10LL;
                    expect(x).toBe(10LL);
                    {
                        std::int32_t x = 20LL;
                        expect(x).toBe(20LL);
                    }
                    expect(x).toBe(10LL);
                }
                expect(x).toBe(0LL);
            });
            test(std::string("if else and else if require Bool", 32), [=]() -> void {
                std::int32_t n = 0LL;
                bool ok = true;
                if (ok)
                {
                    n = 1LL;
                }
                expect(n).toBe(1LL);
                if ((n < 1LL))
                {
                    n = (-1LL);
                }
                else
                    if ((n == 1LL))
                    {
                        n = 2LL;
                    }
                    else
                    {
                        n = 3LL;
                    }
                expect(n).toBe(2LL);
            });
            test(std::string("switch on integer", 17), [=]() -> void {
                std::int32_t expr = 1LL;
                std::int32_t n = 0LL;
                switch (expr) {
                    case 1LL: {
                        n = 1LL;
                        break;
                        break;
                    }
                    default: {
                        n = 9LL;
                        break;
                        break;
                    }
                }
                expect(n).toBe(1LL);
                switch (0LL) {
                    case 1LL: {
                        n = 1LL;
                        break;
                        break;
                    }
                    default: {
                        n = 4LL;
                        break;
                        break;
                    }
                }
                expect(n).toBe(4LL);
            });
            test(std::string("switch on enum", 14), [=]() -> void {
                Kind k = Kind::A;
                std::int32_t n = 0LL;
                switch (k) {
                    case Kind::A: {
                        n = 10LL;
                        break;
                        break;
                    }
                    default: {
                        n = 0LL;
                        break;
                        break;
                    }
                }
                expect(n).toBe(10LL);
            });
            test(std::string("string equality branches", 24), [=]() -> void {
                std::string s = std::string("b", 1);
                std::int32_t n = 0LL;
                if ((s == std::string("a", 1)))
                {
                    n = 1LL;
                }
                else
                {
                    if ((s == std::string("b", 1)))
                    {
                        n = 2LL;
                    }
                    else
                    {
                        n = 3LL;
                    }
                }
                expect(n).toBe(2LL);
            });
            test(std::string("while loops until condition is false", 36), [=]() -> void {
                std::int32_t n = 0LL;
                while ((n < 3LL))
                {
                    n = (n + 1LL);
                }
                expect(n).toBe(3LL);
            });
            test(std::string("for init cond step", 18), [=]() -> void {
                std::int32_t n = 0LL;
                for (std::int32_t i = 0LL; (i < 4LL); i = (i + 1LL))
                {
                    n = (n + i);
                }
                expect(n).toBe(6LL);
            });
            test(std::string("break leaves the nearest loop", 29), [=]() -> void {
                std::int32_t i = 0LL;
                while (true)
                {
                    i = (i + 1LL);
                    if ((i == 3LL))
                    {
                        break;
                    }
                }
                expect(i).toBe(3LL);
            });
            test(std::string("continue starts the next iteration", 34), [=]() -> void {
                std::int32_t sum = 0LL;
                for (std::int32_t i = 0LL; (i < 5LL); i = (i + 1LL))
                {
                    if ((i == 2LL))
                    {
                        continue;
                    }
                    sum = (sum + i);
                }
                expect(sum).toBe(8LL);
            });
            test(std::string("break in switch does not leave the loop", 39), [=]() -> void {
                std::int32_t n = 0LL;
                std::int32_t i = 0LL;
                while ((i < 2LL))
                {
                    switch (i) {
                        case 0LL: {
                            n = (n + 1LL);
                            break;
                            break;
                        }
                        default: {
                            n = (n + 10LL);
                            break;
                            break;
                        }
                    }
                    i = (i + 1LL);
                }
                expect(n).toBe(11LL);
            });
        });
    }


    // Generated from eokas module: eokas.utests.functions
    std::int32_t twice(std::int32_t x) {
        return (x + x);
    }

    std::int32_t bump(std::int32_t y) {
        y = (y + 1LL);
        return y;
    }

    std::int32_t take(std::int32_t x) {
        return x;
    }

    void none() {
        return;
    }

    template<typename T>
    T identity(T x) {
        return x;
    }

    template<typename T>
    bool isValid(T x) {
        return true;
    }

    std::int32_t fib(std::int32_t x) {
        if ((x == 1LL))
        {
            return 1LL;
        }
        if ((x == 2LL))
        {
            return 1LL;
        }
        return (fib((x - 1LL)) + fib((x - 2LL)));
    }

    std::int32_t sign(std::int32_t x) {
        switch (x) {
            case 0LL: {
                return 0LL;
                break;
            }
            default: {
                return ((x > 0LL) ? 1LL : (-1LL));
                break;
            }
        }
    }

    void runFunctions() {
        describe(std::string("functions", 9), [=]() -> void {
            test(std::string("top-level function call", 23), [=]() -> void {
                expect(twice(2LL)).toBe(4LL);
                expect(take(9LL)).toBe(9LL);
            });
            test(std::string("var params can be assigned in the callee", 40), [=]() -> void {
                expect(bump(1LL)).toBe(2LL);
                expect(take(9LL)).toBe(9LL);
            });
            test(std::string("function value bound to proc type", 33), [=]() -> void {
                const std::function<bool(std::int32_t)> myFunc = [=](std::int32_t x) -> bool {
                    return (x > 0LL);
                };
                expect(myFunc(1LL)).toBe(true);
                expect(myFunc((-1LL))).toBe(false);
            });
            test(std::string("named function recursion", 24), [=]() -> void {
                expect(fib(6LL)).toBe(8LL);
            });
            test(std::string("nested function value self is innermost", 39), [=]() -> void {
                const std::function<std::int32_t()> outer = [=]() -> std::int32_t {
                    const std::function<std::int32_t()> inner = [=]() -> std::int32_t {
                        return 7LL;
                    };
                    return inner();
                };
                expect(outer()).toBe(7LL);
            });
            test(std::string("void return and generic call", 28), [=]() -> void {
                none();
                expect(identity<std::int32_t>(42LL)).toBe(42LL);
                expect(identity(std::string("ok", 2))).toBe(std::string("ok", 2));
                expect(isValid<std::int32_t>(1LL)).toBe(true);
                expect(isValid(true)).toBe(true);
            });
            test(std::string("return from switch ends the function", 36), [=]() -> void {
                expect(sign(0LL)).toBe(0LL);
                expect(sign(8LL)).toBe(1LL);
                expect(sign((-3LL))).toBe((-1LL));
            });
        });
    }


    // Generated from eokas module: eokas.utests.geometry
    bool geoAlmost(float a, float b) {
        const float d = (a - b);
        return (abs(d) <= 0.001);
    }

    void runGeometry() {
        describe(std::string("geometry", 8), [=]() -> void {
            test(std::string("spherical conversion", 20), [=]() -> void {
                Spherical s = sphericalFromVector3(VECTOR3_ZERO);
                assert(geoAlmost(s.radius, 0), std::string("zero r", 6));
                assert(geoAlmost(s.phi, 0), std::string("zero phi", 8));
                Vector3 p = Vector3(0, 0, 2);
                Spherical sp = sphericalFromVector3(p);
                assert(geoAlmost(sp.radius, 2), std::string("r", 1));
                Vector3 back = sphericalToVector3(sp);
                expect(back.equals(p)).toBe(true);
            });
            test(std::string("ray point", 9), [=]() -> void {
                Ray ray = Ray(VECTOR3_ZERO, VECTOR3_FORWARD);
                expect(ray.point(0).equals(VECTOR3_ZERO)).toBe(true);
                expect(ray.point(2).equals(Vector3(0, 0, 2))).toBe(true);
            });
            test(std::string("plane side and factories", 24), [=]() -> void {
                Plane plane = Plane(VECTOR3_FORWARD, 0);
                const float s0 = plane.side(Vector3(0, 0, 1));
                expect((s0 > 0)).toBe(true);
                Plane fromN = planeFromNormalPosition(VECTOR3_UP, VECTOR3_ZERO);
                expect(fromN.normal.equals(VECTOR3_UP)).toBe(true);
                assert(geoAlmost(fromN.distance, 0), std::string("dist", 4));
                Plane fromP = planeFromPoints(VECTOR3_ZERO, VECTOR3_RIGHT, VECTOR3_FORWARD);
                expect((fromP.normal.equals(VECTOR3_UP) || fromP.normal.equals(VECTOR3_DOWN))).toBe(true);
            });
            test(std::string("sphere include expand side", 26), [=]() -> void {
                Sphere sph = Sphere(VECTOR3_ZERO, 2);
                expect(sph.include(Vector3(1, 0, 0))).toBe(true);
                expect(sph.include(Vector3(3, 0, 0))).toBe(false);
                assert(geoAlmost(sph.side(VECTOR3_ZERO), (-2)), std::string("inside side", 11));
                sph.expand(Vector3(1, 0, 0));
                assert(geoAlmost(sph.radius, 2), std::string("no expand", 9));
                sph.expand(Vector3(6, 0, 0));
                expect(sph.include(Vector3(6, 0, 0))).toBe(true);
            });
            test(std::string("rect contains", 13), [=]() -> void {
                Rect r = Rect(Vector2(0, 0), Vector2(10, 10));
                expect(r.contains(Vector2(5, 5))).toBe(true);
                expect(r.contains(Vector2(0, 0))).toBe(true);
                expect(r.contains(Vector2(10, 10))).toBe(true);
                expect(r.contains(Vector2(11, 5))).toBe(false);
                expect(r.contains(Vector2(5, (-1)))).toBe(false);
            });
            test(std::string("bounds2 size center extent expand", 33), [=]() -> void {
                Bounds2 b = Bounds2(Vector2(0, 0), Vector2(4, 6));
                assert(geoAlmost(b.width(), 4), std::string("w", 1));
                assert(geoAlmost(b.height(), 6), std::string("h", 1));
                expect(b.size().equals(Vector2(4, 6))).toBe(true);
                expect(b.center().equals(Vector2(2, 3))).toBe(true);
                expect(b.extent().equals(Vector2(2, 3))).toBe(true);
                expect(b.contains(Vector2(1, 1))).toBe(true);
                expect(b.contains(Vector2(9, 1))).toBe(false);
                b.setWidth(8);
                assert(geoAlmost(b.width(), 8), std::string("setw", 4));
                b.setHeight(2);
                assert(geoAlmost(b.height(), 2), std::string("seth", 4));
                b.setSize(Vector2(4, 4));
                expect(b.size().equals(Vector2(4, 4))).toBe(true);
                b.setCenter(VECTOR2_ZERO);
                expect(b.center().equals(VECTOR2_ZERO)).toBe(true);
                b.setExtent(VECTOR2_ONE);
                expect(b.extent().equals(VECTOR2_ONE)).toBe(true);
                b.expand(Vector2(5, (-5)));
                expect(b.contains(Vector2(5, (-5)))).toBe(true);
                Bounds2 extra = Bounds2(Vector2((-8), (-8)), Vector2(8, 8));
                b.expandBounds(extra);
                expect(b.contains(Vector2((-8), 8))).toBe(true);
            });
            test(std::string("bounds3 size center extent expand", 33), [=]() -> void {
                Bounds3 b = Bounds3(VECTOR3_ZERO, Vector3(4, 6, 8));
                assert(geoAlmost(b.width(), 4), std::string("w", 1));
                assert(geoAlmost(b.height(), 6), std::string("h", 1));
                assert(geoAlmost(b.depth(), 8), std::string("d", 1));
                expect(b.size().equals(Vector3(4, 6, 8))).toBe(true);
                expect(b.center().equals(Vector3(2, 3, 4))).toBe(true);
                expect(b.extent().equals(Vector3(2, 3, 4))).toBe(true);
                expect(b.contains(Vector3(1, 1, 1))).toBe(true);
                expect(b.contains(Vector3(9, 0, 0))).toBe(false);
                b.setWidth(10);
                assert(geoAlmost(b.width(), 10), std::string("setw", 4));
                b.setHeight(2);
                assert(geoAlmost(b.height(), 2), std::string("seth", 4));
                b.setDepth(4);
                assert(geoAlmost(b.depth(), 4), std::string("setd", 4));
                b.setCenter(VECTOR3_ZERO);
                expect(b.center().equals(VECTOR3_ZERO)).toBe(true);
                b.setExtent(VECTOR3_ONE);
                expect(b.extent().equals(VECTOR3_ONE)).toBe(true);
                b.expand(Vector3(5, (-5), 3));
                expect(b.contains(Vector3(5, (-5), 3))).toBe(true);
                Bounds3 extra = Bounds3(Vector3((-8), (-8), (-8)), Vector3(8, 8, 8));
                b.expandBounds(extra);
                expect(b.contains(Vector3((-8), 8, 0))).toBe(true);
            });
            test(std::string("ray plane sphere bounds triangle intersects", 43), [=]() -> void {
                Ray ray = Ray(Vector3(0, 0, (-5)), VECTOR3_FORWARD);
                Plane plane = Plane(VECTOR3_FORWARD, 0);
                expect(intersectsRayPlane(ray, plane)).toBe(true);
                float t = 0;
                expect(intersectsRayPlaneHit(t, ray, plane)).toBe(true);
                expect((t >= 0)).toBe(true);
                Ray missRay = Ray(Vector3(0, 0, 5), VECTOR3_FORWARD);
                expect(intersectsRayPlane(missRay, plane)).toBe(false);
                Ray para = Ray(VECTOR3_ZERO, VECTOR3_RIGHT);
                expect(intersectsRayPlane(para, plane)).toBe(false);
                Sphere sph = Sphere(VECTOR3_ZERO, 2);
                Ray hitRay = Ray(Vector3(0, 0, (-5)), VECTOR3_FORWARD);
                expect(intersectsRaySphere(hitRay, sph)).toBe(true);
                Ray inside = Ray(VECTOR3_ZERO, VECTOR3_FORWARD);
                expect(intersectsRaySphere(inside, sph)).toBe(false);
                Ray away = Ray(Vector3(0, 0, (-5)), VECTOR3_BACK);
                expect(intersectsRaySphere(away, sph)).toBe(false);
                float ts = 0;
                expect(intersectsRaySphereHit(ts, hitRay, sph)).toBe(true);
                Bounds3 box = Bounds3(Vector3((-1), (-1), (-1)), Vector3(1, 1, 1));
                Ray bray = Ray(Vector3(0, 0, (-5)), VECTOR3_FORWARD);
                expect(intersectsRayBounds3(bray, box)).toBe(false);
                float tb = 0;
                expect(intersectsRayBounds3Hit(tb, bray, box)).toBe(false);
                Ray cornerRay = Ray(Vector3((-5), (-5), (-5)), Vector3(1, 1, 1));
                expect(intersectsRayBounds3(cornerRay, box)).toBe(true);
                expect(intersectsRayBounds3Hit(tb, cornerRay, box)).toBe(true);
                Ray backRay = Ray(Vector3(0, 0, (-5)), VECTOR3_BACK);
                expect(intersectsRayBounds3(backRay, box)).toBe(false);
                Ray leftRay = Ray(Vector3((-5), 0, 0), VECTOR3_LEFT);
                expect(intersectsRayBounds3(leftRay, box)).toBe(false);
                Ray rightAway = Ray(Vector3(5, 0, 0), VECTOR3_RIGHT);
                expect(intersectsRayBounds3(rightAway, box)).toBe(false);
                Ray downRay = Ray(Vector3(0, (-5), 0), VECTOR3_DOWN);
                expect(intersectsRayBounds3(downRay, box)).toBe(false);
                Ray upAway = Ray(Vector3(0, 5, 0), VECTOR3_UP);
                expect(intersectsRayBounds3(upAway, box)).toBe(false);
                Ray insideBox = Ray(VECTOR3_ZERO, VECTOR3_FORWARD);
                expect(intersectsRayBounds3(insideBox, box)).toBe(false);
                float tt = 0;
                Vector3 v0 = VECTOR3_ZERO;
                Vector3 v1 = VECTOR3_RIGHT;
                Vector3 v2 = VECTOR3_UP;
                Ray tray = Ray(Vector3(0.1, 0.1, (-1)), VECTOR3_FORWARD);
                expect(intersectsRayTriangle(tt, tray, v0, v1, v2)).toBe(true);
                Ray missT = Ray(Vector3(5, 5, (-1)), VECTOR3_FORWARD);
                expect(intersectsRayTriangle(tt, missT, v0, v1, v2)).toBe(false);
                Ray flat = Ray(VECTOR3_ZERO, VECTOR3_RIGHT);
                expect(intersectsRayTriangle(tt, flat, v0, v1, v2)).toBe(false);
                Ray backFace = Ray(Vector3(0.1, 0.1, 1), VECTOR3_BACK);
                expect(intersectsRayTriangle(tt, backFace, v0, v1, v2)).toBe(true);
            });
        });
    }


    // Generated from eokas module: eokas.utests.heap
    void runHeap() {
        describe(std::string("heap", 4), [=]() -> void {
            test(std::string("make initializes count elements to default", 42), [=]() -> void {
                const eokas_heap<std::int64_t> h = eokas_heap_make<std::int64_t>(3LL);
                expect((eokas_heap_count(h) == 3LL)).toBe(true);
                expect((eokas_heap_get(h, 0LL) == 0LL)).toBe(true);
                expect((eokas_heap_get(h, 1LL) == 0LL)).toBe(true);
                expect((eokas_heap_get(h, 2LL) == 0LL)).toBe(true);
                eokas_heap_drop(h);
            });
            test(std::string("push pop get set via at", 23), [=]() -> void {
                const eokas_heap<std::int64_t> h = eokas_heap_make<std::int64_t>(0LL);
                eokas_heap_push(h, 10LL);
                eokas_heap_push(h, 20LL);
                expect((eokas_heap_count(h) == 2LL)).toBe(true);
                expect((eokas_heap_get(h, 0LL) == 10LL)).toBe(true);
                eokas_ref<std::int64_t> r = eokas_heap_at(h, 0LL);
                expect(r.valid()).toBe(true);
                r.set((r.get() + 1LL));
                expect((eokas_heap_get(h, 0LL) == 11LL)).toBe(true);
                expect((eokas_heap_pop(h) == 20LL)).toBe(true);
                expect((eokas_heap_count(h) == 1LL)).toBe(true);
                eokas_heap_drop(h);
            });
            test(std::string("ref tracks element identity across insert and remove", 52), [=]() -> void {
                const eokas_heap<std::int64_t> h = eokas_heap_make<std::int64_t>(3LL);
                eokas_ref<std::int64_t> r0 = eokas_heap_at(h, 0LL);
                eokas_ref<std::int64_t> r1 = eokas_heap_at(h, 1LL);
                eokas_ref<std::int64_t> r2 = eokas_heap_at(h, 2LL);
                r0.set(1LL);
                r1.set(2LL);
                r2.set(3LL);
                const eokas_ref<std::int64_t> rb = eokas_heap_at(h, 1LL);
                eokas_heap_insert(h, 0LL, 9LL);
                expect(rb.valid()).toBe(true);
                expect((rb.get() == 2LL)).toBe(true);
                expect((eokas_heap_get(h, 0LL) == 9LL)).toBe(true);
                expect(eokas_heap_remove(h, 3LL)).toBe(true);
                expect(rb.valid()).toBe(true);
                expect(eokas_heap_remove(h, 2LL)).toBe(true);
                expect(rb.valid()).toBe(false);
                eokas_heap_drop(h);
            });
            test(std::string("drop makes remaining refs none", 30), [=]() -> void {
                const eokas_heap<std::int64_t> h = eokas_heap_make<std::int64_t>(1LL);
                eokas_ref<std::int64_t> slot = eokas_heap_at(h, 0LL);
                slot.set(7LL);
                const eokas_ref<std::int64_t> r = eokas_heap_at(h, 0LL);
                expect(r.valid()).toBe(true);
                eokas_heap_drop(h);
                expect(r.valid()).toBe(false);
            });
            test(std::string("reset only clears the ref", 25), [=]() -> void {
                const eokas_heap<std::int64_t> h = eokas_heap_make<std::int64_t>(1LL);
                eokas_ref<std::int64_t> slot = eokas_heap_at(h, 0LL);
                slot.set(5LL);
                eokas_ref<std::int64_t> r = eokas_heap_at(h, 0LL);
                r.reset();
                expect(r.valid()).toBe(false);
                expect((eokas_heap_get(h, 0LL) == 5LL)).toBe(true);
                eokas_heap_drop(h);
            });
            test(std::string("empty make still requires drop", 30), [=]() -> void {
                const eokas_heap<std::int64_t> h = eokas_heap_make<std::int64_t>(0LL);
                expect((eokas_heap_count(h) == 0LL)).toBe(true);
                eokas_heap_drop(h);
            });
        });
    }


    // Generated from eokas module: eokas.utests.io
    bool hasName(std::vector<std::string> names, std::string want) {
        std::int32_t i = 0LL;
        while ((i < static_cast<std::int32_t>(names.size())))
        {
            if ((names[i] == want))
            {
                return true;
            }
            i = (i + 1LL);
        }
        return false;
    }

    bool hasInfoName(std::vector<FileInfo> infos, std::string want) {
        std::int32_t i = 0LL;
        while ((i < static_cast<std::int32_t>(infos.size())))
        {
            if ((infos[i].name == want))
            {
                return true;
            }
            i = (i + 1LL);
        }
        return false;
    }

    std::string bytesText(std::vector<std::uint8_t> bytes) {
        std::string s = std::string("", 0);
        std::int32_t i = 0LL;
        while ((i < static_cast<std::int32_t>(bytes.size())))
        {
            s = (s + std::string(1, static_cast<char>(bytes[i])));
            i = (i + 1LL);
        }
        return s;
    }

    std::string readPathText(std::string path) {
        FileStream stream = fileOpen(path, std::string("r", 1));
        const std::int32_t n = static_cast<std::int32_t>(stream.size());
        const std::vector<std::uint8_t> bytes = stream.read(n);
        stream.close();
        return bytesText(bytes);
    }

    std::string tmpRoot() {
        return fileCombinePath(processWorkingPath(), std::string("eokas-utest-tmp", 15));
    }

    void runIo() {
        describe(std::string("io", 2), [=]() -> void {
            test(std::string("path helpers", 12), [=]() -> void {
                expect(fileBasePath(std::string("foo.txt", 7))).toBe(std::string("./", 2));
                expect(fileBasePath(std::string("dir/foo.txt", 11))).toBe(std::string("dir", 3));
                expect(fileBasePath(std::string("dir\\foo.txt", 11))).toBe(std::string("dir", 3));
                expect(fileNameOf(std::string("foo.txt", 7))).toBe(std::string("foo.txt", 7));
                expect(fileNameOf(std::string("dir/foo.txt", 11))).toBe(std::string("foo.txt", 7));
                expect(fileNameOf(std::string("dir\\foo.txt", 11))).toBe(std::string("foo.txt", 7));
                expect(fileNameWithoutExtension(std::string("foo.txt", 7))).toBe(std::string("foo", 3));
                expect(fileNameWithoutExtension(std::string("foo", 3))).toBe(std::string("foo", 3));
                expect(fileNameWithoutExtension(std::string("a.b.c", 5))).toBe(std::string("a.b", 3));
                expect(fileExtension(std::string("foo.txt", 7))).toBe(std::string(".txt", 4));
                expect(fileExtension(std::string("foo", 3))).toBe(std::string("", 0));
                expect(fileCombinePath(std::string("", 0), std::string("b", 1))).toBe(std::string("b", 1));
                expect(fileCombinePath(std::string("a", 1), std::string("", 0))).toBe(std::string("a", 1));
                expect(fileCombinePath(std::string("a/", 2), std::string("b", 1))).toBe(std::string("a/b", 3));
                expect(fileCombinePath(std::string("a\\", 2), std::string("b", 1))).toBe(std::string("a\\b", 3));
                expect(fileCombinePath(std::string("a", 1), std::string("b", 1))).toBe(std::string("a/b", 3));
                expect((static_cast<std::int32_t>(fileAbsolutePath(std::string(".", 1)).size()) > 0LL)).toBe(true);
            });
            test(std::string("file write read exists list glob", 32), [=]() -> void {
                const std::string root = tmpRoot();
                expect(fileEnsureDir(std::string("", 0))).toBe(false);
                expect(fileEnsureDir(root)).toBe(true);
                expect(fileEnsureDir(root)).toBe(true);
                const std::string nested = fileCombinePath(root, std::string("nested", 6));
                expect(fileEnsureDir(nested)).toBe(true);
                expect(fileIsFolder(root)).toBe(true);
                expect(fileExists(root)).toBe(true);
                const std::string textPath = fileCombinePath(root, std::string("note.txt", 8));
                std::string hello = std::string("hello", 5);
                expect(fileWriteText(textPath, hello)).toBe(true);
                expect(fileExists(textPath)).toBe(true);
                expect(fileIsFile(textPath)).toBe(true);
                expect(fileIsFolder(textPath)).toBe(false);
                expect(readPathText(textPath)).toBe(std::string("hello", 5));
                std::string loaded = std::string("", 0);
                expect(fileReadText(textPath, loaded)).toBe(true);
                expect(fileReadText(fileCombinePath(root, std::string("missing.txt", 11)), loaded)).toBe(false);
                std::vector<std::uint8_t> bytes = std::vector<std::uint8_t>{1LL, 2LL, 3LL, 4LL};
                const std::string binPath = fileCombinePath(root, std::string("data.bin", 8));
                expect(fileWriteData(binPath, bytes, 10LL)).toBe(true);
                FileStream bin = fileOpen(binPath, std::string("rb", 2));
                const std::vector<std::uint8_t> got = bin.read(10LL);
                bin.close();
                expect(static_cast<std::int32_t>(got.size())).toBe(4LL);
                expect(((static_cast<std::int32_t>(got.size()) > 0LL) && (got[0LL] == 1LL))).toBe(true);
                std::vector<std::uint8_t> out = std::vector<std::uint8_t>{};
                expect(fileReadData(binPath, out, 100LL)).toBe(true);
                expect(fileReadData(fileCombinePath(root, std::string("no.bin", 6)), out, 1LL)).toBe(false);
                expect(fileWriteData(fileCombinePath(root, std::string("slice.bin", 9)), bytes, 2LL)).toBe(true);
                FileStream sliced = fileOpen(fileCombinePath(root, std::string("slice.bin", 9)), std::string("rb", 2));
                const std::vector<std::uint8_t> sliceGot = sliced.read(10LL);
                sliced.close();
                expect(static_cast<std::int32_t>(sliceGot.size())).toBe(2LL);
                const std::vector<std::string> names = fileListFileNames(root);
                expect(hasName(names, std::string("note.txt", 8))).toBe(true);
                const std::vector<std::string> filteredNames = fileListFileNamesWhere(root, [=](std::string name) -> bool {
                    return eokas_string_starts_with(name, std::string("note", 4));
                });
                expect(hasName(filteredNames, std::string("note.txt", 8))).toBe(true);
                const std::vector<std::string> folders = fileListFolderNames(root);
                expect(hasName(folders, std::string("nested", 6))).toBe(true);
                const std::vector<std::string> filteredFolders = fileListFolderNamesWhere(root, [=](std::string name) -> bool {
                    return eokas_string_starts_with(name, std::string("nest", 4));
                });
                expect(hasName(filteredFolders, std::string("nested", 6))).toBe(true);
                const std::vector<FileInfo> infos = fileListFileInfos(root);
                expect(hasInfoName(infos, std::string("note.txt", 8))).toBe(true);
                const std::vector<FileInfo> filteredInfos = fileListFileInfosWhere(root, [=](FileInfo info) -> bool {
                    return info.isFile;
                });
                expect(hasInfoName(filteredInfos, std::string("note.txt", 8))).toBe(true);
                const std::vector<FileInfo> globAll = fileGlob(root, std::string("*.txt", 5));
                expect(hasInfoName(globAll, std::string("note.txt", 8))).toBe(true);
                const std::vector<FileInfo> globQ = fileGlob(root, std::string("note.???", 8));
                expect(hasInfoName(globQ, std::string("note.txt", 8))).toBe(true);
                const std::vector<FileInfo> globCase = fileGlob(root, std::string("NOTE.TXT", 8));
                expect(hasInfoName(globCase, std::string("note.txt", 8))).toBe(true);
                const std::vector<FileInfo> globNone = fileGlob(root, std::string("zzz*", 4));
                expect(hasInfoName(globNone, std::string("note.txt", 8))).toBe(false);
            });
            test(std::string("file stream open close seek modes", 33), [=]() -> void {
                const std::string root = tmpRoot();
                fileEnsureDir(root);
                const std::string path = fileCombinePath(root, std::string("stream.bin", 10));
                FileStream pending = fileStreamOf(path, std::string("w", 1));
                expect(pending.isOpen()).toBe(false);
                expect(pending.open()).toBe(true);
                expect(pending.open()).toBe(true);
                expect(pending.writable()).toBe(true);
                expect(pending.readable()).toBe(false);
                const std::vector<std::uint8_t> payload = std::vector<std::uint8_t>{65LL, 66LL, 67LL};
                expect((pending.write(payload) == 3LL)).toBe(true);
                pending.flush();
                pending.close();
                pending.close();
                FileStream reader = fileOpen(path, std::string("r", 1));
                expect(reader.isOpen()).toBe(true);
                expect(reader.readable()).toBe(true);
                expect(reader.writable()).toBe(false);
                expect((reader.size() == 3LL)).toBe(true);
                expect((reader.pos() == 0LL)).toBe(true);
                const std::vector<std::uint8_t> got = reader.read(2LL);
                expect(static_cast<std::int32_t>(got.size())).toBe(2LL);
                expect((got[0LL] == 65LL)).toBe(true);
                expect(reader.seek(0LL, SeekOrigin::Beg)).toBe(true);
                expect(reader.seek(1LL, SeekOrigin::Cur)).toBe(true);
                expect(reader.seek(0LL, SeekOrigin::End)).toBe(true);
                expect((reader.nativeHandle() != 0LL)).toBe(true);
                reader.read(1LL);
                expect(reader.eos()).toBe(true);
                reader.close();
                FileStream appender = fileStreamOf(path, std::string("a", 1));
                expect(appender.writable()).toBe(true);
                appender.open();
                appender.close();
                FileStream plus = fileStreamOf(path, std::string("r+", 2));
                expect(plus.readable()).toBe(true);
                expect(plus.writable()).toBe(false);
                FileStream missing = fileOpen(fileCombinePath(root, std::string("no-stream.bin", 13)), std::string("r", 1));
                expect(missing.isOpen()).toBe(false);
                missing.close();
            });
            test(std::string("data binary and text streams", 28), [=]() -> void {
                const std::string root = tmpRoot();
                fileEnsureDir(root);
                const std::string path = fileCombinePath(root, std::string("typed.bin", 9));
                FileStream writer = fileOpen(path, std::string("wb", 2));
                BinaryStream bin = binaryStreamOf(std::static_pointer_cast<Stream>(std::make_shared<FileStream>(writer)));
                expect(bin.open()).toBe(true);
                expect(bin.isOpen()).toBe(true);
                expect(bin.writable()).toBe(true);
                std::int8_t w8 = static_cast<std::int8_t>((0LL - 3LL));
                std::int16_t w16 = static_cast<std::int16_t>((0LL - 20LL));
                std::int32_t w32 = (-40LL);
                std::int64_t w64 = (-9LL);
                std::uint8_t wu8 = 7LL;
                std::uint16_t wu16 = 300LL;
                std::uint32_t wu32 = 40000LL;
                std::uint64_t wu64 = 9LL;
                expect(bin.writeU8(wu8)).toBe(true);
                expect(bin.writeI8(w8)).toBe(true);
                expect(bin.writeU16(wu16)).toBe(true);
                expect(bin.writeI16(w16)).toBe(true);
                expect(bin.writeU32(wu32)).toBe(true);
                expect(bin.writeI32(w32)).toBe(true);
                expect(bin.writeU64(wu64)).toBe(true);
                expect(bin.writeI64(w64)).toBe(true);
                expect(bin.writeF32(1.5)).toBe(true);
                expect(bin.writeF64(2.5)).toBe(true);
                expect(bin.writeBool(true)).toBe(true);
                expect(bin.writeBool(false)).toBe(true);
                expect(bin.writeLenString(std::string("hi", 2))).toBe(true);
                bin.flush();
                expect((bin.size() > 0LL)).toBe(true);
                expect((bin.pos() > 0LL)).toBe(true);
                bin.close();
                FileStream raw = fileOpen(path, std::string("rb", 2));
                expect((raw.size() > 0LL)).toBe(true);
                const std::vector<std::uint8_t> rawBytes = raw.read(static_cast<std::int32_t>(raw.size()));
                raw.close();
                expect(((static_cast<std::int32_t>(rawBytes.size()) > 0LL) && (rawBytes[0LL] == wu8))).toBe(true);
                FileStream reader = fileOpen(path, std::string("rb", 2));
                BinaryStream inb = binaryStreamOf(std::static_pointer_cast<Stream>(std::make_shared<FileStream>(reader)));
                expect(inb.readable()).toBe(true);
                std::uint8_t u8v = 0LL;
                const std::int64_t p0 = inb.pos();
                expect(inb.readU8(u8v)).toBe(true);
                expect((inb.pos() > p0)).toBe(true);
                std::int8_t i8v = 0LL;
                expect(inb.readI8(i8v)).toBe(true);
                std::uint16_t u16v = 0LL;
                expect(inb.readU16(u16v)).toBe(true);
                std::int16_t i16v = 0LL;
                expect(inb.readI16(i16v)).toBe(true);
                std::uint32_t u32v = 0LL;
                expect(inb.readU32(u32v)).toBe(true);
                std::int32_t i32v = 0LL;
                expect(inb.readI32(i32v)).toBe(true);
                std::uint64_t u64v = 0LL;
                expect(inb.readU64(u64v)).toBe(true);
                std::int64_t i64v = 0LL;
                expect(inb.readI64(i64v)).toBe(true);
                float f32v = 0;
                expect(inb.readF32(f32v)).toBe(true);
                double f64v = 0;
                expect(inb.readF64(f64v)).toBe(true);
                bool btrue = false;
                expect(inb.readBool(btrue)).toBe(true);
                bool bfalse = true;
                expect(inb.readBool(bfalse)).toBe(true);
                std::string s = std::string("", 0);
                expect(inb.readLenString(s)).toBe(true);
                expect(((inb.pos() == inb.size()) || (inb.pos() > 0LL))).toBe(true);
                inb.close();
                const std::string textPath = fileCombinePath(root, std::string("typed.txt", 9));
                FileStream tw = fileOpen(textPath, std::string("w", 1));
                TextStream text = textStreamOf(std::static_pointer_cast<Stream>(std::make_shared<FileStream>(tw)));
                expect(text.writeText(std::string("ab", 2))).toBe(true);
                expect(text.writeChar(10LL)).toBe(true);
                expect(text.writeLine(std::string("cd", 2))).toBe(true);
                expect(text.writeChar(0LL)).toBe(true);
                text.close();
                expect(eokas_string_starts_with(readPathText(textPath), std::string("ab", 2))).toBe(true);
                FileStream tr = fileOpen(textPath, std::string("r", 1));
                TextStream tin = textStreamOf(std::static_pointer_cast<Stream>(std::make_shared<FileStream>(tr)));
                std::uint8_t c = 0LL;
                const std::int64_t tp0 = tin.pos();
                expect(tin.readChar(c)).toBe(true);
                expect((tin.pos() > tp0)).toBe(true);
                std::string line = std::string("", 0);
                expect(tin.readLine(line)).toBe(true);
                std::string cstr = std::string("", 0);
                tin.seek(0LL, SeekOrigin::Beg);
                expect(tin.readCString(cstr)).toBe(true);
                expect((tin.target())->isOpen()).toBe(true);
                tin.close();
                DataStream rebound = dataStreamOf(std::static_pointer_cast<Stream>(std::make_shared<FileStream>(fileStreamOf(textPath, std::string("r", 1)))));
                rebound.bind(std::static_pointer_cast<Stream>(std::make_shared<FileStream>(fileOpen(textPath, std::string("r", 1)))));
                expect(rebound.open()).toBe(true);
                expect(rebound.readable()).toBe(true);
                expect(rebound.writable()).toBe(false);
                expect(rebound.isOpen()).toBe(true);
                expect((rebound.size() > 0LL)).toBe(true);
                const std::vector<std::uint8_t> chunk = rebound.read(2LL);
                expect((static_cast<std::int32_t>(chunk.size()) > 0LL)).toBe(true);
                rebound.seek(0LL, SeekOrigin::Beg);
                rebound.flush();
                rebound.close();
                expect((rebound.target())->isOpen()).toBe(false);
                const std::string srcPath = fileCombinePath(root, std::string("copy-src.txt", 12));
                const std::string dstPath = fileCombinePath(root, std::string("copy-dst.txt", 12));
                std::string srcText = std::string("copy-me", 7);
                fileWriteText(srcPath, srcText);
                FileStream src = fileOpen(srcPath, std::string("r", 1));
                FileStream dst = fileOpen(dstPath, std::string("w", 1));
                streamReadFrom(std::static_pointer_cast<Stream>(std::make_shared<FileStream>(src)), std::static_pointer_cast<Stream>(std::make_shared<FileStream>(dst)));
                src.close();
                dst.close();
                expect(readPathText(dstPath)).toBe(std::string("copy-me", 7));
                FileStream src2 = fileOpen(srcPath, std::string("r", 1));
                FileStream dst2 = fileOpen(fileCombinePath(root, std::string("copy-dst2.txt", 13)), std::string("w", 1));
                streamWriteTo(std::static_pointer_cast<Stream>(std::make_shared<FileStream>(dst2)), std::static_pointer_cast<Stream>(std::make_shared<FileStream>(src2)));
                src2.close();
                dst2.close();
                expect(readPathText(fileCombinePath(root, std::string("copy-dst2.txt", 13)))).toBe(std::string("copy-me", 7));
            });
            test(std::string("process paths pid run and popen", 31), [=]() -> void {
                expect((processGetPID() != 0LL)).toBe(true);
                expect((static_cast<std::int32_t>(processExecutingPath().size()) > 0LL)).toBe(true);
                expect((static_cast<std::int32_t>(processWorkingPath().size()) > 0LL)).toBe(true);
                expect((processRun(std::string("", 0)) == (0LL - 1LL))).toBe(true);
                expect((processRunFile(std::string("", 0), std::vector<std::string>{}) == (0LL - 1LL))).toBe(true);
                expect((processRun(std::string("echo eokas-utest", 16)) == 0LL)).toBe(true);
                std::vector<std::string> quoted = std::vector<std::string>{std::string("a\"b", 3)};
                expect((processRunFile(std::string("echo", 4), quoted) != 999999LL)).toBe(true);
                FileStream pipe = processOpen(std::string("echo eokas-pipe", 15), std::string("r", 1));
                expect(pipe.isOpen()).toBe(true);
                const std::vector<std::uint8_t> bytes = pipe.read(32LL);
                expect((static_cast<std::int32_t>(bytes.size()) >= 0LL)).toBe(true);
                pipe.close();
                FileStream bad = fileStreamFromHandle(0LL, std::string("r", 1), true);
                bad.close();
            });
            test(std::string("console write", 13), [=]() -> void {
                write(std::string("", 0));
                writeLine(std::string("eokas.utests.io console", 23));
                expect(true).notToBe(false);
            });
            test(std::string("console read is interactive", 27), [=]() -> void {
                skip(std::string("readLine/readKey block for input", 32));
            });
        });
    }


    // Generated from eokas module: eokas.utests.json
    bool jsonAlmostEq64(double a, double b) {
        const double d = (a - b);
        const double x = ((d < 0) ? (0 - d) : d);
        return (x <= 1e-06);
    }

    void runJson() {
        describe(std::string("json", 4), [=]() -> void {
            test(std::string("stringify null bool and string", 30), [=]() -> void {
                expect(jsonStringify(homNull())).toBe(std::string("null", 4));
                expect(jsonStringify(homBoolean(true))).toBe(std::string("true", 4));
                expect(jsonStringify(homBoolean(false))).toBe(std::string("false", 5));
                expect(jsonStringify(homString(std::string("eokas", 5)))).toBe(std::string("\"eokas\"", 7));
            });
            test(std::string("parse object with nested array", 30), [=]() -> void {
                HomNode parsed = jsonParse(std::string("{\"name\":\"eokas\",\"ok\":true,\"files\":[\"README.md\",\"package.json\"]}", 63));
                expect(parsed.isObject()).toBe(true);
                expect(parsed.get(std::string("name", 4)).asString()).toBe(std::string("eokas", 5));
                expect(parsed.get(std::string("ok", 2)).asBoolean()).toBe(true);
                expect(parsed.get(std::string("files", 5)).isArray()).toBe(true);
                expect(parsed.get(std::string("files", 5)).getAt(0LL).asString()).toBe(std::string("README.md", 9));
                expect(parsed.get(std::string("files", 5)).getAt(1LL).asString()).toBe(std::string("package.json", 12));
            });
            test(std::string("roundtrip string and number", 27), [=]() -> void {
                HomNode again = jsonParse(jsonStringify(homString(std::string("round", 5))));
                expect(again.asString()).toBe(std::string("round", 5));
                HomNode num = jsonParse(std::string("1.5", 3));
                expect(num.isNumber()).toBe(true);
                expect(jsonAlmostEq64(num.asNumber(), 1.5)).toBe(true);
                HomNode listed = jsonParse(std::string("[1, 2]", 6));
                expect(listed.isArray()).toBe(true);
                expect(jsonAlmostEq64(listed.getAt(0LL).asNumber(), 1)).toBe(true);
                expect(jsonAlmostEq64(listed.getAt(1LL).asNumber(), 2)).toBe(true);
                expect(jsonStringify(listed)).toBe(std::string("[1, 2]", 6));
            });
            test(std::string("isValid empty valid and invalid", 31), [=]() -> void {
                assert(jsonIsValid(std::string("", 0)), std::string("empty", 5));
                assert(jsonIsValid(std::string("null", 4)), std::string("null", 4));
                assert(jsonIsValid(std::string("true", 4)), std::string("true", 4));
                assert(jsonIsValid(std::string("{\"ok\":true}", 11)), std::string("object", 6));
                assert((!jsonIsValid(std::string("{", 1))), std::string("open-brace", 10));
                assert((!jsonIsValid(std::string("[1,]", 4))), std::string("trailing-comma", 14));
                assert((!jsonIsValid(std::string("nope", 4))), std::string("ident", 5));
            });
        });
    }


    // Generated from eokas module: eokas.utests.lex
    void runLex() {
        describe(std::string("lex", 3), [=]() -> void {
            test(std::string("line comments are stripped", 26), [=]() -> void {
                std::int32_t n = 1LL;
                n = (n + 1LL);
                expect(n).toBe(2LL);
            });
            test(std::string("comment markers inside strings are characters", 45), [=]() -> void {
                expect(std::string("a//b", 4)).toBe(std::string("a//b", 4));
                std::string mixed = std::string("slash star inside", 17);
                expect((static_cast<std::int32_t>(mixed.size()) > 0LL)).toBe(true);
            });
        });
    }


    // Generated from eokas module: eokas.utests.literals
    void runLiterals() {
        describe(std::string("literals", 8), [=]() -> void {
            test(std::string("decimal integer literals default to I32", 39), [=]() -> void {
                std::int32_t a = 0LL;
                std::int32_t b = 99LL;
                expect(a).toBe(0LL);
                expect(b).toBe(99LL);
            });
            test(std::string("hex and binary integer literals", 31), [=]() -> void {
                std::int32_t hex = 255LL;
                std::int32_t hexUpper = 255LL;
                std::int32_t bin = 147LL;
                std::int32_t binUpper = 1LL;
                expect(hex).toBe(255LL);
                expect(hexUpper).toBe(255LL);
                expect(bin).toBe(147LL);
                expect(binUpper).toBe(1LL);
            });
            test(std::string("unary minus on integer literals", 31), [=]() -> void {
                std::int32_t e = (-100LL);
                expect(e).toBe((-100LL));
                expect((-0LL)).toBe(0LL);
            });
            test(std::string("float literals: F64 without suffix, F32 with f/F", 48), [=]() -> void {
                double x = 3.5;
                double y = 3.5;
                float z = (-3.5);
                expect(x).toBe(3.5);
                expect(y).toBe(3.5);
                expect(z).toBe((-3.5));
            });
            test(std::string("scientific notation", 19), [=]() -> void {
                double light = 3e+08;
                double small = 0.15;
                float coarse = 250;
                expect(light).toBe(3e+08);
                expect(small).toBe(0.15);
                expect(coarse).toBe(250);
            });
            test(std::string("string literals and escapes", 27), [=]() -> void {
                std::string s = std::string("str", 3);
                expect(s).toBe(std::string("str", 3));
                expect(std::string("a\nb", 3)).toBe(std::string("a\nb", 3));
                expect(std::string("a\tb", 3)).toBe(std::string("a\tb", 3));
                expect(std::string("\\", 1)).toBe(std::string("\\", 1));
                expect(std::string("\"", 1)).toBe(std::string("\"", 1));
                std::string hexEsc = std::string("A", 1);
                expect((static_cast<std::int32_t>(hexEsc.size()) > 0LL)).toBe(true);
            });
            test(std::string("boolean literals", 16), [=]() -> void {
                bool b = false;
                bool ok = true;
                expect(b).toBe(false);
                expect(ok).toBe(true);
            });
        });
    }


    // Generated from eokas module: eokas.utests.math
    bool almostEq(float a, float b) {
        const float d = (a - b);
        return (abs(d) <= 0.001);
    }

    void runMath() {
        describe(std::string("math", 4), [=]() -> void {
            test(std::string("exported constants", 18), [=]() -> void {
                assert((EPSILON_4 > 0), std::string("eps4", 4));
                assert((EPSILON_5 > 0), std::string("eps5", 4));
                assert((EPSILON_6 > 0), std::string("eps6", 4));
                assert(almostEq(PI, 3.14159), std::string("pi", 2));
                assert(almostEq(PI_MUL_2, (PI + PI)), std::string("pi2", 3));
                assert(almostEq(PI_DIV_2, (PI * 0.5)), std::string("pi/2", 4));
                assert(almostEq((INV_PI * PI), 1), std::string("inv pi", 6));
                assert(almostEq((SQRT_2 * SQRT_2), 2), std::string("sqrt2", 5));
                assert(almostEq((SQRT_3 * SQRT_3), 3), std::string("sqrt3", 5));
                assert(almostEq(radianToAngle(1), DEGREES_PER_RADIAN), std::string("deg/rad", 7));
                assert(almostEq(angleToRadian(1), RADIANS_PER_DEGREE), std::string("rad/deg", 7));
            });
            test(std::string("abs min max", 11), [=]() -> void {
                assert(almostEq(abs((-4)), 4), std::string("abs neg", 7));
                assert(almostEq(abs(4), 4), std::string("abs pos", 7));
                assert(almostEq(abs(0), 0), std::string("abs zero", 8));
                assert(almostEq(min(3, 7), 3), std::string("min", 3));
                assert(almostEq(min(7, 3), 3), std::string("min swap", 8));
                assert(almostEq(max(3, 7), 7), std::string("max", 3));
                assert(almostEq(max(7, 3), 7), std::string("max swap", 8));
            });
            test(std::string("clamp both bound orders", 23), [=]() -> void {
                assert(almostEq(clamp(5, 0, 3), 3), std::string("hi", 2));
                assert(almostEq(clamp((-1), 0, 3), 0), std::string("lo", 2));
                assert(almostEq(clamp(1.5, 0, 3), 1.5), std::string("mid", 3));
                assert(almostEq(clamp(5, 3, 0), 3), std::string("swapped hi", 10));
                assert(almostEq(clamp((-1), 3, 0), 0), std::string("swapped lo", 10));
            });
            test(std::string("lerp and between", 16), [=]() -> void {
                assert(almostEq(lerp(0, 10, 0.25), 2.5), std::string("lerp", 4));
                assert(almostEq(lerp(10, 0, 0.25), 7.5), std::string("lerp reverse", 12));
                expect(between(2, 1, 3)).toBe(true);
                expect(between(0, 1, 3)).toBe(false);
                expect(between(2, 3, 1)).toBe(true);
                expect(between(4, 3, 1)).toBe(false);
            });
            test(std::string("angle conversion", 16), [=]() -> void {
                assert(almostEq(radianToAngle(PI), 180), std::string("rad to deg", 10));
                assert(almostEq(angleToRadian(180), PI), std::string("deg to rad", 10));
                assert(almostEq(radianToAngle(0), 0), std::string("zero rad", 8));
                assert(almostEq(angleToRadian(0), 0), std::string("zero deg", 8));
            });
            test(std::string("trig and sqrt", 13), [=]() -> void {
                assert(almostEq(sin(0), 0), std::string("sin 0", 5));
                assert(almostEq(sin(PI), 0), std::string("sin pi", 6));
                assert(almostEq(sin(PI_DIV_2), 1), std::string("sin pi/2", 8));
                assert(almostEq(cos(0), 1), std::string("cos 0", 5));
                assert(almostEq(cos(PI), (-1)), std::string("cos pi", 6));
                assert(almostEq(tan(0), 0), std::string("tan 0", 5));
                assert(almostEq(acos(1), 0), std::string("acos 1", 6));
                assert(almostEq(acos(0), PI_DIV_2), std::string("acos 0", 6));
                assert(almostEq(asin(0), 0), std::string("asin 0", 6));
                assert(almostEq(asin(1), PI_DIV_2), std::string("asin 1", 6));
                assert(almostEq(atan2(0, 1), 0), std::string("atan2", 5));
                assert(almostEq(atan2(1, 0), PI_DIV_2), std::string("atan2 y", 7));
                assert(almostEq(sqrt(25), 5), std::string("sqrt", 4));
                assert(almostEq(sqrt(0), 0), std::string("sqrt 0", 6));
            });
            test(std::string("random is in unit interval", 26), [=]() -> void {
                const float r = random();
                expect((r >= 0)).toBe(true);
                expect((r <= 1)).toBe(true);
            });
            test(std::string("sample sin and cos curves", 25), [=]() -> void {
                assert(almostEq(sampleSinCurve(2, 1, 0, 1, 0, PI, 0), 1), std::string("sin t0", 6));
                assert(almostEq(sampleSinCurve(2, 1, 0, 1, 0, PI, 0.5), 3), std::string("sin t mid", 9));
                assert(almostEq(sampleCosCurve(2, 1, 0, 1, 0, PI, 0), 3), std::string("cos t0", 6));
                assert(almostEq(sampleCosCurve(2, 1, 0, 1, 0, PI, 1), (-1)), std::string("cos t1", 6));
            });
        });
    }


    // Generated from eokas module: eokas.utests.matrix
    bool matAlmost(float a, float b) {
        const float d = (a - b);
        return (abs(d) <= 0.001);
    }

    void runMatrix() {
        describe(std::string("matrix", 6), [=]() -> void {
            test(std::string("matrix2 at setAt arithmetic", 27), [=]() -> void {
                Matrix2 m = Matrix2(1, 2, 3, 4);
                assert(matAlmost(m.at(0LL, 0LL), 1), std::string("at00", 4));
                assert(matAlmost(m.at(0LL, 1LL), 2), std::string("at01", 4));
                assert(matAlmost(m.at(1LL, 0LL), 3), std::string("at10", 4));
                assert(matAlmost(m.at(1LL, 2LL), 4), std::string("at11", 4));
                m.setAt(0LL, 0LL, 9);
                m.setAt(0LL, 1LL, 8);
                m.setAt(1LL, 0LL, 7);
                m.setAt(1LL, 1LL, 6);
                expect(m.equals(Matrix2(9, 8, 7, 6))).toBe(true);
                Matrix2 a = Matrix2(1, 2, 3, 4);
                Matrix2 b = Matrix2(5, 6, 7, 8);
                expect(a.add(b).equals(Matrix2(6, 8, 10, 12))).toBe(true);
                expect(b.sub(a).equals(Matrix2(4, 4, 4, 4))).toBe(true);
                expect(a.mul(b).equals(Matrix2(19, 22, 43, 50))).toBe(true);
                expect(a.neg().equals(Matrix2((-1), (-2), (-3), (-4)))).toBe(true);
                expect(a.scale(2).equals(Matrix2(2, 4, 6, 8))).toBe(true);
                expect(a.equals(a)).toBe(true);
                expect(a.equals(b)).toBe(false);
                expect(Matrix2(0, 0, 0, 0).equals(MATRIX2_ZERO)).toBe(true);
                expect(Matrix2(1, 0, 0, 1).equals(MATRIX2_IDENTITY)).toBe(true);
            });
            test(std::string("matrix2 transpose det inverse adjoint confactor", 47), [=]() -> void {
                Matrix2 a = Matrix2(1, 2, 3, 4);
                expect(a.transposed().equals(Matrix2(1, 3, 2, 4))).toBe(true);
                a.transpose();
                expect(a.equals(Matrix2(1, 3, 2, 4))).toBe(true);
                Matrix2 d = Matrix2(4, 0, 0, 2);
                assert(matAlmost(d.determinant(), 8), std::string("det", 3));
                expect(d.inverse().equals(Matrix2(0.25, 0, 0, 0.5))).toBe(true);
                expect(d.mul(d.inverse()).equals(MATRIX2_IDENTITY)).toBe(true);
                expect(d.adjoint().equals(Matrix2(2, 0, 0, 4))).toBe(true);
                Matrix2 singular = Matrix2(0, 0, 0, 0);
                expect(singular.inverse().equals(MATRIX2_ZERO)).toBe(true);
                Matrix2 c = Matrix2(1, 2, 3, 4);
                assert(matAlmost(c.confactor(0LL, 0LL), 4), std::string("cof even", 8));
                assert(matAlmost(c.confactor(0LL, 1LL), (-4)), std::string("cof odd", 7));
            });
            test(std::string("matrix3 at setAt arithmetic", 27), [=]() -> void {
                Matrix3 m = Matrix3(1, 2, 3, 4, 5, 6, 7, 8, 9);
                assert(matAlmost(m.at(0LL, 0LL), 1), std::string("00", 2));
                assert(matAlmost(m.at(0LL, 1LL), 2), std::string("01", 2));
                assert(matAlmost(m.at(0LL, 2LL), 3), std::string("02", 2));
                assert(matAlmost(m.at(1LL, 0LL), 4), std::string("10", 2));
                assert(matAlmost(m.at(1LL, 1LL), 5), std::string("11", 2));
                assert(matAlmost(m.at(1LL, 2LL), 6), std::string("12", 2));
                assert(matAlmost(m.at(2LL, 0LL), 7), std::string("20", 2));
                assert(matAlmost(m.at(2LL, 1LL), 8), std::string("21", 2));
                assert(matAlmost(m.at(2LL, 2LL), 9), std::string("22", 2));
                m.setAt(0LL, 0LL, 9);
                m.setAt(0LL, 1LL, 8);
                m.setAt(0LL, 2LL, 7);
                m.setAt(1LL, 0LL, 6);
                m.setAt(1LL, 1LL, 5);
                m.setAt(1LL, 2LL, 4);
                m.setAt(2LL, 0LL, 3);
                m.setAt(2LL, 1LL, 2);
                m.setAt(2LL, 2LL, 1);
                assert(matAlmost(m.at(0LL, 0LL), 9), std::string("set00", 5));
                assert(matAlmost(m.at(1LL, 1LL), 5), std::string("set11", 5));
                assert(matAlmost(m.at(2LL, 2LL), 1), std::string("set22", 5));
                Matrix3 a = Matrix3(1, 2, 0, 0, 1, 0, 0, 0, 1);
                Matrix3 ones = Matrix3(1, 1, 1, 1, 1, 1, 1, 1, 1);
                expect(a.mul(ones).equals(a)).toBe(true);
                expect(a.add(MATRIX3_ZERO).equals(a)).toBe(true);
                expect(a.sub(a).equals(MATRIX3_ZERO)).toBe(true);
                expect(a.neg().add(a).equals(MATRIX3_ZERO)).toBe(true);
                Matrix3 id3 = MATRIX3_IDENTITY;
                expect(id3.scale(2).equals(Matrix3(2, 0, 0, 0, 2, 0, 0, 0, 2))).toBe(true);
                expect(Matrix3(0, 0, 0, 0, 0, 0, 0, 0, 0).equals(MATRIX3_ZERO)).toBe(true);
                expect(a.equals(a)).toBe(true);
                expect(a.equals(ones)).toBe(false);
            });
            test(std::string("matrix3 transpose det inverse adjoint", 37), [=]() -> void {
                Matrix3 a = Matrix3(1, 2, 0, 0, 1, 0, 0, 0, 1);
                Matrix3 t = a.transposed();
                assert(matAlmost(t.m01, 0), std::string("t01", 3));
                assert(matAlmost(t.m10, 2), std::string("t10", 3));
                a.transpose();
                assert(matAlmost(a.m10, 2), std::string("inplace", 7));
                a.transpose();
                Matrix3 inv = a.inverse();
                expect(matrix3Transform(a, inv).equals(MATRIX3_IDENTITY)).toBe(true);
                assert(matAlmost(a.determinant(), 1), std::string("det3", 4));
                Matrix3 adj = a.adjoint();
                expect(adj.equals(a.inverse())).toBe(true);
                Matrix3 singular = MATRIX3_ZERO;
                expect(singular.inverse().equals(MATRIX3_ZERO)).toBe(true);
                float c = a.confactor(1LL, 0LL);
                expect((c != 0)).toBe(true);
            });
            test(std::string("matrix3 translation rotation scaling transform", 46), [=]() -> void {
                Matrix3 tr = matrix3Translation(Vector2(10, 20));
                Vector3 p = matrix3TransformVec(Vector3(1, 2, 1), tr);
                assert(matAlmost(p.x, 11), std::string("tx", 2));
                assert(matAlmost(p.y, 22), std::string("ty", 2));
                Matrix3 sc = matrix3Scaling(Vector2(2, 3));
                Vector3 sp = matrix3TransformVec(Vector3(1, 1, 1), sc);
                assert(matAlmost(sp.x, 2), std::string("sx", 2));
                assert(matAlmost(sp.y, 3), std::string("sy", 2));
                Matrix3 rot = matrix3Rotation(VECTOR2_RIGHT, 0);
                Vector3 rp = matrix3TransformVec(Vector3(1, 0, 1), rot);
                assert(matAlmost(rp.x, 1), std::string("rx", 2));
                Vector3 idp = matrix3TransformVec(Vector3(1, 2, 3), MATRIX3_IDENTITY);
                expect(idp.equals(Vector3(1, 2, 3))).toBe(true);
                expect(matrix3Transform(MATRIX3_IDENTITY, MATRIX3_IDENTITY).equals(MATRIX3_IDENTITY)).toBe(true);
            });
            test(std::string("matrix4 at setAt arithmetic", 27), [=]() -> void {
                Matrix4 m = MATRIX4_IDENTITY;
                assert(matAlmost(m.at(0LL, 0LL), 1), std::string("00", 2));
                assert(matAlmost(m.at(0LL, 1LL), 0), std::string("01", 2));
                assert(matAlmost(m.at(0LL, 2LL), 0), std::string("02", 2));
                assert(matAlmost(m.at(0LL, 3LL), 0), std::string("03", 2));
                assert(matAlmost(m.at(1LL, 0LL), 0), std::string("10", 2));
                assert(matAlmost(m.at(1LL, 1LL), 1), std::string("11", 2));
                assert(matAlmost(m.at(1LL, 2LL), 0), std::string("12", 2));
                assert(matAlmost(m.at(1LL, 3LL), 0), std::string("13", 2));
                assert(matAlmost(m.at(2LL, 0LL), 0), std::string("20", 2));
                assert(matAlmost(m.at(2LL, 1LL), 0), std::string("21", 2));
                assert(matAlmost(m.at(2LL, 2LL), 1), std::string("22", 2));
                assert(matAlmost(m.at(2LL, 3LL), 0), std::string("23", 2));
                assert(matAlmost(m.at(3LL, 0LL), 0), std::string("30", 2));
                assert(matAlmost(m.at(3LL, 1LL), 0), std::string("31", 2));
                assert(matAlmost(m.at(3LL, 2LL), 0), std::string("32", 2));
                assert(matAlmost(m.at(3LL, 3LL), 1), std::string("33", 2));
                m.setAt(0LL, 0LL, 2);
                m.setAt(0LL, 1LL, 3);
                m.setAt(0LL, 2LL, 4);
                m.setAt(0LL, 3LL, 5);
                m.setAt(1LL, 0LL, 6);
                m.setAt(1LL, 1LL, 7);
                m.setAt(1LL, 2LL, 8);
                m.setAt(1LL, 3LL, 9);
                m.setAt(2LL, 0LL, 10);
                m.setAt(2LL, 1LL, 11);
                m.setAt(2LL, 2LL, 12);
                m.setAt(2LL, 3LL, 13);
                m.setAt(3LL, 0LL, 14);
                m.setAt(3LL, 1LL, 15);
                m.setAt(3LL, 2LL, 16);
                m.setAt(3LL, 3LL, 17);
                assert(matAlmost(m.at(0LL, 3LL), 5), std::string("set03", 5));
                assert(matAlmost(m.at(2LL, 2LL), 12), std::string("set22", 5));
                assert(matAlmost(m.at(3LL, 3LL), 17), std::string("set33", 5));
                expect(Matrix4(0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0).equals(MATRIX4_ZERO)).toBe(true);
                Matrix4 id4 = MATRIX4_IDENTITY;
                Matrix4 z4 = MATRIX4_ZERO;
                expect(id4.add(z4).equals(MATRIX4_IDENTITY)).toBe(true);
                expect(id4.sub(id4).equals(MATRIX4_ZERO)).toBe(true);
                expect(id4.neg().add(id4).equals(MATRIX4_ZERO)).toBe(true);
                expect(id4.mul(id4).equals(MATRIX4_IDENTITY)).toBe(true);
                expect((id4.scale(2).at(0LL, 0LL) == 2)).toBe(true);
                expect(id4.equals(MATRIX4_IDENTITY)).toBe(true);
                expect(id4.equals(MATRIX4_ZERO)).toBe(false);
            });
            test(std::string("matrix4 transpose det inverse transform", 39), [=]() -> void {
                Matrix4 id = MATRIX4_IDENTITY;
                expect(id.transposed().equals(MATRIX4_IDENTITY)).toBe(true);
                Matrix4 m = matrix4Translate(Vector3(1, 2, 3));
                m.transpose();
                assert(matAlmost(m.m03, 1), std::string("t03", 3));
                Matrix4 d = MATRIX4_IDENTITY;
                assert(matAlmost(d.determinant(), 1), std::string("det4", 4));
                expect(d.inverse().equals(MATRIX4_IDENTITY)).toBe(true);
                Matrix4 zinv = MATRIX4_ZERO;
                expect(zinv.inverse().equals(MATRIX4_ZERO)).toBe(true);
                Matrix4 adjSrc = MATRIX4_IDENTITY;
                Matrix4 adj = adjSrc.adjoint();
                expect(adj.equals(MATRIX4_IDENTITY)).toBe(true);
                const float cof = adjSrc.confactor(0LL, 1LL);
                expect((cof == 0)).toBe(true);
                Vector4 p = Vector4(1, 2, 3, 1);
                expect(matrix4TransformVec(p, MATRIX4_IDENTITY).equals(p)).toBe(true);
                Matrix4 tr = matrix4Translate(Vector3(10, 20, 30));
                Vector4 tp = matrix4TransformVec(p, tr);
                assert(matAlmost(tp.x, 11), std::string("tx", 2));
                assert(matAlmost(tp.y, 22), std::string("ty", 2));
                assert(matAlmost(tp.z, 33), std::string("tz", 2));
                assert(matAlmost(tp.w, 1), std::string("tw", 2));
                Matrix4 sc = matrix4Scale(Vector3(2, 3, 4));
                Vector4 sp = matrix4TransformVec(VECTOR4_ONE, sc);
                assert(matAlmost(sp.x, 2), std::string("sx", 2));
                assert(matAlmost(sp.y, 3), std::string("sy", 2));
                assert(matAlmost(sp.z, 4), std::string("sz", 2));
                expect(matrix4Transform(MATRIX4_IDENTITY, tr).equals(tr)).toBe(true);
                Matrix4 from3 = matrix4FromMatrix3(MATRIX3_IDENTITY);
                expect(from3.equals(MATRIX4_IDENTITY)).toBe(true);
            });
            test(std::string("matrix4 rotate and look", 23), [=]() -> void {
                Matrix4 rot0 = matrix4Rotate(VECTOR3_UP, 0);
                Vector4 p = matrix4TransformVec(Vector4(1, 0, 0, 1), rot0);
                assert(matAlmost(p.x, 1), std::string("rot0", 4));
                Matrix4 look = matrix4LookToLH(VECTOR3_ZERO, VECTOR3_FORWARD, VECTOR3_UP);
                expect(look.equals(MATRIX4_ZERO)).toBe(false);
                Matrix4 at = matrix4LookAtLH(VECTOR3_ZERO, VECTOR3_FORWARD, VECTOR3_UP);
                expect(at.equals(look)).toBe(true);
                Matrix4 rh = matrix4LookToRH(VECTOR3_ZERO, VECTOR3_FORWARD, VECTOR3_UP);
                expect(rh.equals(MATRIX4_ZERO)).toBe(false);
                Matrix4 atrh = matrix4LookAtRH(VECTOR3_ZERO, VECTOR3_FORWARD, VECTOR3_UP);
                expect(atrh.equals(MATRIX4_ZERO)).toBe(false);
            });
            test(std::string("matrix4 projection factories", 28), [=]() -> void {
                Matrix4 olh = matrix4OrthographicLH(2, 4, 1, 3);
                assert(matAlmost(olh.m00, 1), std::string("olh00", 5));
                assert(matAlmost(olh.m11, 0.5), std::string("olh11", 5));
                Matrix4 orh = matrix4OrthographicRH(2, 4, 1, 3);
                assert(matAlmost(orh.m00, 1), std::string("orh00", 5));
                Matrix4 oclh = matrix4OrthographicOffCenterLH((-1), 1, 1, (-1), 1, 3);
                expect(oclh.equals(MATRIX4_ZERO)).toBe(false);
                Matrix4 ocrh = matrix4OrthographicOffCenterRH((-1), 1, 1, (-1), 1, 3);
                expect(ocrh.equals(MATRIX4_ZERO)).toBe(false);
                Matrix4 plh = matrix4PerspectiveLH(2, 2, 1, 3);
                assert(matAlmost(plh.m23, 1), std::string("plh23", 5));
                Matrix4 prh = matrix4PerspectiveRH(2, 2, 1, 3);
                assert(matAlmost(prh.m23, (-1)), std::string("prh23", 5));
                Matrix4 fovlh = matrix4PerspectiveFovLH(PI_DIV_2, 1, 1, 3);
                expect(fovlh.equals(MATRIX4_ZERO)).toBe(false);
                Matrix4 fovrh = matrix4PerspectiveFovRH(PI_DIV_2, 1, 1, 3);
                expect(fovrh.equals(MATRIX4_ZERO)).toBe(false);
                Matrix4 poclh = matrix4PerspectiveOffCenterLH((-1), 1, 1, (-1), 1, 3);
                expect(poclh.equals(MATRIX4_ZERO)).toBe(false);
                Matrix4 pocrh = matrix4PerspectiveOffCenterRH((-1), 1, 1, (-1), 1, 3);
                expect(pocrh.equals(MATRIX4_ZERO)).toBe(false);
            });
        });
    }


    // Generated from eokas module: eokas.utests.metadata
    // meta Label
    struct Label {
        std::string name = std::string("", 0);
        std::int32_t id = 0LL;
    };

    struct TaggedPoint {
        std::int32_t x = 0LL;
        std::int32_t y = 0LL;
        TaggedPoint() = default;
        TaggedPoint(std::int32_t x_, std::int32_t y_) : x(x_), y(y_) {}
        std::int32_t getX() {
            return (*this).x;
        }
    };

    void runMeta() {
        describe(std::string("metadata", 8), [=]() -> void {
            test(std::string("annotated struct still constructs and runs", 42), [=]() -> void {
                TaggedPoint p = TaggedPoint(3LL, 4LL);
                expect(p.x).toBe(3LL);
                expect(p.y).toBe(4LL);
                expect(p.getX()).toBe(3LL);
            });
        });
    }


    // Generated from eokas module: eokas.utests.support
    const std::int32_t supportAnswer = 42LL;

    std::int32_t supportTwice(std::int32_t x) {
        return (x + x);
    }

    enum class SupportTag {
        One = 0,
        Two = 1,
    };

    struct SupportBox {
        std::int32_t n = 0LL;
        SupportBox() = default;
        SupportBox(std::int32_t n_) : n(n_) {}
    };


    // Generated from eokas module: eokas.utests.modules
    void runModules() {
        describe(std::string("modules", 7), [=]() -> void {
            test(std::string("default import uses exported symbols without prefix", 51), [=]() -> void {
                expect(supportAnswer).toBe(42LL);
                expect(supportTwice(3LL)).toBe(6LL);
                SupportBox box = SupportBox(8LL);
                expect(box.n).toBe(8LL);
                SupportTag tag = SupportTag::Two;
                std::int32_t n = 0LL;
                switch (tag) {
                    case SupportTag::Two: {
                        n = 2LL;
                        break;
                        break;
                    }
                    default: {
                        n = 0LL;
                        break;
                        break;
                    }
                }
                expect(n).toBe(2LL);
            });
        });
    }


    // Generated from eokas module: eokas.utests.operators
    struct OpsPoint {
        std::int32_t x = 0LL;
        std::int32_t y = 0LL;
        OpsPoint() = default;
        OpsPoint(std::int32_t x_, std::int32_t y_) : x(x_), y(y_) {}
    };

    enum class OpsTag {
        One = 0,
        Two = 1,
    };

    void runOperators() {
        describe(std::string("operators", 9), [=]() -> void {
            test(std::string("arithmetic and grouping", 23), [=]() -> void {
                expect((1LL + (2LL * 3LL))).toBe(7LL);
                expect(((1LL + 2LL) * 3LL)).toBe(9LL);
                expect((10LL % 3LL)).toBe(1LL);
                expect((10LL - 4LL)).toBe(6LL);
                expect((8LL / 2LL)).toBe(4LL);
                std::int32_t a = 5LL;
                expect((-a)).toBe((-5LL));
                expect((+a)).toBe(5LL);
            });
            test(std::string("relational equality and string order", 36), [=]() -> void {
                expect((2LL > 1LL)).toBe(true);
                expect((2LL >= 2LL)).toBe(true);
                expect((1LL < 2LL)).toBe(true);
                expect((1LL <= 1LL)).toBe(true);
                expect((1LL == 1LL)).toBe(true);
                expect((1LL != 2LL)).toBe(true);
                expect((std::string("aa", 2) < std::string("ab", 2))).toBe(true);
            });
            test(std::string("logical and not", 15), [=]() -> void {
                expect((true && true)).toBe(true);
                expect((true && false)).toBe(false);
                expect((false || true)).toBe(true);
                expect((false || false)).toBe(false);
                expect((!false)).toBe(true);
                expect((!true)).toBe(false);
            });
            test(std::string("bitwise and shift", 17), [=]() -> void {
                std::int32_t a = 6LL;
                std::int32_t b = 3LL;
                expect((a & b)).toBe(2LL);
                expect((a | b)).toBe(7LL);
                expect((a ^ b)).toBe(5LL);
                expect((~0LL)).toBe((-1LL));
                std::uint32_t x = 1LL;
                std::uint32_t y = (x << 2LL);
                std::uint32_t z = (x >> 1LL);
                expect((y == 4LL)).toBe(true);
                expect((z == 0LL)).toBe(true);
            });
            test(std::string("shift binds tighter than add unlike C", 37), [=]() -> void {
                expect((1LL + (2LL << 3LL))).toBe(17LL);
                expect(((1LL + 2LL) << 3LL)).toBe(24LL);
            });
            test(std::string("ternary condition", 17), [=]() -> void {
                bool ok = true;
                std::int32_t n = (ok ? 1LL : 0LL);
                expect(n).toBe(1LL);
                expect((false ? 4LL : 5LL)).toBe(5LL);
            });
            test(std::string("member access on struct and enum", 32), [=]() -> void {
                OpsPoint point = OpsPoint(1LL, 2LL);
                expect(point.x).toBe(1LL);
                point.x = 3LL;
                expect(point.x).toBe(3LL);
                OpsTag tag = OpsTag::Two;
                std::int32_t n = 0LL;
                switch (tag) {
                    case OpsTag::Two: {
                        n = 2LL;
                        break;
                        break;
                    }
                    default: {
                        n = 0LL;
                        break;
                        break;
                    }
                }
                expect(n).toBe(2LL);
            });
            test(std::string("array subscript", 15), [=]() -> void {
                std::vector<std::int32_t> arr = std::vector<std::int32_t>{1LL, 2LL, 3LL};
                std::int32_t item = arr[0LL];
                arr[0LL] = (item + 1LL);
                expect(arr[0LL]).toBe(2LL);
                expect(arr[(1LL + 1LL)]).toBe(3LL);
            });
        });
    }


    // Generated from eokas module: eokas.utests.os
    bool strContains(std::string s, std::string part) {
        const std::int32_t n = static_cast<std::int32_t>(s.size());
        const std::int32_t p = static_cast<std::int32_t>(part.size());
        if ((p == 0LL))
        {
            return true;
        }
        if ((p > n))
        {
            return false;
        }
        std::int32_t i = 0LL;
        while ((i <= (n - p)))
        {
            if ((eokas_string_slice(s, i, p) == part))
            {
                return true;
            }
            i = (i + 1LL);
        }
        return false;
    }

    bool strEndsWith(std::string s, std::string suf) {
        const std::int32_t n = static_cast<std::int32_t>(s.size());
        const std::int32_t p = static_cast<std::int32_t>(suf.size());
        if ((p > n))
        {
            return false;
        }
        return (eokas_string_slice(s, (n - p), p) == suf);
    }

    std::vector<std::string> split(std::string s, std::string delim) {
        std::vector<std::string> out = std::vector<std::string>{};
        const std::int32_t n = static_cast<std::int32_t>(s.size());
        const std::int32_t d = static_cast<std::int32_t>(delim.size());
        if ((d == 0LL))
        {
            out.push_back(s);
            return out;
        }
        std::int32_t start = 0LL;
        std::int32_t i = 0LL;
        while ((i <= (n - d)))
        {
            if ((eokas_string_slice(s, i, d) == delim))
            {
                out.push_back(eokas_string_slice(s, start, (i - start)));
                i = (i + d);
                start = i;
            }
            else
            {
                i = (i + 1LL);
            }
        }
        out.push_back(eokas_string_slice(s, start, (n - start)));
        return out;
    }

    char asciiUpper(char c) {
        const std::string lower = std::string("abcdefghijklmnopqrstuvwxyz", 26);
        const std::string upper = std::string("ABCDEFGHIJKLMNOPQRSTUVWXYZ", 26);
        std::int32_t i = 0LL;
        while ((i < 26LL))
        {
            if ((eokas_string_at(lower, static_cast<std::uint32_t>(i)) == c))
            {
                return eokas_string_at(upper, static_cast<std::uint32_t>(i));
            }
            i = (i + 1LL);
        }
        return c;
    }

    std::string strUpper(std::string s) {
        std::string out = std::string("", 0);
        std::int32_t i = 0LL;
        while ((i < static_cast<std::int32_t>(s.size())))
        {
            out = (out + std::string(1, asciiUpper(eokas_string_at(s, static_cast<std::uint32_t>(i)))));
            i = (i + 1LL);
        }
        return out;
    }

    bool envHasKey(std::vector<EnvEntry> envs, std::string key) {
        const std::string upper = strUpper(key);
        std::int32_t i = 0LL;
        while ((i < static_cast<std::int32_t>(envs.size())))
        {
            if ((strUpper(envs[i].name) == upper))
            {
                return true;
            }
            i = (i + 1LL);
        }
        return false;
    }

    std::string envValue(std::vector<EnvEntry> envs, std::string key) {
        const std::string upper = strUpper(key);
        std::int32_t i = 0LL;
        while ((i < static_cast<std::int32_t>(envs.size())))
        {
            if ((strUpper(envs[i].name) == upper))
            {
                return envs[i].value;
            }
            i = (i + 1LL);
        }
        return std::string("", 0);
    }

    bool isHexByte(std::string s) {
        if ((static_cast<std::int32_t>(s.size()) != 2LL))
        {
            return false;
        }
        std::int32_t i = 0LL;
        while ((i < 2LL))
        {
            const char c = eokas_string_at(s, static_cast<std::uint32_t>(i));
            const bool ok = ((((c >= '0') && (c <= '9')) || ((c >= 'A') && (c <= 'F'))) || ((c >= 'a') && (c <= 'f')));
            if ((!ok))
            {
                return false;
            }
            i = (i + 1LL);
        }
        return true;
    }

    bool isMac(std::string mac) {
        if ((static_cast<std::int32_t>(mac.size()) == 0LL))
        {
            return true;
        }
        const std::vector<std::string> parts = split(mac, std::string(":", 1));
        if (((static_cast<std::int32_t>(parts.size()) != 6LL) && (static_cast<std::int32_t>(parts.size()) != 8LL)))
        {
            return false;
        }
        std::int32_t i = 0LL;
        while ((i < static_cast<std::int32_t>(parts.size())))
        {
            if ((!isHexByte(parts[i])))
            {
                return false;
            }
            i = (i + 1LL);
        }
        return true;
    }

    bool isIPv4(std::string s) {
        const std::vector<std::string> parts = split(s, std::string(".", 1));
        if ((static_cast<std::int32_t>(parts.size()) != 4LL))
        {
            return false;
        }
        std::int32_t i = 0LL;
        while ((i < 4LL))
        {
            const std::string part = parts[i];
            if (((static_cast<std::int32_t>(part.size()) == 0LL) || (static_cast<std::int32_t>(part.size()) > 3LL)))
            {
                return false;
            }
            if (((static_cast<std::int32_t>(part.size()) > 1LL) && (eokas_string_at(part, static_cast<std::uint32_t>(0LL)) == '0')))
            {
                return false;
            }
            std::int32_t n = 0LL;
            std::int32_t k = 0LL;
            while ((k < static_cast<std::int32_t>(part.size())))
            {
                const char c = eokas_string_at(part, static_cast<std::uint32_t>(k));
                if (((c < '0') || (c > '9')))
                {
                    return false;
                }
                n = ((n * 10LL) + (static_cast<std::int32_t>(static_cast<std::uint8_t>(c)) - 48LL));
                if ((n > 255LL))
                {
                    return false;
                }
                k = (k + 1LL);
            }
            i = (i + 1LL);
        }
        return true;
    }

    bool isIPv6(std::string s) {
        if ((((static_cast<std::int32_t>(s.size()) == 0LL) || (static_cast<std::int32_t>(s.size()) > 45LL)) || (!strContains(s, std::string(":", 1)))))
        {
            return false;
        }
        std::int32_t i = 0LL;
        while ((i < static_cast<std::int32_t>(s.size())))
        {
            const char c = eokas_string_at(s, static_cast<std::uint32_t>(i));
            const bool ok = ((((((c >= '0') && (c <= '9')) || ((c >= 'a') && (c <= 'f'))) || ((c >= 'A') && (c <= 'F'))) || (c == ':')) || (c == '.'));
            if ((!ok))
            {
                return false;
            }
            i = (i + 1LL);
        }
        return true;
    }

    bool isLoopbackAddress(NetInterface nic) {
        if ((nic.family == std::string("IPv4", 4)))
        {
            const std::vector<std::string> parts = split(nic.address, std::string(".", 1));
            return ((static_cast<std::int32_t>(parts.size()) == 4LL) && (parts[0LL] == std::string("127", 3)));
        }
        if ((nic.family == std::string("IPv6", 4)))
        {
            return ((nic.address == std::string("::1", 3)) || (nic.address == std::string("0:0:0:0:0:0:0:1", 15)));
        }
        return false;
    }

    bool isRootPath(std::string path) {
        if ((path == pathSep()))
        {
            return true;
        }
        return (((static_cast<std::int32_t>(path.size()) == 3LL) && (eokas_string_at(path, 1LL) == ':')) && strEndsWith(path, pathSep()));
    }

    bool isVersionLike(std::string s) {
        if ((static_cast<std::int32_t>(s.size()) == 0LL))
        {
            return false;
        }
        bool digit = false;
        std::int32_t i = 0LL;
        while ((i < static_cast<std::int32_t>(s.size())))
        {
            const char c = eokas_string_at(s, static_cast<std::uint32_t>(i));
            if (((c >= '0') && (c <= '9')))
            {
                digit = true;
            }
            else
            {
                if ((((c != '.') && (c != '-')) && (c != '_')))
                {
                    return false;
                }
            }
            i = (i + 1LL);
        }
        return digit;
    }

    bool isKnownArch(std::string arch) {
        return (((((((((((arch == std::string("x86", 3)) || (arch == std::string("x64", 3))) || (arch == std::string("armv7", 5))) || (arch == std::string("arm64", 5))) || (arch == std::string("mips", 4))) || (arch == std::string("superh", 6))) || (arch == std::string("ppc", 3))) || (arch == std::string("ppc64", 5))) || (arch == std::string("sparc", 5))) || (arch == std::string("m68k", 4))) || (arch == std::string("unknown", 7)));
    }

    bool isDesktop() {
        const std::string name = getSystemName();
        return (((name == std::string("Windows", 7)) || (name == std::string("Linux", 5))) || (name == std::string("macOS", 5)));
    }

    std::string osReadPathText(std::string path) {
        FileStream stream = fileOpen(path, std::string("r", 1));
        const std::int32_t n = static_cast<std::int32_t>(stream.size());
        const std::vector<std::uint8_t> bytes = stream.read(n);
        stream.close();
        std::string s = std::string("", 0);
        std::int32_t i = 0LL;
        while ((i < static_cast<std::int32_t>(bytes.size())))
        {
            s = (s + std::string(1, static_cast<char>(bytes[i])));
            i = (i + 1LL);
        }
        return s;
    }

    void runOs() {
        describe(std::string("os", 2), [=]() -> void {
            test(std::string("constants and defaults", 22), [=]() -> void {
                MemoryState memory = MemoryState(0LL, 0LL, 0LL);
                expect((memory.total == 0LL)).toBe(true);
                expect((memory.available == 0LL)).toBe(true);
                expect((memory.process == 0LL)).toBe(true);
                CpuTimes times = CpuTimes(0LL, 0LL, 0LL, 0LL, 0LL);
                expect((times.user == 0LL)).toBe(true);
                expect((times.nice == 0LL)).toBe(true);
                expect((times.sys == 0LL)).toBe(true);
                expect((times.idle == 0LL)).toBe(true);
                expect((times.irq == 0LL)).toBe(true);
                CpuInfo cpu = CpuInfo(std::string("", 0), 0LL, CpuTimes(0LL, 0LL, 0LL, 0LL, 0LL));
                expect((cpu.model == std::string("", 0))).toBe(true);
                expect((cpu.speed == 0LL)).toBe(true);
                UserInfo user = UserInfo(std::string("", 0), (0LL - 1LL), (0LL - 1LL), std::string("", 0), std::string("", 0));
                expect((user.name == std::string("", 0))).toBe(true);
                expect((user.uid == (0LL - 1LL))).toBe(true);
                expect((user.gid == (0LL - 1LL))).toBe(true);
                NetInterface nic = NetInterface(std::string("", 0), std::string("", 0), std::string("", 0), std::string("", 0), std::string("", 0), false);
                expect(nic.internal).toBe(false);
                if ((getSystemName() == std::string("Windows", 7)))
                {
                    expect(lineSep()).toBe(std::string("\r\n", 2));
                    expect(pathSep()).toBe(std::string("\\", 1));
                    expect(pathDelim()).toBe(std::string(";", 1));
                    expect(devNull()).toBe(std::string("NUL", 3));
                }
                else
                {
                    expect(lineSep()).toBe(std::string("\n", 1));
                    expect(pathSep()).toBe(std::string("/", 1));
                    expect(pathDelim()).toBe(std::string(":", 1));
                    expect(devNull()).toBe(std::string("/dev/null", 9));
                }
                expect((lineSep() != pathSep())).toBe(true);
                expect((pathSep() != pathDelim())).toBe(true);
                expect(((!strContains(devNull(), pathSep())) || eokas_string_starts_with(devNull(), pathSep()))).toBe(true);
            });
            test(std::string("system", 6), [=]() -> void {
                const std::string name = getSystemName();
                expect(((((((name == std::string("Windows", 7)) || (name == std::string("Linux", 5))) || (name == std::string("macOS", 5))) || (name == std::string("iOS", 3))) || (name == std::string("Android", 7))) || (name == std::string("Unknown", 7)))).toBe(true);
                expect(getSystemName()).toBe(name);
                const std::string version = getSystemVersion();
                const std::string device = getDeviceName();
                expect(((!strContains(version, std::string("\n", 1))) && (!strContains(version, std::string("\r", 1))))).toBe(true);
                expect(((!strContains(device, std::string("\n", 1))) && (!strContains(device, std::string("\r", 1))))).toBe(true);
                if (isDesktop())
                {
                    expect(isVersionLike(version)).toBe(true);
                    expect((static_cast<std::int32_t>(device.size()) > 0LL)).toBe(true);
                }
                if ((name == std::string("Windows", 7)))
                {
                    expect((static_cast<std::int32_t>(split(version, std::string(".", 1)).size()) >= 3LL)).toBe(true);
                }
                const std::string endian = getEndianness();
                expect(((endian == std::string("LE", 2)) || (endian == std::string("BE", 2)))).toBe(true);
                expect(getEndianness()).toBe(endian);
            });
            test(std::string("cpu", 3), [=]() -> void {
                const std::uint32_t ncpu = getCpuCount();
                expect((ncpu > 0LL)).toBe(true);
                expect((getCpuCount() == ncpu)).toBe(true);
                const std::string arch = getCpuArch();
                expect(isKnownArch(arch)).toBe(true);
                expect(getCpuArch()).toBe(arch);
                const std::vector<CpuInfo> cpus = getCpus();
                const std::vector<CpuInfo> again = getCpus();
                expect((static_cast<std::int32_t>(cpus.size()) > 0LL)).toBe(true);
                expect((static_cast<std::int32_t>(again.size()) == static_cast<std::int32_t>(cpus.size()))).toBe(true);
                if ((isDesktop() || (getSystemName() == std::string("iOS", 3))))
                {
                    expect((static_cast<std::uint32_t>(static_cast<std::int32_t>(cpus.size())) == ncpu)).toBe(true);
                }
                std::int32_t i = 0LL;
                while ((i < static_cast<std::int32_t>(cpus.size())))
                {
                    expect((again[i].model == cpus[i].model)).toBe(true);
                    expect((again[i].speed == cpus[i].speed)).toBe(true);
                    i = (i + 1LL);
                }
                if (((getSystemName() == std::string("Windows", 7)) || (getSystemName() == std::string("macOS", 5))))
                {
                    expect((static_cast<std::int32_t>(cpus[0LL].model.size()) > 0LL)).toBe(true);
                }
                if (isDesktop())
                {
                    bool hasTicks = false;
                    std::int32_t k = 0LL;
                    while ((k < static_cast<std::int32_t>(cpus.size())))
                    {
                        if ((((cpus[k].times.user + cpus[k].times.sys) + cpus[k].times.idle) > 0LL))
                        {
                            hasTicks = true;
                        }
                        k = (k + 1LL);
                    }
                    expect(hasTicks).toBe(true);
                }
            });
            test(std::string("memory and uptime", 17), [=]() -> void {
                const MemoryState dirty = getMemoryState();
                expect((dirty.total > 0LL)).toBe(true);
                expect((dirty.process > 0LL)).toBe(true);
                expect((dirty.available <= dirty.total)).toBe(true);
                expect((dirty.process <= dirty.total)).toBe(true);
                if (isDesktop())
                {
                    expect((dirty.available > 0LL)).toBe(true);
                }
                const MemoryState memory = getMemoryState();
                expect((memory.total == dirty.total)).toBe(true);
                const std::uint64_t a = getUptime();
                const std::uint64_t b = getUptime();
                expect((a > 0LL)).toBe(true);
                expect((b >= a)).toBe(true);
                expect(((b - a) < 5LL)).toBe(true);
            });
            test(std::string("env", 3), [=]() -> void {
                const std::string missing = std::string("EOKAS_UNIT_OS_MISSING_KEY_XYZ", 29);
                expect((getEnv(missing) == std::string("", 0))).toBe(true);
                const std::vector<EnvEntry> before = getEnvs();
                expect((static_cast<std::int32_t>(before.size()) > 0LL)).toBe(true);
                expect(envHasKey(before, missing)).toBe(false);
                const std::string path = getEnv(std::string("PATH", 4));
                expect((static_cast<std::int32_t>(path.size()) > 0LL)).toBe(true);
                expect(envHasKey(before, std::string("PATH", 4))).toBe(true);
                expect((envValue(before, std::string("PATH", 4)) == path)).toBe(true);
                std::int32_t i = 0LL;
                while ((i < static_cast<std::int32_t>(before.size())))
                {
                    expect((static_cast<std::int32_t>(before[i].name.size()) > 0LL)).toBe(true);
                    expect((eokas_string_at(before[i].name, static_cast<std::uint32_t>(0LL)) != '=')).toBe(true);
                    expect((!strContains(before[i].name, std::string("=", 1)))).toBe(true);
                    expect((getEnv(before[i].name) == before[i].value)).toBe(true);
                    i = (i + 1LL);
                }
                const std::string key = std::string("EOKAS_UNIT_OS_ENV", 17);
                unsetEnv(key);
                expect((getEnv(key) == std::string("", 0))).toBe(true);
                expect(setEnv(key, std::string("eokas", 5))).toBe(true);
                expect(getEnv(key)).toBe(std::string("eokas", 5));
                expect(envValue(getEnvs(), key)).toBe(std::string("eokas", 5));
                expect(setEnv(key, std::string("rewrite", 7))).toBe(true);
                expect(getEnv(key)).toBe(std::string("rewrite", 7));
                expect(setEnv(key, std::string("a=b;c", 5))).toBe(true);
                expect(getEnv(key)).toBe(std::string("a=b;c", 5));
                expect(setEnv(key, std::string("", 0))).toBe(true);
                expect((getEnv(key) == std::string("", 0))).toBe(true);
                if ((getSystemName() == std::string("Windows", 7)))
                {
                    expect(envHasKey(getEnvs(), key)).toBe(false);
                }
                else
                {
                    expect(envHasKey(getEnvs(), key)).toBe(true);
                    expect(unsetEnv(key)).toBe(true);
                    expect(envHasKey(getEnvs(), key)).toBe(false);
                }
                expect(unsetEnv(key)).toBe(true);
                expect((getEnv(key) == std::string("", 0))).toBe(true);
            });
            test(std::string("user and home", 13), [=]() -> void {
                const std::string user = getCurrentUser();
                if (isDesktop())
                {
                    expect((static_cast<std::int32_t>(user.size()) > 0LL)).toBe(true);
                    expect((!strContains(user, std::string("\n", 1)))).toBe(true);
                    expect(getCurrentUser()).toBe(user);
                }
                const std::string home = getHomeDir();
                const UserInfo info = getUserInfo();
                expect(info.home).toBe(home);
                if ((getSystemName() == std::string("Windows", 7)))
                {
                    expect((static_cast<std::int32_t>(home.size()) > 0LL)).toBe(true);
                    expect(fileIsFolder(home)).toBe(true);
                    expect((isRootPath(home) || (!strEndsWith(home, pathSep())))).toBe(true);
                    expect(info.name).toBe(user);
                    expect((info.uid == (0LL - 1LL))).toBe(true);
                    expect((info.gid == (0LL - 1LL))).toBe(true);
                    expect((info.shell == std::string("", 0))).toBe(true);
                    const std::string profile = getEnv(std::string("USERPROFILE", 11));
                    if ((static_cast<std::int32_t>(profile.size()) > 0LL))
                    {
                        std::string norm = profile;
                        while (((static_cast<std::int32_t>(norm.size()) > 1LL) && strEndsWith(norm, pathSep())))
                        {
                            if (((static_cast<std::int32_t>(norm.size()) == 3LL) && (eokas_string_at(norm, static_cast<std::uint32_t>(1LL)) == ':')))
                            {
                                break;
                            }
                            norm = eokas_string_slice(norm, 0LL, (static_cast<std::int32_t>(norm.size()) - 1LL));
                        }
                        expect(home).toBe(norm);
                    }
                }
                if ((((getSystemName() == std::string("Linux", 5)) || (getSystemName() == std::string("macOS", 5))) || (getSystemName() == std::string("iOS", 3))))
                {
                    expect((static_cast<std::int32_t>(home.size()) > 0LL)).toBe(true);
                    expect(fileIsFolder(home)).toBe(true);
                    expect((info.uid >= 0LL)).toBe(true);
                    expect((info.gid >= 0LL)).toBe(true);
                }
                expect(getHomeDir()).toBe(home);
            });
            test(std::string("temp dir file", 13), [=]() -> void {
                const std::string tmp = getTempDir();
                if ((getSystemName() == std::string("iOS", 3)))
                {
                    expect(((static_cast<std::int32_t>(tmp.size()) == 0LL) || fileIsFolder(tmp))).toBe(true);
                }
                else
                {
                    expect((static_cast<std::int32_t>(tmp.size()) > 0LL)).toBe(true);
                    expect(fileIsFolder(tmp)).toBe(true);
                    expect((isRootPath(tmp) || (!strEndsWith(tmp, pathSep())))).toBe(true);
                    expect(getTempDir()).toBe(tmp);
                    const std::string path = ((tmp + pathSep()) + std::string("eokas-os-unit.tmp", 17));
                    std::string content = std::string("eokas-os-temp", 13);
                    expect(fileWriteText(path, content)).toBe(true);
                    expect(fileExists(path)).toBe(true);
                    expect(fileIsFile(path)).toBe(true);
                    expect(osReadPathText(path)).toBe(std::string("eokas-os-temp", 13));
                }
            });
            test(std::string("net", 3), [=]() -> void {
                const std::vector<NetInterface> ifs = getNetInterfaces();
                const std::vector<NetInterface> again = getNetInterfaces();
                if (isDesktop())
                {
                    expect((static_cast<std::int32_t>(ifs.size()) > 0LL)).toBe(true);
                    expect((static_cast<std::int32_t>(again.size()) == static_cast<std::int32_t>(ifs.size()))).toBe(true);
                }
                bool hasLoopback = false;
                bool hasLoopbackV4 = false;
                std::int32_t i = 0LL;
                while ((i < static_cast<std::int32_t>(ifs.size())))
                {
                    const NetInterface nic = ifs[i];
                    expect((static_cast<std::int32_t>(nic.name.size()) > 0LL)).toBe(true);
                    expect((!strContains(nic.name, std::string("\n", 1)))).toBe(true);
                    expect((!eokas_string_starts_with(nic.name, std::string("{", 1)))).toBe(true);
                    expect(isMac(nic.mac)).toBe(true);
                    expect((((static_cast<std::int32_t>(nic.family.size()) == 0LL) || (nic.family == std::string("IPv4", 4))) || (nic.family == std::string("IPv6", 4)))).toBe(true);
                    if ((nic.family == std::string("IPv4", 4)))
                    {
                        expect(isIPv4(nic.address)).toBe(true);
                        if (isLoopbackAddress(nic))
                        {
                            expect((static_cast<std::int32_t>(nic.netmask.size()) > 0LL)).toBe(true);
                            hasLoopbackV4 = true;
                        }
                    }
                    else
                    {
                        if ((nic.family == std::string("IPv6", 4)))
                        {
                            expect(isIPv6(nic.address)).toBe(true);
                        }
                        else
                        {
                            expect((nic.address == std::string("", 0))).toBe(true);
                            expect((nic.netmask == std::string("", 0))).toBe(true);
                        }
                    }
                    if (isLoopbackAddress(nic))
                    {
                        expect(nic.internal).toBe(true);
                        hasLoopback = true;
                    }
                    i = (i + 1LL);
                }
                if (isDesktop())
                {
                    expect(hasLoopback).toBe(true);
                    expect(hasLoopbackV4).toBe(true);
                }
            });
        });
    }


    // Generated from eokas module: eokas.utests.quat
    bool quatAlmost(float a, float b) {
        const float d = (a - b);
        return (abs(d) <= 0.001);
    }

    void runQuat() {
        describe(std::string("quat", 4), [=]() -> void {
            test(std::string("identity conjugate magnitude", 28), [=]() -> void {
                expect(Quaternion(0, 0, 0, 1).equals(QUATERNION_IDENTITY)).toBe(true);
                Quaternion ident = QUATERNION_IDENTITY;
                expect(ident.conjugate().equals(QUATERNION_IDENTITY)).toBe(true);
                assert(quatAlmost(ident.sqrmagnitude(), 1), std::string("sqr", 3));
                assert(quatAlmost(ident.magnitude(), 1), std::string("mag", 3));
                expect(ident.inverse().equals(QUATERNION_IDENTITY)).toBe(true);
            });
            test(std::string("arithmetic", 10), [=]() -> void {
                Quaternion a = Quaternion(1, 2, 3, 4);
                Quaternion b = Quaternion(4, 3, 2, 1);
                expect(a.add(b).equals(Quaternion(5, 5, 5, 5))).toBe(true);
                expect(a.sub(b).equals(Quaternion((-3), (-1), 1, 3))).toBe(true);
                expect(a.neg().equals(Quaternion((-1), (-2), (-3), (-4)))).toBe(true);
                expect(a.equals(a)).toBe(true);
                expect(a.equals(b)).toBe(false);
                Quaternion q = quaternionRotateAxisAngle(VECTOR3_FORWARD, 90);
                expect(q.mul(QUATERNION_IDENTITY).equals(q)).toBe(true);
            });
            test(std::string("rotate axis euler between", 25), [=]() -> void {
                Quaternion q = quaternionRotateAxisAngle(VECTOR3_FORWARD, 90);
                assert(quatAlmost(q.z, sin(angleToRadian(45))), std::string("z", 1));
                assert(quatAlmost(q.w, cos(angleToRadian(45))), std::string("w", 1));
                assert(quatAlmost(q.magnitude(), 1), std::string("unit", 4));
                Quaternion ex = quaternionRotateEulerAngles(90, 0, 0);
                Quaternion ax = quaternionRotateAxisAngle(VECTOR3_RIGHT, 90);
                expect(ex.equals(ax)).toBe(true);
                Quaternion same = quaternionRotateBetweenVec(VECTOR3_RIGHT, VECTOR3_RIGHT);
                expect(same.equals(QUATERNION_IDENTITY)).toBe(true);
                Quaternion between = quaternionRotateBetweenVec(VECTOR3_RIGHT, VECTOR3_UP);
                expect(between.equals(q)).toBe(true);
                Quaternion opp = quaternionRotateBetweenVec(VECTOR3_RIGHT, VECTOR3_LEFT);
                assert(quatAlmost(opp.magnitude(), 1), std::string("opp", 3));
                Quaternion oppUp = quaternionRotateBetweenVec(VECTOR3_UP, VECTOR3_DOWN);
                assert(quatAlmost(oppUp.magnitude(), 1), std::string("opp up", 6));
                Quaternion rel = quaternionRotateBetweenQuat(QUATERNION_IDENTITY, q);
                expect(rel.equals(q)).toBe(true);
                Quaternion sameQ = quaternionRotateBetweenQuat(q, q);
                expect(sameQ.equals(QUATERNION_IDENTITY)).toBe(true);
            });
            test(std::string("inverse of near-zero and lerp slerp", 35), [=]() -> void {
                Quaternion tiny = Quaternion(0, 0, 0, 0);
                Quaternion inv = tiny.inverse();
                expect(inv.equals(QUATERNION_IDENTITY)).toBe(false);
                Quaternion a = quaternionRotateAxisAngle(VECTOR3_FORWARD, 0);
                Quaternion b = quaternionRotateAxisAngle(VECTOR3_FORWARD, 90);
                Quaternion l0 = lerpQuaternion(a, b, 0);
                expect(l0.equals(a)).toBe(true);
                Quaternion l1 = lerpQuaternion(a, b, 1);
                expect(l1.equals(b)).toBe(true);
                Quaternion lm = lerpQuaternion(a, b, 0.5);
                assert(quatAlmost(lm.magnitude(), 1), std::string("lerp mag", 8));
                Quaternion s0 = slerpQuaternion(a, b, 0);
                expect(s0.equals(a)).toBe(true);
                Quaternion s1 = slerpQuaternion(a, b, 1);
                expect(s1.equals(b)).toBe(true);
                Quaternion sm = slerpQuaternion(a, b, 0.5);
                assert(quatAlmost(sm.magnitude(), 1), std::string("slerp mag", 9));
                Quaternion near = slerpQuaternion(a, a, 0.3);
                expect(near.equals(a)).toBe(true);
                Quaternion flipped = Quaternion((0 - b.x), (0 - b.y), (0 - b.z), (0 - b.w));
                Quaternion sneg = slerpQuaternion(a, flipped, 0.5);
                assert(quatAlmost(sneg.magnitude(), 1), std::string("slerp neg d", 11));
            });
        });
    }


    // Generated from eokas module: eokas.utests.time
    bool almostEq64(double a, double b) {
        const double d = (a - b);
        const double x = ((d < 0) ? (0 - d) : d);
        return (x <= 1e-06);
    }

    void runTime() {
        describe(std::string("time", 4), [=]() -> void {
            test(std::string("span constants and factories", 28), [=]() -> void {
                expect((US_COUNT_PER_MS == 1000LL)).toBe(true);
                expect((US_COUNT_PER_SECOND == 1000000LL)).toBe(true);
                expect((US_COUNT_PER_MINUTE == 60000000LL)).toBe(true);
                expect((US_COUNT_PER_HOUR == 3600000000LL)).toBe(true);
                expect((US_COUNT_PER_DAY == 86400000000LL)).toBe(true);
                expect(timeSpanMaxValue().equals(TIME_SPAN_MAX)).toBe(true);
                expect(timeSpanMinValue().equals(TIME_SPAN_MIN)).toBe(true);
                TimeSpan span = timeSpanFromMicroseconds(1000LL);
                expect(span.equals(TimeSpan(1000LL))).toBe(true);
                TimeSpan of = timeSpanOf(1LL, 2LL, 3LL, 4LL, 5LL, 6LL);
                expect((of.usecs == (((((US_COUNT_PER_DAY + (US_COUNT_PER_HOUR * 2LL)) + (US_COUNT_PER_MINUTE * 3LL)) + (US_COUNT_PER_SECOND * 4LL)) + (US_COUNT_PER_MS * 5LL)) + 6LL))).toBe(true);
            });
            test(std::string("span add sub equals compare", 27), [=]() -> void {
                TimeSpan a = timeSpanFromMicroseconds(10LL);
                TimeSpan b = timeSpanFromMicroseconds(3LL);
                expect(a.add(b).equals(timeSpanFromMicroseconds(13LL))).toBe(true);
                expect(a.sub(b).equals(timeSpanFromMicroseconds(7LL))).toBe(true);
                expect(a.equals(a)).toBe(true);
                expect(a.equals(b)).toBe(false);
                expect((a.compare(b) == 1LL)).toBe(true);
                expect((b.compare(a) == (0LL - 1LL))).toBe(true);
                expect((a.compare(a) == 0LL)).toBe(true);
            });
            test(std::string("span parts totals and exact", 27), [=]() -> void {
                TimeSpan span = timeSpanOf(1LL, 2LL, 3LL, 4LL, 5LL, 6LL);
                expect((span.dayPart() == 1LL)).toBe(true);
                expect((span.hourPart() == 2LL)).toBe(true);
                expect((span.minutePart() == 3LL)).toBe(true);
                expect((span.secondPart() == 4LL)).toBe(true);
                expect((span.millisecondPart() == 5LL)).toBe(true);
                expect((span.microsecondPart() == 6LL)).toBe(true);
                expect((timeSpanFromMicroseconds(US_COUNT_PER_DAY).totalDays() == 1LL)).toBe(true);
                expect((timeSpanFromMicroseconds((US_COUNT_PER_DAY + 1LL)).totalDays() == 2LL)).toBe(true);
                expect((timeSpanFromMicroseconds(US_COUNT_PER_HOUR).totalHours() == 1LL)).toBe(true);
                expect((timeSpanFromMicroseconds((US_COUNT_PER_HOUR + 1LL)).totalHours() == 2LL)).toBe(true);
                expect((timeSpanFromMicroseconds(US_COUNT_PER_MINUTE).totalMinutes() == 1LL)).toBe(true);
                expect((timeSpanFromMicroseconds((US_COUNT_PER_MINUTE + 1LL)).totalMinutes() == 2LL)).toBe(true);
                expect((timeSpanFromMicroseconds(US_COUNT_PER_SECOND).totalSeconds() == 1LL)).toBe(true);
                expect((timeSpanFromMicroseconds((US_COUNT_PER_SECOND + 1LL)).totalSeconds() == 2LL)).toBe(true);
                expect((timeSpanFromMicroseconds(US_COUNT_PER_MS).totalMilliseconds() == 1LL)).toBe(true);
                expect((timeSpanFromMicroseconds((US_COUNT_PER_MS + 1LL)).totalMilliseconds() == 2LL)).toBe(true);
                expect(almostEq64(timeSpanFromMicroseconds(US_COUNT_PER_DAY).exactDays(), 1)).toBe(true);
                expect(almostEq64(timeSpanFromMicroseconds(US_COUNT_PER_HOUR).exactHours(), 1)).toBe(true);
                expect(almostEq64(timeSpanFromMicroseconds(US_COUNT_PER_MINUTE).exactMinutes(), 1)).toBe(true);
                expect(almostEq64(timeSpanFromMicroseconds(US_COUNT_PER_SECOND).exactSeconds(), 1)).toBe(true);
                expect(almostEq64(timeSpanFromMicroseconds(US_COUNT_PER_MS).exactMilliseconds(), 1)).toBe(true);
            });
            test(std::string("point epoch civil fields", 24), [=]() -> void {
                TimePoint point = timePointFromTimestamp(0LL);
                expect((point.timestamp() == 0LL)).toBe(true);
                expect((point.year() == 1970LL)).toBe(true);
                expect((point.month() == 1LL)).toBe(true);
                expect((point.date() == 1LL)).toBe(true);
                expect((point.hour() == 0LL)).toBe(true);
                expect((point.minute() == 0LL)).toBe(true);
                expect((point.second() == 0LL)).toBe(true);
                expect((point.dayOfWeek() == 4LL)).toBe(true);
                expect((point.dayOfYear() == 0LL)).toBe(true);
                expect(point.toString()).toBe(std::string("1970-01-01 00:00:00", 19));
                expect(point.equals(timePointFromTimestamp(0LL))).toBe(true);
                expect(point.equals(timePointFromTimestamp(1LL))).toBe(false);
                expect((point.compare(timePointFromTimestamp(1LL)) == (0LL - 1LL))).toBe(true);
                expect((timePointFromTimestamp(1LL).compare(point) == 1LL)).toBe(true);
                expect((point.compare(point) == 0LL)).toBe(true);
            });
            test(std::string("point of leap year and formats", 30), [=]() -> void {
                TimePoint leap1900 = timePointOf(1900LL, 1LL, 1LL, 0LL, 0LL, 0LL);
                expect(leap1900.isLeapYear()).toBe(true);
                TimePoint notLeap = timePointOf(1971LL, 1LL, 1LL, 0LL, 0LL, 0LL);
                expect(notLeap.isLeapYear()).toBe(false);
                TimePoint y2000 = timePointOf(2000LL, 1LL, 1LL, 0LL, 0LL, 0LL);
                expect(y2000.isLeapYear()).toBe(true);
                TimePoint march = timePointOf(1970LL, 3LL, 1LL, 12LL, 30LL, 45LL);
                expect((march.month() == 3LL)).toBe(true);
                expect((march.date() == 1LL)).toBe(true);
                expect((march.hour() == 12LL)).toBe(true);
                expect((march.minute() == 30LL)).toBe(true);
                expect((march.second() == 45LL)).toBe(true);
                TimePoint jan = timePointOf(1970LL, 1LL, 15LL, 7LL, 8LL, 9LL);
                expect(jan.toStringWithFormat(std::string("YYYY", 4))).toBe(std::string("1970", 4));
                expect(jan.toStringWithFormat(std::string("YYY", 3))).toBe(std::string("970", 3));
                expect(jan.toStringWithFormat(std::string("YY", 2))).toBe(std::string("70", 2));
                expect(jan.toStringWithFormat(std::string("Y", 1))).toBe(std::string("1970", 4));
                expect(jan.toStringWithFormat(std::string("MM", 2))).toBe(std::string("01", 2));
                expect(jan.toStringWithFormat(std::string("M", 1))).toBe(std::string("1", 1));
                expect(jan.toStringWithFormat(std::string("DD", 2))).toBe(std::string("15", 2));
                expect(jan.toStringWithFormat(std::string("D", 1))).toBe(std::string("15", 2));
                expect(jan.toStringWithFormat(std::string("hh", 2))).toBe(std::string("07", 2));
                expect(jan.toStringWithFormat(std::string("h", 1))).toBe(std::string("7", 1));
                expect(jan.toStringWithFormat(std::string("mm", 2))).toBe(std::string("08", 2));
                expect(jan.toStringWithFormat(std::string("m", 1))).toBe(std::string("8", 1));
                expect(jan.toStringWithFormat(std::string("ss", 2))).toBe(std::string("09", 2));
                expect(jan.toStringWithFormat(std::string("s", 1))).toBe(std::string("9", 1));
            });
            test(std::string("point add subtract delta now and negative unix", 46), [=]() -> void {
                TimePoint point = timePointFromTimestamp(0LL);
                TimePoint shifted = point.addTimeSpan(timeSpanFromMicroseconds(1500000LL));
                expect((shifted.timestamp() == 2LL)).toBe(true);
                TimePoint back = shifted.subtractTimeSpan(timeSpanFromMicroseconds(1500000LL));
                expect((back.timestamp() == 0LL)).toBe(true);
                TimePoint later = timePointFromTimestamp(10LL);
                expect(later.delta(point).equals(timeSpanFromMicroseconds((US_COUNT_PER_SECOND * 10LL)))).toBe(true);
                TimePoint now = timePointNow();
                expect((now.year() >= 1970LL)).toBe(true);
                TimePoint before = timePointFromTimestamp((0LL - 1LL));
                expect((before.year() == 1969LL)).toBe(true);
                expect((before.month() == 12LL)).toBe(true);
                expect((before.date() == 31LL)).toBe(true);
                expect((before.hour() == 23LL)).toBe(true);
                expect((before.minute() == 59LL)).toBe(true);
                expect((before.second() == 59LL)).toBe(true);
                expect((before.dayOfWeek() >= 0LL)).toBe(true);
                expect((before.dayOfWeek() <= 6LL)).toBe(true);
            });
        });
    }


    // Generated from eokas module: eokas.utests.types
    // schema Ping (契约); value type is std::shared_ptr<Ping>
    struct Ping {
        virtual ~Ping() = default;
        virtual std::int32_t ping() = 0;
    };

    // schema Countable (契约); value type is std::shared_ptr<Countable>
    struct Countable : public Ping {
        virtual ~Countable() = default;
        virtual std::int32_t tally() = 0;
    };

    struct Dot : public Ping {
        std::int32_t n = 0LL;
        Dot() = default;
        Dot(std::int32_t n_) : n(n_) {}
        std::int32_t ping() override {
            return (*this).n;
        }
    };

    struct Dash : public Ping {
        Dash() = default;
        std::int32_t ping() override {
            return 100LL;
        }
    };

    struct CountDot : public Countable {
        std::int32_t n = 0LL;
        CountDot() = default;
        CountDot(std::int32_t n_) : n(n_) {}
        std::int32_t ping() override {
            return (*this).n;
        }
        std::int32_t tally() override {
            return (*this).n;
        }
    };

    template<typename T>
    struct Holder {
        T inner;
        Holder() = default;
        Holder(T inner_) : inner(inner_) {}
    };

    struct Point {
        std::int32_t x = 0LL;
        std::int32_t y = 0LL;
        Point() = default;
        Point(std::int32_t x_, std::int32_t y_) : x(x_), y(y_) {}
        std::int32_t getX() {
            return (*this).x;
        }
        void reset() {
            (*this).x = 0LL;
            (*this).y = 0LL;
        }
    };

    template<typename T>
    struct Cell {
        T v;
        Cell() = default;
        Cell(T v_) : v(v_) {}
        T get() {
            return (*this).v;
        }
    };

    struct Counter {
        std::int32_t n = 0LL;
        Counter() = default;
        Counter(std::int32_t n_) : n(n_) {}
        void bump(std::int32_t k) {
            if ((k <= 0LL))
            {
                return;
            }
            (*this).n = ((*this).n + 1LL);
            (*this).bump((k - 1LL));
        }
    };

    enum class Status {
        Err = 1,
        Ok = 0,
        Pending = 2,
    };

    void runTypes() {
        describe(std::string("types", 5), [=]() -> void {
            test(std::string("struct value, fields, methods and this", 38), [=]() -> void {
                Point point = Point(1LL, 2LL);
                expect(point.x).toBe(1LL);
                expect(point.y).toBe(2LL);
                point.x = 3LL;
                expect(point.getX()).toBe(3LL);
                Point origin = Point(0LL, 0LL);
                expect(origin.x).toBe(0LL);
                expect(origin.y).toBe(0LL);
                Point half = Point(42LL, 0LL);
                expect(half.x).toBe(42LL);
                expect(half.y).toBe(0LL);
                point.reset();
                expect(point.x).toBe(0LL);
                expect(point.y).toBe(0LL);
            });
            test(std::string("enum constants and switch", 25), [=]() -> void {
                Status tag = Status::Ok;
                std::int32_t n = 0LL;
                switch (tag) {
                    case Status::Ok: {
                        n = 1LL;
                        break;
                        break;
                    }
                    case Status::Err: {
                        n = 2LL;
                        break;
                        break;
                    }
                    default: {
                        n = 3LL;
                        break;
                        break;
                    }
                }
                expect(n).toBe(1LL);
                tag = Status::Pending;
                switch (tag) {
                    case Status::Ok: {
                        n = 1LL;
                        break;
                        break;
                    }
                    default: {
                        n = 9LL;
                        break;
                        break;
                    }
                }
                expect(n).toBe(9LL);
            });
            test(std::string("proc function type and function value", 37), [=]() -> void {
                const std::function<bool(std::int32_t)> isEven = [=](std::int32_t x) -> bool {
                    return ((x % 2LL) == 0LL);
                };
                expect(isEven(4LL)).toBe(true);
                expect(isEven(5LL)).toBe(false);
            });
            test(std::string("schema value type and method dispatch", 37), [=]() -> void {
                std::shared_ptr<Ping> p = std::static_pointer_cast<Ping>(std::make_shared<Dot>(Dot(7LL)));
                expect((p)->ping()).toBe(7LL);
                p = std::static_pointer_cast<Ping>(std::make_shared<Dash>(Dash()));
                expect((p)->ping()).toBe(100LL);
            });
            test(std::string("child schema effective method set", 33), [=]() -> void {
                std::shared_ptr<Countable> c = std::static_pointer_cast<Countable>(std::make_shared<CountDot>(CountDot(4LL)));
                expect((c)->ping()).toBe(4LL);
                expect((c)->tally()).toBe(4LL);
                std::shared_ptr<Ping> p = std::static_pointer_cast<Ping>(std::make_shared<CountDot>(CountDot(8LL)));
                expect((p)->ping()).toBe(8LL);
            });
            test(std::string("generic struct and method type params", 37), [=]() -> void {
                Cell<std::int32_t> cell = Cell<std::int32_t>(42LL);
                expect(cell.get()).toBe(42LL);
                expect(cell.v).toBe(42LL);
            });
            test(std::string("generic struct constrained by schema", 36), [=]() -> void {
                Holder<Dot> h = Holder<Dot>(Dot(9LL));
                expect(h.inner.ping()).toBe(9LL);
            });
            test(std::string("instance method self recursion", 30), [=]() -> void {
                Counter c = Counter(0LL);
                c.bump(3LL);
                expect(c.n).toBe(3LL);
            });
        });
    }


    // Generated from eokas module: eokas.utests.variables
    void runVariables() {
        describe(std::string("variables", 9), [=]() -> void {
            test(std::string("var can be reassigned", 21), [=]() -> void {
                std::uint32_t x = 0LL;
                x = 5LL;
                expect((x == 5LL)).toBe(true);
            });
            test(std::string("val is initialized once", 23), [=]() -> void {
                const std::uint32_t y = 7LL;
                expect((y == 7LL)).toBe(true);
            });
            test(std::string("omitted type is inferred from initializer", 41), [=]() -> void {
                bool b = false;
                std::string s = std::string("This is a string", 16);
                std::int32_t n = 12LL;
                expect(b).toBe(false);
                expect(s).toBe(std::string("This is a string", 16));
                expect(n).toBe(12LL);
            });
            test(std::string("assignment requires compatible types", 36), [=]() -> void {
                std::int32_t x = 0LL;
                x = 5LL;
                x = (x + 1LL);
                expect(x).toBe(6LL);
            });
        });
    }


    // Generated from eokas module: eokas.utests.vector
    bool vecAlmost(float a, float b) {
        const float d = (a - b);
        return (abs(d) <= 0.001);
    }

    void runVector() {
        describe(std::string("vector", 6), [=]() -> void {
            test(std::string("vector2 constants", 17), [=]() -> void {
                expect(Vector2(0, 0).equals(VECTOR2_ZERO)).toBe(true);
                expect(Vector2(1, 1).equals(VECTOR2_ONE)).toBe(true);
                expect(Vector2(0, 1).equals(VECTOR2_UP)).toBe(true);
                expect(Vector2(0, (-1)).equals(VECTOR2_DOWN)).toBe(true);
                expect(Vector2(1, 0).equals(VECTOR2_RIGHT)).toBe(true);
                expect(Vector2((-1), 0).equals(VECTOR2_LEFT)).toBe(true);
            });
            test(std::string("vector2 arithmetic and magnitude", 32), [=]() -> void {
                Vector2 a = Vector2(3, 4);
                assert(vecAlmost(a.sqrmagnitude(), 25), std::string("sqr", 3));
                assert(vecAlmost(a.magnitude(), 5), std::string("mag", 3));
                expect(Vector2(1, 2).add(Vector2(3, 4)).equals(Vector2(4, 6))).toBe(true);
                expect(Vector2(4, 6).sub(Vector2(1, 2)).equals(Vector2(3, 4))).toBe(true);
                expect(Vector2(2, 3).mul(Vector2(4, 5)).equals(Vector2(8, 15))).toBe(true);
                expect(Vector2(1, (-2)).neg().equals(Vector2((-1), 2))).toBe(true);
                expect(Vector2(1, 2).scale(3).equals(Vector2(3, 6))).toBe(true);
                expect(a.equals(Vector2(3, 4))).toBe(true);
                expect(a.equals(VECTOR2_ZERO)).toBe(false);
            });
            test(std::string("vector2 normalize zero and nonzero", 34), [=]() -> void {
                Vector2 n = Vector2(3, 4).normalized();
                assert(vecAlmost(n.magnitude(), 1), std::string("normalized", 10));
                Vector2 z = Vector2(0, 0);
                Vector2 zn = z.normalized();
                expect(zn.equals(VECTOR2_ZERO)).toBe(true);
                Vector2 m = Vector2(0, 2);
                m.normalize();
                assert(vecAlmost(m.y, 1), std::string("normalize in place", 18));
                Vector2 zero = Vector2(0, 0);
                zero.normalize();
                expect(zero.equals(VECTOR2_ZERO)).toBe(true);
            });
            test(std::string("vector2 angles and random", 25), [=]() -> void {
                assert(vecAlmost(vector2Dot(VECTOR2_RIGHT, VECTOR2_UP), 0), std::string("dot", 3));
                assert(vecAlmost(vector2CosA(VECTOR2_RIGHT, VECTOR2_RIGHT), 1), std::string("cos", 3));
                assert(vecAlmost(vector2Radians(VECTOR2_RIGHT, VECTOR2_UP), PI_DIV_2), std::string("rad", 3));
                assert(vecAlmost(vector2Angles(VECTOR2_RIGHT, VECTOR2_UP), 90), std::string("ang", 3));
                Vector2 rnd = vector2Random(5);
                assert(vecAlmost(rnd.magnitude(), 5), std::string("random mag", 10));
            });
            test(std::string("vector3 constants and arithmetic", 32), [=]() -> void {
                expect(Vector3(0, 0, 0).equals(VECTOR3_ZERO)).toBe(true);
                expect(Vector3(1, 1, 1).equals(VECTOR3_ONE)).toBe(true);
                expect(Vector3(0, 1, 0).equals(VECTOR3_UP)).toBe(true);
                expect(Vector3(0, (-1), 0).equals(VECTOR3_DOWN)).toBe(true);
                expect(Vector3(1, 0, 0).equals(VECTOR3_RIGHT)).toBe(true);
                expect(Vector3((-1), 0, 0).equals(VECTOR3_LEFT)).toBe(true);
                expect(Vector3(0, 0, 1).equals(VECTOR3_FORWARD)).toBe(true);
                expect(Vector3(0, 0, (-1)).equals(VECTOR3_BACK)).toBe(true);
                expect(vector3Cross(VECTOR3_RIGHT, VECTOR3_UP).equals(VECTOR3_FORWARD)).toBe(true);
                expect(Vector3(1, 2, 3).add(Vector3(4, 5, 6)).equals(Vector3(5, 7, 9))).toBe(true);
                expect(Vector3(5, 7, 9).sub(Vector3(1, 2, 3)).equals(Vector3(4, 5, 6))).toBe(true);
                expect(Vector3(2, 3, 4).mul(Vector3(5, 6, 7)).equals(Vector3(10, 18, 28))).toBe(true);
                expect(Vector3(1, (-2), 3).neg().equals(Vector3((-1), 2, (-3)))).toBe(true);
                expect(Vector3(1, 2, 3).scale(2).equals(Vector3(2, 4, 6))).toBe(true);
                Vector3 v = Vector3(0, 3, 4);
                assert(vecAlmost(v.sqrmagnitude(), 25), std::string("sqr3", 4));
                assert(vecAlmost(v.magnitude(), 5), std::string("mag3", 4));
                assert(vecAlmost(vector3Dot(VECTOR3_RIGHT, VECTOR3_UP), 0), std::string("dot3", 4));
                Vector3 n = v.normalized();
                assert(vecAlmost(n.magnitude(), 1), std::string("n3", 2));
                Vector3 m = Vector3(0, 0, 2);
                m.normalize();
                assert(vecAlmost(m.z, 1), std::string("norm3", 5));
                Vector3 zero = Vector3(0, 0, 0);
                zero.normalize();
                expect(zero.equals(VECTOR3_ZERO)).toBe(true);
                Vector3 zn = Vector3(0, 0, 0).normalized();
                expect(zn.equals(VECTOR3_ZERO)).toBe(true);
            });
            test(std::string("vector3 angles conversions and random", 37), [=]() -> void {
                expect(vector3FromVector2(Vector2(2, 3)).equals(Vector3(2, 3, 1))).toBe(true);
                assert(vecAlmost(vector3CosA(VECTOR3_RIGHT, VECTOR3_RIGHT), 1), std::string("cos3", 4));
                assert(vecAlmost(vector3Radians(VECTOR3_RIGHT, VECTOR3_UP), PI_DIV_2), std::string("rad3", 4));
                assert(vecAlmost(vector3Angles(VECTOR3_RIGHT, VECTOR3_UP), 90), std::string("ang3", 4));
                Vector3 rnd = vector3Random(4);
                assert(vecAlmost(rnd.magnitude(), 4), std::string("rnd3", 4));
            });
            test(std::string("vector4 arithmetic and conversions", 34), [=]() -> void {
                expect(Vector4(0, 0, 0, 0).equals(VECTOR4_ZERO)).toBe(true);
                expect(Vector4(1, 1, 1, 1).equals(VECTOR4_ONE)).toBe(true);
                expect(Vector4(1, 2, 3, 4).add(Vector4(4, 3, 2, 1)).equals(Vector4(5, 5, 5, 5))).toBe(true);
                expect(Vector4(5, 5, 5, 5).sub(Vector4(1, 2, 3, 4)).equals(Vector4(4, 3, 2, 1))).toBe(true);
                expect(Vector4(1, 2, 3, 4).mul(Vector4(2, 3, 4, 5)).equals(Vector4(2, 6, 12, 20))).toBe(true);
                expect(Vector4(1, (-2), 3, (-4)).neg().equals(Vector4((-1), 2, (-3), 4))).toBe(true);
                expect(Vector4(1, 2, 3, 4).scale(2).equals(Vector4(2, 4, 6, 8))).toBe(true);
                Vector4 v = Vector4(0, 0, 3, 4);
                assert(vecAlmost(v.sqrmagnitude(), 25), std::string("sqr4", 4));
                assert(vecAlmost(v.magnitude(), 5), std::string("mag4", 4));
                Vector4 n = v.normalized();
                assert(vecAlmost(n.magnitude(), 1), std::string("n4", 2));
                Vector4 m = Vector4(0, 0, 0, 2);
                m.normalize();
                assert(vecAlmost(m.w, 1), std::string("norm4", 5));
                Vector4 zero = Vector4(0, 0, 0, 0);
                zero.normalize();
                expect(zero.equals(VECTOR4_ZERO)).toBe(true);
                Vector4 zn = Vector4(0, 0, 0, 0).normalized();
                expect(zn.equals(VECTOR4_ZERO)).toBe(true);
                assert(vecAlmost(vector4Dot(Vector4(1, 0, 0, 0), Vector4(0, 1, 0, 0)), 0), std::string("dot4", 4));
                expect(vector4FromVector3(Vector3(1, 2, 3)).equals(Vector4(1, 2, 3, 1))).toBe(true);
            });
            test(std::string("between clamp lerp slerp and bezier", 35), [=]() -> void {
                expect(betweenVector2(Vector2(1, 1), VECTOR2_ZERO, VECTOR2_ONE)).toBe(true);
                expect(betweenVector2(Vector2(2, 0), VECTOR2_ZERO, VECTOR2_ONE)).toBe(false);
                expect(betweenVector3(Vector3(0.5, 0.5, 0.5), VECTOR3_ZERO, VECTOR3_ONE)).toBe(true);
                expect(betweenVector3(Vector3(2, 0, 0), VECTOR3_ZERO, VECTOR3_ONE)).toBe(false);
                expect(clampVector2(Vector2((-1), 2), VECTOR2_ZERO, VECTOR2_ONE).equals(Vector2(0, 1))).toBe(true);
                expect(clampVector3(Vector3((-1), 2, 0.5), VECTOR3_ZERO, VECTOR3_ONE).equals(Vector3(0, 1, 0.5))).toBe(true);
                expect(lerpVector2(VECTOR2_ZERO, Vector2(10, 20), 0.25).equals(Vector2(2.5, 5))).toBe(true);
                expect(lerpVector3(VECTOR3_ZERO, Vector3(10, 20, 40), 0.25).equals(Vector3(2.5, 5, 10))).toBe(true);
                expect(lerpVector2Comp(VECTOR2_ZERO, Vector2(10, 20), Vector2(0.5, 0.25)).equals(Vector2(5, 5))).toBe(true);
                expect(lerpVector3Comp(VECTOR3_ZERO, Vector3(10, 20, 40), Vector3(0.5, 0.25, 0)).equals(Vector3(5, 5, 0))).toBe(true);
                Vector3 s = slerpVector3(VECTOR3_RIGHT, VECTOR3_UP, 0);
                expect(s.equals(VECTOR3_RIGHT)).toBe(true);
                Vector3 s1 = slerpVector3(VECTOR3_RIGHT, VECTOR3_UP, 1);
                expect(s1.equals(VECTOR3_UP)).toBe(true);
                Vector3 smid = slerpVector3(VECTOR3_RIGHT, VECTOR3_UP, 0.5);
                assert(vecAlmost(smid.magnitude(), 1), std::string("slerp mag", 9));
                Vector3 zlerp = slerpVector3(VECTOR3_ZERO, VECTOR3_RIGHT, 0.5);
                expect(zlerp.equals(Vector3(0.5, 0, 0))).toBe(true);
                Vector3 zlerp2 = slerpVector3(VECTOR3_RIGHT, VECTOR3_ZERO, 0.5);
                expect(zlerp2.equals(Vector3(0.5, 0, 0))).toBe(true);
                Vector3 right = VECTOR3_RIGHT;
                Vector3 para = slerpVector3(VECTOR3_RIGHT, right.scale(2), 0.5);
                expect(para.equals(Vector3(1.5, 0, 0))).toBe(true);
                Vector3 b = sampleBezierCurve(VECTOR3_ZERO, VECTOR3_UP, VECTOR3_RIGHT, 0);
                expect(b.equals(VECTOR3_ZERO)).toBe(true);
                Vector3 b1 = sampleBezierCurve(VECTOR3_ZERO, VECTOR3_UP, VECTOR3_RIGHT, 1);
                expect(b1.equals(VECTOR3_RIGHT)).toBe(true);
                Vector3 c = sampleBezierCurveCubic(VECTOR3_ZERO, VECTOR3_UP, VECTOR3_FORWARD, VECTOR3_RIGHT, 0);
                expect(c.equals(VECTOR3_ZERO)).toBe(true);
                Vector3 c1 = sampleBezierCurveCubic(VECTOR3_ZERO, VECTOR3_UP, VECTOR3_FORWARD, VECTOR3_RIGHT, 1);
                expect(c1.equals(VECTOR3_RIGHT)).toBe(true);
            });
        });
    }


    // Generated from eokas module: eokas.utests
    std::int32_t runTests(std::vector<std::string> args) {
        return suite(args, [=]() -> void {
            runLex();
            runLiterals();
            runBuiltins();
            runHeap();
            runTypes();
            runCompat();
            runVariables();
            runFunctions();
            runOperators();
            runControl();
            runModules();
            runMeta();
            runMath();
            runVector();
            runMatrix();
            runQuat();
            runGeometry();
            runTime();
            runColor();
            runJson();
            runIo();
            runOs();
        });
    }

    std::int32_t eokas_entry(const std::vector<std::string>& args) {
        return runTests(args);
        return 0;
    }


} // namespace eokas_rt

int main(int argc, char** argv) {
    std::vector<std::string> args;
    for (int i = 1; i < argc; ++i)
        args.emplace_back(argv[i]);
    return static_cast<int>(eokas_rt::eokas_entry(args));
}

