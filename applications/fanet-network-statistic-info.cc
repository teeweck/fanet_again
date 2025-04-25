#include "fanet-network-statistic-info.h"

namespace ns3
{
    NetStatInfo::NetStatInfo()
    {

    }

    NetStatInfo::~NetStatInfo()
    {

    }

    TypeId NetStatInfo::GetTypeId()
    {
        static TypeId tid = 
            TypeId("NetStatInfo")
            .SetParent<ns3::Object>()
            .AddConstructor<NetStatInfo>();

        return tid;
    }

    void NetStatInfo::StoreRSSI(uint32_t nodeId, double rssi, double time)
    {
        m_RSSI[nodeId] = RSSIData{ .rssi = rssi, .lastUpdated = time};
    }

    void NetStatInfo::StoreTxPLR(uint32_t nodeId, double plr, double time)
    {
        m_txPLR[nodeId] = PLRData{ .plr = plr, .lastUpdated = time};
    }

    void NetStatInfo::StoreRxPLR(uint32_t nodeId, double plr, double time)
    {
        m_rxData[nodeId] = PLRData{ .plr = plr, .lastUpdated = time};
    }

    void NetStatInfo::StoreLatency(uint32_t nodeId, double latency, double time)
    {
        m_latency[nodeId] = RTTData {.RTT = latency, .lastUpdated = time};
    }

    void NetStatInfo::StoreCongestionStatus(uint32_t nodeId, bool isCongested, double time)
    {
        m_congestionStatus[nodeId] = CongestionData {.isCongested = isCongested, .lastUpdated = time };
    }

    RSSIData NetStatInfo::GetRSSI(uint32_t nodeId)
    {
        return m_RSSI.at(nodeId);
    }

    PLRData NetStatInfo::GetTxPLR(uint32_t nodeId)
    {
        return m_txPLR.at(nodeId);
    }

    PLRData NetStatInfo::GetRxPLR(uint32_t nodeId)
    {
        return m_rxData.at(nodeId);
    }

    RTTData NetStatInfo::GetLatency(uint32_t nodeId)
    {
        return m_latency.at(nodeId);
    }

    CongestionData NetStatInfo::GetCongestionSatus(uint32_t nodeId)
    {
        return m_congestionStatus.at(nodeId);
    }

    const std::map<uint32_t, RSSIData>& NetStatInfo::GetNetworkRSSI(uint32_t nodeId) const
    {
        return m_networkRSSI.at(nodeId); // .at() gives const access and throws if not found
    }

    const std::map<uint32_t, PLRData>& NetStatInfo::GetNetworkRxPLR(uint32_t nodeId) const
    {
        return m_networkRxPLR.at(nodeId);
    }

    const std::map<uint32_t, PLRData>& NetStatInfo::GetNetworkTxPLR(uint32_t nodeId) const
    {
        return m_networkTxPLR.at(nodeId);
    }

    const std::map<uint32_t, RTTData>& NetStatInfo::GetNetworkLatency(uint32_t nodeId) const
    {
        return m_networkLatency.at(nodeId);
    }

    const std::map<uint32_t, CongestionData>& NetStatInfo::GetNetworkCongestionStatus(uint32_t nodeId) const
    {
        return m_networkCongestionStatus.at(nodeId);
    }

}