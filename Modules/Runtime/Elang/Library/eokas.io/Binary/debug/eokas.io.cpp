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

// C++ module: eokas.kernel.native
extern "C" std::int64_t unixNow();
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
            return (*this).toStringWithFormat(std::string("YYYY-MM-DD hh:mm:ss"));
        }
        std::string toStringWithFormat(std::string fmt) {
            std::string result = fmt;
            result = eokas_string_replace(result, std::string("YYYY"), eokas_format_i64((*this).year(), 4LL));
            result = eokas_string_replace(result, std::string("YYY"), eokas_format_i64(((*this).year() % 1000LL), 3LL));
            result = eokas_string_replace(result, std::string("YY"), eokas_format_i64(((*this).year() % 100LL), 2LL));
            result = eokas_string_replace(result, std::string("Y"), eokas_format_i64((*this).year(), 0LL));
            result = eokas_string_replace(result, std::string("MM"), eokas_format_i64((*this).month(), 2LL));
            result = eokas_string_replace(result, std::string("M"), eokas_format_i64((*this).month(), 0LL));
            result = eokas_string_replace(result, std::string("DD"), eokas_format_i64((*this).date(), 2LL));
            result = eokas_string_replace(result, std::string("D"), eokas_format_i64((*this).date(), 0LL));
            result = eokas_string_replace(result, std::string("hh"), eokas_format_i64((*this).hour(), 2LL));
            result = eokas_string_replace(result, std::string("h"), eokas_format_i64((*this).hour(), 0LL));
            result = eokas_string_replace(result, std::string("mm"), eokas_format_i64((*this).minute(), 2LL));
            result = eokas_string_replace(result, std::string("m"), eokas_format_i64((*this).minute(), 0LL));
            result = eokas_string_replace(result, std::string("ss"), eokas_format_i64((*this).second(), 2LL));
            result = eokas_string_replace(result, std::string("s"), eokas_format_i64((*this).second(), 0LL));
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
        std::string path = std::string("");
        std::string mode = std::string("");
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
            return eokas_string_starts_with((*this).mode, std::string("r"));
        }
        bool writable() override {
            if (eokas_string_starts_with((*this).mode, std::string("w")))
            {
                return true;
            }
            return eokas_string_starts_with((*this).mode, std::string("a"));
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
        return FileStream(handle, std::string(""), mode, popened);
    }

    FileStream fileOpen(std::string path, std::string mode) {
        const std::int64_t h = ioFileOpen(path.c_str(), mode.c_str());
        return FileStream(h, path, mode, false);
    }

    std::string bytesToString(std::vector<std::uint8_t> bytes) {
        std::string s = std::string("");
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
        FileStream stream = FileStream(0LL, path, std::string("r"), false);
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
        FileStream stream = FileStream(0LL, path, std::string("rb"), false);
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
        FileStream stream = FileStream(0LL, path, std::string("w"), false);
        if ((!stream.open()))
        {
            return false;
        }
        stream.write(stringToBytes(content));
        stream.close();
        return true;
    }

    bool fileWriteData(std::string path, std::vector<std::uint8_t> data, std::int32_t size) {
        FileStream stream = FileStream(0LL, path, std::string("wb"), false);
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
        std::string name = std::string("");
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
            FileInfo info = FileInfo(ioInfoListName(list, i), ioInfoListSize(list, i), (ioInfoListIsFile(list, i) != 0LL), (ioInfoListIsHidden(list, i) != 0LL), ioInfoListAtime(list, i), ioInfoListMtime(list, i), ioInfoListCtime(list, i));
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
            const std::string name = ioNameListAt(list, i);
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
            FileInfo info = FileInfo(ioInfoListName(list, i), ioInfoListSize(list, i), (ioInfoListIsFile(list, i) != 0LL), (ioInfoListIsHidden(list, i) != 0LL), ioInfoListAtime(list, i), ioInfoListMtime(list, i), ioInfoListCtime(list, i));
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
        return ioFileAbsolutePath(path.c_str());
    }

    std::string fileBasePath(std::string path) {
        const std::int32_t index = lastPathSeparator(path);
        if ((index < 0LL))
        {
            return std::string("./");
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
            return std::string("");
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
        return ((path1 + std::string("/")) + path2);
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
        return ioProcessExecutingPath();
    }

    std::string processWorkingPath() {
        return ioProcessWorkingPath();
    }

    std::int32_t processRun(std::string command) {
        if ((static_cast<std::int32_t>(command.size()) == 0LL))
        {
            return (0LL - 1LL);
        }
        return ioProcessRunCommand(command.c_str());
    }

    std::string processQuote(std::string value) {
        std::string escaped = std::string("\"");
        std::int32_t i = 0LL;
        const std::int32_t n = static_cast<std::int32_t>(value.size());
        while ((i < n))
        {
            const std::uint8_t c = eokas_string_at(value, i);
            if ((c == 34LL))
            {
                escaped = (escaped + std::string("\\\""));
            }
            else
            {
                escaped = (escaped + std::string(1, static_cast<char>(c)));
            }
            i = (i + 1LL);
        }
        return (escaped + std::string("\""));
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
            cmd = ((cmd + std::string(" ")) + processQuote(args[i]));
            i = (i + 1LL);
        }
        return ioProcessRunFile(file.c_str(), cmd.c_str());
    }


} // namespace eokas_rt

