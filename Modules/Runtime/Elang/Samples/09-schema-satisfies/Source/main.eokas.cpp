// Target standard: C++20 (sema-driven backend)
#include <cstdint>
#include <string>
#include <vector>
#include <functional>
#include <utility>
#include <memory>
#include <iostream>

namespace eokas_rt {

    // Generated from eokas module: app.main
    // schema Number (契约); value type is std::shared_ptr<Number>
    struct Number {
        virtual ~Number() = default;
        virtual std::shared_ptr<Number> add(std::shared_ptr<Number> a0) = 0;
    };

    // schema Countable (契约); value type is std::shared_ptr<Countable>
    struct Countable : public Number {
        virtual ~Countable() = default;
        virtual std::int32_t count() = 0;
    };

    struct Vec2 : public Number {
        float x = 0;
        float y = 0;
        Vec2() = default;
        Vec2(float x_, float y_) : x(x_), y(y_) {}
        std::shared_ptr<Number> add(std::shared_ptr<Number> rhs) override {
            return std::static_pointer_cast<Number>(std::make_shared<Vec2>(Vec2((*this).x, (*this).y)));
        }
    };

    template<typename T>
    struct Holder {
        T inner;
        std::shared_ptr<Number> tagged;
        Holder() = default;
        Holder(T inner_, std::shared_ptr<Number> tagged_) : inner(inner_), tagged(tagged_) {}
    };

    std::int32_t main(std::vector<std::string> args) {
        std::shared_ptr<Number> n = std::static_pointer_cast<Number>(std::make_shared<Vec2>(Vec2(1, 2)));
        n = std::static_pointer_cast<Number>(std::make_shared<Vec2>(Vec2(0, 0)));
        std::shared_ptr<Number> other = std::static_pointer_cast<Number>(std::make_shared<Vec2>(Vec2(3, 4)));
        n = (n)->add(other);
        Holder<Vec2> h = Holder<Vec2>(Vec2(1, 2), std::static_pointer_cast<Number>(std::make_shared<Vec2>(Vec2(3, 4))));
        n = std::static_pointer_cast<Number>(std::make_shared<Vec2>(h.inner));
        n = h.tagged;
        return 0LL;
    }


} // namespace eokas_rt

