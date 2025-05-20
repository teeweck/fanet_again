#include "fanet-network-statistic.h"

#include "ns3/tdma-wifi-mac.h"
#include "ns3/wifi-net-device.h"
#include "ns3/cluster-node-app.h"
#include "ns3/gdt-app.h"
#include "ns3/fanet-simulation-config.h"

namespace ns3 
{

    NS_LOG_COMPONENT_DEFINE("NetworkStatisticManager");
    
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
                        "plrDataPktToSend",
                        "Number of data packets to send in order to determine PLR",
                        UintegerValue(20),
                        MakeUintegerAccessor(&NetworkStatisticManager::m_plrDataPktToSend),
                        MakeUintegerChecker<uint32_t>()
                    )
                    .AddAttribute(
                        "plrDataPktInterval",
                        "Interval between each sending of PLR packets",
                        DoubleValue(0.5),
                        MakeDoubleAccessor(&NetworkStatisticManager::m_plrDataPktInterval),
                        MakeDoubleChecker<double>()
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
        m_plrManager = CreateObject<PLRManager>();
        m_latencyManager = CreateObject<LatencyManager>();
        m_rssiManager = CreateObject<RSSIManager>();
        m_congestionManager = CreateObject<CongestionManager>();
        m_networkStatisticInfo = CreateObject<NetworkStatisticInfo>();
        m_netstatCollectionManager = CreateObject<NetstatCollectionManager>();
    }

    NetworkStatisticManager::~NetworkStatisticManager()
    {

    }

    void NetworkStatisticManager::Setup(Ptr<Node> node, Ptr<FANETTopologyHelper> fanet)
    {
        node->AggregateObject(m_rssiManager);
        node->AggregateObject(m_congestionManager);
        node->AggregateObject(m_plrManager);
        node->AggregateObject(m_latencyManager);
        node->AggregateObject(m_networkStatisticInfo);
        node->AggregateObject(m_netstatCollectionManager);

        FANETSimulationConfig* config = FANETSimulationConfig::GetInstance();
        
        m_plrManager->Setup(config->baseConfig.nNodes, fanet, m_timeout, m_maxRetries);
        
        m_rssiManager->Setup(config->baseConfig.nNodes, fanet, m_timeout, m_maxRetries);
        m_netstatCollectionManager->Setup(m_timeout, m_maxRetries, 5);

        m_latencyManager->Setup(config->baseConfig.nNodes, fanet, config->latencyManagerConfig.timeout, config->latencyManagerConfig.maxRetryCount);

        Ptr<WifiNetDevice> netDevice = DynamicCast<WifiNetDevice>(node->GetDevice(0));
        Ptr<TdmaWifiMac> mac;
        if (netDevice) mac = DynamicCast<TdmaWifiMac>(netDevice->GetMac());
        CongestionManagerConfig congestConfig = config->congestionManagerConfig;
        m_congestionManager->Setup(config->baseConfig.nNodes, fanet, mac, congestConfig.congestionThreshold, congestConfig.timeoutConfig.timeout, congestConfig.timeoutConfig.maxRetryCount);
        
        m_app = DynamicCast<FANETApplication>(node->GetApplication(0));
    }

    void NetworkStatisticManager::RegisterNetStatHandlers(Ptr<FANETApplication> app)
    {
        Ptr<FANETPacketProcessor> pktProcessor = app->packetProcessor;
        pktProcessor->RegisterHandler(app->serviceHandlers, DATA, PLR, [this, app] (FANETHeader* header, Ptr<Packet> packet, Address from) { this->m_plrManager->HandleData(app, header, packet, from); });
        pktProcessor->RegisterHandler(app->serviceHandlers, REQUEST, PLR_QUERY, [this, app] (FANETHeader* header, Ptr<Packet> packet, Address from) { this->m_plrManager->HandleRequest(app, header, packet, from ); });
        pktProcessor->RegisterHandler(app->serviceHandlers, REQUEST, PLR_UPDATE, [this, app] (FANETHeader* header, Ptr<Packet> packet, Address from) { this->m_plrManager->HandleRequest(app, header, packet, from ); });
        pktProcessor->RegisterHandler(app->serviceHandlers, RESPONSE, PLR_QUERY, [this, app] (FANETHeader* header, Ptr<Packet> packet, Address from) { this->m_plrManager->HandleResponse(app, header, packet, from ); });
        pktProcessor->RegisterHandler(app->serviceHandlers, RESPONSE, PLR_UPDATE, [this, app] (FANETHeader* header, Ptr<Packet> packet, Address from) { this->m_plrManager->HandleResponse(app, header, packet, from ); });
        pktProcessor->RegisterHandler(app->serviceHandlers, REQUEST, LATENCY_UPDATE, [this, app] (FANETHeader* header, Ptr<Packet> packet, Address from) { this->m_latencyManager->HandleRequest(app, header, packet, from ); });
        pktProcessor->RegisterHandler(app->serviceHandlers, RESPONSE, LATENCY_UPDATE, [this, app] (FANETHeader* header, Ptr<Packet> packet, Address from) { this->m_latencyManager->HandleResponse(app, header, packet, from ); });
        pktProcessor->RegisterHandler(app->serviceHandlers, REQUEST, LATENCY_QUERY, [this, app] (FANETHeader* header, Ptr<Packet> packet, Address from) { this->m_latencyManager->HandleRequest(app, header, packet, from ); });
        pktProcessor->RegisterHandler(app->serviceHandlers, RESPONSE, LATENCY_QUERY, [this, app] (FANETHeader* header, Ptr<Packet> packet, Address from) { this->m_latencyManager->HandleResponse(app, header, packet, from ); });
        pktProcessor->RegisterHandler(app->serviceHandlers, REQUEST, RSSI_QUERY, [this, app] (FANETHeader* header, Ptr<Packet> packet, Address from) { this->m_rssiManager->HandleRequest(app, header, packet, from ); });
        pktProcessor->RegisterHandler(app->serviceHandlers, RESPONSE, RSSI_QUERY, [this, app] (FANETHeader* header, Ptr<Packet> packet, Address from) { this->m_rssiManager->HandleResponse(app, header, packet, from ); });
        pktProcessor->RegisterHandler(app->serviceHandlers, REQUEST, CONGESTION_QUERY, [this, app] (FANETHeader* header, Ptr<Packet> packet, Address from) { this->m_congestionManager->HandleRequest(app, header, packet, from); });
        pktProcessor->RegisterHandler(app->serviceHandlers, RESPONSE, CONGESTION_QUERY, [this, app] (FANETHeader* header, Ptr<Packet> packet, Address from) { this->m_congestionManager->HandleResponse(app, header, packet, from); });
        pktProcessor->RegisterHandler(app->serviceHandlers, REQUEST, NETSTAT_QUERY, [this, app] (FANETHeader* header, Ptr<Packet> packet, Address from) { this->m_netstatCollectionManager->HandleRequest(app, header, packet, from); });
        pktProcessor->RegisterHandler(app->serviceHandlers, RESPONSE, NETSTAT_QUERY, [this, app] (FANETHeader* header, Ptr<Packet> packet, Address from) { this->m_netstatCollectionManager->HandleResponse(app, header, packet, from); });

    }

    void NetworkStatisticManager::StartNetStat(double interval)
    {
        Simulator::ScheduleNow(&NetworkStatisticManager::RunAndScheduleUpdateNetStat, this, interval);
    }

    void NetworkStatisticManager::ScheduleUpdateNetStat(double startTime)
    {
        Simulator::Schedule(Seconds(startTime), &NetworkStatisticManager::UpdateNetStat, this);
    }

    void NetworkStatisticManager::RunAndScheduleUpdateNetStat(double interval)
    {
        UpdateNetStat();
        Simulator::Schedule(Seconds(interval), &NetworkStatisticManager::RunAndScheduleUpdateNetStat, this, interval);
    }

    void NetworkStatisticManager::UpdateNetStat()
    {
        uint32_t nodeId = m_app->GetNode()->GetId();
        if (Ptr<ClusterNodeApp> clusterNodeApp = DynamicCast<ClusterNodeApp>(m_app))
        {
            Ipv4Address clusterBroadcastAddress = clusterNodeApp->GetClusterBroadcastIP();
            m_plrManager->StartPLRTest(m_app, 0.0, nodeId, clusterBroadcastAddress, m_plrDataPktToSend, m_plrDataPktInterval);
            m_latencyManager->MeasureLatencyToNode(m_app, 0.2, nodeId, clusterBroadcastAddress);
        }
        else if (Ptr<GDTApp> gdtApp = DynamicCast<GDTApp>(m_app))
        {
            gdtApp->netStatManager->m_latencyManager->MeasureLatencyToNode(m_app, 0.0, 0, Ipv4Address("0.0.0.0"));
            gdtApp->netStatManager->m_plrManager->StartPLRTest(m_app, 0.2, 0, Ipv4Address("0.0.0.0"), m_plrDataPktToSend, m_plrDataPktInterval);
        }
    }

    void NetworkStatisticManager::QueryNetStat()
    {
        if (Ptr<ClusterNodeApp> clusterNodeApp = DynamicCast<ClusterNodeApp>(m_app))
        {
            uint32_t nodeId = m_app->GetNode()->GetId();

            m_plrManager->SendRequest(m_app, nodeId, clusterNodeApp->GetClusterBroadcastIP(), RequestType::NETSTAT_QUERY);
            m_latencyManager->SendRequest(m_app, nodeId, clusterNodeApp->GetClusterBroadcastIP(), RequestType::NETSTAT_QUERY);
            m_rssiManager->SendRequest(m_app, nodeId, clusterNodeApp->GetClusterBroadcastIP());
            m_congestionManager->SendRequest(m_app, nodeId, clusterNodeApp->GetClusterBroadcastIP());
        }

    }
}
