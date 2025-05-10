#ifndef FANET_BYTE_TRACKER_H
#define FANET_BYTE_TRACKER_H

#include <stdint.h>
#include <sstream>

namespace ns3
{
    class BytesSent {
        public:
            uint32_t bytes;
            uint32_t kilobytes;
            uint32_t megabytes;
            uint32_t gigabytes;

            BytesSent();
            ~BytesSent();

            void AddBytes(uint32_t newBytes);
            std::string GetBytesSentStr() const;
            BytesSent operator+(const BytesSent& other) const;
    };

    class PLRTracker {
        private:
            std::vector<int> plrBuckets;
            uint64_t totalCount;
        
        public:
            PLRTracker();
            virtual ~PLRTracker();

            void AddPLR(double plr);
            void PrintStats();
            const std::vector<int>& GetBuckets() const;
            int GetTotalCount();
            void AppendStatisticsToCSV(uint32_t nClusters, const std::string& clusterNodes, const std::string& filename);
    };

    class RTTTracker {
        private:
            static const int NUM_BUCKETS = 10;
            static constexpr double BUCKET_SIZE = 0.3; // 10 ms = 0.01 sec
            int rttBuckets[NUM_BUCKETS] = {0};
            double totalRtt = 0.0;
            double minRtt = std::numeric_limits<double>::max();
            double maxRtt = std::numeric_limits<double>::lowest();
            int totalCount = 0;
        public:
            RTTTracker();
            virtual ~RTTTracker();
            void RecordRTT(double rttSeconds);
            void PrintStats();
            void AppendStatisticsToCSV(uint32_t nClusters, const std::string& clusterNodes, const std::string& filename);
    };

    class RSSITracker {
        private:
            static const int NUM_BUCKETS = 10;
            static constexpr int MIN_RSSI = -100;
            static constexpr int MAX_RSSI = 0;
            static constexpr int BUCKET_SIZE = (MAX_RSSI - MIN_RSSI) / NUM_BUCKETS;

            int rssiBuckets[NUM_BUCKETS] = {0};
            int totalCount = 0;
            double totalRssi = 0.0;
            double minRssi = std::numeric_limits<double>::max();
            double maxRssi = std::numeric_limits<double>::lowest();
        
        public:
            RSSITracker() = default;
            virtual ~RSSITracker() = default;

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