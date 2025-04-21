#include "fanet-byte-tracker.h"
#include <iomanip>
#include "ns3/core-module.h"

namespace ns3
{

    NS_LOG_COMPONENT_DEFINE("FANETByteTracker");

    BytesSent::BytesSent()
        : bytes(0), kilobytes(0), megabytes(0), gigabytes(0)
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


    BytesSent FANETByteTracker::PLRBytes;
    BytesSent FANETByteTracker::LatencyBytes;
    BytesSent FANETByteTracker::RSSIBytes;
    BytesSent FANETByteTracker::CongestionBytes;
    uint32_t FANETByteTracker::timeoutCount = 0;

    FANETByteTracker::FANETByteTracker()
    {

    }

    FANETByteTracker::~FANETByteTracker()
    {

    }

    BytesSent FANETByteTracker::GetTotalBytesSent()
    {
        BytesSent totalBytesSent = PLRBytes + LatencyBytes + RSSIBytes + CongestionBytes;

        return totalBytesSent;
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
    double FANETByteTracker::GetPercentage(const BytesSent& categoryBytes)
    {
        BytesSent total = GetTotalBytesSent();

        // Convert both to total bytes (as double for precision)
        double categoryTotal = static_cast<double>(categoryBytes.gigabytes) * 1024 * 1024 * 1024 +
                            static_cast<double>(categoryBytes.megabytes) * 1024 * 1024 +
                            static_cast<double>(categoryBytes.kilobytes) * 1024 +
                            static_cast<double>(categoryBytes.bytes);

        double totalBytes = static_cast<double>(total.gigabytes) * 1024 * 1024 * 1024 +
                            static_cast<double>(total.megabytes) * 1024 * 1024 +
                            static_cast<double>(total.kilobytes) * 1024 +
                            static_cast<double>(total.bytes);

        if (totalBytes == 0) return 0.0;

        return (categoryTotal / totalBytes) * 100.0;
    }

    void FANETByteTracker::AppendStatisticToCSV(uint32_t nClusters, uint32_t nClusterNodes, const std::string& filename)
    {
        uint64_t totalPLRBytesSent = PLRBytes.megabytes * 1024 * 1024 + PLRBytes.kilobytes * 1024 + PLRBytes.bytes;
        uint64_t totalLatencyBytesSent = LatencyBytes.megabytes * 1024 * 1024 + LatencyBytes.kilobytes * 1024 + LatencyBytes.bytes;
        uint64_t totalRSSIBytesSent = RSSIBytes.megabytes * 1024 * 1024 + RSSIBytes.kilobytes * 1024 + RSSIBytes.bytes;
        uint64_t totalCongestionBytesSent = CongestionBytes.megabytes * 1024 * 1024 + CongestionBytes.kilobytes * 1024 + CongestionBytes.bytes;

        uint64_t totalBytesSent = totalPLRBytesSent + totalLatencyBytesSent + totalRSSIBytesSent + totalCongestionBytesSent;

        // Check if file exists to decide whether to write headers
        std::ifstream infile(filename);
        bool writeHeader = !infile.good();
        infile.close();

        std::ofstream file(filename, std::ios::app);
        if (!file.is_open()) {
            NS_LOG_ERROR("Failed to open CSV file: " << filename);
            return;
        }

        if (writeHeader) {
            file << "nClusters,nClusterNodes,PLR_Bytes,PLR_%,Latency_Bytes,Latency_%,RSSI_Bytes,RSSI_%,Congestion_Bytes,Congestion_%,Timeout_Count,Total_Bytes\n";
        }


        file << nClusters << ","
            << nClusterNodes << ","
            << totalPLRBytesSent << ","
            << GetPercentage(PLRBytes) << ","
            << totalLatencyBytesSent << ","
            << GetPercentage(LatencyBytes) << ","
            << totalRSSIBytesSent << ","
            << GetPercentage(RSSIBytes) << ","
            << totalCongestionBytesSent << ","
            << GetPercentage(CongestionBytes) << ","
            << timeoutCount << ","
            << totalBytesSent << "\n";


        file.close();
    }

}

