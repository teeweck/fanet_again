#ifndef FANET_PLR_H
#define FANET_PLR_H

#include "ns3/internet-module.h"
#include "ns3/FANETHeader.h"
#include "ns3/FANETTopologyHelper.h"
#include "ns3/fanet-network-statistic-info.h"
#include "ns3/fanet-application.h"
#include "ns3/fanet-byte-tracker.h"

namespace ns3
{

    class FANETApplication;

    /// @brief A network statistic manager in charge of managing PLR
    class PLRManager : public Object
    {
        public:
            /// @brief Method to register the class attributes in NS3
            /// @return TypeId
            static TypeId GetTypeId();
            /// @brief Tracker to track the PLR recorded accross all the nodes during the simulation
            static PLRTracker m_plrTracker;
            
            /// @brief Constructor of PLRManager
            PLRManager();

            /// @brief Destructor of PLRManager
            virtual ~PLRManager();

            /// @brief Method to setup PLRManager for it to function properly
            /// @param nNodes Number of nodes in the network
            /// @param fanet FANETTopology helper to allow the manager to know the network topology
            /// @param timeout Number of seconds after sending a request, before timing out to resend the request again
            /// @param maxRetries Number of timeout retries before giving up
            void Setup(uint32_t nNodes, Ptr<FANETTopologyHelper> fanet, double timeout, uint32_t maxRetries);

            /// @brief Method to schedule PLR test
            /// @param app Pointer to the app
            /// @param startTime Relative time before the test begins
            /// @param nodeId ID of the node the test is for
            /// @param destAddress Destination Address of the node the test is for
            /// @param pktsToSend Number of packets to send for the test
            /// @param interval Number of seconds between each data packet for the test
            void StartPLRTest(Ptr<FANETApplication> app, double startTime, uint32_t nodeId, Ipv4Address destAddress, uint32_t pktsToSend, double interval);

            /// @brief Method to schedule the PLR query request to obtain all its collated PLR info
            /// @param app Pointer to the app
            /// @param startTime Relative time before the request is sent
            /// @param nodeId ID of the node the node to query from
            /// @param destAddress Destination address of the node to query from
            void QueryNodePLRData(Ptr<FANETApplication> app, double startTime, uint32_t nodeId, Ipv4Address destAddress);
            
            /// @brief Method to handle PLR Data packets
            /// @param app Pointer to the app
            /// @param header Pointer to the header
            /// @param packet Pointer to the payload
            /// @param from Address information of the sender
            void HandleData(Ptr<FANETApplication> app, FANETHeader* header, Ptr<Packet> packet, Address from);

            /// @brief Method to handle PLR requests packets
            /// @param app Pointer to the app
            /// @param header Pointer to the header
            /// @param packet Pointer to the payload
            /// @param from Address information of the sender
            void HandleRequest(Ptr<FANETApplication> app, FANETHeader* header, Ptr<Packet> packet, Address from);

            /// @brief Method to handle PLR responses packets
            /// @param app Pointer to the app
            /// @param header Pointer to the header
            /// @param packet Pointer to the payload
            /// @param from Address information of the sender
            void HandleResponse(Ptr<FANETApplication> app, FANETHeader* header, Ptr<Packet> packet, Address from);

            /// @brief Method to send data packets to a node to test for PLR
            /// @param app Pointer to the app
            /// @param nodeId ID of the node the test is initiated for
            /// @param destAddress Destination Address of the node the test is initiated for
            /// @param pktsToSend Number of data packets to send for the test
            /// @param interval Time between each data packet
            /// @details SendRequest with the request type of update is sent when the number of pktsToSend is hit
            void SendData(Ptr<FANETApplication> app, uint32_t nodeId, Ipv4Address destAddress, uint32_t pktsToSend, double interval);
            
            /// @brief Method to send the PLR requests
            /// @param app Pointer to the app
            /// @param nodeId ID of the node to send the request to
            /// @param destAddress Address of the node to send the request to
            /// @param type Type of request to send
            void SendRequest(Ptr<FANETApplication> app, uint32_t nodeId, Ipv4Address destAddress, RequestType type);

            /// @brief Method to send the PLR responses
            /// @param app Pointer to the app
            /// @param nodeId ID of the node to send to
            /// @param destAddress Destination address of the node to send to
            /// @param type Type of latency response being sent
            void SendResponse(Ptr<FANETApplication> app, uint32_t nodeId, Ipv4Address destAddress, RequestType type);
            
            

        private:
            /// @brief vector for PLR test initiator to track the current seq number for the PLR test to each node
            std::vector<uint32_t> m_sequenceNumberPLR;

            /// @brief vector for PLR test receiver to track what is the next seq number it expects for the initator
            std::vector<uint32_t> m_expectedSeqPLR;

            /// @brief vector for PLR test receiver to track how many data packets it has recevied for the current test
            std::vector<uint32_t> m_receivedPacketsPLR;

            /// @brief vector for PLR test receiver to track how many data packet was lost for the current test
            std::vector<uint32_t> m_lostPacketsPLR;

            /// @brief vector for PLR test initiator to track how many data packets it has sent thus far for the current test
            std::vector<uint32_t> m_packetsSentPLR;

            /// @brief Vector of sets to track what are the received sequence number thus far, in order to account for out of order packets
            std::vector<std::set<uint32_t>> m_seqNumRcv;

            /// @brief Map to manage the diiferent request type timeout to each node
            std::map<uint32_t, std::vector<RequestEvent>> m_timeoutEvent;

            /// @brief Time after a request is sent before a timeout occurs if no response packet is received
            double m_timeout;

            /// @brief Max number of times a request is allowed to timeout before giving up
            uint32_t m_maxRetries;

            /// @brief Pointer to FANETTopolgyHelper to get the topology of the network
            Ptr<FANETTopologyHelper> m_fanet;

            /// @brief The last request id that was used
            uint64_t curRequestId;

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

            /// @brief Method to cacluate the PLR
            /// @param nodeId ID of the node the test is for
            /// @return PLR to that node
            double CalculatePLR(uint32_t nodeId);

            /// @brief Method to resend the request after timeout has occured
            /// @param app Pointer to the app
            /// @param nodeId ID of the node is the request is for
            /// @param destAddress Destination address of the node the request is for
            /// @param it Iterator for this request event
            void ResendRequest(Ptr<FANETApplication> app, uint32_t nodeId, Ipv4Address destAddress, std::vector<RequestEvent>::iterator it);
    };
}


#endif