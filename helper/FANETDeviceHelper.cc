#include "FANETDeviceHelper.h"
#include "ns3/core-module.h"
#include "ns3/FANETMobilityHelper.h"
#include "ns3/FANETHeader.h"
#include <iostream>
#include "ns3/gdt-app.h"
#include "ns3/fanet-simulation-config.h"

namespace ns3
{
    NS_LOG_COMPONENT_DEFINE("FANETDeviceHelper");

    std::map<Mac48Address, uint32_t> g_macToNodeId;

    TypeId FANETDeviceHelper::GetTypeId()
    {
        static TypeId tid = 
            TypeId("ns3::FANETDeviceHelper")
                .SetParent<ns3::Object>()
                .AddConstructor<FANETDeviceHelper>();
        return tid;
    }

    // Constructor
    FANETDeviceHelper::FANETDeviceHelper() {
    }

    // Destructor
    FANETDeviceHelper::~FANETDeviceHelper() {

    }

    void FANETDeviceHelper::SetupGDTWifi(NodeContainer GDTNode)
    {
        FANETSimulationConfig* config = FANETSimulationConfig::GetInstance();
        wifi.SetStandard(config->deviceConfig.wifiStandard);
        //wifi.SetRemoteStationManager("ns3::ConstantRateWifiManager", "DataMode", StringValue("DsssRate11Mbps"), "ControlMode", StringValue("DsssRate11Mbps"));
        
        // Create a separate WiFi channel for the dedicated GDT WiFi device
        Ptr<PropagationDelayModel> delayModel = CreatePropDelayModel(config->deviceConfig.wifiChannelPropagationDelay);
        Ptr<PropagationLossModel> lossModel = CreatePropLossModel(config->deviceConfig.propagationLossModel1);
        if (config->deviceConfig.propagationLossModel2 != "nil")
        {
            lossModel->SetNext(CreatePropLossModel(config->deviceConfig.propagationLossModel2));
        }

        // Create and configure the channel
        Ptr<YansWifiChannel> wifiChannel = CreateObject<YansWifiChannel>();
        wifiChannel->SetPropagationLossModel(lossModel);
        wifiChannel->SetPropagationDelayModel(delayModel);

        // Setup the PHY layer for the GDT WiFi device
        YansWifiPhyHelper wifiPhyGDT;
        wifiPhyGDT.SetChannel(wifiChannel);

        wifiPhyGDT.Set("TxPowerStart", DoubleValue(config->deviceConfig.txPowerStart));
        wifiPhyGDT.Set("TxPowerEnd", DoubleValue(config->deviceConfig.txPowerEnd));
        wifiPhyGDT.Set("RxSensitivity", DoubleValue(config->deviceConfig.rxSensitivity));

        // Configure the MAC layer for AdHoc mode
        WifiMacHelper wifiMacAdHocGDT;
        wifiMacAdHocGDT.SetType(config->deviceConfig.macType, "Ssid", SsidValue(Ssid("GDT-WiFi")));

        // Install the WiFi device on the GDT node
        NetDeviceContainer gdtWiFiDevice = wifi.Install(wifiPhyGDT, wifiMacAdHocGDT, GDTNode.Get(0));

        // Store the new device
        this->GDTDevice = gdtWiFiDevice;
    }

    void FANETDeviceHelper::SetupClustersWifi(std::vector<NodeContainer> clusters) {
        // Ensure the WiFi standard is set
        FANETSimulationConfig* config = FANETSimulationConfig::GetInstance();
        wifi.SetStandard(config->deviceConfig.wifiStandard);
        //wifi.SetRemoteStationManager("ns3::ConstantRateWifiManager", "DataMode", StringValue("DsssRate11Mbps"), "ControlMode", StringValue("DsssRate11Mbps"));

        // Install WiFi devices for each cluster
        for (size_t i = 0; i < clusters.size(); i++) {
            
            // Create a unique Wi-Fi channel for this cluster
            Ptr<PropagationDelayModel> delayModel = CreatePropDelayModel(config->deviceConfig.wifiChannelPropagationDelay);
            Ptr<PropagationLossModel> lossModel = CreatePropLossModel(config->deviceConfig.propagationLossModel1);
            if (config->deviceConfig.propagationLossModel2 != "nil")
            {
                lossModel->SetNext(CreatePropLossModel(config->deviceConfig.propagationLossModel2));
            }
            // Create and configure the channel
            Ptr<YansWifiChannel> wifiChannel = CreateObject<YansWifiChannel>();
            wifiChannel->SetPropagationLossModel(lossModel);
            wifiChannel->SetPropagationDelayModel(delayModel);

            // Setup the PHY layer for this cluster with the unique channel
            YansWifiPhyHelper wifiPhyCluster;
            wifiPhyCluster.SetChannel(wifiChannel);
            

            // TODO: Change this to be able to be manually set by user
            wifiPhyCluster.Set("TxPowerStart", DoubleValue(config->deviceConfig.txPowerStart));
            wifiPhyCluster.Set("TxPowerEnd", DoubleValue(config->deviceConfig.txPowerEnd));
            wifiPhyCluster.Set("RxSensitivity", DoubleValue(config->deviceConfig.rxSensitivity));

            // Configure SSID for the cluster
            std::ostringstream ssidStream;
            ssidStream << "Cluster_" << i;
            std::string ssid = ssidStream.str();

            // Configure the MAC layer for AdHoc (for both GDT and CH)
            WifiMacHelper wifiMacCM;
            wifiMacCM.SetType(config->deviceConfig.macType, "Ssid", SsidValue(Ssid(ssid)));

            // Install WiFi devices on nodes in the current cluster
            NetDeviceContainer clusterDevices = wifi.Install(wifiPhyCluster, wifiMacCM, clusters[i]);
            clustersDevices.push_back(clusterDevices);
        }

        NS_LOG_DEBUG("Devices for intra-cluster communication installed on the nodes");
    }

    // Create the link for nodes to the GDT to prepare for dynamic assignment of CH during the simulation
    void FANETDeviceHelper::SetUpLinksWifi(Ptr<FANETTopologyHelper> fanet) {
        // Ensure the WiFi standard is set
        FANETSimulationConfig* config = FANETSimulationConfig::GetInstance();
        wifi.SetStandard(config->deviceConfig.wifiStandard);
        //wifi.SetRemoteStationManager("ns3::ConstantRateWifiManager", "DataMode", StringValue("DsssRate11Mbps"), "ControlMode", StringValue("DsssRate11Mbps"));

        for (size_t i = 0; i < fanet->clusters.size(); i++){
            std::vector<NetDeviceContainer> clusterLinks;
            this->clustersLinkDevices.push_back(clusterLinks);
        }

        // Iterate over each cluster, and create the link between each cluster's node and the GDT
        for (size_t i = 0; i < fanet->clusters.size(); i++) {
            // Iterate over each node in the cluster
            
            for (uint32_t j = 0; j < fanet->clusters[i].GetN(); j++)
            {
                
                // Create a separate WiFi channel for the link between cluster node and GDT 
                Ptr<PropagationDelayModel> delayModel = CreatePropDelayModel(config->deviceConfig.wifiChannelPropagationDelay);
                Ptr<PropagationLossModel> lossModel = CreatePropLossModel(config->deviceConfig.propagationLossModel1);
                if (config->deviceConfig.propagationLossModel2 != "nil")
                {
                    lossModel->SetNext(CreatePropLossModel(config->deviceConfig.propagationLossModel2));
                }
                // Create and configure the channel
                Ptr<YansWifiChannel> wifiChannel = CreateObject<YansWifiChannel>();
                wifiChannel->SetPropagationLossModel(lossModel);
                wifiChannel->SetPropagationDelayModel(delayModel);
                

                // Setup the PHY layer for CH-GDT links
                YansWifiPhyHelper wifiPhyLink;
                wifiPhyLink.SetChannel(wifiChannel);
                wifiPhyLink.Set("TxPowerStart", DoubleValue(config->deviceConfig.txPowerStart));
                wifiPhyLink.Set("TxPowerEnd", DoubleValue(config->deviceConfig.txPowerEnd));
                wifiPhyLink.Set("RxSensitivity", DoubleValue(config->deviceConfig.rxSensitivity));
                // Create a unique SSID for each CH-GDT pair
                std::ostringstream ssidStream;
                ssidStream << "Link_" << i << "_" << j;
                std::string ssid = ssidStream.str();

                // Configure the MAC layer for AdHoc (for both GDT and CH)
                WifiMacHelper wifiMacAdHoc;
                wifiMacAdHoc.SetType(config->deviceConfig.macType, "Ssid", SsidValue(Ssid(ssid)));

                // Install the WiFi device on the GDT node (AdHoc mode)
                NetDeviceContainer adhocDeviceGDT = wifi.Install(wifiPhyLink, wifiMacAdHoc, fanet->GDTNode.Get(0));  

                // Install the WiFi device on the CH node (AdHoc mode)
                NetDeviceContainer adhocDeviceClusterNode = wifi.Install(wifiPhyLink, wifiMacAdHoc, fanet->clusters[i].Get(j));

                // Combine the devices into a single container for this link
                NetDeviceContainer linkDevices;
                linkDevices.Add(adhocDeviceGDT);
                linkDevices.Add(adhocDeviceClusterNode);

                this->clustersLinkDevices[i].push_back(linkDevices);
            }
        }

        NS_LOG_DEBUG("Devices for GDT-Cluster communication installed on the nodes");
    }

    void FANETDeviceHelper::AssignTdmaSlots(NodeContainer nodes, Time cycleDuration){
        for (uint32_t i = 0; i < nodes.GetN(); ++i)
        {
            Ptr<Node> node = nodes.Get(i);
            
            // Iterate through all devices of this node
            for (uint32_t j = 0; j < node->GetNDevices(); ++j)
            {
                Ptr<WifiNetDevice> wifiDevice = DynamicCast<WifiNetDevice>(node->GetDevice(j));
                
                // Check if it's a valid WifiNetDevice
                if (wifiDevice)
                {
                    Ptr<TdmaWifiMac> tdmaMac = DynamicCast<TdmaWifiMac>(wifiDevice->GetMac());
                    
                    // Ensure that the device has a valid TDMA MAC
                    if (tdmaMac)
                    {
                        // Assign the TDMA slot for this device
                        tdmaMac->SetTdmaParameters(nodes.GetN(), cycleDuration, node->GetId());
                        
                        // Start TDMA for this device
                        tdmaMac->StartTdma();
                    }
                }
            }
        }

        NS_LOG_DEBUG("Slots allocated to each node for TDMA");
    }


    void FANETDeviceHelper::AssignClusterHeads(Ptr<FANETTopologyHelper> fanet, Ptr<FANETAddressHelper> ipv4, FANETAnimationHelper* anim)
    {
        for (size_t i = 0; i < fanet->clusters.size(); i++)
        {
            // Obtain the closest node of the cluster to the GDT 
            Ptr<Node> closestNode = FANETMobilityHelper::GetClosestNode(fanet->GDTNode.Get(0), fanet->clusters[i]);

            for (size_t j = 0; j < ipv4->clustersLinkInterfaces[i].size(); j++)
            {
                Ptr<Node> clusterNode = ipv4->clustersLinkInterfaces[i][j].Get(1).first->GetObject<Node>();

                // Find the closted node
                if (closestNode->GetId() == clusterNode->GetId())
                {
                    Ptr<Ipv4> gdtIpv4Ptr = ipv4->clustersLinkInterfaces[i][j].Get(0).first;
                    Ptr<Ipv4> clusterNodeIpv4Ptr = ipv4->clustersLinkInterfaces[i][j].Get(1).first;
                    uint32_t gdtInterfaceIndex = ipv4->clustersLinkInterfaces[i][j].Get(0).second;
                    uint32_t clusterNodeInterfaceIndex = ipv4->clustersLinkInterfaces[i][j].Get(1).second;

                    // update the Cluster Head addresses in GDT
                    Ptr<GDTApp> gdtApp = DynamicCast<GDTApp>(fanet->GDTNode.Get(0)->GetApplication(0));
                    gdtApp->CHAddresses.push_back(clusterNodeIpv4Ptr->GetAddress(clusterNodeInterfaceIndex, 0).GetLocal());

                    // Enable the link interfaces between gdt and the CH
                    gdtIpv4Ptr->SetUp(gdtInterfaceIndex);
                    clusterNodeIpv4Ptr->SetUp(clusterNodeInterfaceIndex);

                    // Storing the nodes in the link
                    fanet->CHNodes.push_back(clusterNode);
                    std::vector<Ptr<Node>> link;
                    link.push_back(fanet->GDTNode.Get(0));
                    link.push_back(clusterNode);
                    fanet->links.push_back(link);

                    // Storing the devices in the link
                    std::vector<Ptr<NetDevice>> linkDevice;
                    linkDevice.push_back(clustersLinkDevices[i][j].Get(0));
                    linkDevice.push_back(clustersLinkDevices[i][j].Get(1));
                    linksDevices.push_back(linkDevice);
                    
                    // Storing the interfaces in the link
                    std::vector<std::pair<Ptr<Ipv4>, uint32_t>> linkInterface;
                    linkInterface.push_back(ipv4->clustersLinkInterfaces[i][j].Get(0));
                    linkInterface.push_back(ipv4->clustersLinkInterfaces[i][j].Get(1));
                    ipv4->linksInterfaces.push_back(linkInterface);

                    NS_LOG_INFO("At time " << Simulator::Now().GetSeconds() << "s, Node " 
                          << clusterNode->GetId() << " selected as cluster head");

                    // Schedule to notify the application layer of the promotion
                    Simulator::ScheduleNow(&FANETDeviceHelper::NotifyCHStatusChange, this, clusterNode, "BECOME_CH");

                    break;
                }
            }
        }

        // Schedule the reassignment of cluster heads after the specified interval
        Simulator::Schedule(Seconds(FANETSimulationConfig::GetInstance()->deviceConfig.chUpdateInterval), &FANETDeviceHelper::ReassignClusterHeads, this, fanet, ipv4, anim);
    }

    void FANETDeviceHelper::ReassignClusterHeads(Ptr<FANETTopologyHelper> fanet, Ptr<FANETAddressHelper> ipv4, FANETAnimationHelper* anim)
    {

        for (size_t i = 0; i < fanet->clusters.size(); i++)
        {
            // Obtain the closest node of the cluster to the GDT 
            Ptr<Node> closestNode = FANETMobilityHelper::GetClosestNode(fanet->GDTNode.Get(0), fanet->clusters[i]);
            
            // Obtain the current CH
            Ptr<Node> clusterHeadNode = fanet->CHNodes[i];

            if (closestNode->GetId() != clusterHeadNode->GetId())
            {
                // Disable the previous link
                Ptr<Ipv4> curGdtIpv4Ptr = ipv4->linksInterfaces[i][0].first;
                Ptr<Ipv4> curCHIpv4Ptr = ipv4->linksInterfaces[i][1].first;
                uint32_t gdtInterfaceIndex = ipv4->linksInterfaces[i][0].second;
                uint32_t clusterNodeInterfaceIndex = ipv4->linksInterfaces[i][1].second;

                curGdtIpv4Ptr->SetDown(gdtInterfaceIndex);
                curCHIpv4Ptr->SetDown(clusterNodeInterfaceIndex);

                Simulator::ScheduleNow(&FANETDeviceHelper::NotifyCHStatusChange, this, clusterHeadNode, "STOP_CH");

                for (size_t j = 0; j < ipv4->clustersLinkInterfaces[i].size(); j++)
                {
                    Ptr<Node> clusterNode = ipv4->clustersLinkInterfaces[i][j].Get(1).first->GetObject<Node>();
                    // Loop through the clustersLinkInterfaces to find the appropriate index for the closest node
                    if (closestNode->GetId() == clusterNode->GetId())
                    {
                        // Enabling the interface of the node for the link to the GDT
                        Ptr<Ipv4> gdtIpv4Ptr = ipv4->clustersLinkInterfaces[i][j].Get(0).first;
                        Ptr<Ipv4> clusterNodeIpv4Ptr = ipv4->clustersLinkInterfaces[i][j].Get(1).first;
                        uint32_t gdtInterfaceIndex = ipv4->clustersLinkInterfaces[i][j].Get(0).second;
                        uint32_t clusterNodeInterfaceIndex = ipv4->clustersLinkInterfaces[i][j].Get(1).second;

                        gdtIpv4Ptr->SetUp(gdtInterfaceIndex);
                        clusterNodeIpv4Ptr->SetUp(clusterNodeInterfaceIndex);   
                        
                        Ptr<GDTApp> gdtApp = DynamicCast<GDTApp>(fanet->GDTNode.Get(0)->GetApplication(0));
                        gdtApp->CHAddresses[i] = clusterNodeIpv4Ptr->GetAddress(clusterNodeInterfaceIndex, 0).GetLocal();

                        // Storing the CH node,devices,interfaces in appropriate containers
                        fanet->CHNodes[i] = closestNode;

                        std::vector<Ptr<Node>> link;
                        link.push_back(fanet->GDTNode.Get(0));
                        link.push_back(clusterNode);
                        fanet->links[i].clear();
                        fanet->links[i] = link;

                        std::vector<Ptr<NetDevice>> linkDevice;
                        linkDevice.push_back(clustersLinkDevices[i][j].Get(0));
                        linkDevice.push_back(clustersLinkDevices[i][j].Get(1));
                        linksDevices[i].clear();
                        linksDevices[i] = linkDevice;
                        
                        std::vector<std::pair<Ptr<Ipv4>, uint32_t>> linkInterface;
                        linkInterface.push_back(ipv4->clustersLinkInterfaces[i][j].Get(0));
                        linkInterface.push_back(ipv4->clustersLinkInterfaces[i][j].Get(1));
                        ipv4->linksInterfaces[i].clear();
                        ipv4->linksInterfaces[i] = linkInterface;

                        NS_LOG_INFO("At time " << Simulator::Now().GetSeconds() << "s, Node " 
                          << clusterNode->GetId() << " reassigned as cluster head");

                        // Notify application layer of change in CH status
                        Simulator::ScheduleNow(&FANETDeviceHelper::NotifyCHStatusChange, this, clusterNode, "BECOME_CH");

                        break;
                    }
                }

            }
        }  

        anim->UpdateCHAnim(fanet->CHNodes);

        Simulator::Schedule(Seconds(FANETSimulationConfig::GetInstance()->deviceConfig.chUpdateInterval), &FANETDeviceHelper::ReassignClusterHeads, this, fanet, ipv4, anim);      
    }

    void FANETDeviceHelper::NotifyCHStatusChange(Ptr<Node> node, std::string status)
    {
        Ptr<Socket> socket = Socket::CreateSocket(node, UdpSocketFactory::GetTypeId());
        InetSocketAddress addr = InetSocketAddress(Ipv4Address("127.0.0.1"), 8080);

        FANETHeader header;
        header.SetNodeId(node->GetId());
        header.SetClusterId(999);
        header.SetType(HELLO);
        header.SetService(CH_PROMO);

        Ptr<Packet> packet = Create<Packet>((uint8_t*) status.c_str(), status.length());
        packet->AddHeader(header);

        socket->Connect(addr);
        socket->Send(packet);
        socket->Close();

        //NS_LOG_DEBUG("Node " << node->GetId() <<" notifying application of CH status change");
    }

    void FANETDeviceHelper::MapMacToNodeId(NodeContainer allNodes)
    {
        for (uint32_t i = 0; i < allNodes.GetN(); i++)
        {
            Ptr<Node> node = allNodes.Get(i);
            for (uint32_t j = 0; j < node->GetNDevices(); j++)
            {
                Ptr<NetDevice> device = node->GetDevice(j);
                Ptr<WifiNetDevice> wifiDev = DynamicCast<WifiNetDevice>(device);
                if (wifiDev)
                {
                    auto result = g_macToNodeId.insert({wifiDev->GetMac()->GetAddress(), node->GetId()});
                    if(!result.second)
                        NS_LOG_WARN("MAC address " << wifiDev->GetMac()->GetAddress() << " already mapped to Node ID " << result.first->second);
                }
            }
        }
    }

    int FANETDeviceHelper::GetNodeIdFromMac (Mac48Address mac)
    {
        auto it = g_macToNodeId.find(mac);
        if (it != g_macToNodeId.end()) {
            return it->second;  // This is the node ID
        } else {
            NS_LOG_WARN("MAC address not found in g_macToNodeId!");
            return -1;  // or some invalid value
        }
    }

    void FANETDeviceHelper::PrintMacAddresses(Ptr<Node> node) { 
        for (uint32_t i = 0; i < node->GetNDevices(); ++i) {
            Ptr<NetDevice> device = node->GetDevice(i);
            Ptr<WifiNetDevice> wifiDev = DynamicCast<WifiNetDevice>(device);
            if (wifiDev) {
                Mac48Address mac = wifiDev->GetMac()->GetAddress();
                std::cout << "Device " << i << " on Node " << node->GetId()
                        << " has MAC address: " << mac << std::endl;
            }
        }
    }

    void FANETDeviceHelper::PrintMacToNodeIdMap()
    {
        for (const auto& entry : g_macToNodeId)
        {
            std::cout << "Mac Address: " << entry.first << ", Node ID: " << entry.second << std::endl;
        }
    }

    Ptr<ns3::PropagationLossModel> FANETDeviceHelper::CreatePropLossModel(std::string model)
    {
        FANETSimulationConfig* config = FANETSimulationConfig::GetInstance();
        if (model == "ns3::FriisPropagationLossModel")
        {
            Ptr<FriisPropagationLossModel> lossModel = CreateObject<FriisPropagationLossModel>();
            FriisLossConfig friis = config->deviceConfig.friis;
            lossModel->SetFrequency(friis.frequency);
            lossModel->SetSystemLoss(friis.systemLoss);
            lossModel->SetMinLoss(friis.minLoss);
            return lossModel;
        }
        else if (model == "ns3::TwoRayGroundPropagationLossModel")
        {
            Ptr<TwoRayGroundPropagationLossModel> lossModel = CreateObject<TwoRayGroundPropagationLossModel>();
            TwoRayGroundLossConfig twoRayGround = config->deviceConfig.twoRayGround;
            lossModel->SetFrequency(twoRayGround.frequency);
            lossModel->SetSystemLoss(twoRayGround.systemLoss);
            lossModel->SetMinDistance(twoRayGround.minDistance);
            lossModel->SetHeightAboveZ(twoRayGround.heightAboveZ);
            return lossModel;
        }
        else if (model == "ns3::NakagamiPropagationLossModel")
        {
            Ptr<NakagamiPropagationLossModel> lossModel = CreateObject<NakagamiPropagationLossModel>();
            NakagamiLossConfig nakagami = config->deviceConfig.nakagami;
            // Set distance thresholds for the piecewise model
            lossModel->SetAttribute("Distance1", DoubleValue(nakagami.distance1));   // up to this, use m0
            lossModel->SetAttribute("Distance2", DoubleValue(nakagami.distance2));  // up to this, use m1; beyond this, use m2

            // Set the m parameters (fading severity)
            lossModel->SetAttribute("m0", DoubleValue(nakagami.m0));   // for d < Distance1
            lossModel->SetAttribute("m1", DoubleValue(nakagami.m1));  // for Distance1 <= d < Distance2
            lossModel->SetAttribute("m2", DoubleValue(nakagami.m2));  // for d >= Distance2

            return lossModel;
        } 
        else if (model == "ns3::LogDistancePropagationLossModel")
        {
            Ptr<LogDistancePropagationLossModel> lossModel = CreateObject<LogDistancePropagationLossModel>();
            LogDistanceLossConfig logDist = config->deviceConfig.logDist;
            lossModel->SetPathLossExponent(logDist.exponent);
            lossModel->SetReference(logDist.refDistance, logDist.refLoss);
            return lossModel;
        }
        else
            NS_FATAL_ERROR("Unsupported PropagationLossModel: " << model);
    }

    Ptr<ns3::PropagationDelayModel> FANETDeviceHelper::CreatePropDelayModel(std::string model)
    {
        FANETSimulationConfig* config = FANETSimulationConfig::GetInstance();
        if (model == "ns3::ConstantSpeedPropagationDelayModel")
        {
            Ptr<ConstantSpeedPropagationDelayModel> delayModel = CreateObject<ConstantSpeedPropagationDelayModel>();
            ConstSpeedDelayConfig constSpeed = config->deviceConfig.constSpeedDelayConfig;
            delayModel->SetSpeed(constSpeed.speed);
            return delayModel;
        }
        NS_FATAL_ERROR("Unsupported PropagationDelayModel: " << model);
    }
}


