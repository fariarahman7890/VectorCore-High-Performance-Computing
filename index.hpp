#pragma once
#include <algorithm>
#include <cmath>
#include <future>
#include <numeric>
#include <queue>
#include <span>
#include <stdexcept>
#include <vector>

namespace vectorcore {
using Row = std::span<const float>;
using Hit = std::pair<double, size_t>;
using Results = std::vector<Hit>;

class Index {
    size_t dim;
    std::vector<float> rows;

    static std::vector<float> unit(Row x) {
        double sum = 0;
        for (double v : x) sum += v*v;
        if (!std::isfinite(sum) || sum == 0)
            throw std::invalid_argument("expected finite nonzero vector");
        std::vector<float> out;
        out.reserve(x.size());
        double scale = 1/std::sqrt(sum);
        for (float v : x) out.push_back(float(v*scale));
        return out;
    }

    Results scan(Row q, size_t k, size_t start, size_t end) const {
        // Negated score makes the least desirable hit the heap root.
        std::priority_queue<Hit> heap;
        for (size_t id = start; id < end; ++id) {
            auto offset = rows.begin() + dim*id;
            double score = std::inner_product(q.begin(), q.end(), offset, 0.0);
            Hit candidate{-score, id};
            if (heap.size() == k && candidate >= heap.top()) continue;
            heap.push(candidate);
            if (heap.size() > k) heap.pop();
        }
        Results hits;
        while (!heap.empty()) {
            hits.push_back(heap.top());
            heap.pop();
        }
        return hits;
    }

public:
    explicit Index(size_t dimensions) : dim(dimensions) {
        if (!dim) throw std::invalid_argument("zero dimensions");
    }
    size_t size() const { return rows.size()/dim; }

    void add(Row x) {
        if (x.size() != dim) throw std::invalid_argument("wrong dimensions");
        auto row = unit(x);
        rows.insert(rows.end(), row.begin(), row.end());
    }

    Results search(Row query, size_t k, size_t threads = 1) const {
        if (query.size() != dim || !threads || threads > 64)
            throw std::invalid_argument("invalid query or worker count");
        auto q = unit(query);
        if (!k || !size()) return {};
        threads = std::min(threads, size());
        std::vector<std::future<Results>> jobs;
        for (size_t i = 1; i < threads; ++i)
            jobs.push_back(std::async(std::launch::async, &Index::scan, this,
                                      Row(q), k, size()*i/threads, size()*(i+1)/threads));
        auto out = scan(q,k,0,size()/threads);
        for (auto& job : jobs) {
            auto more = job.get();
            out.insert(out.end(), more.begin(), more.end());
        }
        std::sort(out.begin(), out.end());
        out.resize(std::min(k, size()));
        for (auto& hit : out) hit.first = -hit.first;
        return out;
    }
};
}
