#ifndef FANET_ADDRESS_HELPER_H
#define FANET_ADDRESS_HELPER_H

#include "ns3/internet-module.h"
#include "ns3/ipv4-global-routing-helper.h"


#include <cstdint>
#include <vector>

#define NETWORK_BROADCAST Ipv4Address("255.255.255.255")

namespace ns3
{

    extern std::map<uint32_t, Ipv4Address> g_ipv4ToNodeId;
    /**
     * @class FANETAddressHelper
     * @brief Manages the allocation of IP addresses for FANET networks.
     */
    class FANETAddressHelper : public Object {
        private:
            /// @brief Base network address
            Ipv4Address network;
            Ipv4Address linkNetwork;
            /// @brief Subnet mask
            Ipv4Mask mask;
            /// @brief NS-3 IPv4 Address Helper
            Ipv4AddressHelper ipv4;
            /**
             * @brief Increments the network address for the next subnet
             */
            void IncrementNetwork(Ipv4Address& network);                                           
            
        public:
            /// @brief Interface container for the GDT device
            Ipv4InterfaceContainer GDTInterface;
            /// @brief Vector containing the Interface container of each cluster
            std::vector<Ipv4InterfaceContainer> clustersInterfaces;
            /// @brief Vector containing the base IP of each cluster
            std::vector<Ipv4Address> clustersBaseIP;
            /// @brief Interfaces of the links between cluster nodes and gdt. Outer vecter being the clusters, inner vector being the links of each cluster node to the gdt
            std::vector<std::vector<Ipv4InterfaceContainer>> clustersLinkInterfaces;
            /// @brief Interface details of CH-GDT links
            std::vector<std::vector<std::pair<Ptr<Ipv4>, uint32_t>>> linksInterfaces;

            /**
             * @brief Default constructor
             */
            FANETAddressHelper();         

            /**
             * @brief Parameterized constructor
             * @param network Base network address
             * @param mask Subnet mask 
            */                                     
            FANETAddressHelper(Ipv4Address network, Ipv4Address linkNetwork, Ipv4Mask mask);  
            /**
             * @brief Destructor 
             * */          
            ~FANETAddressHelper();                       

            static TypeId GetTypeId();                      

            /**
             * @brief Initialize the network base address and subnet mask
             * @param network Base network address
             * @param mask Subnet mask
             */
            void SetUp(Ipv4Address network, Ipv4Address linkNetwork, Ipv4Mask mask, uint32_t nClusters);                    
            
            /**
             * @brief Assigns IP addresses to the devices in the FANET network
             * @param GDTDevice The GDT network device
             * @param clustersDevices Vector of network devices in clusters
             * @param clustersLinkDevices 2D vector of network devices linking the GDT to cluster nodes
             */
            void SetBases(NetDeviceContainer GDTDevice, std::vector<NetDeviceContainer> clustersDevices, std::vector<std::vector<NetDeviceContainer>> clustersLinkDevices);
            
            /**
             * @brief Computes the base network address from a given IP address.
             * @param ip The IP address to extract the base address from.
             * @return The base network address.
             */
            static Ipv4Address GetBaseAddress(Ipv4Address ip);

            void StoreClusterBaseIP(Ipv4Address addr);

            Ipv4Address GetClusterBaseIP(uint32_t clusterIndex);

            Ipv4Address GetBroadcastIP(Ipv4Address addr);

            static bool IsClusterBroadcast(Ipv4Address addr);

            static void MapNodeIdtoIpv4(NodeContainer allNodes);

            static Ipv4Address GetIpv4FromNodeId(uint32_t nodeId);

            static void MapIpv4ToNodeId(NodeContainer allNodes);

            static uint32_t GetNodeIdFromIpv4(Ipv4Address addr);

            static void PrintNodeIdToIpv4Map();

        };
}

#endif