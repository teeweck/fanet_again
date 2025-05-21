#include "fanet-byte-tracker.h"
#include <iomanip>
#include "ns3/core-module.h"

namespace ns3
{

    NS_LOG_COMPONENT_DEFINE("FANETByteTracker");

    PLRTracker::PLRTracker()
    {
    }


    PLRTracker::~PLRTracker()
    {
    }

    void PLRTracker::Setup(int numBuckets)
    {
        plrBuckets.assign(numBuckets, 0);
        totalCount = 0;
        bucketCount = numBuckets;
        bucketWidth = 1.0 / numBuckets;
    }

    void PLRTracker::AddPLR(double plr) {
        if (plr < 0.0) return;

        int bucket = static_cast<int>(plr / bucketWidth);
        if (bucket >= bucketCount) bucket = bucketCount - 1;
        plrBuckets[bucket]++;
        totalCount++;
    }

    void PLRTracker::PrintStats() {
        std::cout << std::fixed << std::setprecision(2);
        std::cout << "\nPLR Statistics :\n";
        std::cout << "----------------------------\n";
        std::cout << std::left
                << std::setw(15) << "PLR Range"
                << std::setw(10) << "Count"
                << std::setw(10) << "Percentage" << "\n";

        for (int i = 0; i < bucketCount; ++i) {
            double lower = i * bucketWidth;
            double upper = (i + 1) * bucketWidth;
            int count = plrBuckets[i];
            double percent = (totalCount > 0) ? (100.0 * count / totalCount) : 0.0;

            std::ostringstream range;
            range << std::fixed << std::setprecision(2)
                << lower << "–" << upper;

            std::cout << std::left
                    << std::setw(17) << range.str()
                    << std::setw(10) << count
                    << std::setw(10) << percent << "%\n";
        }
    }


    void PLRTracker::AppendStatisticsToCSV(uint32_t nClusters, const std::string& clusterNodes, const std::string& filename)
    {
        // Check if file exists
        std::ifstream infile(filename);
        bool writeHeader = !infile.good();
        infile.close();

        std::ofstream file(filename, std::ios::app);
        if (!file.is_open()) {
            NS_LOG_UNCOND("Failed to open CSV file: " << filename);
            return;
        }

        if (writeHeader)
        {
            file << "nClusters,clusterNodes,";

        for (int i = 0; i < bucketCount; ++i) {
            double lower = i * bucketWidth;
            double upper = (i + 1) * bucketWidth;
            std::ostringstream range;
            range << std::fixed << std::setprecision(2) << lower << "-" << upper;
            file << range.str() << " Count," << range.str() << " %,";
        }

            file << "totalCount\n";
        }

        file << nClusters << "," << clusterNodes << ",";
        for (int i = 0; i < bucketCount; i++)
        {
            double percent = (totalCount > 0) ? (100.0 * plrBuckets[i] / totalCount) : 0.0;
            file << plrBuckets[i] << "," << percent << ",";
        }

        file << totalCount << "\n";
    }

    RTTTracker::RTTTracker()
    {

    }

    RTTTracker::~RTTTracker()
    {

    }

    void RTTTracker::Setup(int numBuckets, double bucketSize)
    {
        bucketCount = numBuckets;
        bucketWidth = bucketSize;
        rttBuckets.assign(numBuckets, 0);
        totalCount = 0;
    }

    void RTTTracker::RecordRTT(double rttSeconds)
    {
        totalRtt += rttSeconds;
        ++totalCount;

        if (rttSeconds < minRtt) minRtt = rttSeconds;
        if (rttSeconds > maxRtt) maxRtt = rttSeconds;

        int bucketIndex = static_cast<int>(rttSeconds / bucketWidth);
        if (bucketIndex >= bucketCount)
            bucketIndex = bucketCount - 1;
        rttBuckets[bucketIndex]++;
    }

    void RTTTracker::PrintStats() {
        std::cout << std::fixed << std::setprecision(3);
        double avgRtt = (totalCount > 0) ? totalRtt / totalCount : 0.0;

        std::cout << "\nRTT Statistics (in seconds):\n";
        std::cout << "----------------------------\n";
        std::cout << "Count:     " << totalCount << "\n";
        std::cout << "Min RTT:   " << minRtt << " s\n";
        std::cout << "Max RTT:   " << maxRtt << " s\n";
        std::cout << "Avg RTT:   " << avgRtt << " s\n\n";

        std::cout << "RTT Range (s)\tCount\tPercentage\n";
        for (int i = 0; i < bucketCount; ++i) {
            double lower = i * bucketWidth; 
            double upper = (i + 1) * bucketWidth;
            int count = rttBuckets[i];
            double percent = (totalCount > 0) ? (100.0 * count / totalCount) : 0.0;

            std::cout << std::setprecision(3)
                      << lower << "–" << upper << "\t"
                      << count << "\t"
                      << std::setprecision(2) << percent << "%\n";
        }
    }
    
    void RTTTracker::AppendStatisticsToCSV(uint32_t nClusters, const std::string& clusterNodes, const std::string& filename)
    {
        // Check if file exists
        std::ifstream infile(filename);
        bool writeHeader = !infile.good();
        infile.close();

        std::ofstream file(filename, std::ios::app);
        if (!file.is_open()) {
            NS_LOG_ERROR("Failed to open CSV file: " << filename);
            return;
        }

        if (writeHeader)
        {
            file << "nClusters,clusterNodes,";

            for (int i = 0; i < bucketCount; ++i)
            {
                double lower = i * bucketWidth; 
                double upper = (i + 1) * bucketWidth;
                std::ostringstream range;
                range << std::fixed << std::setprecision(2) << lower << "-" << upper;
                file << range.str() << " Count,"
                    << range.str() << " %,";
            }

            file << "totalCount,min,max,avg\n";
        }

        file << nClusters << "," << clusterNodes << ",";
        for (int i = 0; i < bucketCount; i++)
        {
            double percent = (totalCount > 0) ? (100.0 * rttBuckets[i] / totalCount) : 0.0;
            file << rttBuckets[i] << "," << percent << ",";
        }

        double avgRtt = (totalCount > 0) ? totalRtt / totalCount : 0.0;

        file << totalCount << "," << minRtt << "," << maxRtt << "," << avgRtt  << "\n";       
    }

    RSSITracker::RSSITracker() : rssiBuckets(20, 0) { }

    void RSSITracker::Setup(int buckets)
    {
        numBuckets = buckets;
        bucketSize = (MAX_RSSI - MIN_RSSI) / numBuckets;
        rssiBuckets.assign(numBuckets, 0);
        totalCount = 0;
        totalRssi = 0.0;
    }

    void RSSITracker::RecordRSSI(double rssiDbm )
    {
        if (rssiDbm < MIN_RSSI) rssiDbm = MIN_RSSI;
        if (rssiDbm > MAX_RSSI) rssiDbm = MAX_RSSI;

        int bucket = static_cast<int>((rssiDbm - MIN_RSSI) / bucketSize);
        if (bucket < 0) bucket = 0;
        if (bucket >= numBuckets) bucket = numBuckets - 1;

        rssiBuckets[bucket]++;
        totalCount++;
        totalRssi += rssiDbm;

        if (rssiDbm < minRssi) minRssi = rssiDbm;
        if (rssiDbm > maxRssi) maxRssi = rssiDbm;
    }

    void RSSITracker::PrintStats()
    {
        std::cout << std::fixed << std::setprecision(2);
        std::cout << "\nRSSI Statistics (in dBm):\n";
        std::cout << "----------------------------\n";

        if (totalCount > 0) {
            std::cout << "\nAverage RSSI: " << (totalRssi / totalCount) << " dBm\n";
            std::cout << "Min RSSI: " << minRssi << " dBm\n";
            std::cout << "Max RSSI: " << maxRssi << " dBm\n\n";
        }

        std::cout << std::left
                  << std::setw(20) << "RSSI Range (dBm)"
                  << std::setw(10) << "Count"
                  << std::setw(10) << "Percentage" << "\n";

        for (int i = 0; i < numBuckets; ++i) {
            double lower = MIN_RSSI + i * bucketSize;
            double upper = lower + bucketSize;
            int count = rssiBuckets[i];
            double percent = (totalCount > 0) ? (100.0 * count / totalCount) : 0.0;

            std::ostringstream range;
            range << std::fixed << std::setprecision(1) << lower << "–" << upper;

            std::cout << std::left
                      << std::setw(22) << range.str()
                      << std::setw(10) << count
                      << std::setw(10) << std::setprecision(2) << percent << "%\n";
        }
    }

    void RSSITracker::AppendStatisticsToCSV(uint32_t nClusters, const std::string& clusterNodes, const std::string& filename)
    {
        // Check if file exists
        std::ifstream infile(filename);
        bool writeHeader = !infile.good();
        infile.close();

        std::ofstream file(filename, std::ios::app);
        if (!file.is_open()) {
            NS_LOG_ERROR("Failed to open CSV file: " << filename);
            return;
        }

        if (writeHeader)
        {
            file << "nClusters,clusterNodes,";

            for (int i = 0; i < numBuckets; ++i)
            {
                double lower = MIN_RSSI + i * bucketSize;
                double upper = lower + bucketSize;
                std::ostringstream range;
                range << std::fixed << std::setprecision(2) << lower << "-" << upper;
                file << range.str() << " Count,"
                    << range.str() << " %,";
            }

            file << "totalCount,min,max,avg\n";
        }

        file << nClusters << "," << clusterNodes << ",";
        for (int i = 0; i < numBuckets; i++)
        {
            double percent = (totalCount > 0) ? (100.0 * rssiBuckets[i] / totalCount) : 0.0;
            file << rssiBuckets[i] << "," << percent << ",";
        }

        double avgRssi = totalRssi / totalCount;

        file << totalCount << "," << minRssi << "," << maxRssi << "," << avgRssi << "\n";
    }

    void CongestionStatusTracker::RecordStatus(bool isCongested) {
        if (isCongested)
            congestedCount++;
        else
            notCongestedCount++;
        totalCount++;
    }

    void CongestionStatusTracker::PrintStats() {
        std::cout << "\nCongestion Status Statistics :\n";
        std::cout << "----------------------------\n";
        std::cout << std::left << std::setw(15) << "Status"
                  << std::setw(10) << "Count"
                  << std::setw(10) << "Percentage\n";

        double congestedPercent = (totalCount > 0) ? (100.0 * congestedCount / totalCount) : 0.0;
        double notCongestedPercent = (totalCount > 0) ? (100.0 * notCongestedCount / totalCount) : 0.0;

        std::cout << std::left << std::setw(15) << "Congested"
                  << std::setw(10) << congestedCount
                  << std::fixed << std::setprecision(2) << congestedPercent << "%\n";

        std::cout << std::left << std::setw(15) << "Not Congested"
                  << std::setw(10) << notCongestedCount
                  << std::fixed << std::setprecision(2) << notCongestedPercent << "%\n";
    }

    void CongestionStatusTracker::AppendStatisticsToCSV(uint32_t nClusters, const std::string& clusterNodes, const std::string& filename)
    {
        // Check if file exists
        std::ifstream infile(filename);
        bool writeHeader = !infile.good();
        infile.close();

        std::ofstream file(filename, std::ios::app);
        if (!file.is_open()) {
            NS_LOG_ERROR("Failed to open CSV file: " << filename);
            return;
        }

        if (writeHeader)
        {
            file << "nClusters,clusterNodes,congestedCount,congestedCount_%,notCongestedCount,notCongestedCount_%,totalCount\n";
        }

        double congestedPercent = (totalCount > 0) ? (100.0 * congestedCount / totalCount) : 0.0;
        double notCongestedPercent = (totalCount > 0) ? (100.0 * notCongestedCount / totalCount) : 0.0;

        file << nClusters << "," << clusterNodes << "," << congestedCount << "," << congestedPercent << "," << notCongestedCount << "," << notCongestedPercent << "," << totalCount << "\n";
    }
    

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


    BytesSent FANETByteTracker::PLRDataBytes;
    BytesSent FANETByteTracker::PLRUpdateReqBytes;
    BytesSent FANETByteTracker::PLRUpdateResBytes;
    BytesSent FANETByteTracker::PLRQueryReqBytes;
    BytesSent FANETByteTracker::PLRQueryResBytes;

    BytesSent FANETByteTracker::LatencyUpdateReqBytes;
    BytesSent FANETByteTracker::LatencyUpdateResBytes;
    BytesSent FANETByteTracker::LatencyQueryReqBytes;
    BytesSent FANETByteTracker::LatencyQueryResBytes;

    BytesSent FANETByteTracker::RSSIQueryReqBytes;
    BytesSent FANETByteTracker::RSSIQueryResBytes;

    BytesSent FANETByteTracker::CongestionQueryReqBytes;
    BytesSent FANETByteTracker::CongestionQueryResBytes;

    BytesSent FANETByteTracker::NetstatQueryReqBytes;
    BytesSent FANETByteTracker::NetstatQueryResBytes;

    // Timeout counters for each request type
    uint32_t FANETByteTracker::PLRUpdateReqTimeouts = 0;
    uint32_t FANETByteTracker::PLRQueryReqTimeouts = 0;

    uint32_t FANETByteTracker::LatencyUpdateReqTimeouts = 0;
    uint32_t FANETByteTracker::LatencyQueryReqTimeouts = 0;

    uint32_t FANETByteTracker::RSSIQueryReqTimeouts = 0;

    uint32_t FANETByteTracker::CongestionQueryReqTimeouts = 0;

    uint32_t FANETByteTracker::NetstatQueryReqTimeouts = 0;


    FANETByteTracker::FANETByteTracker()
    {

    }

    FANETByteTracker::~FANETByteTracker()
    {

    }

    BytesSent FANETByteTracker::GetTotalBytesSent()
    {
        BytesSent totalBytesSent = PLRDataBytes + PLRQueryReqBytes + PLRQueryResBytes 
                                    + PLRUpdateReqBytes + PLRUpdateResBytes 
                                    + LatencyUpdateReqBytes + LatencyUpdateResBytes
                                    + LatencyQueryReqBytes + LatencyQueryResBytes
                                    + RSSIQueryReqBytes + RSSIQueryResBytes
                                    + CongestionQueryReqBytes + CongestionQueryResBytes
                                    + NetstatQueryReqBytes +NetstatQueryResBytes;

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
        
        oss << "\nBytes Sent Statistics :\n"
            << "-----------------------------------------------------------------------\n";

        // PLR
        oss << formatWithPercentage("PLRData", PLRDataBytes) << "\n"
            << formatWithPercentage("PLRUpdateReq", PLRUpdateReqBytes) << " (Timeouts: " << PLRUpdateReqTimeouts << ")\n"
            << formatWithPercentage("PLRUpdateRes", PLRUpdateResBytes) << "\n"
            << formatWithPercentage("PLRQueryReq", PLRQueryReqBytes) << " (Timeouts: " << PLRQueryReqTimeouts << ")\n"
            << formatWithPercentage("PLRQueryRes", PLRQueryResBytes) << "\n";

        // Latency
        oss << formatWithPercentage("LatencyUpdateReq", LatencyUpdateReqBytes) << " (Timeouts: " << LatencyUpdateReqTimeouts << ")\n"
            << formatWithPercentage("LatencyUpdateRes", LatencyUpdateResBytes) << "\n"
            << formatWithPercentage("LatencyQueryReq", LatencyQueryReqBytes) << " (Timeouts: " << LatencyQueryReqTimeouts << ")\n"
            << formatWithPercentage("LatencyQueryRes", LatencyQueryResBytes) << "\n";

        // RSSI
        oss << formatWithPercentage("RSSIQueryReq", RSSIQueryReqBytes) << " (Timeouts: " << RSSIQueryReqTimeouts << ")\n"
            << formatWithPercentage("RSSIQueryRes", RSSIQueryResBytes) << "\n";

        // Congestion
        oss << formatWithPercentage("CongestionQueryReq", CongestionQueryReqBytes) << " (Timeouts: " << CongestionQueryReqTimeouts << ")\n"
            << formatWithPercentage("CongestionQueryRes", CongestionQueryResBytes) << "\n";

        // Netstat
        oss << formatWithPercentage("NetstatQueryReq", NetstatQueryReqBytes) << " (Timeouts: " << NetstatQueryReqTimeouts << ")\n"
            << formatWithPercentage("NetstatQueryRes", NetstatQueryResBytes) << "\n";

        // Total
        oss << "[Total] " << GetTotalBytesSent().GetBytesSentStr();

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

    void FANETByteTracker::AppendStatisticToCSV(uint32_t nClusters, const std::string& clusterNodes, const std::string& filename, const std::string& byteUnit)
    {
        auto getTotalBytes = [](const BytesSent& b) -> uint64_t {
            return b.gigabytes * 1024ULL * 1024ULL * 1024ULL +
                b.megabytes * 1024ULL * 1024ULL +
                b.kilobytes * 1024ULL +
                b.bytes;
        };

        auto convertBytes = [&](uint64_t bytes) -> double {
            if (byteUnit == "KB")
                return static_cast<double>(bytes) / 1024.0;
            else if (byteUnit == "MB")
                return static_cast<double>(bytes) / (1024.0 * 1024.0);
            else if (byteUnit == "GB")
                return static_cast<double>(bytes) / (1024.0 * 1024.0 * 1024.0);
            else  // Default is bytes
                return static_cast<double>(bytes);
        };

        std::map<std::string, BytesSent> byteMap = {
            {"PLRData", PLRDataBytes},
            {"PLRUpdateReq", PLRUpdateReqBytes},
            {"PLRUpdateRes", PLRUpdateResBytes},
            {"PLRQueryReq", PLRQueryReqBytes},
            {"PLRQueryRes", PLRQueryResBytes},
            {"LatencyUpdateReq", LatencyUpdateReqBytes},
            {"LatencyUpdateRes", LatencyUpdateResBytes},
            {"LatencyQueryReq", LatencyQueryReqBytes},
            {"LatencyQueryRes", LatencyQueryResBytes},
            {"RSSIQueryReq", RSSIQueryReqBytes},
            {"RSSIQueryRes", RSSIQueryResBytes},
            {"CongestionQueryReq", CongestionQueryReqBytes},
            {"CongestionQueryRes", CongestionQueryResBytes},
            {"NetstatQueryReq", NetstatQueryReqBytes},
            {"NetstatQueryRes", NetstatQueryResBytes}
        };

        std::map<std::string, uint32_t> timeoutMap = {
            {"PLRUpdateReq", PLRUpdateReqTimeouts},
            {"PLRQueryReq", PLRQueryReqTimeouts},
            {"LatencyUpdateReq", LatencyUpdateReqTimeouts},
            {"LatencyQueryReq", LatencyQueryReqTimeouts},
            {"RSSIQueryReq", RSSIQueryReqTimeouts},
            {"CongestionQueryReq", CongestionQueryReqTimeouts},
            {"NetstatQueryReq", NetstatQueryReqTimeouts}
        };

        uint64_t totalRawBytes = 0;
        for (const auto& [_, b] : byteMap) {
            totalRawBytes += getTotalBytes(b);
        }

        std::ifstream infile(filename);
        bool writeHeader = !infile.good();
        infile.close();

        std::ofstream file(filename, std::ios::app);
        if (!file.is_open()) {
            NS_LOG_ERROR("Failed to open CSV file: " << filename);
            return;
        }

        if (writeHeader) {
            file << "nClusters,ClusterNodes,";
            for (const auto& [label, _] : byteMap) {
                file << label << "_Bytes(" << byteUnit << ")," << label << "_%";
                if (timeoutMap.find(label) != timeoutMap.end()) {
                    file << "," << label << "_Timeouts";
                }
                file << ",";
            }
            file << "Total_Bytes(" << byteUnit << ")\n";
        }

        file << nClusters << "," << clusterNodes << ",";
        for (const auto& [label, b] : byteMap) {
            uint64_t rawBytes = getTotalBytes(b);
            double convertedBytes = convertBytes(rawBytes);
            double percent = totalRawBytes > 0 ? (100.0 * rawBytes / totalRawBytes) : 0.0;
            file << std::fixed << std::setprecision(2) << convertedBytes << "," << percent;
            if (timeoutMap.find(label) != timeoutMap.end()) {
                file << "," << timeoutMap[label];
            }
            file << ",";
        }

        file << std::fixed << std::setprecision(2) << convertBytes(totalRawBytes) << "\n";
        file.close();
    }

}

