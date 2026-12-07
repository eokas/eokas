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

namespace eokas_rt {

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

    inline std::uint8_t eokas_string_at(const std::string& s, std::int32_t i) {
        if (i < 0 || i >= static_cast<std::int32_t>(s.size()))
            return 0;
        return static_cast<std::uint8_t>(static_cast<unsigned char>(s[static_cast<std::size_t>(i)]));
    }

    inline std::string eokas_string_slice(const std::string& s, std::int32_t start, std::int32_t n) {
        if (start < 0) start = 0;
        if (n < 0) n = 0;
        if (start >= static_cast<std::int32_t>(s.size()))
            return std::string();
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


} // namespace eokas_rt
