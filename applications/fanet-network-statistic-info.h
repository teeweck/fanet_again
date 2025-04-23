#ifndef FANET_NETWORK_STATISTIC_INFO_H
#define FANET_NETWORK_STATISTIC_INFO_H

#include "ns3/core-module.h"

namespace ns3
{
    typedef struct _CongestionData{
        bool isCongested;
        double lastUpdated;
    } CongestionData;

    typedef struct _RTTData 
    {
        double RTT;
        double lastUpdated;
    } RTTData;

    typedef struct _PLRData {
        double plr;
        double lastUpdated;
    } PLRData;

    typedef struct _RSSIData{
        std::vector<double> rssi;
        double lastUpdated;
    } RSSIData;


    class NetStatInfo
    {
        public:
            void SetRSSI(uint32_t nodeId, const std::map<uint32_t, RSSIData>& rssi);
            void SetPLR(uint32_t nodeId, double plr);
            void SetLatency(uint32_t nodeId, double latency);
            void SetCongestionStatus(uint32_t nodeId, bool isCongested);

            const std::map<uint32_t, double>& GetRSSI(uint32_t nodeId) const;
            double GetPLR(uint32_t nodeId);
            double GetLatency(uint32_t nodeId);
            bool GetCongestionStatus(uint32_t nodeId);
        
        private:
            std::map<uint32_t, std::map<uint32_t, RSSIData>> m_networkRSSI;
            std::map<uint32_t, PLRData> m_networkPLR;
            std::map<uint32_t, RTTData> m_networkLatency;
            std::map<uint32_t, CongestionData> m_networkCongestionStatus;
    };
}

#endif