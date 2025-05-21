/**
 * @file fanet-byte-tracker.h
 * @brief Contains utility classes to track metrics in FANET simulations including bytes sent, PLR, RTT, RSSI, and congestion status.
 */

#ifndef FANET_BYTE_TRACKER_H
#define FANET_BYTE_TRACKER_H

#include <stdint.h>
#include <sstream>
#include <vector>
#include <string>
#include <limits>

namespace ns3
{
    /**
     * @brief Utility class to store number of bytes sent in various units.
     */
    class BytesSent {
    public:
        uint32_t bytes;       ///< Number of bytes
        uint32_t kilobytes;   ///< Number of kilobytes
        uint32_t megabytes;   ///< Number of megabytes
        uint32_t gigabytes;   ///< Number of gigabytes

        /**
         * @brief Constructor of BytesSent.
         */
        BytesSent();

        /**
         * @brief Destructor of BytesSent.
         */
        virtual ~BytesSent();

        /**
         * @brief Add new bytes to the current byte count.
         * @param newBytes Number of bytes to add.
         */
        void AddBytes(uint32_t newBytes);

        /**
         * @brief Get the total bytes sent in human-readable string format.
         * @return A string representing the total bytes sent.
         */
        std::string GetBytesSentStr() const;

        /**
         * @brief Overloaded + operator to add two BytesSent instances.
         * @param other The other BytesSent instance to add.
         * @return A new BytesSent instance with the sum of both.
         */
        BytesSent operator+(const BytesSent& other) const;
    };

    /**
     * @brief Tracks Packet Loss Ratio (PLR) across the network.
     */
    class PLRTracker {
    private:
        std::vector<int> plrBuckets;   ///< Buckets to store PLR distribution.
        uint64_t totalCount;           ///< Total number of samples.
        int bucketCount;               ///< Number of PLR buckets.
        double bucketWidth;            ///< Width of each PLR bucket.

    public:
        PLRTracker();
        virtual ~PLRTracker();

        /**
         * @brief Setup the tracker with specified bucket count.
         * @param numBuckets Number of buckets to divide the PLR range into.
         */
        void Setup(int numBuckets);

        /**
         * @brief Add a PLR sample.
         * @param plr PLR value (0.0 to 1.0).
         */
        void AddPLR(double plr);

        /**
         * @brief Print PLR statistics to console.
         */
        void PrintStats();

        /**
         * @brief Append PLR statistics to a CSV file.
         * @param nClusters Number of clusters.
         * @param clusterNodes String representing number of nodes in each cluster
         * @param filename Name of the output CSV file.
         */
        void AppendStatisticsToCSV(uint32_t nClusters, const std::string& clusterNodes, const std::string& filename);
    };

    /**
     * @brief Tracks Round-Trip Time (RTT) values.
     */
    class RTTTracker {
    private:
        int bucketCount = 10;                         ///< Number of RTT buckets.
        double bucketWidth = 0.3;                     ///< Bucket size in seconds.
        std::vector<int> rttBuckets;                  ///< Buckets to store RTT distribution.
        double totalRtt = 0.0;                        ///< Sum of all RTT samples.
        double minRtt = std::numeric_limits<double>::max(); ///< Minimum RTT.
        double maxRtt = std::numeric_limits<double>::lowest(); ///< Maximum RTT.
        int totalCount = 0;                           ///< Total number of RTT samples.

    public:
        RTTTracker();
        virtual ~RTTTracker();

        /**
         * @brief Setup the tracker with custom bucket parameters.
         * @param numBuckets Number of buckets.
         * @param bucketSize Size of each bucket (in seconds).
         */
        void Setup(int numBuckets, double bucketSize);

        /**
         * @brief Record a new RTT measurement.
         * @param rttSeconds RTT in seconds.
         */
        void RecordRTT(double rttSeconds);

        /**
         * @brief Print RTT statistics.
         */
        void PrintStats();

        /**
         * @brief Append RTT statistics to a CSV file.
         * @param nClusters Number of clusters.
         * @param clusterNodes String representing number of nodes in each cluster
         * @param filename Output CSV filename.
         */
        void AppendStatisticsToCSV(uint32_t nClusters, const std::string& clusterNodes, const std::string& filename);
    };

    /**
     * @brief Tracks Received Signal Strength Indicator (RSSI) values.
     */
    class RSSITracker {
    private:
        int numBuckets = 20;                          ///< Number of buckets.
        static constexpr int MIN_RSSI = -100;         ///< Minimum expected RSSI (dBm).
        static constexpr int MAX_RSSI = 0;            ///< Maximum expected RSSI (dBm).
        int bucketSize = (MAX_RSSI - MIN_RSSI) / numBuckets; ///< Width of each bucket.

        std::vector<int> rssiBuckets;                 ///< Buckets for RSSI distribution.
        int totalCount = 0;                           ///< Total RSSI samples.
        double totalRssi = 0.0;                       ///< Sum of all RSSI values.
        double minRssi = std::numeric_limits<double>::max(); ///< Minimum RSSI value.
        double maxRssi = std::numeric_limits<double>::lowest(); ///< Maximum RSSI value.

    public:
        RSSITracker();
        virtual ~RSSITracker() = default;

        /**
         * @brief Setup the tracker with a number of buckets.
         * @param buckets Number of RSSI buckets.
         */
        void Setup(int buckets);

        /**
         * @brief Record an RSSI value.
         * @param rssiDbm RSSI in dBm.
         */
        void RecordRSSI(double rssiDbm);

        /**
         * @brief Print RSSI statistics.
         */
        void PrintStats();

        /**
         * @brief Append RSSI statistics to CSV.
         * @param nClusters Number of clusters.
         * @param clusterNodes String representing number of nodes in each cluster
         * @param filename Output CSV file name.
         */
        void AppendStatisticsToCSV(uint32_t nClusters, const std::string& clusterNodes, const std::string& filename);
    };

    /**
     * @brief Tracks how often the network is in a congested state.
     */
    class CongestionStatusTracker {
    private:
        uint64_t congestedCount = 0;      ///< Times the network was congested.
        uint64_t notCongestedCount = 0;   ///< Times the network was not congested.
        uint64_t totalCount = 0;          ///< Total number of checks.

    public:
        CongestionStatusTracker() = default;
        virtual ~CongestionStatusTracker() = default;

        /**
         * @brief Record the current congestion status.
         * @param isCongested True if congested, false otherwise.
         */
        void RecordStatus(bool isCongested);

        /**
         * @brief Print congestion statistics.
         */
        void PrintStats();

        /**
         * @brief Append congestion statistics to a CSV file.
         * @param nClusters Number of clusters.
         * @param clusterNodes String representing number of nodes in each cluster
         * @param filename Output CSV filename.
         */
        void AppendStatisticsToCSV(uint32_t nClusters, const std::string& clusterNodes, const std::string& filename);
    };

    /**
     * @brief Tracks the number of bytes sent and received for different types of FANET messages.
     */
    class FANETByteTracker {
    public:
        FANETByteTracker();
        virtual ~FANETByteTracker();

        static BytesSent PLRDataBytes;              ///< Bytes for PLR data messages.
        static BytesSent PLRUpdateReqBytes;         ///< Bytes for PLR update requests.
        static BytesSent PLRUpdateResBytes;         ///< Bytes for PLR update responses.
        static BytesSent PLRQueryReqBytes;          ///< Bytes for PLR query requests.
        static BytesSent PLRQueryResBytes;          ///< Bytes for PLR query responses.

        static BytesSent LatencyUpdateReqBytes;     ///< Bytes for latency update requests.
        static BytesSent LatencyUpdateResBytes;     ///< Bytes for latency update responses.
        static BytesSent LatencyQueryReqBytes;      ///< Bytes for latency query requests.
        static BytesSent LatencyQueryResBytes;      ///< Bytes for latency query responses.

        static BytesSent RSSIQueryReqBytes;         ///< Bytes for RSSI query requests.
        static BytesSent RSSIQueryResBytes;         ///< Bytes for RSSI query responses.

        static BytesSent CongestionQueryReqBytes;   ///< Bytes for congestion query requests.
        static BytesSent CongestionQueryResBytes;   ///< Bytes for congestion query responses.

        static BytesSent NetstatQueryReqBytes;      ///< Bytes for netstat query requests.
        static BytesSent NetstatQueryResBytes;      ///< Bytes for netstat query responses.

        static uint32_t PLRUpdateReqTimeouts;       ///< Timeout count for PLR update requests.
        static uint32_t PLRQueryReqTimeouts;        ///< Timeout count for PLR query requests.

        static uint32_t LatencyUpdateReqTimeouts;   ///< Timeout count for latency update requests.
        static uint32_t LatencyQueryReqTimeouts;    ///< Timeout count for latency query requests.

        static uint32_t RSSIQueryReqTimeouts;       ///< Timeout count for RSSI query requests.

        static uint32_t CongestionQueryReqTimeouts; ///< Timeout count for congestion query requests.

        static uint32_t NetstatQueryReqTimeouts;    ///< Timeout count for netstat query requests.

        /**
         * @brief Get the total number of bytes sent across all message types.
         * @return BytesSent object representing the total.
         */
        static BytesSent GetTotalBytesSent();

        /**
         * @brief Get a string summary of all bytes sent.
         * @return Human-readable byte statistics.
         */
        static std::string GetBytesSentStatistic();

        /**
         * @brief Get the percentage of a category's byte usage relative to total.
         * @param categoryBytes Bytes used by the category.
         * @return Percentage of total bytes.
         */
        static double GetPercentage(const BytesSent& categoryBytes);

        /**
         * @brief Append a summary of all byte statistics to a CSV file.
         * @param nClusters Number of clusters.
         * @param clusterNodes String representing number of nodes in each cluster
         * @param filename Output file name.
         * @param byteUnit Desired byte unit for formatting (e.g., KB, MB).
         */
        static void AppendStatisticToCSV(uint32_t nClusters, const std::string& clusterNodes, const std::string& filename, const std::string& byteUnit);
    };
}

#endif // FANET_BYTE_TRACKER_H
