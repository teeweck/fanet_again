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

            static uint32_t timeoutCount;

            static BytesSent GetTotalBytesSent();
            static std::string GetBytesSentStatistic();
            static double GetPercentage(const BytesSent& categoryBytes);
            static void AppendStatisticToCSV(uint32_t nClusters, uint32_t nClusterNodes, const std::string& filename);

    };
}


#endif