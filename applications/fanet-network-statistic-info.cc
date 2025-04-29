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

    void NetworkStatisticInfo::StoreCongestionStatus(uint32_t nodeId, bool isCongested, double time)
    {
        m_congestionStatus[nodeId] = CongestionData {.isCongested = isCongested, .lastUpdated = time };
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

    void NetworkStatisticInfo::StoreNetworkCongestionStatus(uint32_t nodeId, std::map<uint32_t, CongestionData> nodeCongestionStatus)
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

    CongestionData NetworkStatisticInfo::GetCongestionSatus(uint32_t nodeId)
    {
        return m_congestionStatus.at(nodeId);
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

    const std::map<uint32_t, CongestionData>& NetworkStatisticInfo::GetCongestionStatus() const
    {
        return m_congestionStatus;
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

    const std::map<uint32_t, CongestionData>& NetworkStatisticInfo::GetNetworkCongestionStatus(uint32_t nodeId) const
    {
        return m_networkCongestionStatus.at(nodeId);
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

        
        for (const auto& entry : m_congestionStatus)
        {
            std::cout << "======== Node " << node->GetId() << " ==========" << std::endl;
            uint32_t nodeId = entry.first;
            const CongestionData& data = entry.second;

            std::cout << "NodeId: " << nodeId
                      << "  Congestion Status: " << (data.isCongested ? "Congested" : "Not Congested")
                      << "  Last Updated: " << data.lastUpdated << std::endl;
        }        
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
        std::cout << "============================ Node " << node->GetId() << " ============================" << std::endl;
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

    void NetworkStatisticInfo::PrintNetworkStatistics()
    {
        Ptr<Node> node = GetObject<Node>();
        std::cout << "\n========== Aggregated Network Statistics for Node " << node->GetId() << " ==========\n";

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
        for (const auto& [nodeId, congestionStatusMap] : m_networkCongestionStatus)
        {
            std::cout << "Node ID: " << nodeId << std::endl;
            for (const auto& [targetNodeId, congestionData] : congestionStatusMap)
            {
                std::cout << "  -> Target Node ID: " << targetNodeId
                        << ", TxPLR: " << congestionData.isCongested
                        << ", Last Updated: " << congestionData.lastUpdated
                        << std::endl;
            }
        }

        std::cout << "\n==============================================================\n" << std::endl;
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
        for (const auto& entry : m_congestionStatus)
        {
            uint32_t nodeId = entry.first;
            const CongestionData& data = entry.second;
            std::cout << "NodeId " << nodeId << ": " 
                    << (data.isCongested ? "Congested" : "Not Congested")
                    << ", Last Updated = " << data.lastUpdated << "\n";
        }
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


}