#include "FANETAddressHelper.h"

namespace ns3
{
    NS_LOG_COMPONENT_DEFINE("FANETAddressHelper");

    std::map<uint32_t, Ipv4Address> g_ipv4ToNodeId;
    std::map<Ipv4Address, uint32_t> g_nodeIdFromIpv4;

    
    FANETAddressHelper::FANETAddressHelper(){
        
    }

    FANETAddressHelper::FANETAddressHelper(Ipv4Address network, Ipv4Address linkNetwork, Ipv4Mask mask)
        : network(network), linkNetwork(linkNetwork), mask(mask)
    {

    }

    void FANETAddressHelper::SetUp(Ipv4Address network, Ipv4Address linkNetwork, Ipv4Mask mask, uint32_t nClusters){
        this->network = network;
        this->linkNetwork = linkNetwork;
        this->mask = mask;
    }

    FANETAddressHelper::~FANETAddressHelper(){

    }

    TypeId FANETAddressHelper::GetTypeId()
    {
        static TypeId tid =
            TypeId("ns3::FANETAddressHelper")
                .SetParent<ns3::Object>()
                .AddConstructor<FANETAddressHelper>()
                .AddAttribute(  "baseNetworkAddress",
                                "Base Network Address for the simulator to set the IP for the entire fanet",
                                Ipv4AddressValue(Ipv4Address("0.0.0.0")),
                                MakeIpv4AddressAccessor(&FANETAddressHelper::network),
                                MakeIpv4AddressChecker())
                .AddAttribute(  "baseLinkAddress",
                                "Base link Address for the simulator to set the IP for the links",
                                Ipv4AddressValue(Ipv4Address("0.0.0.0")),
                                MakeIpv4AddressAccessor(&FANETAddressHelper::linkNetwork),
                                MakeIpv4AddressChecker())
                .AddAttribute(  "baseSubnetMask",
                                "Subnet mask to be used for the network",
                                Ipv4MaskValue(Ipv4Mask("255.255.255.255")),
                                MakeIpv4MaskAccessor(&FANETAddressHelper::mask),
                                MakeIpv4MaskChecker());

        return tid;
    }

    void FANETAddressHelper::IncrementNetwork( Ipv4Address& network ){
        uint32_t address = network.Get();

        // Extract the octets
        uint8_t octet1 = (address >> 24) & 0xFF;
        uint8_t octet2 = (address >> 16) & 0xFF;
        uint8_t octet3 = (address >> 8) & 0xFF;
        uint8_t octet4 = address & 0xFF;

        // Increment the third octet
        octet3++;   

        // Reconstruct the IP address with last octet set to 0
        network = Ipv4Address((octet1 << 24) | (octet2 << 16) | (octet3 << 8) | 0);   

        return;
    }

    // void FANETAddressHelper::SetBases(std::vector<NetDeviceContainer> clustersDevices, std::vector<NetDeviceContainer> GDTtoCHLinksDevices){
    //     for (size_t i = 0; i < clustersDevices.size(); i++){
    //         ipv4.SetBase(network, mask);
    //         Ipv4InterfaceContainer clusterInterface = ipv4.Assign(clustersDevices[i]);
    //         clustersInterfaces.push_back(clusterInterface);
    //         IncrementNetwork();
    //     }

    //     for (size_t i = 0; i < GDTtoCHLinksDevices.size(); i++){
    //         ipv4.SetBase(network, mask);
    //         Ipv4InterfaceContainer linkInterface = ipv4.Assign(GDTtoCHLinksDevices[i]);
    //         GDTtoCHLinksInterfaces.push_back(linkInterface);  
    //         IncrementNetwork();
    //     }

    //     Ipv4GlobalRoutingHelper::PopulateRoutingTables();
    // }

    void FANETAddressHelper::SetBases(NetDeviceContainer GDTDevice, std::vector<NetDeviceContainer> clustersDevices, std::vector<std::vector<NetDeviceContainer>> clustersLinkDevices)
    {
       // Setup the common interface on GDT that all cluster nodes can use to communicate with the GDT
        ipv4.SetBase(network, mask);
        IncrementNetwork(network);
        this->GDTInterface = ipv4.Assign(GDTDevice);
        
        for (size_t i = 0; i < clustersDevices.size(); i++){
            // Setup the interfaces for intra-cluster communication
            ipv4.SetBase(network, mask);
            Ipv4InterfaceContainer clusterInterface = ipv4.Assign(clustersDevices[i]);
            clustersInterfaces.push_back(clusterInterface);
            StoreClusterBaseIP(network);
            IncrementNetwork(network);
            
            // For each nodes in the cluster create the interface between the GDT and cluster node devices and disable them
            std::vector<Ipv4InterfaceContainer> clusterLinkInterfaces;
            for (size_t j = 0; j < clustersLinkDevices[i].size(); j++)
            {
                //ipv4.SetBase(linkNetwork, Ipv4Mask("255.255.255.252"));
                ipv4.SetBase(linkNetwork, mask);
                IncrementNetwork(linkNetwork);
                Ipv4InterfaceContainer linkInterface = ipv4.Assign(clustersLinkDevices[i][j]);
                
                Ptr<Ipv4> gdtIpv4Ptr = linkInterface.Get(0).first;
                Ptr<Ipv4> clusterNodeIpv4Ptr = linkInterface.Get(1).first;
                uint32_t gdtInterfaceIndex = linkInterface.Get(0).second;
                uint32_t clusterNodeInterfaceIndex = linkInterface.Get(1).second;

                gdtIpv4Ptr->SetDown(gdtInterfaceIndex);
                clusterNodeIpv4Ptr->SetDown(clusterNodeInterfaceIndex);

                clusterLinkInterfaces.push_back(linkInterface);

                //address += 4;
                //linkNetwork = Ipv4Address(address);
            }

            clustersLinkInterfaces.push_back(clusterLinkInterfaces);
            //IncrementNetwork();
        }

        Ipv4GlobalRoutingHelper::PopulateRoutingTables();
    }

    void FANETAddressHelper::StoreClusterBaseIP(Ipv4Address addr)
    {
        clustersBaseIP.push_back(addr);
    }

    Ipv4Address FANETAddressHelper::GetClusterBaseIP(uint32_t clusterIndex)
    {
        return clustersBaseIP[clusterIndex];
    }

    Ipv4Address FANETAddressHelper::GetBaseAddress(Ipv4Address ip)
    {
        uint32_t ipInt = ip.Get(); // Convert IP to integer

        // Mask out the last octet (set it to 0)
        uint32_t baseIPInt = ipInt & 0xFFFFFF00; 

        return Ipv4Address(baseIPInt); // Convert back to Ipv4Address
    }

    Ipv4Address FANETAddressHelper::GetBroadcastIP(Ipv4Address addr)
    {

        { return Ipv4Address( addr.Get() | 0x000000FF); }
    }

    bool FANETAddressHelper::IsClusterBroadcast(Ipv4Address addr)
    {
        if (addr.IsBroadcast()) return false;

        uint8_t lastOctet = addr.Get() & 0xFF;

        if (lastOctet == 0xFF) return true;

        return false;
    }

    void FANETAddressHelper::MapNodeIdtoIpv4(NodeContainer allNodes)
    {
        for (NodeContainer::Iterator it = allNodes.Begin(); it != allNodes.End(); ++it)
        {
            Ptr<Node> node = *it;
            uint32_t nodeId = node->GetId();
            
            Ptr<Ipv4> ipv4 = node->GetObject<Ipv4>();
            if (ipv4)
            {
                // Assuming you want the first non-loopback address
                for (uint32_t i = 0; i < ipv4->GetNInterfaces(); ++i)
                {
                    for (uint32_t j = 0; j < ipv4->GetNAddresses(i); ++j)
                    {
                        Ipv4Address addr = ipv4->GetAddress(i, j).GetLocal();
                        if (addr != Ipv4Address("127.0.0.1"))
                        {
                            g_ipv4ToNodeId[nodeId] = addr;
                            break;
                        }
                    }
                    if (g_ipv4ToNodeId.find(nodeId) != g_ipv4ToNodeId.end())
                        break; // address already found
                }
            }
        }
    }

    void FANETAddressHelper::MapIpv4ToNodeId(NodeContainer allNodes)
    {
        for (NodeContainer::Iterator it = allNodes.Begin(); it != allNodes.End(); ++it)
        {
            Ptr<Node> node = *it;
            uint32_t nodeId = node->GetId();

            Ptr<Ipv4> ipv4 = node->GetObject<Ipv4>();
            if (ipv4)
            {
                for (uint32_t i = 0; i < ipv4->GetNInterfaces(); ++i)
                {
                    for (uint32_t j = 0; j < ipv4->GetNAddresses(i); ++j)
                    {
                        Ipv4Address addr = ipv4->GetAddress(i, j).GetLocal();
                        if (addr != Ipv4Address("127.0.0.1"))
                        {
                            g_nodeIdFromIpv4[addr] = nodeId;
                            break;
                        }
                    }
                }
            }
        }
    }


    void FANETAddressHelper::PrintNodeIdToIpv4Map()
    {
        NS_LOG_UNCOND("================== NodeId to IPv4 Map ==================");
        for (const auto& entry : g_ipv4ToNodeId)
        {
            uint32_t nodeId = entry.first;
            Ipv4Address addr = entry.second;
            NS_LOG_UNCOND("NodeId: " << nodeId << " -> IP Address: " << addr);
        }
        NS_LOG_UNCOND("=========================================================");
    }

    Ipv4Address FANETAddressHelper::GetIpv4FromNodeId(uint32_t nodeId)
    {
        auto it = g_ipv4ToNodeId.find(nodeId);
        if (it != g_ipv4ToNodeId.end())
        {
            return it->second;
        }
        else
        {
            NS_LOG_ERROR("GetIpv4FromNodeId: NodeId " << nodeId << " not found in g_ipv4ToNodeId map!");
            return Ipv4Address("0.0.0.0"); // Return an invalid address if not found
        }
    }

    uint32_t FANETAddressHelper::GetNodeIdFromIpv4(Ipv4Address addr)
    {
        auto it = g_nodeIdFromIpv4.find(addr);
        if (it != g_nodeIdFromIpv4.end())
        {
            return it->second;
        }
        else
        {
            NS_LOG_ERROR("GetNodeIdFromIpv4: IP " << addr << " not found in g_nodeIdFromIpv4 map!");
            return UINT32_MAX; // Return an invalid nodeId
        }
    }


}