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
        delete this->mobility;
    }

    void FANETSimulator::Setup()
    {
        this->fanet = CreateObject<FANETTopologyHelper>(nClusters, nClusterNodes);
        this->fanetDevices = CreateObject<FANETDeviceHelper>();
        this->router = CreateObject<FANETRoutingHelper>();
        this->ipv4 = CreateObject<FANETAddressHelper>();
        this->appHelper = CreateObject<FANETAppHelper>();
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
        this->mobility = new FANETMobilityHelper();
        mobility->ApplyMobilityWireless(this->fanet);
    }

    void FANETSimulator::InstallDevices()
    {
        this->fanetDevices->SetupGDTWifi(this->fanet->GDTNode);
        this->fanetDevices->SetupClustersWifi(this->fanet->clusters);
        this->fanetDevices->SetUpLinksWifi(this->fanet);
        this->fanetDevices->AssignTdmaSlots(this->fanet->allNodes, MilliSeconds(this->cycleDuration));
    }

    void FANETSimulator::SetRoutingProtocol()
    {
        this->router->InstallRoutingProtocol(this->fanet->allNodes);

    }

    void FANETSimulator::AssignAddress()
    {
        this->ipv4->SetBases(this->fanetDevices->GDTDevice,  this->fanetDevices->clustersDevices, this->fanetDevices->clustersLinkDevices);
    }

    void FANETSimulator::SetUpNetAnim()
    {
        this->anim = new FANETAnimationHelper(this->fileName);
        anim->SetMaxPktsPerTraceFile(5000000);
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

        this->appHelper->InstallRSSIUpdate(0.0, 5.0);

        //this->appHelper->InstallTestP2P(PLR, 5.0, GDT_CLUSTER, 0, 1, 0, 20, 0.5);
        //this->appHelper->InstallTestClusterBroadcast(PLR, 5.0, 0, 0, 20, 0.5);
        //this->appHelper->InstallTestNetworkBroadcast(PLR, 5.0, GDT_CLUSTER, 0, 20, 0.5);
        //this->appHelper->InstallTestP2P(LATENCY, 5.0, GDT_CLUSTER, 0, 1, 0);
        //this->appHelper->InstallTestClusterBroadcast(LATENCY, 5.0, 0, 0);
        //this->appHelper->InstallTestNetworkBroadcast(LATENCY, 5.0, GDT_CLUSTER, 0);
        //this->appHelper->InstallTestP2P(RSSI, 5.0, GDT_CLUSTER, 0, 1, 0);
        //this->appHelper->InstallTestClusterBroadcast(RSSI, 5.0, 0, 0);
        this->appHelper->InstallTestNetworkBroadcast(RSSI, 5.0, 0, 0);
        //this->appHelper->InstallTestP2P(CONGESTION, 5.0, GDT_CLUSTER, 0, 1, 0);
        //this->appHelper->InstallTestClusterBroadcast(CONGESTION, 5.0, 0, 0);
        //this->appHelper->InstallTestNetworkBroadcast(CONGESTION, 5.0, 1, 0);

        this->SetUpNetAnim();

        this->fanetDevices->AssignClusterHeads(this->fanet, this->ipv4, this->anim);

        // Ptr<Node> node = this->fanet->GDTNode.Get(0);
        // Ptr<FANETApplication> app = DynamicCast<FANETApplication>(node->GetApplication(0));
        // uint32_t nodeId = this->fanet->clusters[1].Get(0)->GetId();
        // Ipv4Address destAddr = this->ipv4->clustersInterfaces[1].GetAddress(0);
        // Ptr<FANETApplication> tarApp = DynamicCast<FANETApplication>(this->fanet->clusters[1].Get(0)->GetApplication(0));
        // app->m_rssiManager->ScheduleRSSIUpdate(tarApp, this->fanet->allNodes, 3.0, 5.0, true);
        // //Simulator::Schedule(Seconds(3.0), &RSSIManager::UpdateRSSI, app->m_rssiManager, this->fanet->clusters[1].Get(0), this->fanet->allNodes);
        // Simulator::Schedule(Seconds(5.0), &RSSIManager::SendRequest, app->m_rssiManager, app, nodeId, destAddr);
        // //app->m_latencyManager->StartTest(app, 10.0,nodeId, destAddr);

        // Ptr<Node> node = this->fanet->GDTNode.Get(0);
        // Ptr<FANETApplication> app = DynamicCast<FANETApplication>(node->GetApplication(0));
        // uint32_t nodeId = this->fanet->clusters[1].Get(0)->GetId();
        // Ipv4Address destAddress = this->ipv4->clustersInterfaces[1].GetAddress(0);
        // Simulator::Schedule(Seconds(5), &CongestionManager::SendRequest, app->m_congestionManager, app, nodeId, destAddress);
        //pp->m_congestionManager->SendRequest(app, nodeId, destAddress);

        this->anim->AnimateFANET(this->fanet);

        Simulator::Stop(Seconds(simDuration));
        Simulator::Run();
        Simulator::Destroy();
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

        router->SetAttribute("routingProtocol", EnumValue(routingProtocolMap[config["router"]["routingProtocol"].get<std::string>()]));
        
        ipv4->SetAttribute("baseNetworkAddress", Ipv4AddressValue(Ipv4Address(config["ipv4"]["baseNetworkAddress"].get<std::string>().c_str())));
        ipv4->SetAttribute("baseLinkAddress", Ipv4AddressValue(Ipv4Address(config["ipv4"]["baseLinkAddress"].get<std::string>().c_str())));
        ipv4->SetAttribute("baseSubnetMask", Ipv4MaskValue(Ipv4Mask(config["ipv4"]["baseSubnetMask"].get<std::string>().c_str())));

        appHelper->SetAttribute("clusterPort", UintegerValue(config["appData"]["clusterPort"]));
        appHelper->SetAttribute("gdtPort", UintegerValue(config["appData"]["gdtPort"]));
        appHelper->SetAttribute("pktProcDelay", UintegerValue(config["appData"]["pktProcDelay"]));
        appHelper->SetAttribute("pktSendDelay", UintegerValue(config["appData"]["pktSendDelay"]));
    }
}