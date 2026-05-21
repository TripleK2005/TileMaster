#include "QueueBar.h"
#include <unordered_map>
#include <algorithm>

void QueueBar::push(const Tile &t)
{
    if (items_.size() < static_cast<size_t>(capacity_))
    {
        items_.push_back(t);
        checkAndClearMatches();
    }
}

bool QueueBar::full() const { return items_.size() >= static_cast<size_t>(capacity_); }
void QueueBar::clear() { items_.clear(); }

void QueueBar::checkAndClearMatches()
{
    // Count occurrences by tile id
    std::unordered_map<uint16_t, int> counts;
    for (const auto &t : items_)
        counts[t.id]++;

    // Compute removals: floor(count/3) * 3 for each id
    std::unordered_map<uint16_t, int> toRemove;
    for (const auto &p : counts)
    {
        int k = (p.second / 3) * 3;
        if (k >= 3)
            toRemove[p.first] = k;
    }

    if (toRemove.empty())
        return;

    // Build filtered queue, removing exactly requested counts per id (left-to-right)
    std::vector<Tile> result;
    result.reserve(items_.size());
    for (const auto &t : items_)
    {
        auto it = toRemove.find(t.id);
        if (it != toRemove.end() && it->second > 0)
        {
            it->second -= 1; // consume one removal
            // skip push (removed)
        }
        else
        {
            result.push_back(t);
        }
    }
    items_.swap(result);
}
