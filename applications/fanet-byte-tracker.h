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
            void RecordRTT(double rttSeconds);
            void PrintStats();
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
            static void AppendStatisticToCSV(uint32_t nClusters, uint32_t nClusterNodes, const std::string& filename);

    };
}


#endif