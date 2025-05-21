#ifndef FANET_ADDRESS_HELPER_H
#define FANET_ADDRESS_HELPER_H

#include "ns3/internet-module.h"
#include "ns3/ipv4-global-routing-helper.h"

#include <cstdint>
#include <vector>
#include <map>

#define NETWORK_BROADCAST Ipv4Address("255.255.255.255")

namespace ns3
{

    /**
     * @brief Global mapping from Node ID to IPv4 Address.
     */
    extern std::map<uint32_t, Ipv4Address> g_ipv4ToNodeId;

    /**
     * @class FANETAddressHelper
     * @brief Manages the allocation and mapping of IP addresses in FANET (Flying Ad Hoc Networks).
     */
    class FANETAddressHelper : public Object
    {
    private:
        Ipv4Address network;             ///< Base network address for clusters
        Ipv4Address linkNetwork;         ///< Base network address for cluster-GDT links
        Ipv4Mask mask;                   ///< Subnet mask used for address assignment
        Ipv4AddressHelper ipv4;          ///< Helper for IP address allocation

        /**
         * @brief Increments the network address to prepare for the next subnet.
         * @param network Reference to the network address to be incremented.
         */
        void IncrementNetwork(Ipv4Address& network);

    public:
        Ipv4InterfaceContainer GDTInterface;   ///< Interface container for the GDT device
        std::vector<Ipv4InterfaceContainer> clustersInterfaces;  ///< Interfaces of devices within each cluster
        std::vector<Ipv4Address> clustersBaseIP;                 ///< Base IP of each cluster
        std::vector<std::vector<Ipv4InterfaceContainer>> clustersLinkInterfaces; ///< Interfaces between cluster nodes and the GDT
        std::vector<std::vector<std::pair<Ptr<Ipv4>, uint32_t>>> linksInterfaces; ///< Interface details of CH-GDT links

        /**
         * @brief Default constructor.
         */
        FANETAddressHelper();

        /**
         * @brief Constructs the address helper with given base network and subnet mask.
         * @param network Base network address for clusters.
         * @param linkNetwork Base network address for links.
         * @param mask Subnet mask.
         */
        FANETAddressHelper(Ipv4Address network, Ipv4Address linkNetwork, Ipv4Mask mask);

        /**
         * @brief Destructor.
         */
        ~FANETAddressHelper();

        /**
         * @brief Registers this class with the ns-3 TypeId system.
         * @return The TypeId associated with FANETAddressHelper.
         */
        static TypeId GetTypeId();

        /**
         * @brief Initializes base network addresses and subnet mask.
         * @param network Base network address for clusters.
         * @param linkNetwork Base network address for links.
         * @param mask Subnet mask.
         * @param nClusters Number of clusters in the network.
         */
        void SetUp(Ipv4Address network, Ipv4Address linkNetwork, Ipv4Mask mask, uint32_t nClusters);

        /**
         * @brief Assigns IP addresses to GDT and cluster devices.
         * @param GDTDevice NetDeviceContainer for the GDT.
         * @param clustersDevices Vector of NetDeviceContainers for cluster nodes.
         * @param clustersLinkDevices 2D vector of link devices between GDT and cluster nodes.
         */
        void SetBases(NetDeviceContainer GDTDevice, std::vector<NetDeviceContainer> clustersDevices,
                    std::vector<std::vector<NetDeviceContainer>> clustersLinkDevices);

        /**
         * @brief Computes the base address from a given IP using the subnet mask.
         * @param ip IP address.
         * @return Corresponding base network address.
         */
        static Ipv4Address GetBaseAddress(Ipv4Address ip);

        /**
         * @brief Stores the base IP address of a cluster.
         * @param addr Base IP address of the cluster.
         */
        void StoreClusterBaseIP(Ipv4Address addr);

        /**
         * @brief Retrieves the base IP of a specific cluster.
         * @param clusterIndex Index of the cluster.
         * @return Base IP address of the cluster.
         */
        Ipv4Address GetClusterBaseIP(uint32_t clusterIndex);

        /**
         * @brief Calculates the broadcast address of the subnet.
         * @param addr IP address within the subnet.
         * @return Broadcast address for the subnet.
         */
        Ipv4Address GetBroadcastIP(Ipv4Address addr);

        /**
         * @brief Checks if an address is a cluster broadcast address.
         * @param addr Address to check.
         * @return True if it's a broadcast address, false otherwise.
         */
        static bool IsClusterBroadcast(Ipv4Address addr);

        /**
         * @brief Maps each node's ID to its primary IPv4 address.
         * @param allNodes Container of all nodes in the simulation.
         */
        static void MapNodeIdtoIpv4(NodeContainer allNodes);

        /**
         * @brief Gets the IPv4 address associated with a given Node ID.
         * @param nodeId ID of the node.
         * @return IPv4 address of the node.
         */
        static Ipv4Address GetIpv4FromNodeId(uint32_t nodeId);

        /**
         * @brief Maps each IPv4 address to its corresponding Node ID.
         * @param allNodes Container of all nodes in the simulation.
         */
        static void MapIpv4ToNodeId(NodeContainer allNodes);

        /**
         * @brief Retrieves the Node ID for a given IPv4 address.
         * @param addr IPv4 address.
         * @return Corresponding Node ID.
         */
        static uint32_t GetNodeIdFromIpv4(Ipv4Address addr);

        /**
         * @brief Prints the IPv4 to Node ID mapping.
         */
        static void PrintNodeIdToIpv4Map();
    };

    } // namespace ns3

#endif // FANET_ADDRESS_HELPER_H
