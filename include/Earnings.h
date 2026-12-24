#pragma once

#include "Stock.h"

namespace fre {

// The event study and model validator share the same earnings parser.
std::vector<Stock> readEarnings(const std::filesystem::path& directory);
Groups groupStocks(std::vector<Stock> stocks, const std::filesystem::path& directory,
                   std::string& firstAnnouncement);
void showSectors(const Groups& groups);

} // namespace fre
