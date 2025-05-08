#ifndef FANET_NETWORK_STATISTIC_INFO_H
#define FANET_NETWORK_STATISTIC_INFO_H

#include "ns3/core-module.h"
#include "ns3/node.h"
#include "ns3/json.hpp"

namespace ns3
{
    using json = nlohmann::json;

    typedef struct _CongestionData{
        bool isCongested = false;
        double lastUpdated = 0.0;
    } CongestionData;

    typedef struct _RTTData 
    {
        double RTT = 9999;
        double lastUpdated = 0.0;
    } RTTData;

    typedef struct _PLRData {
        double plr = 100;
        double lastUpdated = 0.0;
    } PLRData;

    typedef struct _RSSIData{
        double rssi = -9999;
        double lastUpdated = 0;
    } RSSIData;

    void to_json(nlohmann::json& j, const ns3::RSSIData& d);
    void to_json(nlohmann::json& j, const ns3::PLRData& d);
    void to_json(nlohmann::json& j, const ns3::RTTData& d);
    void to_json(nlohmann::json& j, const ns3::CongestionData& d);

    void to_json(nlohmann::json& j, const std::map<uint32_t, ns3::RSSIData>& m);
    void to_json(nlohmann::json& j, const std::map<uint32_t, ns3::PLRData>& m);
    void to_json(nlohmann::json& j, const std::map<uint32_t, ns3::RTTData>& m);
    void to_json(nlohmann::json& j, const std::map<uint32_t, ns3::CongestionData>& m);

    void from_json(const json& j, _RSSIData& d);
    void from_json(const json& j, _PLRData& d);
    void from_json(const json& j, _RTTData& d);
    void from_json(const json& j, CongestionData& d);

    void from_json(const json& j, std::map<uint32_t, RSSIData>& m);
    void from_json(const json& j, std::map<uint32_t, PLRData>& m);
    void from_json(const json& j, std::map<uint32_t, RTTData>& m);
    void from_json(const json& j, std::map<uint32_t, CongestionData>& m);

    class NetworkStatisticInfo : public Object
    {
        public:

            NetworkStatisticInfo();
            virtual ~NetworkStatisticInfo();

            static TypeId GetTypeId();

            void StoreRSSI(uint32_t nodeId, double rssi, double time);
            void StoreTxPLR(uint32_t nodeId, double plr, double time);
            void StoreRxPLR(uint32_t nodeId, double latency, double time);
            void StoreLatency(uint32_t nodeId, double latency, double time);
            void StoreCongestionStatus(bool isCongested, double time);

            void StoreNetworkRSSI(uint32_t nodeId, std::map<uint32_t, RSSIData> nodeRSSI);
            void StoreNetworkTxPLR(uint32_t nodeId, std::map<uint32_t, PLRData> nodeTxPLR);
            void StoreNetworkRxPLR(uint32_t nodeId, std::map<uint32_t, PLRData> nodeRxPLR);
            void StoreNetworkLatency(uint32_t nodeId, std::map<uint32_t, RTTData> nodeLatency);
            void StoreNetworkCongestionStatus(uint32_t nodeId, CongestionData nodeCongestionStatus);
            
            RSSIData GetRSSI(uint32_t nodeId);
            PLRData GetTxPLR(uint32_t nodeId);
            PLRData GetRxPLR(uint32_t nodeId);
            RTTData GetLatency(uint32_t nodeId);
            CongestionData GetCongestionSatus();

            const std::map<uint32_t, RSSIData>& GetRSSI() const;
            const std::map<uint32_t, PLRData>& GetRxPLR() const;
            const std::map<uint32_t, PLRData>& GetTxPLR() const;
            const std::map<uint32_t, RTTData>& GetLatency() const;

            const std::map<uint32_t, RSSIData>& GetNetworkRSSI(uint32_t nodeId) const;
            const std::map<uint32_t, PLRData>& GetNetworkRxPLR(uint32_t nodeId) const;
            const std::map<uint32_t, PLRData>& GetNetworkTxPLR(uint32_t nodeId) const;
            const std::map<uint32_t, RTTData>& GetNetworkLatency(uint32_t nodeId) const;
            CongestionData GetNetworkCongestionStatus(uint32_t nodeId);

            const std::map<uint32_t, RSSIData>& GetOwnRSSI() const;
            const std::map<uint32_t, PLRData>& GetOwnRxPLR() const;
            const std::map<uint32_t, PLRData>& GetOwnTxPLR() const;
            const std::map<uint32_t, RTTData>& GetOwnLatency() const;
            CongestionData GetOwnCongestionStatus();

            json GetRSSIJson() const;
            json GetTxPLRJson() const;
            json GetRxPLRJson() const;
            json GetLatencyJson() const;
            json GetCongestionJson() const;
            json GetNetworkStatisticJson();

            std::string GetRSSIJsonStr() const;
            std::string GetTxPLRJsonStr() const ;
            std::string GetRxPLRJsonStr() const ;
            std::string GetLatencyJsonStr() const ;
            std::string GetCongestionJsonStr() const ;
            std::string GetNetworkStatisticJsonStr();

            void LoadNetworkStatisticJson(const json& j);

            void PrintRSSI();
            void PrintLatency();
            void PrintRxPLR();
            void PrintTxPLR();
            void PrintCongestionStatus();
            void PrintStatistics();

            void PrintNetworkRSSI();
            void PrintNetworkLatency();
            void PrintNetworkTxPLR();
            void PrintNetworkStatistics();
            void PrintNetworkStatisticsJson();
        
        private:
            // Store the congestion status of node
            CongestionData m_congestionStatus;

            // Maps for nodes to store the Network Statistics they have gathered from their neighbours
            std::map<uint32_t, RSSIData> m_RSSI;
            std::map<uint32_t, PLRData> m_txPLR;
            std::map<uint32_t, PLRData> m_rxPLR;
            std::map<uint32_t, RTTData> m_latency;

            // Maps for Cluster Heads/GDT to store all the NetStat information of many nodes
            std::map<uint32_t, std::map<uint32_t, RSSIData>> m_networkRSSI;
            std::map<uint32_t, std::map<uint32_t, PLRData>> m_networkTxPLR;
            std::map<uint32_t, std::map<uint32_t, PLRData>> m_networkRxPLR;
            std::map<uint32_t, std::map<uint32_t, RTTData>> m_networkLatency;
            std::map<uint32_t , CongestionData> m_networkCongestionStatus;

    };
}

#endif
