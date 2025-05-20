#ifndef FANET_CONGESTION_H
#define FANET_CONGESTION_H

#include "ns3/node.h"
#include "ns3/tdma-wifi-mac.h"
#include "ns3/FANETHeader.h"
#include "ns3/fanet-packet-processor.h"
#include "ns3/FANETTopologyHelper.h"
#include "ns3/fanet-network-statistic-info.h"
#include "ns3/fanet-byte-tracker.h"

namespace ns3
{
    class FANETApplication;

    /// @brief A network statistic manager in charge of managing congestion status
    class CongestionManager : public Object
    {
        public: 
            /// @brief Method to register the class attributes in NS3
            /// @return TypeId
            static TypeId GetTypeId();

            /// @brief Tracker to track the congestion status received for all the nodes during the simulation
            static CongestionStatusTracker m_congestionStatusTracker;

            /// @brief Constructor of CongestionManager
            CongestionManager();

            /// @brief Destructor of CongestionManager
            virtual ~CongestionManager();

            /// @brief Method to setup CongestionManager in order for it to function properly
            /// @param nNodes Number of nodes in the network
            /// @param fanet FANETTopologyHelper to allow the manager to know the topology
            /// @param mac Mac of this device
            /// @param congestionThreshold At what point will the node be considered to be congested
            /// @param timeout Number of seconds after sending a query request, before timing out to resend the request again
            /// @param maxRetries Number of timeout retries before giving up
            void Setup(uint32_t nNodes, Ptr<FANETTopologyHelper> fanet, Ptr<TdmaWifiMac> mac, size_t congestionThreshold, double timeout, uint32_t maxRetries);

            /// @brief Method to schedule the querying of congestionStatus of another node
            /// @param app Pointer to the application
            /// @param startTime Relative time before sending the request
            /// @param nodeId ID of the node to request the status from
            /// @param destAddress Destination address of the node to request the status from
            void QueryNodeCongestionStatus(Ptr<FANETApplication> app, double startTime, uint32_t nodeId, Ipv4Address destAddress);

            /// @brief Handler to handle Congestion Status request related packets
            /// @param app Pointer to the application
            /// @param header Pointer to the header
            /// @param packet Payload of the packet
            /// @param from Information of where the packet is from
            void HandleRequest(Ptr<FANETApplication> app, FANETHeader* header, Ptr<Packet> packet, Address from);

            /// @brief Handler to handle Congestion Status response related packets
            /// @param app Pointer to the application
            /// @param header Pointer to the header
            /// @param packet Payload of the packet
            /// @param from Information of where the packet is from
            void HandleResponse(Ptr<FANETApplication> app, FANETHeader* header, Ptr<Packet> packet, Address from);

            /// @brief Method to send the CongestionStatus query request
            /// @param app Pointer to the application
            /// @param nodeId ID of the node to request the status from
            /// @param destAddress ID of the node to request the status from
            void SendRequest(Ptr<FANETApplication> app, uint32_t nodeId, Ipv4Address destAddress);

            /// @brief Method to send the CongestionStatus query response
            /// @param app Pointer to the application
            /// @param nodeId ID of the node that requested the congestion status
            /// @param destAddress Address of the node that requested the congestion status
            void SendResponse(Ptr<FANETApplication> app, uint32_t nodeId, Ipv4Address destAddress);

            /// @brief Method to check if the node is congested or not
            /// @param packetProcessor Packet processor of this node
            /// @return True if number of packets in the queues exceed the congestion threshold
            bool isCongested(Ptr<FANETPacketProcessor> packetProcessor);
        
        private:
            /// @brief Pointer to the Mac
            Ptr<TdmaWifiMac> m_mac;

            /// @brief Congestion Status of the node
            bool m_isCongested;

            /// @brief Threshold to indicate when the node is considered to be congested
            uint32_t m_congestionTreshold;

            /// @brief Vector to track the number of times a request has timeout and is retrying, for the requests from each node
            std::vector<uint32_t> m_retryCount;
            /// @brief Vector to store the EventId of the scheduled timeouts for each nodes request
            std::vector<EventId> m_timeoutEvent;

            /// @brief Time after a request is sent before a timeout occurs if no response packet is received
            double m_timeout;

            /// @brief Max number of times a request is allowed to timeout before giving up
            uint32_t m_maxRetries;

            /// @brief Pointer to FANETTopolgyHelper to get the topology of the network
            Ptr<FANETTopologyHelper> m_fanet;

            /// @brief Method to manage and handle all the request timeout to all the other nodes
            /// @param app Pointer to the application
            /// @param nodeId ID of the node the request is being sent to
            void HandleTimeout(Ptr<FANETApplication> app, uint32_t nodeId);
    }; 
}

#endif