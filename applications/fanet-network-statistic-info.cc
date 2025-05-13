#include "fanet-network-statistic-info.h"
#include "fanet-application.h"
#include "ns3/json.hpp"

namespace ns3
{
    NetworkStatisticInfo::NetworkStatisticInfo()
    {
        //Simulator::Schedule(Seconds(6.4), &NetworkStatisticInfo::PrintRSSI, this);

    }

    NetworkStatisticInfo::~NetworkStatisticInfo()
    {

    }

    TypeId NetworkStatisticInfo::GetTypeId()
    {
        static TypeId tid = 
            TypeId("NetworkStatisticInfo")
            .SetParent<ns3::Object>()
            .AddConstructor<NetworkStatisticInfo>();

        return tid;
    }

    void NetworkStatisticInfo::StoreRSSI(uint32_t nodeId, double rssi, double time)
    {
        m_RSSI[nodeId] = RSSIData{ .rssi = rssi, .lastUpdated = time};
    }

    void NetworkStatisticInfo::StoreTxPLR(uint32_t nodeId, double plr, double time)
    {
        m_txPLR[nodeId] = PLRData{ .plr = plr, .lastUpdated = time};
    }

    void NetworkStatisticInfo::StoreRxPLR(uint32_t nodeId, double plr, double time)
    {
        m_rxPLR[nodeId] = PLRData{ .plr = plr, .lastUpdated = time};
    }

    void NetworkStatisticInfo::StoreLatency(uint32_t nodeId, double latency, double time)
    {
        m_latency[nodeId] = RTTData {.RTT = latency, .lastUpdated = time};
    }

    void NetworkStatisticInfo::StoreCongestionStatus(bool isCongested, double time)
    {
        m_congestionStatus = CongestionData {.isCongested = isCongested, .lastUpdated = time };
    }

    void NetworkStatisticInfo::StoreNetworkRSSI(uint32_t nodeId, std::map<uint32_t, RSSIData> nodeRSSI)
    {
        m_networkRSSI[nodeId] = nodeRSSI;
    }

    void NetworkStatisticInfo::StoreNetworkTxPLR(uint32_t nodeId, std::map<uint32_t, PLRData> nodeTxPLR)
    {
        m_networkTxPLR[nodeId] = nodeTxPLR;
    }

    void NetworkStatisticInfo::StoreNetworkRxPLR(uint32_t nodeId, std::map<uint32_t, PLRData> nodeRxPLR)
    {
        m_networkRxPLR[nodeId] = nodeRxPLR;
    }

    void NetworkStatisticInfo::StoreNetworkLatency(uint32_t nodeId, std::map<uint32_t, RTTData> nodeLatency)
    {
        m_networkLatency[nodeId] = nodeLatency;
    }

    void NetworkStatisticInfo::StoreNetworkCongestionStatus(uint32_t nodeId, CongestionData nodeCongestionStatus)
    {
        m_networkCongestionStatus[nodeId] = nodeCongestionStatus;
    }

    RSSIData NetworkStatisticInfo::GetRSSI(uint32_t nodeId)
    {
        return m_RSSI.at(nodeId);
    }

    PLRData NetworkStatisticInfo::GetTxPLR(uint32_t nodeId)
    {
        return m_txPLR.at(nodeId);
    }

    PLRData NetworkStatisticInfo::GetRxPLR(uint32_t nodeId)
    {
        return m_rxPLR.at(nodeId);
    }

    RTTData NetworkStatisticInfo::GetLatency(uint32_t nodeId)
    {
        return m_latency.at(nodeId);
    }

    CongestionData NetworkStatisticInfo::GetCongestionSatus()
    {
        return m_congestionStatus;
    }
    
    const std::map<uint32_t, RSSIData>& NetworkStatisticInfo::GetRSSI() const
    {
        return m_RSSI; 
    }

    const std::map<uint32_t, PLRData>& NetworkStatisticInfo::GetRxPLR() const
    {
        return m_rxPLR;
    }

    const std::map<uint32_t, PLRData>& NetworkStatisticInfo::GetTxPLR() const
    {
        return m_txPLR;
    }

    const std::map<uint32_t, RTTData>& NetworkStatisticInfo::GetLatency() const
    {
        return m_latency;
    }

    const std::map<uint32_t, RSSIData>& NetworkStatisticInfo::GetNetworkRSSI(uint32_t nodeId) const
    {
        return m_networkRSSI.at(nodeId); // .at() gives const access and throws if not found
    }

    const std::map<uint32_t, PLRData>& NetworkStatisticInfo::GetNetworkRxPLR(uint32_t nodeId) const
    {
        return m_networkRxPLR.at(nodeId);
    }

    const std::map<uint32_t, PLRData>& NetworkStatisticInfo::GetNetworkTxPLR(uint32_t nodeId) const
    {
        return m_networkTxPLR.at(nodeId);
    }

    const std::map<uint32_t, RTTData>& NetworkStatisticInfo::GetNetworkLatency(uint32_t nodeId) const
    {
        return m_networkLatency.at(nodeId);
    }

    CongestionData NetworkStatisticInfo::GetNetworkCongestionStatus(uint32_t nodeId) 
    {
        return m_networkCongestionStatus.at(nodeId);
    }

    const std::map<uint32_t, RSSIData>& NetworkStatisticInfo::GetOwnRSSI() const
    {
        return m_RSSI; 
    }

    const std::map<uint32_t, PLRData>& NetworkStatisticInfo::GetOwnRxPLR() const
    {
        return m_txPLR;
    }

    const std::map<uint32_t, PLRData>& NetworkStatisticInfo::GetOwnTxPLR() const
    {
        return m_txPLR;
    }

    const std::map<uint32_t, RTTData>& NetworkStatisticInfo::GetOwnLatency() const
    {
        return m_latency;
    }

    CongestionData NetworkStatisticInfo::GetOwnCongestionStatus() 
    {
        return m_congestionStatus;
    }

    void NetworkStatisticInfo::PrintRSSI()
    {
        
        Ptr<Node> node = GetObject<Node>();

        for (const auto& entry : m_RSSI)
        {
            std::cout << "======== Node " << node->GetId() << " ==========" << std::endl;
            uint32_t nodeId = entry.first;
            const RSSIData& data = entry.second;

            std::cout << "NodeId: " << nodeId
                      << "  RSSI: " << data.rssi
                      << "  Last Updated: " << data.lastUpdated << std::endl;
        }
    }

    void NetworkStatisticInfo::PrintLatency()
    {
        Ptr<Node> node = GetObject<Node>();

        for (const auto& entry : m_latency)
        {
            std::cout << "======== Node " << node->GetId() << " ==========" << std::endl;
            uint32_t nodeId = entry.first;
            const RTTData& data = entry.second;

            std::cout << "NodeId: " << nodeId
                      << "  RTT: " << data.RTT
                      << "  Last Updated: " << data.lastUpdated << std::endl;
        }        
    }

    void NetworkStatisticInfo::PrintRxPLR()
    {
        Ptr<Node> node = GetObject<Node>();

        for (const auto& entry : m_rxPLR)
        {
            std::cout << "======== Node " << node->GetId() << " ==========" << std::endl;
            uint32_t nodeId = entry.first;
            const PLRData& data = entry.second;

            std::cout << "NodeId: " << nodeId
                      << "  RxPLR: " << data.plr
                      << "  Last Updated: " << data.lastUpdated << std::endl;
        }
    }

    void NetworkStatisticInfo::PrintTxPLR()
    {
        Ptr<Node> node = GetObject<Node>();


        for (const auto& entry : m_txPLR)
        {
            std::cout << "======== Node " << node->GetId() << " ==========" << std::endl;
            uint32_t nodeId = entry.first;
            const PLRData& data = entry.second;

            std::cout << "NodeId: " << nodeId
                      << "  txPLR: " << data.plr
                      << "  Last Updated: " << data.lastUpdated << std::endl;
        }
    }

    void NetworkStatisticInfo::PrintCongestionStatus()
    {
        Ptr<Node> node = GetObject<Node>();

        std::cout << "======== Node " << node->GetId() << " ==========" << std::endl;
        std::cout << "Congestion Status: " << (m_congestionStatus.isCongested ? "Congested" : "Not Congested")
                    << "  Last Updated: " << m_congestionStatus.lastUpdated << std::endl;
    }

    void NetworkStatisticInfo::PrintNetworkRSSI()
    {
        for (const auto& [nodeId, rssiMap] : m_networkRSSI)
        {
            std::cout << "Node ID: " << nodeId << std::endl;
            for (const auto& [targetNodeId, rssiData] : rssiMap)
            {
                std::cout << "  -> Target Node ID: " << targetNodeId
                        << ", RSSI: " << rssiData.rssi
                        << ", Last Updated: " << rssiData.lastUpdated
                        << std::endl;
            }
        }
    }

    void NetworkStatisticInfo::PrintNetworkLatency()
    {
        Ptr<Node> node = GetObject<Node>();
        std::cout << "============================ Node " << node->GetId() << " ( at " << Simulator::Now().GetSeconds() << "s)" << " ============================" << std::endl;
        for (const auto& [nodeId, latencyMap] : m_networkLatency)
        {
            std::cout << "Node ID: " << nodeId << std::endl;
            for (const auto& [targetNodeId, latencyData] : latencyMap)
            {
                std::cout << "  -> Target Node ID: " << targetNodeId
                        << ", RTT: " << latencyData.RTT
                        << ", Last Updated: " << latencyData.lastUpdated
                        << std::endl;
            }
        }
    }

    void NetworkStatisticInfo::PrintNetworkTxPLR()
    {
        Ptr<Node> node = GetObject<Node>();
        std::cout << "============================ Node " << node->GetId() << " ============================" << std::endl;
        for (const auto& [nodeId, txPlrMap] : m_networkTxPLR)
        {
            std::cout << "Node ID: " << nodeId << std::endl;
            for (const auto& [targetNodeId, txPlrData] : txPlrMap)
            {
                std::cout << "  -> Target Node ID: " << targetNodeId
                        << ", PLR: " << txPlrData.plr
                        << ", Last Updated: " << txPlrData.lastUpdated
                        << std::endl;
            }
        }
    }

    void NetworkStatisticInfo::PrintNetworkStatistics()
    {
        Ptr<Node> node = GetObject<Node>();
        std::cout << "\n========== Aggregated Network Statistics for Node " << node->GetId() << " ( at " << Simulator::Now().GetSeconds() << "s)" <<  " ==========\n";

        std::cout << "\n--- Network RSSI ---\n";
        if (m_networkRSSI.size() == 0)
            std::cout << "\n{ No Data }\n";
        for (const auto& [nodeId, rssiMap] : m_networkRSSI)
        {
            std::cout << "Node ID: " << nodeId << std::endl;
            for (const auto& [targetNodeId, rssiData] : rssiMap)
            {
                std::cout << "  -> Target Node ID: " << targetNodeId
                        << ", RSSI: " << rssiData.rssi
                        << ", Last Updated: " << rssiData.lastUpdated
                        << std::endl;
            }
        }

        std::cout << "\n--- Network Latency (RTT) ---\n";
        if (m_networkLatency.size() == 0)
            std::cout << "\n{ No Data }\n";
        for (const auto& [nodeId, latencyMap] : m_networkLatency)
        {
            std::cout << "Node ID: " << nodeId << std::endl;
            for (const auto& [targetNodeId, latencyData] : latencyMap)
            {
                std::cout << "  -> Target Node ID: " << targetNodeId
                        << ", RTT: " << latencyData.RTT
                        << ", Last Updated: " << latencyData.lastUpdated
                        << std::endl;
            }
        }

        std::cout << "\n--- Network Packet Loss Ratio (PLR) ---\n";
        if (m_networkTxPLR.size() == 0)
            std::cout << "\n{ No Data }\n";
        for (const auto& [nodeId, plrMap] : m_networkTxPLR)
        {
            std::cout << "Node ID: " << nodeId << std::endl;
            for (const auto& [targetNodeId, plrData] : plrMap)
            {
                std::cout << "  -> Target Node ID: " << targetNodeId
                        << ", TxPLR: " << plrData.plr
                        << ", Last Updated: " << plrData.lastUpdated
                        << std::endl;
            }
        }

        std::cout << "\n--- Congestion Status ---\n";
        if (m_networkCongestionStatus.size() == 0)
            std::cout << "\n{ No Data }\n";
        for (const auto& [nodeId, congestionData] : m_networkCongestionStatus)
        {
            std::cout << "Node ID: " << nodeId << std::endl;
            std::cout << "  -> "
                        << "Congestion Status: " << (congestionData.isCongested ? "Congested" : "Not Congested")
                        << ", Last Updated: " << congestionData.lastUpdated
                        << std::endl;
        }

        std::cout << "\n==============================================================\n" << std::endl;
    }

    void NetworkStatisticInfo::PrintNetworkStatisticsJson()
    {
        Ptr<Node> node = GetObject<Node>();
        std::cout << "\n========== Aggregated Network Statistics for Node " << node->GetId() << " ==========\n";
        std::cout << GetNetworkStatisticJsonStr();
    }


    void NetworkStatisticInfo::PrintStatistics()
    {
        Ptr<Node> node = GetObject<Node>();

        std::cout << "\n========= STATISTICS FOR Node " << node->GetId() << " =========\n";

        std::cout << "\n--- RSSI ---\n";
        for (const auto& entry : m_RSSI)
        {
            uint32_t nodeId = entry.first;
            const RSSIData& data = entry.second;
            std::cout << "NodeId " << nodeId << ": RSSI = " << data.rssi << ", Last Updated = " << data.lastUpdated << "\n";
        }

        std::cout << "\n--- Latency (RTT) ---\n";
        for (const auto& entry : m_latency)
        {
            uint32_t nodeId = entry.first;
            const RTTData& data = entry.second;
            std::cout << "NodeId " << nodeId << ": RTT = " << data.RTT << ", Last Updated = " << data.lastUpdated << "\n";
        }

        std::cout << "\n--- Rx Packet Loss Ratio (PLR) ---\n";
        for (const auto& entry : m_rxPLR)
        {
            uint32_t nodeId = entry.first;
            const PLRData& data = entry.second;
            std::cout << "NodeId " << nodeId << ": RxPLR = " << data.plr << ", Last Updated = " << data.lastUpdated << "\n";
        }

        std::cout << "\n--- Tx Packet Loss Ratio (PLR) ---\n";
        for (const auto& entry : m_txPLR)
        {
            uint32_t nodeId = entry.first;
            const PLRData& data = entry.second;
            std::cout << "NodeId " << nodeId << ": TxPLR = " << data.plr << ", Last Updated = " << data.lastUpdated << "\n";
        }

        std::cout << "\n--- Congestion Status ---\n";
        std::cout << "Congestion Status: " 
                << (m_congestionStatus.isCongested ? "Congested" : "Not Congested")
                << ", Last Updated = " << m_congestionStatus.lastUpdated << "\n";
    }


    json NetworkStatisticInfo::GetRSSIJson() const {
        return json(m_RSSI);
    }

    json NetworkStatisticInfo::GetTxPLRJson() const {
        return json(m_txPLR);
    }

    json NetworkStatisticInfo::GetRxPLRJson() const {
        return json(m_rxPLR);
    }

    json NetworkStatisticInfo::GetLatencyJson() const {
        return json(m_latency);
    }

    json NetworkStatisticInfo::GetCongestionJson() const {
        return json(m_congestionStatus);
    }

    json NetworkStatisticInfo::GetNetworkStatisticJson()
    {
        json result;

        // Convert each map individually using the map of maps
        json rssiJson;
        for (const auto& [nodeId, innerMap] : m_networkRSSI)
            rssiJson[std::to_string(nodeId)] = innerMap;
        result["rssi"] = rssiJson;

        json txPlrJson;
        for (const auto& [nodeId, innerMap] : m_networkTxPLR)
            txPlrJson[std::to_string(nodeId)] = innerMap;
        result["txPLR"] = txPlrJson;

        json rxPlrJson;
        for (const auto& [nodeId, innerMap] : m_networkRxPLR)
            rxPlrJson[std::to_string(nodeId)] = innerMap;
        result["rxPLR"] = rxPlrJson;

        json latencyJson;
        for (const auto& [nodeId, innerMap] : m_networkLatency)
            latencyJson[std::to_string(nodeId)] = innerMap;
        result["latency"] = latencyJson;

        json congestionJson;
        for (const auto& [nodeId, data] : m_networkCongestionStatus)
            congestionJson[std::to_string(nodeId)] = data;
        result["congestion"] = congestionJson;

        return result;
    }

    void NetworkStatisticInfo::LoadNetworkStatisticJson(const json& j)
    {

        // Load RSSI
        if (j.contains("rssi"))
        {
            for (auto& [nodeIdStr, innerJson] : j.at("rssi").items())
            {
                uint32_t nodeId = std::stoul(nodeIdStr);
                m_networkRSSI[nodeId] = innerJson.get<std::map<uint32_t, RSSIData>>();
            }
        }

        // Load TX PLR
        if (j.contains("txPLR"))
        {
            for (auto& [nodeIdStr, innerJson] : j.at("txPLR").items())
            {
                uint32_t nodeId = std::stoul(nodeIdStr);
                m_networkTxPLR[nodeId] = innerJson.get<std::map<uint32_t, PLRData>>();
            }
        }

        // Load RX PLR
        if (j.contains("rxPLR"))
        {
            for (auto& [nodeIdStr, innerJson] : j.at("rxPLR").items())
            {
                uint32_t nodeId = std::stoul(nodeIdStr);
                m_networkRxPLR[nodeId] = innerJson.get<std::map<uint32_t, PLRData>>();
            }
        }

        // Load Latency
        if (j.contains("latency"))
        {
            for (auto& [nodeIdStr, innerJson] : j.at("latency").items())
            {
                uint32_t nodeId = std::stoul(nodeIdStr);
                m_networkLatency[nodeId] = innerJson.get<std::map<uint32_t, RTTData>>();
            }
        }

        // Load Congestion
        if (j.contains("congestion"))
        {
            for (auto& [nodeIdStr, innerJson] : j.at("congestion").items())
            {
                uint32_t nodeId = std::stoul(nodeIdStr);
                m_networkCongestionStatus[nodeId] = innerJson.get<CongestionData>();
            }
        }
    }



    void to_json(json& j, const ns3::RSSIData& d) {
        j = json{{"rssi", d.rssi}, {"lastUpdated", d.lastUpdated}};
    }

    void to_json(json& j, const ns3::PLRData& d) {
        j = json{{"plr", d.plr}, {"lastUpdated", d.lastUpdated}};
    }

    void to_json(json& j, const ns3::RTTData& d) {
        j = json{{"rtt", d.RTT}, {"lastUpdated", d.lastUpdated}};
    }

    void to_json(json& j, const ns3::CongestionData& d) {
        j = json{{"isCongested", d.isCongested}, {"lastUpdated", d.lastUpdated}};
    }

    void to_json(json& j, const std::map<uint32_t, ns3::RSSIData>& m) {
        j = json::object();
        for (const auto& [key, value] : m) {
            j[std::to_string(key)] = json(value);
        }
    }

    void to_json(json& j, const std::map<uint32_t, ns3::PLRData>& m) {
        j = json::object();
        for (const auto& [key, value] : m) {
            j[std::to_string(key)] = json(value);
        }
    }

    void to_json(json& j, const std::map<uint32_t, ns3::RTTData>& m) {
        j = json::object();
        for (const auto& [key, value] : m) {
            j[std::to_string(key)] = json(value);
        }
    }

    void to_json(json& j, const std::map<uint32_t, ns3::CongestionData>& m) {
        j = json::object();
        for (const auto& [key, value] : m) {
            j[std::to_string(key)] = json(value);
        }
    }

    void from_json(const json& j, CongestionData& d) {
        j.at("isCongested").get_to(d.isCongested);
        j.at("lastUpdated").get_to(d.lastUpdated);
    }

    void from_json(const json& j, _RSSIData& data) {
        j.at("rssi").get_to(data.rssi);
        j.at("lastUpdated").get_to(data.lastUpdated);
    }

    void from_json(const json& j, _PLRData& data)
    {
        j.at("plr").get_to(data.plr);
        j.at("lastUpdated").get_to(data.lastUpdated); 
    }

    void from_json(const json& j, _RTTData& data)
    {
        j.at("rtt").get_to(data.RTT);
        j.at("lastUpdated").get_to(data.lastUpdated); 
    }

    void from_json(const json& j, std::map<uint32_t, ns3::PLRData>& m) {
        for (auto it = j.begin(); it != j.end(); ++it) {
            uint32_t key = static_cast<uint32_t>(std::stoul(it.key()));
            ns3::PLRData value = it.value().get<ns3::PLRData>();
            m[key] = value;
            }
    }

    void from_json(const json& j, std::map<uint32_t, ns3::RTTData>& m) {
        for (auto it = j.begin(); it != j.end(); ++it) {
            uint32_t key = static_cast<uint32_t>(std::stoul(it.key()));
            ns3::RTTData value = it.value().get<ns3::RTTData>();
            m[key] = value;
        }
    }

    void from_json(const json& j, std::map<uint32_t, ns3::CongestionData>& m) {
        for (auto it = j.begin(); it != j.end(); ++it) {
            uint32_t key = static_cast<uint32_t>(std::stoul(it.key()));
            ns3::CongestionData value = it.value().get<ns3::CongestionData>();
            m[key] = value;
        }
    }

    void from_json(const json& j, std::map<uint32_t, ns3::RSSIData>& m) {
        for (auto it = j.begin(); it != j.end(); ++it) {
            uint32_t key = static_cast<uint32_t>(std::stoul(it.key()));
            ns3::RSSIData value = it.value().get<ns3::RSSIData>();
            m[key] = value;
        }
    }

    
    std::string NetworkStatisticInfo::GetRSSIJsonStr() const {
        return GetRSSIJson().dump();
    }

    std::string NetworkStatisticInfo::GetTxPLRJsonStr() const {
        return GetTxPLRJson().dump();
    }

    std::string NetworkStatisticInfo::GetRxPLRJsonStr() const {
        return GetRxPLRJson().dump();
    }

    std::string NetworkStatisticInfo::GetLatencyJsonStr() const {
        return GetLatencyJson().dump();
    }

    std::string NetworkStatisticInfo::GetCongestionJsonStr() const {
        return GetCongestionJson().dump();
    }

    std::string NetworkStatisticInfo::GetNetworkStatisticJsonStr() {
        return GetNetworkStatisticJson().dump();
    }


}