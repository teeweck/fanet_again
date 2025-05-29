#ifndef FANET_NETWORK_STATISTIC_INFO_H
#define FANET_NETWORK_STATISTIC_INFO_H

#include "ns3/core-module.h"
#include "ns3/node.h"
#include "ns3/json.hpp"

namespace ns3
{
    using json = nlohmann::json;

    /**
     * @brief Represents the congestion status of a node.
     */
    typedef struct _CongestionData {
        bool isCongested = false;     ///< Indicates if the node is currently congested.
        double lastUpdated = 0.0;     ///< Timestamp of the last update.
    } CongestionData;

    /**
     * @brief Represents round-trip time (RTT) statistics.
     */
    typedef struct _RTTData {
        double RTT = 9999;            ///< RTT value.
        double lastUpdated = 0.0;     ///< Timestamp of the last update.
    } RTTData;

    /**
     * @brief Represents packet loss rate (PLR) statistics.
     */
    typedef struct _PLRData {
        double plr = 100;             ///< PLR value in percentage.
        double lastUpdated = 0.0;     ///< Timestamp of the last update.
    } PLRData;

    /**
     * @brief Represents RSSI (Received Signal Strength Indicator) data.
     */
    typedef struct _RSSIData {
        double rssi = -9999;          ///< RSSI value.
        double lastUpdated = 0.0;     ///< Timestamp of the last update.
    } RSSIData;

    // JSON serialization functions
    void to_json(nlohmann::json& j, const ns3::RSSIData& d);
    void to_json(nlohmann::json& j, const ns3::PLRData& d);
    void to_json(nlohmann::json& j, const ns3::RTTData& d);
    void to_json(nlohmann::json& j, const ns3::CongestionData& d);

    void to_json(nlohmann::json& j, const std::map<uint32_t, ns3::RSSIData>& m);
    void to_json(nlohmann::json& j, const std::map<uint32_t, ns3::PLRData>& m);
    void to_json(nlohmann::json& j, const std::map<uint32_t, ns3::RTTData>& m);
    void to_json(nlohmann::json& j, const std::map<uint32_t, ns3::CongestionData>& m);

    // JSON deserialization functions
    void from_json(const json& j, _RSSIData& d);
    void from_json(const json& j, _PLRData& d);
    void from_json(const json& j, _RTTData& d);
    void from_json(const json& j, CongestionData& d);

    void from_json(const json& j, std::map<uint32_t, RSSIData>& m);
    void from_json(const json& j, std::map<uint32_t, PLRData>& m);
    void from_json(const json& j, std::map<uint32_t, RTTData>& m);
    void from_json(const json& j, std::map<uint32_t, CongestionData>& m);

    /**
     * @brief Stores and retrieves network statistics for nodes and GDT/Cluster Heads.
     */
    class NetworkStatisticInfo : public Object
    {
        public:

            NetworkStatisticInfo();
            virtual ~NetworkStatisticInfo();

            /**
             * @brief Get the TypeId for this class.
             */
            static TypeId GetTypeId();

            // ==== Store own NetStat info ====

            /// Store this node’s RSSI info.
            void StoreRSSI(uint32_t nodeId, double rssi, double time);
            /// Store this node’s TX PLR info.
            void StoreTxPLR(uint32_t nodeId, double plr, double time);
            /// Store this node’s RX PLR info.
            void StoreRxPLR(uint32_t nodeId, double plr, double time);
            /// Store this node’s latency info.
            void StoreLatency(uint32_t nodeId, double latency, double time);
            /// Store this node’s congestion status.
            void StoreCongestionStatus(bool isCongested, double time);

            // ==== Store entire network info (used by GDT/Cluster Head) ====

            /// Store network-wide RSSI info for a node.
            void StoreNetworkRSSI(uint32_t nodeId, std::map<uint32_t, RSSIData> nodeRSSI);
            /// Store network-wide TX PLR info for a node.
            void StoreNetworkTxPLR(uint32_t nodeId, std::map<uint32_t, PLRData> nodeTxPLR);
            /// Store network-wide RX PLR info for a node.
            void StoreNetworkRxPLR(uint32_t nodeId, std::map<uint32_t, PLRData> nodeRxPLR);
            /// Store network-wide latency info for a node.
            void StoreNetworkLatency(uint32_t nodeId, std::map<uint32_t, RTTData> nodeLatency);
            /// Store network-wide congestion status for a node.
            void StoreNetworkCongestionStatus(uint32_t nodeId, CongestionData nodeCongestionStatus);

            // ==== Get own NetStat info ====

            RSSIData GetRSSI(uint32_t nodeId);
            PLRData GetTxPLR(uint32_t nodeId);
            PLRData GetRxPLR(uint32_t nodeId);
            RTTData GetLatency(uint32_t nodeId);
            CongestionData GetCongestionSatus();

            const std::map<uint32_t, RSSIData>& GetRSSI() const;
            const std::map<uint32_t, PLRData>& GetRxPLR() const;
            const std::map<uint32_t, PLRData>& GetTxPLR() const;
            const std::map<uint32_t, RTTData>& GetLatency() const;

            // ==== Get network-wide info (for GDT/Cluster Head) ====

            const std::map<uint32_t, RSSIData>& GetNetworkRSSI(uint32_t nodeId) const;
            const std::map<uint32_t, PLRData>& GetNetworkRxPLR(uint32_t nodeId) const;
            const std::map<uint32_t, PLRData>& GetNetworkTxPLR(uint32_t nodeId) const;
            const std::map<uint32_t, RTTData>& GetNetworkLatency(uint32_t nodeId) const;
            CongestionData GetNetworkCongestionStatus(uint32_t nodeId);

            // ==== Get this node's entire NetStat info ====

            const std::map<uint32_t, RSSIData>& GetOwnRSSI() const;
            const std::map<uint32_t, PLRData>& GetOwnRxPLR() const;
            const std::map<uint32_t, PLRData>& GetOwnTxPLR() const;
            const std::map<uint32_t, RTTData>& GetOwnLatency() const;
            CongestionData GetOwnCongestionStatus();

            // ==== Export own NetStat info to JSON ====

            json GetRSSIJson() const;
            json GetTxPLRJson() const;
            json GetRxPLRJson() const;
            json GetLatencyJson() const;
            json GetCongestionJson() const;
            json GetNetworkStatisticJson();

            std::string GetRSSIJsonStr() const;
            std::string GetTxPLRJsonStr() const;
            std::string GetRxPLRJsonStr() const;
            std::string GetLatencyJsonStr() const;
            std::string GetCongestionJsonStr() const;
            std::string GetNetworkStatisticJsonStr();

            // ==== Load entire network statistics from JSON ====
            void LoadNetworkStatisticJson(const json& j);

            // ==== Print own NetStat info ====
            void PrintRSSI();
            void PrintLatency();
            void PrintRxPLR();
            void PrintTxPLR();
            void PrintCongestionStatus();
            void PrintStatistics();

            // ==== Print network-wide statistics ====
            void PrintNetworkRSSI();
            void PrintNetworkLatency();
            void PrintNetworkTxPLR();
            void PrintNetworkStatistics();
            void PrintNetworkStatisticsJson();
        
        private:
            CongestionData m_congestionStatus; ///< This node’s congestion status.

            // === Maps for own statistics ===
            std::map<uint32_t, RSSIData> m_RSSI;      ///< RSSI data by neighbor ID.
            std::map<uint32_t, PLRData> m_txPLR;      ///< TX PLR data by neighbor ID.
            std::map<uint32_t, PLRData> m_rxPLR;      ///< RX PLR data by neighbor ID.
            std::map<uint32_t, RTTData> m_latency;    ///< Latency data by neighbor ID.

            // === Maps for storing other nodes' NetStat data (used by GDT/Cluster Head) ===
            std::map<uint32_t, std::map<uint32_t, RSSIData>> m_networkRSSI;
            std::map<uint32_t, std::map<uint32_t, PLRData>> m_networkTxPLR;
            std::map<uint32_t, std::map<uint32_t, PLRData>> m_networkRxPLR;
            std::map<uint32_t, std::map<uint32_t, RTTData>> m_networkLatency;
            std::map<uint32_t , CongestionData> m_networkCongestionStatus;
    };
}

#endif
