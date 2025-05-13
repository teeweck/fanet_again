#include "FANETSimulator.h"
#include "ns3/applications-module.h"
#include "ns3/add-client.h"
#include "ns3/add-server.h"
#include "ns3/cluster-node-app.h"
#include "ns3/gdt-app.h"
#include "ns3/FANETAppHelper.h"
#include "ns3/json.hpp"

namespace ns3 
{

    NS_LOG_COMPONENT_DEFINE("FANETSimulator");

    using json = nlohmann::json;

    TypeId FANETSimulator::GetTypeId()
    {
        static TypeId tid = 
            TypeId("ns3::FANETSimulator")
                .SetParent<ns3::Object>()
                .AddConstructor<FANETSimulator>()
                .AddAttribute(  "nClusters",
                                "The number of clusters in the FANET Network",
                                UintegerValue(3),
                                MakeUintegerAccessor(&FANETSimulator::nClusters),
                                MakeUintegerChecker<uint32_t>())
                .AddAttribute(  "nClusterNodes",
                                "Space-separated list of number of nodes in each cluster: 'x1 y1 z1 x2 y2 z2 ...'",
                                StringValue("3 3 3"),
                                MakeStringAccessor(&FANETSimulator::nClusterNodesString),
                                MakeStringChecker())
                .AddAttribute(  "cycleDuration",
                                "Period of each cycle",
                                UintegerValue(200),
                                MakeUintegerAccessor(&FANETSimulator::cycleDuration),
                                MakeUintegerChecker<uint32_t>())
                .AddAttribute(  "filename",
                                "Output .xml file name for NetAnim",
                                StringValue("animation.xml"),
                                MakeStringAccessor(&FANETSimulator::fileName),
                                MakeStringChecker())
                .AddAttribute(  "simulationDuration",
                                "Duration of simulation",
                                DoubleValue(0.0),
                                MakeDoubleAccessor(&FANETSimulator::simDuration),
                                MakeDoubleChecker<double>());

        return tid;
    }

    FANETSimulator::FANETSimulator()
    {

    }

    FANETSimulator::~FANETSimulator()
    {
        //delete this->mobility;
    }

    void FANETSimulator::Setup()
    {
        this->fanet = CreateObject<FANETTopologyHelper>(nClusters, nClusterNodes);
        this->fanetDevices = CreateObject<FANETDeviceHelper>();
        this->router = CreateObject<FANETRoutingHelper>();
        this->ipv4 = CreateObject<FANETAddressHelper>();
        this->appHelper = CreateObject<FANETAppHelper>();
        this->mobility = CreateObject<FANETMobilityHelper>();
    }

    void FANETSimulator::GetNClusters()
    {
        std::cout << "Number of clusters to simulate: ";
        std::string input;
        std::getline(std::cin, input);  // Read input as a string

        this->nClusters = std::stoul(input);  // Convert string to uint32_t
    }

    void FANETSimulator::GetNClusterNodes()
    {
        std::string input;
        uint32_t temp;

        for (uint32_t i = 0; i < this->nClusters; i++)
        {
            std::cout << "Number of cluster nodes in Cluster " << i << ": ";
            std::getline(std::cin, input);

            temp = std::stoul(input);
            this->nClusterNodes.push_back(temp);
        }
    }

    void FANETSimulator::SetConstNClusterNodes(uint32_t nClusters, uint32_t nClusterNodes)
    {
        for (uint32_t i = 0; i < nClusters; i++)
            this->nClusterNodes.push_back(nClusterNodes);
    }

    void FANETSimulator::GetCycleDuration()
    {
        std::string input;
        uint32_t temp;

        std::cout << "Duration of each cycle for TDMA (ms) " << ": ";
        std::getline(std::cin, input);

        temp = std::stoul(input);
        this->cycleDuration = temp;
    }

    void FANETSimulator::GetSimulationDuration()
    {
        std::string input;
        double duration;

        std::cout << "Duration of simulation (s) : ";
        std::getline(std::cin, input);

        duration = std::stod(input);
        this->simDuration = duration;
    }

    void FANETSimulator::CreateNetwork()
    {
        
        //this->mobility = new FANETMobilityHelper();
        this->fanet->CreateFANET(this->nClusters, this->nClusterNodes);
    }

    void FANETSimulator::SetMobility()
    {
        mobility->ApplyMobilityWireless(this->fanet);
    }

    void FANETSimulator::InstallDevices()
    {
        this->fanetDevices->SetupGDTWifi(this->fanet->GDTNode);
        this->fanetDevices->SetupClustersWifi(this->fanet->clusters);
        this->fanetDevices->SetUpLinksWifi(this->fanet);
        this->fanetDevices->AssignTdmaSlots(this->fanet->allNodes, MilliSeconds(this->cycleDuration));

        FANETDeviceHelper::MapMacToNodeId(this->fanet->allNodes);
    }

    void FANETSimulator::SetRoutingProtocol()
    {
        this->router->InstallRoutingProtocol(this->fanet->allNodes);

    }

    void FANETSimulator::AssignAddress()
    {
        this->ipv4->SetBases(this->fanetDevices->GDTDevice,  this->fanetDevices->clustersDevices, this->fanetDevices->clustersLinkDevices);
        FANETAddressHelper::MapNodeIdtoIpv4(fanet->allNodes);
        FANETAddressHelper::MapIpv4ToNodeId(fanet->allNodes);
    }

    void FANETSimulator::SetUpNetAnim()
    {
        this->anim = new FANETAnimationHelper(this->fileName);
        anim->SetMaxPktsPerTraceFile(500000000);
    }

    void FANETSimulator::ParseClusterNodesString()
    {
        std::stringstream ss(nClusterNodesString);
        uint32_t value;
        while (ss >> value) nClusterNodes.push_back(value);

    }

    void FANETSimulator::InstallApplications()
    {
        this->appHelper->Setup(this->fanet, this->ipv4);
        this->appHelper->InstallBasicFanetApp(simDuration);
    }


    void FANETSimulator::RunSimulation()
    {
        ns3::PacketMetadata::Enable();

        //this->GetNClusters();

        //this->GetNClusterNodes();

        //this->GetCycleDuration();

        //this->GetSimulationDuration();

        this->CreateNetwork();

        this->SetMobility();

        this->InstallDevices();

        this->SetRoutingProtocol();

        this->AssignAddress();

        this->InstallApplications();

        //this->appHelper->InstallPLRTestNetworkBroadcast(3.0, 20, 0.5, 0, 0);
        //this->appHelper->InstallPLRTestClusterBroadcast(3.0, 20, 0.5, 1, 2);
        //this->appHelper->InstallPLRTestP2P(3.0, 20, 0.5, 2, 1, 0, 2);

        //this->appHelper->InstallLatencyTestNetworkBroadcast(3.0, 2, 0);
        //this->appHelper->InstallLatencyTestClusterBroadcast(3.0, 0, 0);
        //this->appHelper->InstallLatencyTestP2P(3.0, GDT_CLUSTER, 0, 1, 2);

        //this->appHelper->InstallRSSITestP2P(5.0, GDT_CLUSTER, 0, 1, 0);
        //this->appHelper->InstallRSSITestClusterBroadcast(5.0, 1, 0);
        //this->appHelper->InstallRSSITestNetworkBroadcast(5.0, GDT_CLUSTER, 0);

        //this->appHelper->InstallRSSIUpdate(0.0, 5.0);

        //this->appHelper->InstallTestP2P(PLR, 0.0, GDT_CLUSTER, 0, 1, 2, 20, 0.15);
        //this->appHelper->InstallTestP2P(PLR_QUERY, 7.0, 0, 0, 0, 2);
        // this->appHelper->InstallTestClusterBroadcast(PLR, 0.0, 2, 0, 20, 0.2);
        
        //this->appHelper->InstallTestNetworkBroadcast(PLR, 0.0, 0, 0, 20, 0.1);
        //this->appHelper->InstallTestNetworkBroadcast(PLR_QUERY, 7, 0, 0, 20, 0.1);
        //
        //this->appHelper->InstallTestClusterBroadcast(LATENCY, 2.0, 0, 0);
        // this->appHelper->InstallTestClusterBroadcast(LATENCY, 2.0, 0, 1);
        //
        
        //this->appHelper->InstallTestNetworkBroadcast(LATENCY, 5.0, GDT_CLUSTER, 0);
        //this->appHelper->InstallTestP2P(RSSI, 5.0, GDT_CLUSTER, 0, 1, 0);
        
        //this->appHelper->InstallTestNetworkBroadcast(RSSI, 5.0, GDT_CLUSTER, 0);
        //this->appHelper->InstallTestP2P(CONGESTION, 5.0, GDT_CLUSTER, 0, 1, 0);
        // this->appHelper->InstallTestClusterBroadcast(CONGESTION, 2.0, 0, 0);
        // this->appHelper->InstallTestClusterBroadcast(CONGESTION, 4.0, 0, 0);
        //this->appHelper->InstallTestNetworkBroadcast(CONGESTION, 5.0, 0, 0);

        // Ptr<Node> node = this->fanet->clusters[0].Get(0);
        // Ptr<FANETApplication> app = DynamicCast<FANETApplication>(node->GetApplication(0));
        // app->netStatManager->StartNetStat(7.0);

        // node = this->fanet->clusters[1].Get(1);
        // Ptr<FANETApplication> app2 = DynamicCast<FANETApplication>(node->GetApplication(0));
        // app2->netStatManager->StartNetStat(7.0);

        //FANETDeviceHelper::PrintMacAddresses(fanet->GDTNode.Get(0));

        // this->appHelper->InstallTestP2P(LATENCY_UPDATE, 5.0, 0, 0, 0, 2);
        // this->appHelper->InstallTestClusterBroadcast(LATENCY_UPDATE, 1.0, 0, 2);

        // Ptr<GDTApp> gdtApp = DynamicCast<GDTApp>(fanet->GDTNode.Get(0)->GetApplication(0));
        // Simulator::Schedule(Seconds(20.5), &GDTApp::SendPacketToClusterHeads, gdtApp, ipv4->CHAddresses);

        // Ptr<GDTApp> gdtApp = DynamicCast<GDTApp>(fanet->GDTNode.Get(0)->GetApplication(0));
        // Ptr<FANETApplication> app =  DynamicCast<FANETApplication>(fanet->GDTNode.Get(0)->GetApplication(0));

        // this->appHelper->InstallTestClusterBroadcast(LATENCY_UPDATE, 1, 0, 2);
        // this->appHelper->InstallTestClusterBroadcast(LATENCY_UPDATE, 1, 0, 0);
        // this->appHelper->InstallTestClusterBroadcast(LATENCY_UPDATE, 1, 0, 1);
        // gdtApp->netStatManager->m_latencyManager->MeasureLatencyToNode(app, 1.0, 0, Ipv4Address("0.0.0.0"));

        // this->appHelper->InstallTestClusterBroadcast(PLR, 1, 0, 2, 20, 0.1);
        // this->appHelper->InstallTestClusterBroadcast(PLR, 1, 0, 0, 20, 0.1);
        // this->appHelper->InstallTestClusterBroadcast(PLR, 1, 0, 1, 20, 0.1);
        // gdtApp->netStatManager->m_plrManager->StartPLRTest(app, 1.0, 0, Ipv4Address("0.0.0.0"), 20, 0.1);

        // this->appHelper->InstallTestClusterBroadcast(LATENCY_QUERY, 3.0, 0, 2);
        // this->appHelper->InstallTestClusterBroadcast(PLR_QUERY, 7.0, 0, 2);


        // gdtApp->netStatManager->m_congestionManager->QueryNodeCongestionStatus(app, 19.5, 0, Ipv4Address("0.0.0.0"));
        // gdtApp->netStatManager->m_latencyManager->QueryNodeLatencyData(15.5, 0, Ipv4Address("0.0.0.0"));
        // gdtApp->netStatManager->m_plrManager->QueryNodePLRData(app, 15.5, 0, Ipv4Address("0.0.0.0"));
        // gdtApp->netStatManager->m_rssiManager->QueryNodeRssiData(app, 15.5, 0, Ipv4Address("0.0.0.0"));
        
        
        // this->appHelper->InstallTestClusterBroadcast(PLR_QUERY, 15, 0, 2);
        // this->appHelper->InstallTestClusterBroadcast(LATENCY_QUERY, 15, 0, 2);
        // this->appHelper->InstallTestClusterBroadcast(RSSI_QUERY, 15, 0, 2);
    // this->appHelper->InstallTestClusterBroadcast(CONGESTION_QUERY, 15, 0, 2);

        this->SetUpNetAnim();

        this->fanetDevices->AssignClusterHeads(this->fanet, this->ipv4, this->anim);

        this->anim->AnimateFANET(this->fanet);

        Ptr<FANETApplication> app =  DynamicCast<FANETApplication>(fanet->GDTNode.Get(0)->GetApplication(0));
        // Simulator::Schedule(Seconds(45.0), &NetworkStatisticInfo::PrintNetworkStatistics, app->netStatManager->m_networkStatisticInfo);
        // app->netStatManager->m_netstatCollectionManager->StartGatherNetstat(10, 15);

        Simulator::Schedule(Seconds(39.5), &NetworkStatisticInfo::PrintNetworkStatistics, app->netStatManager->m_networkStatisticInfo);
        // Simulator::Schedule(Seconds(20.0), &NetworkStatisticInfo::PrintNetworkStatistics, app->netStatManager->m_networkStatisticInfo);
        // for (uint32_t i = 0; i < fanet->allNodes.GetN(); i++)
        // {
        //     Ptr<FANETApplication> app = DynamicCast<FANETApplication>(fanet->allNodes.Get(i)->GetApplication(0));
        //     Simulator::Schedule(Seconds(20), &NetworkStatisticInfo::PrintStatistics, app->netStatManager->m_networkStatisticInfo);
        //     //Simulator::Schedule(Seconds(6.5), &NetworkStatisticInfo::PrintLatency, app->netStatManager->m_networkStatisticInfo);

        // }

        Simulator::Stop(Seconds(simDuration));
        Simulator::Run();
        Simulator::Destroy();

        std::cout << "Press Enter to display statistics..." << std::endl;
        std::cin.get();  // Waits until Enter is pressed

        NS_LOG_UNCOND(FANETCommunication::byteTracker.GetBytesSentStatistic());
        PLRManager::m_plrTracker.PrintStats();
        LatencyManager::m_rttTracker.PrintStats();
        RSSIManager::m_rssiTracker.PrintStats();
        CongestionManager::m_congestionStatusTracker.PrintStats();
        PLRManager::m_plrTracker.AppendStatisticsToCSV(nClusters, nClusterNodesString, "plr.csv");
        LatencyManager::m_rttTracker.AppendStatisticsToCSV(nClusters, nClusterNodesString, "rtt.csv");
        RSSIManager::m_rssiTracker.AppendStatisticsToCSV(nClusters, nClusterNodesString, "rssi.csv");
        CongestionManager::m_congestionStatusTracker.AppendStatisticsToCSV(nClusters, nClusterNodesString, "congestion.csv");
        FANETCommunication::byteTracker.AppendStatisticToCSV(nClusters, nClusterNodesString, "bytes.csv", "KB");
        



        //FANETCommunication::byteTracker.AppendStatisticToCSV(nClusters, nClusterNodes[0], "incrementClusterNodes.csv");
    }

    void FANETSimulator::SetupSimulation(std::string jsonFilePath)
    {
        std::ifstream file(jsonFilePath);
        json config;
        file >> config;

        Setup();
        SetAttribute("nClusters", UintegerValue(config["nClusters"]));
        SetAttribute("nClusterNodes", StringValue(config["nClusterNodes"].get<std::string>()));
        ParseClusterNodesString();
        SetAttribute("cycleDuration", UintegerValue(config["cycleDuration"]));
        SetAttribute("filename", StringValue(config["filename"].get<std::string>()));
        SetAttribute("simulationDuration", DoubleValue(config["simulationDuration"]));
 
        fanetDevices->SetAttribute("chUpdateInterval", DoubleValue(config["fanetDevices"]["chUpdateInterval"]));
        fanetDevices->SetAttribute("clusterWifiStandard", EnumValue(wifiStandardMap[config["fanetDevices"]["clusterWifiStandard"].get<std::string>()]));
        fanetDevices->SetAttribute("clusterWifiChannelPropagationDelay", StringValue(config["fanetDevices"]["clusterWifiChannelPropagationDelay"].get<std::string>()));
        fanetDevices->SetAttribute("clusterPropagationLossModel", StringValue(config["fanetDevices"]["clusterPropagationLossModel"].get<std::string>()));
        fanetDevices->SetAttribute("clusterMacType", StringValue(config["fanetDevices"]["clusterMacType"].get<std::string>()));
        fanetDevices->SetAttribute("linkWifiStandard", EnumValue(wifiStandardMap[config["fanetDevices"]["linkWifiStandard"].get<std::string>()]));
        fanetDevices->SetAttribute("linkWifiChannelPropagationDelay", StringValue(config["fanetDevices"]["linkWifiChannelPropagationDelay"].get<std::string>()));
        fanetDevices->SetAttribute("linkPropagationLossModel", StringValue(config["fanetDevices"]["linkPropagationLossModel"].get<std::string>()));
        fanetDevices->SetAttribute("linkMacType", StringValue(config["fanetDevices"]["linkMacType"].get<std::string>()));
        fanetDevices->SetAttribute("txPowerStart", DoubleValue(config["fanetDevices"]["txPowerStart"]));
        fanetDevices->SetAttribute("txPowerEnd", DoubleValue(config["fanetDevices"]["txPowerEnd"]));

        mobility->SetAttribute("centerX", DoubleValue(config["mobility"]["centerX"]));
        mobility->SetAttribute("centerY", DoubleValue(config["mobility"]["centerY"]));

        router->SetAttribute("routingProtocol", EnumValue(routingProtocolMap[config["router"]["routingProtocol"].get<std::string>()]));
        
        ipv4->SetAttribute("baseNetworkAddress", Ipv4AddressValue(Ipv4Address(config["ipv4"]["baseNetworkAddress"].get<std::string>().c_str())));
        ipv4->SetAttribute("baseLinkAddress", Ipv4AddressValue(Ipv4Address(config["ipv4"]["baseLinkAddress"].get<std::string>().c_str())));
        ipv4->SetAttribute("baseSubnetMask", Ipv4MaskValue(Ipv4Mask(config["ipv4"]["baseSubnetMask"].get<std::string>().c_str())));

        appHelper->SetAttribute("clusterPort", UintegerValue(config["appData"]["clusterPort"]));
        appHelper->SetAttribute("gdtPort", UintegerValue(config["appData"]["gdtPort"]));
        appHelper->SetAttribute("pktProcDelay", UintegerValue(config["appData"]["pktProcDelay"]));
        appHelper->SetAttribute("pktSendDelay", UintegerValue(config["appData"]["pktSendDelay"]));

        appHelper->SetAttribute("interval", DoubleValue(config["networkStatistics"]["interval"]));
        appHelper->SetAttribute("timeout", DoubleValue(config["networkStatistics"]["timeout"]));
        appHelper->SetAttribute("maxRetries", UintegerValue(config["networkStatistics"]["maxRetries"]));
        appHelper->SetAttribute("txPower", DoubleValue(config["networkStatistics"]["txPower"]));
        appHelper->SetAttribute("congestionThreshold", UintegerValue(config["networkStatistics"]["congestionThreshold"]));
        appHelper->SetAttribute("nNodes", UintegerValue(config["nNodes"]));
        appHelper->SetAttribute("plrDataPktToSend", UintegerValue(config["networkStatistics"]["plrDataPktToSend"]));
        appHelper->SetAttribute("plrDataPktInterval", DoubleValue(config["networkStatistics"]["plrDataPktInterval"]));
    }
}

void PrintAllRSSI(const NodeContainer& nodes)
{
    for (uint32_t i = 0; i < nodes.GetN(); i++)
    {
        Ptr<FANETApplication> app = DynamicCast<FANETApplication>(nodes.Get(i)->GetApplication(0));
        if (app && app->netStatManager && app->netStatManager->m_networkStatisticInfo)
        {
            app->netStatManager->m_networkStatisticInfo->PrintRSSI();
        }
        else
        {
            std::cout << "Null pointer at Node " << nodes.Get(i)->GetId() << std::endl;
        }
    }
}
