#include "FANETAppHelper.h"

#include "ns3/wifi-net-device.h"

namespace ns3
{
    NS_LOG_COMPONENT_DEFINE("FANETAppHelper");

    class LatencyManager;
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
                                MakeUintegerChecker<uint32_t>());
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
                app->EnableInfoLog();
                app->packetProcessor->SetAttribute("pktSendDelay", UintegerValue(m_pktSendDelay));
                app->packetProcessor->SetAttribute("pktProcDelay", UintegerValue(m_pktProcDelay));
                app->m_plrManager->Setup(m_fanet->allNodes.GetN());
                app->m_latencyManager->Setup(m_fanet->allNodes.GetN(), 2.0, 3);
                app->m_rssiManager->Setup(20.0, m_fanet->allNodes.GetN());
                Ptr<WifiNetDevice> netDevice = DynamicCast<WifiNetDevice>(app->GetNode()->GetDevice(0));
                Ptr<TdmaWifiMac> mac;
                if (netDevice) mac = DynamicCast<TdmaWifiMac>(netDevice->GetMac());
                app->m_congestionManager->Setup(m_fanet->allNodes.GetN(), mac, 10);
            }     
        );

        for (size_t i = 0; i < m_fanet->clusters.size(); i++)
        {
            for (uint32_t j = 0; j < m_fanet->clusters[i].GetN(); j++)
            {
                InstallApplication<ClusterNodeApp>(
                    m_fanet->clusters[i].Get(j), 0.0, simDuration,
                    [this, i](Ptr<ClusterNodeApp> app) {
                        app->SetUp(m_ipv4->GDTInterface.GetAddress(0), m_clusterPort, i, m_ipv4->GetClusterBaseIP(i));
                        app->packetProcessor->SetAttribute("pktProcDelay", UintegerValue(m_pktProcDelay));
                        app->packetProcessor->SetAttribute("pktSendDelay", UintegerValue(m_pktSendDelay));
                        app->m_plrManager->Setup(m_fanet->allNodes.GetN());  
                        app->m_latencyManager->Setup(m_fanet->allNodes.GetN(), 2.0, 3); 
                        app->m_rssiManager->Setup(20.0, m_fanet->allNodes.GetN());
                        app->EnableInfoLog();
                        Ptr<WifiNetDevice> netDevice = DynamicCast<WifiNetDevice>(app->GetNode()->GetDevice(0));
                        Ptr<TdmaWifiMac> mac;
                        if (netDevice) mac = DynamicCast<TdmaWifiMac>(netDevice->GetMac());
                        app->m_congestionManager->Setup(m_fanet->allNodes.GetN(), mac, 10);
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
            app->m_rssiManager->UpdateRSSI(m_fanet->allNodes.Get(i), m_fanet->allNodes, interval, true);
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
        if (app) app->m_plrManager->StartTest(app, startTime, destNodeId, destAddr, pktsToSend, interval);
    }

    void FANETAppHelper::RunLatencyTest(Ptr<Node> node, double startTime, uint32_t destNodeId, Ipv4Address destAddr)
    {
        Ptr<FANETApplication> app = DynamicCast<FANETApplication>(node->GetApplication(0));
        if (app) app->m_latencyManager->StartTest(app, startTime, destNodeId, destAddr);
    }    

    void FANETAppHelper::RunRSSIRetrival(Ptr<Node> node, double startTime, uint32_t destNodeId, Ipv4Address destAddr)
    {
        Ptr<FANETApplication> app = DynamicCast<FANETApplication>(node->GetApplication(0));
        if (app) app->m_rssiManager->StartTest(app, startTime, node->GetId(), destAddr);
    }

    void FANETAppHelper::RunCongestionStatusRetrival(Ptr<Node> node, double startTime, uint32_t destNodeId, Ipv4Address destAddr)
    {
        Ptr<FANETApplication> app = DynamicCast<FANETApplication>(node->GetApplication(0));
        if (app) app->m_congestionManager->StartTest(app, startTime, node->GetId(), destAddr);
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
            
            case LATENCY: {
                RunLatencyTest(node, startTime, destNodeId, destAddr);
                break;
            }

            case RSSI: {
                RunRSSIRetrival(node, startTime, destNodeId, destAddr);
                break;
            }

            case CONGESTION: {
                RunCongestionStatusRetrival(node, startTime, destNodeId, destAddr);
            }

            default: {
                NS_LOG_WARN("No such service");
            }
        }
    }
}