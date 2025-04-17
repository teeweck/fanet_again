#include "fanet-byte-tracker.h"
#include <iomanip>


BytesSent::BytesSent()
{

}

BytesSent::~BytesSent()
{

}

void BytesSent::AddBytes(uint32_t newBytes)
{
    bytes += newBytes;

    // Handle overflow from bytes to kilobytes
    if (bytes >= 1024) {
        kilobytes += bytes / 1024;
        bytes = bytes % 1024; // Remainder stays in bytes
    }

    // Handle overflow from kilobytes to megabytes
    if (kilobytes >= 1024) {
        megabytes += kilobytes / 1024;
        kilobytes = kilobytes % 1024; // Remainder stays in kilobytes
    }

    // Handle overflow from megabytes to gigabytes
    if (megabytes >= 1024) {
        gigabytes += megabytes / 1024;
        megabytes = megabytes % 1024; // Remainder stays in megabytes
    }
}

BytesSent BytesSent::operator+(const BytesSent& other) const {
    BytesSent result;
    result.AddBytes(this->bytes);
    result.AddBytes(this->kilobytes * 1024);
    result.AddBytes(this->megabytes * 1024 * 1024);
    result.AddBytes(this->gigabytes * uint64_t(1024) * 1024 * 1024); // prevent overflow

    result.AddBytes(other.bytes);
    result.AddBytes(other.kilobytes * 1024);
    result.AddBytes(other.megabytes * 1024 * 1024);
    result.AddBytes(other.gigabytes * uint64_t(1024) * 1024 * 1024); // prevent overflow

    return result;
}

std::string BytesSent::GetBytesSentStr() const
{
    std::ostringstream oss;
    oss << "Gigabytes: " << gigabytes
        << ", Megabytes: " << megabytes
        << ", Kilobytes: " << kilobytes
        << ", Bytes: " << bytes;
    return oss.str();
}


BytesSent FANETByteTracker::GetTotalBytesSent()
{
    BytesSent totalBytesSent = PLRBytes + LatencyBytes + RSSIBytes + CongestionBytes;

    return totalBytesSent;
}

std::string FANETByteTracker::GetBytesSentStatistic()
{
    std::ostringstream oss;
    oss << "[PLR] " << PLRBytes.GetBytesSentStr() << "\n"
        << "[Latency] " << LatencyBytes.GetBytesSentStr() << "\n"
        << "[RSSI] " << RSSIBytes.GetBytesSentStr() << "\n"
        << "[Congestion] " << CongestionBytes.GetBytesSentStr() << "\n"
        << "[Total] " << GetTotalBytesSent().GetBytesSentStr();
    return oss.str();
}

std::string FANETByteTracker::GetBytesSentStatistic()
{
    std::ostringstream oss;

    auto formatWithPercentage = [&](const std::string& label, const BytesSent& b) -> std::string {
        double percentage = GetPercentage(b);
        std::ostringstream line;
        line << "[" << label << "] "
             << b.GetBytesSentStr()
             << " (" << std::fixed << std::setprecision(2) << percentage << "%)";
        return line.str();
    };

    oss << formatWithPercentage("PLR", PLRBytes) << "\n"
        << formatWithPercentage("Latency", LatencyBytes) << "\n"
        << formatWithPercentage("RSSI", RSSIBytes) << "\n"
        << formatWithPercentage("Congestion", CongestionBytes) << "\n"
        << "[Total] " << GetTotalBytesSent().GetBytesSentStr();

    return oss.str();
}
