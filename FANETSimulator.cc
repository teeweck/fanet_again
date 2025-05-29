#include "FANETSimulator.h"
#include "ns3/applications-module.h"
#include "ns3/add-client.h"
#include "ns3/add-server.h"
#include "ns3/cluster-node-app.h"
#include "ns3/gdt-app.h"
#include "ns3/FANETAppHelper.h"
#include "ns3/fanet-simulation-config.h"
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
                .AddConstructor<FANETSimulator>();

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
        this->fanet = CreateObject<FANETTopologyHelper>(configInstance->baseConfig.nClusters, configInstance->baseConfig.nClusterNodes);
        this->fanetDevices = CreateObject<FANETDeviceHelper>();
        this->router = CreateObject<FANETRoutingHelper>();
        this->ipv4 = CreateObject<FANETAddressHelper>();
        this->appHelper = CreateObject<FANETAppHelper>();
        this->mobility = CreateObject<FANETMobilityHelper>();
    }

    void FANETSimulator::CreateNetwork()
    {
        
        //this->mobility = new FANETMobilityHelper();
        this->fanet->CreateFANET(configInstance->baseConfig.nClusters, configInstance->baseConfig.nClusterNodes);
    }

    void FANETSimulator::SetMobility()
    {
        mobility->ApplyMobilityWireless(this->fanet);
    }

    void FANETSimulator::InstallDevices()
    {
        //this->fanetDevices->Setup(FANETSimulationConfig::GetInstance()->deviceConfig);
        this->fanetDevices->SetupGDTWifi(this->fanet->GDTNode);
        this->fanetDevices->SetupClustersWifi(this->fanet->clusters);
        this->fanetDevices->SetUpLinksWifi(this->fanet);
        this->fanetDevices->AssignTdmaSlots(this->fanet->allNodes, MilliSeconds(configInstance->baseConfig.cycleDuration));

        FANETDeviceHelper::MapMacToNodeId(this->fanet->allNodes);
    }

    void FANETSimulator::SetRoutingProtocol()
    {
        this->router->SetRoutingProtocol(FANETSimulationConfig::GetInstance()->routingProtocol);
        this->router->InstallRoutingProtocol(this->fanet->allNodes);
    }

    void FANETSimulator::AssignAddress()
    {
        this->ipv4->SetUp(configInstance->baseNetworkAddress, configInstance->baseLinkAddress, configInstance->baseSubnetMask);
        this->ipv4->SetBases(this->fanetDevices->GDTDevice,  this->fanetDevices->clustersDevices, this->fanetDevices->clustersLinkDevices);
        FANETAddressHelper::MapNodeIdtoIpv4(fanet->allNodes);
        FANETAddressHelper::MapIpv4ToNodeId(fanet->allNodes);
    }

    void FANETSimulator::SetUpNetAnim()
    {
        this->anim = new FANETAnimationHelper(configInstance->baseConfig.netanimFilename);
        anim->SetMaxPktsPerTraceFile(500000000);
    }

    void FANETSimulator::InstallApplications()
    {
        this->appHelper->Setup(this->fanet, this->ipv4);
        this->appHelper->InstallBasicFanetApp(configInstance->baseConfig.simulationDuration);
    }


    void FANETSimulator::RunSimulation()
    {
        ns3::PacketMetadata::Enable();

        this->CreateNetwork();

        this->SetMobility();

        this->InstallDevices();

        this->SetRoutingProtocol();

        this->AssignAddress();

        this->InstallApplications();

        this->SetUpNetAnim();

        this->fanetDevices->AssignClusterHeads(this->fanet, this->ipv4, this->anim);

        this->anim->AnimateFANET(this->fanet);

        Ptr<GDTApp> app = DynamicCast<GDTApp>(fanet->GDTNode.Get(0)->GetApplication(0));
        Simulator::Schedule(Seconds(39.5), &NetworkStatisticInfo::PrintNetworkStatistics, app->netStatManager->m_networkStatisticInfo);

        Simulator::Stop(Seconds(configInstance->baseConfig.simulationDuration));
        Simulator::Run();

        std::cout << "Press Enter to display statistics..." << std::endl;
        std::cin.get();  // Waits until Enter is pressed

        NS_LOG_UNCOND(FANETCommunication::byteTracker.GetBytesSentStatistic());
        PLRManager::m_plrTracker.PrintStats();
        LatencyManager::m_rttTracker.PrintStats();
        RSSIManager::m_rssiTracker.PrintStats();
        CongestionManager::m_congestionStatusTracker.PrintStats();

        FANETSimulationConfig* config = FANETSimulationConfig::GetInstance();
        if (config->simulationStatisticConfig.enableDataSaving)
        {
            PLRManager::m_plrTracker.AppendStatisticsToCSV(config->baseConfig.nClusters, config->baseConfig.nClusterNodesStr, config->simulationStatisticConfig.plrTrackerConfig.filename);
            LatencyManager::m_rttTracker.AppendStatisticsToCSV(config->baseConfig.nClusters, config->baseConfig.nClusterNodesStr, config->simulationStatisticConfig.rttTrackerConfig.filename);
            RSSIManager::m_rssiTracker.AppendStatisticsToCSV(config->baseConfig.nClusters, config->baseConfig.nClusterNodesStr, config->simulationStatisticConfig.rssiTrackerConfig.filename);
            CongestionManager::m_congestionStatusTracker.AppendStatisticsToCSV(config->baseConfig.nClusters, config->baseConfig.nClusterNodesStr, config->simulationStatisticConfig.congestionTrackerConfig.filename);
            FANETCommunication::byteTracker.AppendStatisticToCSV(config->baseConfig.nClusters, config->baseConfig.nClusterNodesStr, config->simulationStatisticConfig.byteTrackerConfig.filename, config->simulationStatisticConfig.byteTrackerConfig.units);
        }
        
        Simulator::Destroy();
    }

    void FANETSimulator::SetupSimulation(std::string jsonFilePath)
    {
        configInstance = FANETSimulationConfig::GetInstance();
        configInstance->LoadFromJson(jsonFilePath);

        std::ifstream file(jsonFilePath);
        json config;
        file >> config;

        Setup();
    }
}

