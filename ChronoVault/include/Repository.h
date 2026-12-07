#pragma once
// ---------------------------------------------------------------------------
// Repository.h  --  CLASS TEMPLATE (generic programming)
//
// Repository<T> is a small reusable container that stores objects of any type T
// which has an `int id() const` method. ChronoVault uses Repository<Mission> to
// store all missions; the same template could store any other record type.
// The template is written once and the compiler generates the code for each
// type it is used with (compile-time polymorphism).
// ---------------------------------------------------------------------------
#include <algorithm>
#include <functional>
#include <vector>

template <typename T>
class Repository {
private:
    std::vector<T> items_;   // STL vector does the actual storage

public:
    // Add a new item and return a reference to the stored object.
    T& add(const T& item) {
        items_.push_back(item);
        return items_.back();
    }

    // Find an item by id. Returns nullptr when it does not exist.
    T* findById(int id) {
        auto it = std::find_if(items_.begin(), items_.end(),
                               [id](const T& x) { return x.id() == id; });
        return it == items_.end() ? nullptr : &(*it);
    }
    const T* findById(int id) const {
        auto it = std::find_if(items_.begin(), items_.end(),
                               [id](const T& x) { return x.id() == id; });
        return it == items_.end() ? nullptr : &(*it);
    }

    // Return copies of every item for which the predicate is true.
    std::vector<T> filter(const std::function<bool(const T&)>& keep) const {
        std::vector<T> result;
        std::copy_if(items_.begin(), items_.end(), std::back_inserter(result), keep);
        return result;
    }

    // Count the items for which the predicate is true.
    int countIf(const std::function<bool(const T&)>& test) const {
        return static_cast<int>(std::count_if(items_.begin(), items_.end(), test));
    }

    void clear() { items_.clear(); }
    std::size_t size() const { return items_.size(); }
    const std::vector<T>& all() const { return items_; }
};
