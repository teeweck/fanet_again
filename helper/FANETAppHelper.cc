#include "FANETAppHelper.h"

#include "ns3/wifi-net-device.h"
#include "ns3/fanet-network-statistic.h"
#include "ns3/fanet-simulation-config.h"

namespace ns3
{
    NS_LOG_COMPONENT_DEFINE("FANETAppHelper");

    TypeId FANETAppHelper::GetTypeId()
    {
        static TypeId tid = 
            TypeId("ns3::FANETAppHelper")
                .SetParent<ns3::Object>()
                .AddConstructor<FANETAppHelper>()
                .AddAttribute(  "gdtPort",
                                "Port number that GDT app socket binds to",
                                UintegerValue(8080),
                                MakeUintegerAccessor(&FANETAppHelper::m_gdtPort),
                                MakeUintegerChecker<uint16_t>())
                .AddAttribute(  "clusterPort",
                                "Port number that cluster node app socket binds to",
                                UintegerValue(8080),
                                MakeUintegerAccessor(&FANETAppHelper::m_clusterPort),
                                MakeUintegerChecker<uint16_t>())
                .AddAttribute(  "pktProcDelay",
                                "Delay between processing of each packet in microseconds",
                                UintegerValue(0),
                                MakeUintegerAccessor(&FANETAppHelper::m_pktProcDelay),
                                MakeUintegerChecker<uint32_t>())
                .AddAttribute(  "pktSendDelay",
                                "Delay between sending of each packet in microseconds",
                                UintegerValue(0),
                                MakeUintegerAccessor(&FANETAppHelper::m_pktSendDelay),
                                MakeUintegerChecker<uint32_t>())
                .AddAttribute(
                        "interval",
                        "Interval before the next network statistic gathering",
                        DoubleValue(7.0),
                        MakeDoubleAccessor(&FANETAppHelper::m_interval),
                        MakeDoubleChecker<double>()
                    )
                    .AddAttribute(
                        "plrDataPktToSend",
                        "Number of data packets to send in order to determine PLR",
                        UintegerValue(20),
                        MakeUintegerAccessor(&FANETAppHelper::m_plrDataPktToSend),
                        MakeUintegerChecker<uint32_t>()
                    )
                    .AddAttribute(
                        "plrDataPktInterval",
                        "Interval between each sending of PLR packets",
                        DoubleValue(0.5),
                        MakeDoubleAccessor(&FANETAppHelper::m_plrDataPktInterval),
                        MakeDoubleChecker<double>() 
                    )
                    .AddAttribute(
                        "nNodes",
                        "Number of nodes in the FANET",
                        UintegerValue(0),
                        MakeUintegerAccessor(&FANETAppHelper::m_nNodes),
                        MakeUintegerChecker<uint32_t>()
                    )
                    .AddAttribute( 
                        "timeout",
                        "Time before resending a request packet",
                        DoubleValue(3.0),
                        MakeDoubleAccessor(&FANETAppHelper::m_timeout),
                        MakeDoubleChecker<double>()
                    )
                    .AddAttribute(
                        "maxRetries",
                        "Number of times to resend request packets",
                        UintegerValue(0),
                        MakeUintegerAccessor(&FANETAppHelper::m_maxRetries),
                        MakeUintegerChecker<uint32_t>()
                    )
                    .AddAttribute(
                        "txPower",
                        "Transmission power of the nodes for RSSI calculation",
                        DoubleValue(20.0),
                        MakeDoubleAccessor(&FANETAppHelper::m_txPower),
                        MakeDoubleChecker<double>()
                    )
                    .AddAttribute(
                        "congestionThreshold",
                        "Threshold number of packets in tx/rx queue before considering that there is a network congestion",
                        UintegerValue(10),
                        MakeUintegerAccessor(&FANETAppHelper::m_congestionThreshold),
                        MakeUintegerChecker<uint32_t>()
                    );
        return tid;
    }

    FANETAppHelper::FANETAppHelper()
    {

    }

    FANETAppHelper::~FANETAppHelper()
    {

    }

    void FANETAppHelper::Setup(Ptr<FANETTopologyHelper> fanet, Ptr<FANETAddressHelper> ipv4)
    {
        m_fanet = fanet;
        m_ipv4 = ipv4;
    }

    void FANETAppHelper::InstallBasicFanetApp(double simDuration)
    {
        InstallApplication<GDTApp>(
            m_fanet->GDTNode.Get(0), 0.0, simDuration,
            [this](Ptr<GDTApp> app) {
                
                app->SetPort(m_gdtPort);
                //app->EnableInfoLog();
                FANETSimulationConfig* config = FANETSimulationConfig::GetInstance();
                app->packetProcessor->Setup(config->appConfig.pktProcDelay, config->appConfig.pktSendDelay);
                app->netStatManager->SetAttribute("interval", DoubleValue(m_interval));
                app->netStatManager->SetAttribute("nNodes", UintegerValue(m_nNodes));
                app->netStatManager->SetAttribute("plrDataPktToSend", UintegerValue(m_plrDataPktToSend));
                app->netStatManager->SetAttribute("plrDataPktInterval", DoubleValue(m_plrDataPktInterval));
                app->netStatManager->SetAttribute("timeout", DoubleValue(m_timeout));
                app->netStatManager->SetAttribute("maxRetries", UintegerValue(m_maxRetries));
                app->netStatManager->SetAttribute("txPower", DoubleValue(m_txPower));
                app->netStatManager->SetAttribute("congestionThreshold", UintegerValue(m_congestionThreshold));
                app->netStatManager->Setup(app->GetNode(), m_fanet);
                app->netStatManager->StartNetStat(7.0);
                app->netStatManager->m_netstatCollectionManager->StartGatherNetstat(7.0, 7.0);
            }     
        );

        ClusterNodeApp::EnableInfoLog();
        for (size_t i = 0; i < m_fanet->clusters.size(); i++)
        {
            for (uint32_t j = 0; j < m_fanet->clusters[i].GetN(); j++)
            {
                InstallApplication<ClusterNodeApp>(
                    m_fanet->clusters[i].Get(j), 0.0, simDuration,
                    [this, i](Ptr<ClusterNodeApp> app) {
                        FANETSimulationConfig* config = FANETSimulationConfig::GetInstance();
                        app->SetUp(m_ipv4->GDTInterface.GetAddress(0), m_fanet->clusters[i], m_ipv4->clustersInterfaces[i], m_clusterPort, i, m_ipv4->GetClusterBaseIP(i));
                        //app->EnableInfoLog();

                        app->packetProcessor->Setup(config->appConfig.pktProcDelay, config->appConfig.pktSendDelay);
                        app->netStatManager->SetAttribute("interval", DoubleValue(m_interval));
                        app->netStatManager->SetAttribute("nNodes", UintegerValue(m_nNodes));
                        app->netStatManager->SetAttribute("plrDataPktToSend", UintegerValue(m_plrDataPktToSend));
                        app->netStatManager->SetAttribute("plrDataPktInterval", DoubleValue(m_plrDataPktInterval));
                        app->netStatManager->SetAttribute("timeout", DoubleValue(m_timeout));
                        app->netStatManager->SetAttribute("maxRetries", UintegerValue(m_maxRetries));
                        app->netStatManager->SetAttribute("txPower", DoubleValue(m_txPower));
                        app->netStatManager->SetAttribute("congestionThreshold", UintegerValue(m_congestionThreshold));
                        app->netStatManager->Setup(app->GetNode(), m_fanet);
                        app->netStatManager->StartNetStat(7.0);
                    }
                ); 
            }
        }
    }

    void FANETAppHelper::InstallTestP2P(ServiceType service, double startTime, uint32_t srcClus, uint32_t srcClusNodeId, uint32_t destClus, 
                                    uint32_t destClusNodeId, uint32_t pktsToSend, double interval)
    {
        Ptr<Node> srcNode = srcClus == GDT_CLUSTER ? m_fanet->GDTNode.Get(0) 
                                : m_fanet->clusters[srcClus].Get(srcClusNodeId);

        Ptr<Node> destNode = destClus == GDT_CLUSTER ? m_fanet->GDTNode.Get(0) 
                                : m_fanet->clusters[destClus].Get(destClusNodeId);

        uint32_t destNodeId = destNode->GetId();

        Ipv4Address destAddr = destClus == GDT_CLUSTER ? m_ipv4->GDTInterface.GetAddress(0) 
                                : m_ipv4->clustersInterfaces[destClus].GetAddress(destClusNodeId); 

        RunTest(service, srcNode, startTime, destNodeId, destAddr, pktsToSend, interval);    
    }

    void FANETAppHelper::InstallTestClusterBroadcast(ServiceType service, double startTime, uint32_t srcClus, uint32_t srcClusNodeId, uint32_t pktsToSend, double interval)
    {
        Ptr<Node> srcNode = srcClus == GDT_CLUSTER ? m_fanet->GDTNode.Get(0) 
                                : m_fanet->clusters[srcClus].Get(srcClusNodeId);

        uint32_t destNodeId = srcNode->GetId();

        Ipv4Address clustBroadcastAddr = Ipv4Address(m_ipv4->clustersInterfaces[srcClus].GetAddress(srcClusNodeId).Get() | 0x000000FF);

        RunTest(service, srcNode, startTime, destNodeId, clustBroadcastAddr, pktsToSend, interval);
    }

    void FANETAppHelper::InstallTestNetworkBroadcast(ServiceType service, double startTime, uint32_t srcClus, uint32_t srcClusNodeId, uint32_t pktsToSend, double interval)
    {
        Ptr<Node> srcNode = srcClus == GDT_CLUSTER ? m_fanet->GDTNode.Get(0) 
                        : m_fanet->clusters[srcClus].Get(srcClusNodeId);
        
        uint32_t destNodeId = srcNode->GetId();
       
        RunTest(service, srcNode, startTime, destNodeId, NETWORK_BROADCAST, pktsToSend, interval);
    }
    

    // void FANETAppHelper::InstallPLRTestP2P(double startTime, uint32_t pktsToSend, double interval, 
    //                                 uint32_t srcClus, uint32_t srcClusNodeId, uint32_t destClus, uint32_t destClusNodeId)
    // {
    //     Ptr<Node> srcNode = srcClus == GDT_CLUSTER ? srcNode = m_fanet->GDTNode.Get(0) 
    //                             : m_fanet->clusters[srcClus].Get(srcClusNodeId);

    //     Ptr<Node> destNode = destClus == GDT_CLUSTER ? m_fanet->GDTNode.Get(0) 
    //                             : m_fanet->clusters[destClus].Get(destClusNodeId);

    //     uint32_t destNodeId = destNode->GetId();

    //     Ipv4Address destAddr = destClus == GDT_CLUSTER ? m_ipv4->GDTInterface.GetAddress(0) 
    //                             : m_ipv4->clustersInterfaces[destClus].GetAddress(destClusNodeId); 

    //     RunPLRTest(srcNode, startTime, destNodeId, destAddr, pktsToSend, interval);
    // }

    // void FANETAppHelper::InstallPLRTestClusterBroadcast(double startTime, uint32_t pktsToSend, double interval, uint32_t srcClus, uint32_t srcClusNodeId)
    // {
    //     Ptr<Node> srcNode = srcClus == GDT_CLUSTER ? m_fanet->GDTNode.Get(0) 
    //                             : m_fanet->clusters[srcClus].Get(srcClusNodeId);

    //     uint32_t destNodeId = srcNode->GetId();

    //     Ipv4Address clustBroadcastAddr = Ipv4Address(m_ipv4->clustersInterfaces[srcClus].GetAddress(srcClusNodeId).Get() | 0x000000FF);

    //     RunPLRTest(srcNode, startTime, destNodeId, clustBroadcastAddr, pktsToSend, interval);
    // }

    // void FANETAppHelper::InstallPLRTestNetworkBroadcast(double startTime, uint32_t pktsToSend, double interval, uint32_t srcClus, uint32_t srcClusNodeId)
    // {
    //     Ptr<Node> srcNode = srcClus == GDT_CLUSTER ? m_fanet->GDTNode.Get(0) 
    //                     : m_fanet->clusters[srcClus].Get(srcClusNodeId);
        
    //     uint32_t destNodeId = srcNode->GetId();

    //     RunPLRTest(srcNode, startTime, destNodeId, NETWORK_BROADCAST, pktsToSend, interval);
    // }

    // void FANETAppHelper::InstallLatencyTestP2P(double startTime, uint32_t srcClus, uint32_t srcClusNodeId, uint32_t destClus, uint32_t destClusNodeId)
    // {
    //     Ptr<Node> srcNode = srcClus == GDT_CLUSTER ? m_fanet->GDTNode.Get(0) 
    //                             : m_fanet->clusters[srcClus].Get(srcClusNodeId);

    //     Ptr<Node> destNode = destClus == GDT_CLUSTER ? m_fanet->GDTNode.Get(0) 
    //                             : m_fanet->clusters[destClus].Get(destClusNodeId);

    //     uint32_t destNodeId = destNode->GetId();

    //     Ipv4Address destAddr = destClus == GDT_CLUSTER ? m_ipv4->GDTInterface.GetAddress(0) 
    //                             : m_ipv4->clustersInterfaces[destClus].GetAddress(destClusNodeId); 

    //     RunLatencyTest(srcNode, startTime, destNodeId, destAddr);
    // }

    // void FANETAppHelper::InstallLatencyTestClusterBroadcast(double startTime, uint32_t srcClus, uint32_t srcClusNodeId)
    // {
    //     Ptr<Node> srcNode = srcClus == GDT_CLUSTER ? m_fanet->GDTNode.Get(0) 
    //                             : m_fanet->clusters[srcClus].Get(srcClusNodeId);

    //     uint32_t destNodeId = srcNode->GetId();

    //     Ipv4Address clustBroadcastAddr = Ipv4Address(m_ipv4->clustersInterfaces[srcClus].GetAddress(srcClusNodeId).Get() | 0x000000FF);

    //     RunLatencyTest(srcNode, startTime, destNodeId, clustBroadcastAddr);
    // }

    // void FANETAppHelper::InstallLatencyTestNetworkBroadcast(double startTime, uint32_t srcClus, uint32_t srcClusNodeId)
    // {
    //     Ptr<Node> srcNode = srcClus == GDT_CLUSTER ? m_fanet->GDTNode.Get(0) 
    //                     : m_fanet->clusters[srcClus].Get(srcClusNodeId);
        
    //     uint32_t destNodeId = srcNode->GetId();

    //     RunLatencyTest(srcNode, startTime, destNodeId, NETWORK_BROADCAST);
    // }

    void FANETAppHelper::InstallRSSIUpdate(double startTime, double interval)
    {
        for (uint32_t i = 0; i < m_fanet->allNodes.GetN(); i++)
        {
            Ptr<FANETApplication> app = DynamicCast<FANETApplication>(m_fanet->allNodes.Get(i)->GetApplication(0));
            //app->netStatManager->m_rssiManager->UpdateRSSI(m_fanet->allNodes.Get(i), m_fanet->allNodes, interval, true);
        }
    }

    // void FANETAppHelper::InstallRSSITestP2P(double startTime, uint32_t srcClus, uint32_t srcClusNodeId, uint32_t destClus, uint32_t destClusNodeId)
    // {
    //     Ptr<Node> srcNode = srcClus == GDT_CLUSTER ? m_fanet->GDTNode.Get(0) 
    //                             : m_fanet->clusters[srcClus].Get(srcClusNodeId);

        
    //     Ptr<Node> destNode = destClus == GDT_CLUSTER ? m_fanet->GDTNode.Get(0) 
    //                             : m_fanet->clusters[destClus].Get(destClusNodeId);

    //     uint32_t destNodeId = destNode->GetId();

    //     Ipv4Address destAddr = destClus == GDT_CLUSTER ? m_ipv4->GDTInterface.GetAddress(0) 
    //                             : m_ipv4->clustersInterfaces[destClus].GetAddress(destClusNodeId); 

    //     RunRSSIRetrival(srcNode, startTime, destNodeId, destAddr);     
    // }

    // void FANETAppHelper::InstallRSSITestClusterBroadcast(double startTime, uint32_t srcClus, uint32_t srcClusNodeId)
    // {
    //     Ptr<Node> srcNode = srcClus == GDT_CLUSTER ? m_fanet->GDTNode.Get(0) 
    //                             : m_fanet->clusters[srcClus].Get(srcClusNodeId);

    //     uint32_t destNodeId = srcNode->GetId();

    //     if (srcClus == GDT_CLUSTER)
    //     {
    //         for (size_t i = 0; i < m_ipv4->clustersLinkInterfaces.size(); i++)
    //         {
    //             for (size_t j = 0; j < m_ipv4->clustersLinkInterfaces[i].size(); j++)
    //             {
    //                 if (!m_ipv4->clustersLinkInterfaces[i][j].Get(1).first->IsUp(1)) continue;
    //                 Ipv4Address addr = m_ipv4->clustersLinkInterfaces[i][j].GetAddress(1);
    //                 RunRSSIRetrival(srcNode, startTime, destNodeId, addr);
    //             }
    //         }
    //     }
    //     else {
    //         // If not GDT_CLUSTER, handle as before
    //         Ipv4Address clustBroadcastAddr = Ipv4Address(m_ipv4->clustersInterfaces[srcClus].GetAddress(srcClusNodeId).Get() | 0x000000FF);
    //         RunRSSIRetrival(srcNode, startTime, destNodeId, clustBroadcastAddr);
    //     }
    // }    

    // void FANETAppHelper::InstallRSSITestNetworkBroadcast(double startTime, uint32_t srcClus, uint32_t srcClusNodeId)
    // {
    //     Ptr<Node> srcNode = srcClus == GDT_CLUSTER ? m_fanet->GDTNode.Get(0) 
    //                     : m_fanet->clusters[srcClus].Get(srcClusNodeId);
        
    //     uint32_t destNodeId = srcNode->GetId();

    //     RunRSSIRetrival(srcNode, startTime, destNodeId, NETWORK_BROADCAST);
    // }

    void FANETAppHelper::RunPLRTest(Ptr<Node> node, double startTime, uint32_t destNodeId, Ipv4Address destAddr, uint32_t pktsToSend, double interval)
    {
        Ptr<FANETApplication> app = DynamicCast<FANETApplication>(node->GetApplication(0));
        if (app) app->netStatManager->m_plrManager->StartPLRTest(app, startTime, destNodeId, destAddr, pktsToSend, interval);
    }

    void FANETAppHelper::RunPLRQuery(Ptr<Node> node, double startTime, uint32_t destNodeId, Ipv4Address destAddr)
    {
        Ptr<FANETApplication> app = DynamicCast<FANETApplication>(node->GetApplication(0));
        if (app) app->netStatManager->m_plrManager->QueryNodePLRData(app, startTime, destNodeId, destAddr);
    }

    void FANETAppHelper::RunLatencyUpdate(Ptr<Node> node, double startTime, uint32_t destNodeId, Ipv4Address destAddr)
    {
        Ptr<FANETApplication> app = DynamicCast<FANETApplication>(node->GetApplication(0));
        if (app) app->netStatManager->m_latencyManager->MeasureLatencyToNode(app, startTime, destNodeId, destAddr);
    }    

    void FANETAppHelper::RunLatencyQuery(Ptr<Node> node, double startTime, uint32_t destNodeId, Ipv4Address destAddr)
    {
        Ptr<FANETApplication> app = DynamicCast<FANETApplication>(node->GetApplication(0));
        if (app) app->netStatManager->m_latencyManager->QueryNodeLatencyData(startTime, destNodeId, destAddr);
    }    

    void FANETAppHelper::RunRSSIRetrival(Ptr<Node> node, double startTime, uint32_t destNodeId, Ipv4Address destAddr)
    {
        Ptr<FANETApplication> app = DynamicCast<FANETApplication>(node->GetApplication(0));
        if (app) app->netStatManager->m_rssiManager->QueryNodeRssiData(app, startTime, node->GetId(), destAddr);
    }

    void FANETAppHelper::RunCongestionStatusRetrival(Ptr<Node> node, double startTime, uint32_t destNodeId, Ipv4Address destAddr)
    {
        Ptr<FANETApplication> app = DynamicCast<FANETApplication>(node->GetApplication(0));
        if (app) app->netStatManager->m_congestionManager->QueryNodeCongestionStatus(app, startTime, node->GetId(), destAddr);
    }

    void FANETAppHelper::RunTest(ServiceType service, Ptr<Node> node, double startTime, uint32_t destNodeId, Ipv4Address destAddr, 
                                    uint32_t pktsToSend, double interval)
    {
        switch (service)
        {
            case PLR: {
                RunPLRTest(node, startTime, destNodeId, destAddr, pktsToSend, interval);
                break;
            }

            case PLR_QUERY: {
                RunPLRQuery(node, startTime, destNodeId, destAddr);
                break;
            }
            
            case LATENCY_UPDATE: {
                RunLatencyUpdate(node, startTime, destNodeId, destAddr);
                break;
            }

            case LATENCY_QUERY: {
                RunLatencyQuery(node, startTime, destNodeId, destAddr);
                break;
            }

            case RSSI_QUERY: {
                RunRSSIRetrival(node, startTime, destNodeId, destAddr);
                break;
            }

            case CONGESTION_QUERY: {
                RunCongestionStatusRetrival(node, startTime, destNodeId, destAddr);
            }

            default: {
                NS_LOG_WARN("No such service");
            }
        }
    }
}