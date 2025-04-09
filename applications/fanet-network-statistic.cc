#include "fanet-network-statistic.h"

#include "ns3/tdma-wifi-mac.h"
#include "ns3/wifi-net-device.h"

namespace ns3 
{
    TypeId NetworkStatisticManager::GetTypeId()
    {
        static TypeId tid = 
                TypeId("NetworkStatisticManager")
                    .SetParent<ns3::Object>()
                    .AddConstructor<NetworkStatisticManager>()
                    .AddAttribute(
                        "interval",
                        "Interval before the next network statistic gathering",
                        DoubleValue(7.0),
                        MakeDoubleAccessor(&NetworkStatisticManager::m_interval),
                        MakeDoubleChecker<double>()
                    )
                    .AddAttribute(
                        "nNodes",
                        "Number of nodes in the FANET",
                        UintegerValue(0),
                        MakeUintegerAccessor(&NetworkStatisticManager::m_nNodes),
                        MakeUintegerChecker<uint32_t>()
                    )
                    .AddAttribute(
                        "timeout",
                        "Time before resending a request packet",
                        DoubleValue(3.0),
                        MakeDoubleAccessor(&NetworkStatisticManager::m_timeout),
                        MakeDoubleChecker<double>()
                    )
                    .AddAttribute(
                        "maxRetries",
                        "Number of times to resend request packets",
                        UintegerValue(0),
                        MakeUintegerAccessor(&NetworkStatisticManager::m_maxRetries),
                        MakeUintegerChecker<uint32_t>()
                    )
                    .AddAttribute(
                        "txPower",
                        "Transmission power of the nodes for RSSI calculation",
                        DoubleValue(20.0),
                        MakeDoubleAccessor(&NetworkStatisticManager::m_txPower),
                        MakeDoubleChecker<double>()
                    )
                    .AddAttribute(
                        "congestionThreshold",
                        "Threshold number of packets in tx/rx queue before considering that there is a network congestion",
                        UintegerValue(10),
                        MakeUintegerAccessor(&NetworkStatisticManager::m_congestionThreshold),
                        MakeUintegerChecker<uint32_t>()
                    );

        return tid;
    }

    NetworkStatisticManager::NetworkStatisticManager()
    {

    }

    NetworkStatisticManager::~NetworkStatisticManager()
    {

    }

    void NetworkStatisticManager::Setup(Ptr<Node> node)
    {
        m_plrManager->Setup(m_nNodes);
        m_latencyManager->Setup(m_nNodes, m_timeout, m_maxRetries);
        m_rssiManager->Setup(m_txPower, m_nNodes);
        Ptr<WifiNetDevice> netDevice = DynamicCast<WifiNetDevice>(node->GetDevice(0));
        Ptr<TdmaWifiMac> mac;
        if (netDevice) mac = DynamicCast<TdmaWifiMac>(netDevice->GetMac());
        m_congestionManager->Setup(m_nNodes, mac, m_congestionThreshold);
    }
}

