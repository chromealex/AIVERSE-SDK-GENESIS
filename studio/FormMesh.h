#pragma once
// Draft meshes of body plans for the Studio planet panel (genesis_form_mesh).
//
// A plan vector (morphospace/1) is meshed by the C++ SDF mesher at a coarse,
// bounded octree (depth 7, about 2.5-9 s per animal) on one background worker,
// so a Studio call never waits for it: the first call queues the job and answers
// "pending", later calls with the same key answer "ready" with the mesh. Results
// stay in a small LRU cache keyed by (vector, seed, quality): moving a planet
// slider back, or a change that leaves a niche's vector alone, costs nothing.
// That is the incremental part of the panel: only niches whose plan changed are
// meshed again.
#include "MorphLabel.h"
#include "engine/platform/PluginJson.h"
#include <atomic>
#include <chrono>
#include <cmath>
#include <condition_variable>
#include <deque>
#include <list>
#include <map>
#include <mutex>
#include <string>
#include <thread>

namespace aiverse::genesis::studio {
using plugins::json::Value;

struct FormJob {
    std::string key, vector;
    std::uint32_t seed = 7;
    int depth = 7;
};

class FormMeshes {
public:
    static constexpr std::size_t cacheSize = 24, queueSize = 4;

    ~FormMeshes() {
        {
            std::lock_guard<std::mutex> lock(mutex_);
            stop_ = true;
        }
        wake_.notify_all();
        if (worker_.joinable()) worker_.join();
    }

    // Reply for one request; queues the job when it is neither cached nor running.
    // wait > 0 blocks up to that many ms for the result (tests and agents).
    std::string request(const FormJob& job, int waitMs) {
        std::unique_lock<std::mutex> lock(mutex_);
        if (auto hit = lookup(job.key)) return *hit;
        if (running_ != job.key && !queued(job.key)) {
            // Newest first: the designer looks at the latest planet. Old jobs fall off the end.
            queue_.push_front(job);
            while (queue_.size() > queueSize) queue_.pop_back();
            if (!worker_.joinable()) worker_ = std::thread([this] { work(); });
            wake_.notify_all();
        }
        if (waitMs > 0) {
            done_.wait_for(lock, std::chrono::milliseconds(waitMs), [&] { return cache_.count(job.key) > 0; });
            if (auto hit = lookup(job.key)) return *hit;
        }
        auto v = Value::object();
        v.set("status", Value::string("pending")).set("key", Value::string(job.key))
         .set("queued", Value::number((long long)queue_.size())).set("running", Value::boolean_(!running_.empty()));
        return plugins::json::dump(v);
    }

    Value stats() {
        std::lock_guard<std::mutex> lock(mutex_);
        auto v = Value::object();
        v.set("cached", Value::number((long long)cache_.size())).set("queued", Value::number((long long)queue_.size()))
         .set("running", Value::boolean_(!running_.empty())).set("built", Value::number(built_))
         .set("hits", Value::number(hits_));
        return v;
    }

private:
    const std::string* lookup(const std::string& key) {
        auto it = cache_.find(key);
        if (it == cache_.end()) return nullptr;
        order_.splice(order_.begin(), order_, it->second.second);
        ++hits_;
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
            FormJob job = queue_.front();
            queue_.pop_front();
            running_ = job.key;
            lock.unlock();
            std::string reply = build(job);
            lock.lock();
            running_.clear();
            order_.push_front(job.key);
            cache_[job.key] = {std::move(reply), order_.begin()};
            ++built_;
            while (cache_.size() > cacheSize) {
                cache_.erase(order_.back());
                order_.pop_back();
            }
            done_.notify_all();
        }
    }

    static std::string build(const FormJob& job) {
        using namespace morph;
        const auto t0 = std::chrono::steady_clock::now();
        auto out = Value::object();
        out.set("key", Value::string(job.key));
        try {
            const Plan plan = buildPlan(parseTraits(job.vector), job.seed);
            Body body(plan, {});
            MeshOptions options;
            options.resolution = 1.5;
            options.maxDepth = job.depth;
            Mesher mesher(body, options);
            const Mesh mesh = mesher.run();
            if (mesh.faces.empty()) throw std::runtime_error("this plan has no solid body for the mesher (plants are drawn as plans)");
            // Quantised positions keep the reply small; parts colour the faces.
            constexpr double scale = 10000;
            auto positions = Value::array();
            for (const auto& p : mesh.positions)
                for (double c : p) positions.push(Value::number((long long)std::llround(c * scale)));
            auto faces = Value::array();
            auto owners = Value::array();
            for (const auto& f : mesh.faces) {
                for (int i : f) faces.push(Value::number((long long)i));
                Vec3 c{};
                for (int i : f) c = add(c, mesh.positions[i], 1. / 3);
                int best = 0;
                double bestD = INFINITY;
                for (int part = 0; part < (int)plan.parts.size(); ++part) {
                    const double d = body.partDistance(part, c);
                    if (d < bestD) { bestD = d; best = part; }
                }
                owners.push(Value::number((long long)best));
            }
            auto parts = Value::array();
            for (const auto& part : plan.parts) {
                auto p = Value::object();
                auto rgb = Value::array();
                for (int k = 0; k < 3; ++k) rgb.push(Value::number((long long)std::llround(part.color[k] * 1000)));
                p.set("id", Value::string(part.id)).set("role", Value::string(part.role)).set("colorPermille", std::move(rgb));
                parts.push(std::move(p));
            }
            const double ms = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - t0).count();
            out.set("status", Value::string("ready")).set("ms", Value::number((long long)std::llround(ms)))
               .set("scale", Value::number((long long)scale)).set("vertices", Value::number((long long)mesh.positions.size()))
               .set("triangles", Value::number((long long)mesh.faces.size()))
               .set("positions", std::move(positions)).set("faces", std::move(faces))
               .set("faceParts", std::move(owners)).set("parts", std::move(parts));
        } catch (const std::exception& e) {
            out.set("status", Value::string("failed")).set("error", Value::string(e.what()));
        }
        return plugins::json::dump(out);
    }

    std::mutex mutex_;
    std::condition_variable wake_, done_;
    std::deque<FormJob> queue_;
    std::string running_;
    std::list<std::string> order_;  // most recent first
    std::map<std::string, std::pair<std::string, std::list<std::string>::iterator>> cache_;
    std::thread worker_;
    bool stop_ = false;
    long long built_ = 0, hits_ = 0;
};

}  // namespace aiverse::genesis::studio
