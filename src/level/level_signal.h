#pragma once

#include <string>
#include <unordered_set>

namespace rgp {
    class SignalBoard {
    public:
        void set(std::string signal) { m_signals.insert(std::move(signal)); }
        [[nodiscard]] auto has(const std::string& signal) const -> bool { return m_signals.contains(signal); }
        void clear() { m_signals.clear(); }

    private:
        std::unordered_set<std::string> m_signals;
    };
}
