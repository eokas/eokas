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

// C++ module: eokas.time.native
extern "C" std::int64_t unixNow();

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


    // Generated from eokas module: eokas.time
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


} // namespace eokas_rt

