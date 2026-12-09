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

    inline std::string eokas_string_from_cstr(const char* p) {
        return p ? std::string(p) : std::string();
    }

    inline std::uint8_t eokas_string_at(const std::string& s, std::int32_t i) {
        if (i < 0 || i >= static_cast<std::int32_t>(s.size()))
            throw std::out_of_range("String.at index out of range");
        return static_cast<std::uint8_t>(static_cast<unsigned char>(s[static_cast<std::size_t>(i)]));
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
                bytes.push_back(eokas_string_at(value, i));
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
                bytes.push_back(eokas_string_at(value, i));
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
            bytes.push_back(eokas_string_at(s, i));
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

    std::uint8_t asciiLower(std::uint8_t c) {
        if (((c >= 65LL) && (c <= 90LL)))
        {
            return (c + 32LL);
        }
        return c;
    }

    bool globMatchAt(std::string name, std::int32_t ni, std::string pat, std::int32_t pi) {
        const std::int32_t nn = static_cast<std::int32_t>(name.size());
        const std::int32_t pn = static_cast<std::int32_t>(pat.size());
        if ((pi >= pn))
        {
            return (ni >= nn);
        }
        const std::uint8_t pc = eokas_string_at(pat, pi);
        if ((pc == 42LL))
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
        const std::uint8_t nc = eokas_string_at(name, ni);
        if ((pc == 63LL))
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
            const std::uint8_t c = eokas_string_at(path, i);
            if (((c == 47LL) || (c == 92LL)))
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
            if ((eokas_string_at(name, i) == 46LL))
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
            if ((eokas_string_at(name, i) == 46LL))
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
        const std::uint8_t end = eokas_string_at(path1, (static_cast<std::int32_t>(path1.size()) - 1LL));
        if (((end == 47LL) || (end == 92LL)))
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
            const std::uint8_t c = eokas_string_at(value, i);
            if ((c == 34LL))
            {
                escaped = (escaped + std::string("\\\"", 2));
            }
            else
            {
                escaped = (escaped + std::string(1, static_cast<char>(c)));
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


} // namespace eokas_rt

