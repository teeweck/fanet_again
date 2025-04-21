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
            static BytesSent PLRBytes;
            static BytesSent LatencyBytes;
            static BytesSent RSSIBytes;
            static BytesSent CongestionBytes;
            static uint32_t timeoutCount;

            static BytesSent GetTotalBytesSent();
            static std::string GetBytesSentStatistic();
            static double GetPercentage(const BytesSent& categoryBytes);
            static void AppendStatisticToCSV(uint32_t nClusters, uint32_t nClusterNodes, const std::string& filename);

    };
}


#endif