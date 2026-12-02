#pragma once
#include <algorithm>
#include <cstdint>
#include <deque>
#include <list>
#include <map>
#include <vector>
#include <string>
#include <stdexcept>

using Page = std::uint64_t;
class Policy {
public:
    virtual ~Policy() = default;
    virtual bool access(Page page) = 0;
};
class FIFO : public Policy {
    std::size_t capacity; std::deque<Page> pages;
public:
    explicit FIFO(std::size_t n) : capacity(n) { if (!n) throw std::invalid_argument("capacity"); }
    bool access(Page p) override {
        if (std::find(pages.begin(), pages.end(), p) != pages.end()) return false;
        if (pages.size() == capacity) pages.pop_front();
        pages.push_back(p); return true;
    }
};
class LRU : public Policy {
    std::size_t capacity; std::list<Page> pages;
public:
    explicit LRU(std::size_t n) : capacity(n) { if (!n) throw std::invalid_argument("capacity"); }
    bool access(Page p) override {
        auto it = std::find(pages.begin(), pages.end(), p);
        bool fault = it == pages.end();
        if (!fault) pages.erase(it); else if (pages.size() == capacity) pages.pop_front();
        pages.push_back(p); return fault;
    }
};
class Clock : public Policy {
    struct Frame { Page page; bool used; };
    std::size_t capacity, hand = 0; std::vector<Frame> frames;
public:
    explicit Clock(std::size_t n) : capacity(n) { if (!n) throw std::invalid_argument("capacity"); }
    bool access(Page p) override {
        for (auto &f : frames) if (f.page == p) { f.used = true; return false; }
        if (frames.size() < capacity) { frames.push_back({p,true}); return true; }
        while (frames[hand].used) { frames[hand].used = false; hand = (hand+1)%capacity; }
        frames[hand] = {p,true}; hand = (hand+1)%capacity; return true;
    }
};
class LFU : public Policy {
    struct Entry { std::uint64_t count, inserted; };
    std::size_t capacity; std::uint64_t tick = 0; std::map<Page,Entry> pages;
public:
    explicit LFU(std::size_t n) : capacity(n) { if (!n) throw std::invalid_argument("capacity"); }
    bool access(Page p) override {
        ++tick; auto it = pages.find(p);
        if (it != pages.end()) { ++it->second.count; return false; }
        if (pages.size() == capacity) {
            auto victim = std::min_element(pages.begin(), pages.end(), [](const std::pair<const Page,Entry>& a, const std::pair<const Page,Entry>& b) {
                return a.second.count != b.second.count ? a.second.count < b.second.count : a.second.inserted < b.second.inserted;
            }); pages.erase(victim);
        }
        pages[p] = {1,tick}; return true;
    }
};
