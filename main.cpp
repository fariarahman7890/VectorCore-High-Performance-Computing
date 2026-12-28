#include "index.hpp"
#include <cassert>
#include <chrono>
#include <iostream>
#include <random>
#include <string>

using namespace vectorcore;
using Vector = std::vector<float>;

void tests() {
    Index tiny(2);
    Vector q{1,0};
    assert(tiny.search(q,2).empty());
    for (Vector v : {q,Vector{2,0},Vector{-1,0},Vector{0,2}}) tiny.add(v);
    assert((tiny.search(q,8,3) == Results{{1,0},{1,1},{0,3},{-1,2}}));
    for (Vector bad : {Vector{0,0},Vector{NAN,1},Vector{1}}) {
        try { tiny.add(bad); assert(false); }
        catch (const std::invalid_argument&) {}
    }
    Index index(3);
    Results reference;
    for (int i=-50; i<=50; ++i) {
        index.add(Vector{float(i),1,2});
        reference.emplace_back(-i/std::sqrt(i*i+5.),i+50);
    }
    std::sort(reference.begin(),reference.end());
    for (auto threads : {1,2,5,8}) {
        auto hits = index.search(Vector{1,0,0},12,threads);
        assert(hits.size()==12);
        for (size_t j=0;j<hits.size();++j) {
            assert(hits[j].second == reference[j].second);
            assert(std::abs(hits[j].first+reference[j].first)<1e-6);
        }
    }
}

int main(int argc, char** argv) {
    if (argc==2 && std::string(argv[1])=="test") { tests(); return 0; }
    std::mt19937 rng(42);
    std::normal_distribution<float> sample;
    auto generate = [&] {
        Vector row(128);
        for (auto& v : row) v = sample(rng);
        return row;
    };
    Index index(128);
    for (int i=0; i<50000; ++i) index.add(generate());
    std::vector<Vector> queries;
    for (int i=0; i<55; ++i) queries.push_back(generate());
    std::cout << "workers,p50_ms,p95_ms,checksum\n";
    for (auto workers : {1,2,4}) {
        std::vector<double> times;
        size_t checksum = 0;
        for (auto& query : queries) {
            using Clock = std::chrono::steady_clock;
            auto start = Clock::now();
            auto hits = index.search(query,10,workers);
            auto elapsed = std::chrono::duration<double,std::milli>(Clock::now()-start);
            times.push_back(elapsed.count());
            for (auto hit : hits) checksum += hit.second;
        }
        times.erase(times.begin(),times.begin()+5);
        std::sort(times.begin(),times.end());
        std::cout << workers << ',' << times[24] << ',' << times[47] << ',' << checksum << '\n';
    }
}
