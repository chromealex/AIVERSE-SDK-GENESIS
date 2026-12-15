#pragma once
// Slow GENESIS replies for the Studio panel, built on one background worker.
//
// Studio ops are synchronous: a call that takes seconds (exoplanet levers,
// timeline or spread from catalogue errors; the planet atlas) would freeze the
// window. Such calls are queued here instead: the first call answers
// {"status":"pending"}, the worker builds the reply, and a later call with the
// same key answers {"status":"ready","reply":...} from the cache. Same pattern
// as FormMeshes (FormMesh.h), but the work is any function returning JSON text.
#include "engine/platform/PluginJson.h"
#include <chrono>
#include <condition_variable>
#include <deque>
#include <functional>
#include <list>
#include <map>
#include <mutex>
#include <string>
#include <thread>

namespace aiverse::genesis::studio {

class Jobs {
public:
    using Build = std::function<std::string()>;   // returns the reply JSON or throws
    static constexpr std::size_t cacheSize = 32, queueSize = 6;

    ~Jobs() {
        {
            std::lock_guard<std::mutex> lock(mutex_);
            stop_ = true;
        }
        wake_.notify_all();
        if (worker_.joinable()) worker_.join();
    }

    // Answers pending, ready or failed. Newest jobs run first; the oldest waiting
    // ones drop out when more than queueSize wait (the panel asks again if needed).
    std::string request(const std::string& key, Build build, int waitMs) {
        std::unique_lock<std::mutex> lock(mutex_);
        if (auto hit = lookup(key)) return *hit;
        if (running_ != key && !queued(key)) {
            queue_.push_front({key, std::move(build)});
            while (queue_.size() > queueSize) queue_.pop_back();
            if (!worker_.joinable()) worker_ = std::thread([this] { work(); });
            wake_.notify_all();
        }
        if (waitMs > 0) {
            done_.wait_for(lock, std::chrono::milliseconds(waitMs), [&] { return cache_.count(key) > 0; });
            if (auto hit = lookup(key)) return *hit;
        }
        auto v = plugins::json::Value::object();
        v.set("status", plugins::json::Value::string("pending")).set("key", plugins::json::Value::string(key))
         .set("queued", plugins::json::Value::number((long long)queue_.size()))
         .set("running", plugins::json::Value::boolean_(!running_.empty()));
        return plugins::json::dump(v);
    }

    long long built() {
        std::lock_guard<std::mutex> lock(mutex_);
        return built_;
    }

private:
    struct Job { std::string key; Build build; };

    const std::string* lookup(const std::string& key) {
        auto it = cache_.find(key);
        if (it == cache_.end()) return nullptr;
        order_.splice(order_.begin(), order_, it->second.second);
        return &it->second.first;
    }
    bool queued(const std::string& key) const {
        for (const auto& j : queue_) if (j.key == key) return true;
        return false;
    }

    void work() {
        std::unique_lock<std::mutex> lock(mutex_);
        while (true) {
            wake_.wait(lock, [&] { return stop_ || !queue_.empty(); });
            if (stop_) return;
            Job job = std::move(queue_.front());
            queue_.pop_front();
            running_ = job.key;
            lock.unlock();
            std::string out = run(job);
            lock.lock();
            running_.clear();
            order_.push_front(job.key);
            cache_[job.key] = {std::move(out), order_.begin()};
            ++built_;
            while (cache_.size() > cacheSize) {
                cache_.erase(order_.back());
                order_.pop_back();
            }
            done_.notify_all();
        }
    }

    static std::string run(const Job& job) {
        using plugins::json::Value;
        const auto t0 = std::chrono::steady_clock::now();
        // The reply is spliced in as text: it is already JSON and can be large.
        std::string head;
        try {
            std::string reply = job.build();
            const double ms = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - t0).count();
            auto v = Value::object();
            v.set("status", Value::string("ready")).set("key", Value::string(job.key)).set("ms", Value::number((long long)(ms + 0.5)));
            head = plugins::json::dump(v);
            head.pop_back();  // '}'
            return head + ",\"reply\":" + reply + "}";
        } catch (const std::exception& e) {
            auto v = Value::object();
            v.set("status", Value::string("failed")).set("key", Value::string(job.key)).set("error", Value::string(e.what()));
            return plugins::json::dump(v);
        }
    }

    std::mutex mutex_;
    std::condition_variable wake_, done_;
    std::deque<Job> queue_;
    std::list<std::string> order_;
    std::map<std::string, std::pair<std::string, std::list<std::string>::iterator>> cache_;
    std::string running_;
    std::thread worker_;
    bool stop_ = false;
    long long built_ = 0;
};

}  // namespace aiverse::genesis::studio
