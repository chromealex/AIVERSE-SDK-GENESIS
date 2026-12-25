#pragma once
// Work that is done a piece at a time, so that the page answers between the pieces: a function that says `co_yield 0` wherever it may rest and
// ends with `co_return` whether it went well. Nothing runs before the first more().
#include <coroutine>
#include <exception>
#include <utility>

namespace genesis::world {

class Steps {
public:
    struct promise_type {
        bool good=false;
        Steps get_return_object() { return Steps(std::coroutine_handle<promise_type>::from_promise(*this)); }
        std::suspend_always initial_suspend() noexcept { return {}; }
        std::suspend_always final_suspend() noexcept { return {}; }
        std::suspend_always yield_value(int) noexcept { return {}; }
        void return_value(bool g) { good=g; }
        void unhandled_exception() { std::terminate(); }
    };
    Steps()=default;
    Steps(Steps&& o) noexcept : work_(std::exchange(o.work_,{})) {}
    Steps& operator=(Steps&& o) noexcept { std::swap(work_,o.work_); return *this; }
    ~Steps() { if (work_) work_.destroy(); }
    /// Goes on to the next rest; true while something is left.
    bool more() { if (!work_ || work_.done()) return false; work_.resume(); return !work_.done(); }
    bool done() const { return !work_ || work_.done(); }
    bool good() const { return work_ && work_.done() && work_.promise().good; }

private:
    explicit Steps(std::coroutine_handle<promise_type> h) : work_(h) {}
    std::coroutine_handle<promise_type> work_;
};

} // namespace genesis::world
