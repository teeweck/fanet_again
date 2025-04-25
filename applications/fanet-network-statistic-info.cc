#include "fanet-network-statistic-info.h"
#include "fanet-application.h"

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
        m_rxData[nodeId] = PLRData{ .plr = plr, .lastUpdated = time};
    }

    void NetworkStatisticInfo::StoreLatency(uint32_t nodeId, double latency, double time)
    {
        m_latency[nodeId] = RTTData {.RTT = latency, .lastUpdated = time};
    }

    void NetworkStatisticInfo::StoreCongestionStatus(uint32_t nodeId, bool isCongested, double time)
    {
        m_congestionStatus[nodeId] = CongestionData {.isCongested = isCongested, .lastUpdated = time };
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
        return m_rxData.at(nodeId);
    }

    RTTData NetworkStatisticInfo::GetLatency(uint32_t nodeId)
    {
        return m_latency.at(nodeId);
    }

    CongestionData NetworkStatisticInfo::GetCongestionSatus(uint32_t nodeId)
    {
        return m_congestionStatus.at(nodeId);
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

        std::cout << "======== Node " << node->GetId() << " ==========" << std::endl;
        for (const auto& entry : m_RSSI)
        {
            uint32_t nodeId = entry.first;
            const RSSIData& data = entry.second;

            std::cout << "NodeId: " << nodeId
                      << "  RSSI: " << data.rssi
                      << "  Last Updated: " << data.lastUpdated << std::endl;
        }

    }

}