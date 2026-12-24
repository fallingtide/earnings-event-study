#include "Bootstrap.h"
#include "DataUtils.h"

#include <cmath>
#include <iostream>
#include <stdexcept>
#include <string>
#include <vector>

namespace {
using namespace fre;

void check(bool condition, const char* message) {
    if (!condition) throw std::runtime_error(message);
}

void testCalendar() {
    check(earlierDate("2024-03-01", 1) == "2024-02-29", "Leap day was skipped");
    check(!validDate("2026-02-29"), "Invalid date was accepted");

    const std::vector<std::string> days{"2026-07-02", "2026-07-06", "2026-07-07"};
    Stock stock;
    stock.announcement = days.front();
    stock.effectiveTime = "BeforeMarket";
    check(stock.alignDayZero(days) == 0, "Pre-market release moved a session");
    stock.effectiveTime = "AfterMarket";
    check(stock.alignDayZero(days) == 1, "After-close release did not move to the next session");
    stock.announcement = "2026-07-04";
    check(stock.alignDayZero(days) == 1, "Weekend release moved an extra session");
    check(stock.eventDates(days, 1, 1) == days, "Event window lost a price");
}

void testReturns() {
    const std::vector<std::string> days{"2026-07-06", "2026-07-07", "2026-07-08"};
    const PriceHistory prices{{days[0], 100}, {days[1], 110}, {days[2], 99}};
    const PriceHistory iwv{{days[0], 200}, {days[1], 210}, {days[2], 210}};
    Stock stock;
    stock.calculateReturns(days, prices, iwv);
    check(stock.abnormalReturns.size() == 2, "Expected two returns from three closes");
    check(std::abs(stock.abnormalReturns[0] - std::log(1.10 / 1.05)) < 1e-12,
          "IWV return was not subtracted");
    check(std::abs(stock.abnormalReturns[1] - std::log(0.90)) < 1e-12,
          "Wrong second-day return");
    check(std::abs(stock.cumulativeReturns.back() + 0.01) < 1e-12,
          "Wrong cumulative stock return");
    stock.resetWindow();
    try {
        stock.calculateReturns(days, {}, iwv);
    } catch (const PriceError&) {
        check(stock.abnormalReturns.empty(), "Incomplete window retained stale returns");
        return;
    }
    throw std::runtime_error("Missing prices were accepted");
}

void testBootstrap() {
    Groups groups;
    for (int group = Beat; group <= Miss; ++group) {
        for (int i = 0; i < stocksPerSample; ++i) {
            Stock& stock = groups[group][std::to_string(i)];
            const double move = (group + 1) * 0.01;
            stock.abnormalReturns = {move, -move};
        }
    }

    // Every draw within a group has the same path, so the expected statistics are exact.
    const auto results = bootstrap(groups, 1);
    for (int group = Beat; group <= Miss; ++group) {
        const auto& row = results[group];
        check(std::abs(row[AARMean][0] - (group + 1) * 0.01) < 1e-12, "Wrong group mean");
        check(std::abs(row[CAARMean][1]) < 1e-12, "Cumulative returns failed to cancel");
        check(row[CAARStd][0] == 0 && row[AARStd][1] == 0, "Identical paths have dispersion");
    }

    groups[Meet].at("0").abnormalReturns.clear();
    try {
        bootstrap(groups, 1);
    } catch (const std::runtime_error&) {
        return;
    }
    throw std::runtime_error("An incomplete stock counted toward the minimum sample size");
}
} // namespace

int main() {
    try {
        testCalendar();
        testReturns();
        testBootstrap();
        std::cout << "Calendar, return and bootstrap checks passed.\n";
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
