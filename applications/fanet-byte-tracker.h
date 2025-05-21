#ifndef FANET_BYTE_TRACKER_H
#define FANET_BYTE_TRACKER_H

#include <stdint.h>
#include <sstream>

namespace ns3
{
    /// @brief Utility class to store number of bytes
    class BytesSent {
        public:
            /// @brief Number of bytes
            uint32_t bytes;
            /// @brief Number of kilobytes
            uint32_t kilobytes;
            /// @brief Number of megabytes
            uint32_t megabytes;
            /// @brief Number of gigabytes
            uint32_t gigabytes;

            /// @brief Constructor of BytesSent
            BytesSent();
            /// @brief Destructor of BytesSent
            virtual ~BytesSent();

            /// @brief Method to add new number of bytes to the existing number of bytes
            /// @param newBytes Bytes to add to current number of bytes
            void AddBytes(uint32_t newBytes);
            
            /// @brief Method to obtain the number of bytes in string format
            /// @return Number of bytes in string format
            std::string GetBytesSentStr() const;

            /// @brief Overloading of the + operator to enable to addition of 2 BytesSent class
            /// @param other The other BytesSent class to add
            /// @return Result of addition between 2 BytesSent
            BytesSent operator+(const BytesSent& other) const;
    };

    /// @brief Class to help track the PLR across the network for the entire duration of the simulation
    class PLRTracker {
        private:
            std::vector<int> plrBuckets;
            uint64_t totalCount;
            int bucketCount;
            double bucketWidth;

        public:
            PLRTracker();
            virtual ~PLRTracker();
            void Setup(int numBuckets);

            void AddPLR(double plr);
            void PrintStats();
            void AppendStatisticsToCSV(uint32_t nClusters, const std::string& clusterNodes, const std::string& filename);
    };


    class RTTTracker {
        private:
            int bucketCount = 10;
            double bucketWidth = 0.3; // 10 ms = 0.01 sec
            std::vector<int> rttBuckets;
            double totalRtt = 0.0;
            double minRtt = std::numeric_limits<double>::max();
            double maxRtt = std::numeric_limits<double>::lowest();
            int totalCount = 0;
        public:
            RTTTracker();
            virtual ~RTTTracker();
            void Setup(int numBuckets, double bucketSize);
            void RecordRTT(double rttSeconds);
            void PrintStats();
            void AppendStatisticsToCSV(uint32_t nClusters, const std::string& clusterNodes, const std::string& filename);
    };

    class RSSITracker {
        private:
            int numBuckets = 20;
            static constexpr int MIN_RSSI = -100;
            static constexpr int MAX_RSSI = 0;
            int bucketSize = (MAX_RSSI - MIN_RSSI) / numBuckets;

            std::vector<int> rssiBuckets;
            int totalCount = 0;
            double totalRssi = 0.0;
            double minRssi = std::numeric_limits<double>::max();
            double maxRssi = std::numeric_limits<double>::lowest();

            
        
        public:
            RSSITracker();
            virtual ~RSSITracker() = default;
            void Setup(int buckets);
            void RecordRSSI(double rssiDbm);
            void PrintStats();
            void AppendStatisticsToCSV(uint32_t nClusters, const std::string& clusterNodes, const std::string& filename);
    };

    class CongestionStatusTracker {
        private:
            uint64_t congestedCount = 0;
            uint64_t notCongestedCount = 0;
            uint64_t totalCount = 0;
        
        public:
            CongestionStatusTracker() = default;
            virtual ~CongestionStatusTracker() = default;
            void RecordStatus(bool isCongested);
            void PrintStats();
            void AppendStatisticsToCSV(uint32_t nClusters, const std::string& clusterNodes, const std::string& filename);
    };

    class FANETByteTracker
    {
        public:

            FANETByteTracker();
            virtual ~FANETByteTracker();
            
            static BytesSent PLRDataBytes;
            static BytesSent PLRUpdateReqBytes;
            static BytesSent PLRUpdateResBytes;
            static BytesSent PLRQueryReqBytes;
            static BytesSent PLRQueryResBytes;

            static BytesSent LatencyUpdateReqBytes;
            static BytesSent LatencyUpdateResBytes;
            static BytesSent LatencyQueryReqBytes;
            static BytesSent LatencyQueryResBytes;

            static BytesSent RSSIQueryReqBytes;
            static BytesSent RSSIQueryResBytes;

            static BytesSent CongestionQueryReqBytes;
            static BytesSent CongestionQueryResBytes;

            static BytesSent NetstatQueryReqBytes;
            static BytesSent NetstatQueryResBytes;

            // Timeout counters for each request type
            static uint32_t PLRUpdateReqTimeouts;
            static uint32_t PLRQueryReqTimeouts;

            static uint32_t LatencyUpdateReqTimeouts;
            static uint32_t LatencyQueryReqTimeouts;

            static uint32_t RSSIQueryReqTimeouts;

            static uint32_t CongestionQueryReqTimeouts;

            static uint32_t NetstatQueryReqTimeouts;


            static BytesSent GetTotalBytesSent();
            static std::string GetBytesSentStatistic();
            static double GetPercentage(const BytesSent& categoryBytes);
            static void AppendStatisticToCSV(uint32_t nClusters, const std::string& clusterNodes, const std::string& filename, const std::string& byteUnit);

    };
}


#endif