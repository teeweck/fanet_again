#ifndef FANET_RSSI_H
#define FANET_RSSI_H

#include "ns3/node.h"
#include "ns3/node-container.h"
#include "ns3/FANETHeader.h"
#include "ns3/propagation-loss-model.h"
#include "ns3/FANETTopologyHelper.h"
#include "ns3/event-id.h"
#include "ns3/fanet-network-statistic-info.h"
#include "ns3/fanet-byte-tracker.h"

namespace ns3
{
    class FANETApplication;

    /// @brief A network statistic manage in charge of managing RSSI
    class RSSIManager : public Object
    { 
        public:
            /// @brief Method to register the class attributes in NS3
            /// @return TypeId
            static TypeId GetTypeId();

            /// @brief Tracker to track the RSSI recorded accorss all the nodes during the simulation
            static RSSITracker m_rssiTracker;

            /// @brief Set up a trace in the WifiPhy such that RSSI can be reccorded automatically when packet is received
            /// @param app Pointer to the app
            void SetupTrace(Ptr<FANETApplication> app);

            /// @brief Constructor of RSSIManager
            RSSIManager();

            /// @brief Destructor of RSSIManager
            virtual ~RSSIManager();

            /// @brief Method to setup RSSIManager for it to function properly
            /// @param nNodes Number of nodes in the network
            /// @param fanet FANETTopologyHelper to allow the manager to know the network topology
            /// @param timeout Relative time after sending a request before timing out to resend the request again
            /// @param maxRetries Number of timeout retries before giving up
            void Setup(uint32_t nNodes, Ptr<FANETTopologyHelper> fanet, double timeout, uint32_t maxRetries);

            /// @brief Method to handle RSSI Request packets
            /// @param app Pointer to the app
            /// @param header Pointer to the header
            /// @param packet Pointer to the payload
            /// @param from Address information of the sender
            void HandleRequest(Ptr<FANETApplication> app, FANETHeader* header, Ptr<Packet> packet, Address from);
            
            /// @brief Method to handle RSSI Response packets
            /// @param app Pointer to the app
            /// @param header Pointer to the header
            /// @param packet Pointer to the payload
            /// @param from Address information of the sender            
            void HandleResponse(Ptr<FANETApplication> app, FANETHeader* header, Ptr<Packet> packet, Address from);

            /// @brief Method to send RSSI query request
            /// @param app Pointer to the app
            /// @param nodeId ID of the node to send the request to
            /// @param destAddress Address of the node to send the request to
            /// @return 
            void SendRequest(Ptr<FANETApplication> app, uint32_t nodeId, Ipv4Address destAddress);

            /// @brief Method to send RSSI query response
            /// @param app Pointer to the app
            /// @param nodeId ID of the node to send to
            /// @param destAddress Destination address of the node to send to
            void SendResponse(Ptr<FANETApplication> app, uint32_t nodeId, Ipv4Address destAddress);

            /// @brief Method to schedule the querying of RSSI
            /// @param app Pointer to the app
            /// @param startTime Relative time before the request is sent
            /// @param nodeId ID of the destination node
            /// @param destAddress Address of the destination node
            void QueryNodeRssiData(Ptr<FANETApplication> app, double startTime, uint32_t nodeId, Ipv4Address destAddress);

        private:
            /// @brief vector to keep track of the number of retry counts for each node
            std::vector<uint32_t> m_retryCount;
            /// @brief vector to keep track of timeout events for each node
            std::vector<EventId> m_timeoutEvent;

            /// @brief Time after a request is sent before a timeout occurs if no response packet is received
            double m_timeout;

            /// @brief Max number of times a request is allowed to timeout before giving up
            uint32_t m_maxRetries;

            // @brief Pointer to FANETTopolgyHelper to get the topology of the network
            Ptr<FANETTopologyHelper> m_fanet;

            /// @brief Method to manage the timeouts for the different nodes
            /// @param app Pointer to the app
            /// @param nodeId ID of the node that the request is for
            void HandleTimeout(Ptr<FANETApplication> app, uint32_t nodeId);
    };
}

#endif