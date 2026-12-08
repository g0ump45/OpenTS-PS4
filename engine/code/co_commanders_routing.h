// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

namespace co_commanders {

class OrderRouting {
public:
    bool Configure(int first, int second, int local, int house, int limit)
    {
        if (first < 0 || first >= limit || second < 0 || second >= limit || first == second
            || (local != first && local != second) || house < 0 || house >= limit) {
            return false;
        }
        First = first;
        Second = second;
        Local = local;
        House = house;
        return true;
    }

    int Local_Sender(int fallback) const { return Local >= 0 ? Local : fallback; }

    int Command_House(int sender) const
    {
        return House >= 0 && (sender == First || sender == Second) ? House : sender;
    }

private:
    int First = -1;
    int Second = -1;
    int Local = -1;
    int House = -1;
};

} // namespace co_commanders
