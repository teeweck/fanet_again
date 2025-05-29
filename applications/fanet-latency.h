#ifndef FANET_LATENCY_H
#define FANET_LATENCY_H

#include "ns3/FANETHeader.h"
#include "ns3/internet-module.h"
#include "ns3/FANETTopologyHelper.h"
#include "ns3/fanet-network-statistic-info.h"
#include "ns3/fanet-application.h"
#include "ns3/fanet-byte-tracker.h"

namespace ns3
{

    class FANETApplication;

    /// @brief A network statistic manager in charge of managing RTT
    class LatencyManager : public Object
    {
        public:

            /// @brief Method to register the class attributes in NS3
            /// @return TypeId
            static TypeId GetTypeId();

            /// @brief Tracker to track the RTT recorded accross all the nodes during the simulation
            static RTTTracker m_rttTracker;
            
            /// @brief Constructor of LatencyManager
            LatencyManager();

            /// @brief Destructor of Latency Manager
            virtual ~LatencyManager();

            /// @brief Method to setup LatencyManager for it to function properly
            /// @param nNodes Number of nodes in the network
            /// @param fanet FANETTopology helper to allow the manager to know the network topology
            /// @param timeout Number of seconds after sending a request, before timing out to resend the request again
            /// @param maxRetries Number of timeout retries before giving up
            void Setup(uint32_t nNodes, Ptr<FANETTopologyHelper> fanet, double timeout, uint32_t maxRetries);

            /// @brief Method to schedule latency update request
            /// @param app Pointer to the app
            /// @param startTime Relative time before the update request is sent
            /// @param nodeId ID of the node to measure the latency info
            /// @param destAddress Destination address of the node to measure latency info
            void MeasureLatencyToNode(Ptr<FANETApplication> app, double startTime, uint32_t nodeId, Ipv4Address destAddress);

            /// @brief Method to schedule latency query request to obtain all its collated RTT info
            /// @param startTime Relative time before the request is sent
            /// @param nodeId ID of the node to request from
            /// @param destAddress Destination address of the node to request from
            void QueryNodeLatencyData(double startTime, uint32_t nodeId, Ipv4Address destAddress);
            
            /// @brief Method to handle Latency Request packets
            /// @param app Pointer to the app
            /// @param header Pointer to the header
            /// @param packet Pointer to the payload
            /// @param from Address information of the sender
            void HandleRequest(Ptr<FANETApplication> app, FANETHeader* header, Ptr<Packet> packet, Address from);

            /// @brief Method to handle Latency response packets
            /// @param app Pointer to the app
            /// @param header Pointer to the header
            /// @param packet Pointer to the payload
            /// @param from Address information of the sender
            void HandleResponse(Ptr<FANETApplication> app, FANETHeader* header, Ptr<Packet> packet, Address from);
 
            /// @brief Method to send the latency requests
            /// @param app Pointer to the app
            /// @param nodeId ID of the node to send the request to
            /// @param destAddress Address of the node to send the request to
            /// @param type Type of request to send
            void SendRequest(Ptr<FANETApplication> app, uint32_t nodeId, Ipv4Address destAddress, RequestType type);

            /// @brief Method to send the latency responses
            /// @param app Pointer to the app
            /// @param nodeId ID of the node to send to
            /// @param destAddress Destination address of the node to send to
            /// @param type Type of latency response being sent
            /// @param sentTime Time of which the request packet was sent to calculate the RTT (only for update response)
            void SendResponse(Ptr<FANETApplication> app, uint32_t nodeId, Ipv4Address destAddress, RequestType type, double sentTime);
 
        private:
            /// @brief Map to manage the diiferent request type timeout to each node
            std::map<uint32_t, std::vector<RequestEvent>> m_timeoutEvent;

            /// @brief Time after a request is sent before a timeout occurs if no response packet is received
            double m_timeout;

            /// @brief Max number of times a request is allowed to timeout before giving up
            uint32_t m_maxRetries;

            /// @brief Pointer to FANETTopolgyHelper to get the topology of the network
            Ptr<FANETTopologyHelper> m_fanet;

            /// @brief The last request id that was used
            uint64_t curRequestId = 0;

            /// @brief Mehtod to manage the timeouts for the different request types for different nodes
            /// @param app Pointer to the app
            /// @param nodeId ID of the node that the request is for
            /// @param reqId Request Id for that request
            void HandleTimeout(Ptr<FANETApplication> app, uint32_t nodeId, uint64_t reqId);

            /// @brief Helper method to generate unqiue id for each request
            /// @return Unique request id
            uint64_t GenerateRequestId();

            /// @brief Helper method to check if the latency update/query request is already on going to help reduce requests being sent
            /// @param nodeId ID of the node the request is for
            /// @param type Type of request (update/query)
            /// @return Return true if the request of that type for that node is already in progress
            bool IsRequestInProgress(uint32_t nodeId, RequestType type);

            /// @brief Helper method to calculate the RTT
            /// @param sentTime Time when the request is sent
            /// @param rcvTime Time when the response is recevied
            /// @return The calculated RTT
            double CalculateLatency(double sentTime, double rcvTime);

            /// @brief Method to resend the request after timeout has occured
            /// @param app Pointer to the app
            /// @param nodeId ID of the node is the request is for
            /// @param destAddress Destination address of the node the request is for
            /// @param it Iterator for this request event
            void ResendRequest(Ptr<FANETApplication> app, uint32_t nodeId, Ipv4Address destAddress, std::vector<RequestEvent>::iterator it);
    };
}

#endif