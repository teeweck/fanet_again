#ifndef FANET_GDT_NETSTAT_MANAGER_H
#define FANET_GDT_NETSTAT_MANAGER_H

#include "ns3/core-module.h"
#include "ns3/FANETHeader.h"
#include "ns3/packet.h"
#include "ns3/fanet-application.h"

namespace ns3
{
    /**
     * @class NetstatCollectionManager
     * @brief Manages periodic netstat data collection for GDT and request/response handling in a FANET simulation.
     *
     * This class is responsible for initiating, scheduling, and managing the collection of netstat
     * statistics from various nodes in a FANET (Flying Ad-hoc Network) simulation environment.
     * It includes functionality to handle timeouts and retry mechanisms.
     */
    class NetstatCollectionManager : public Object
    {
        public:
            /**
             * @brief Get the TypeId of this class for NS-3 type system.
             * @return The TypeId.
             */
            static TypeId GetTypeId();

            /**
             * @brief Constructor for NetstatCollectionManager.
             */
            NetstatCollectionManager();

            /**
             * @brief Destructor for NetstatCollectionManager.
             */
            virtual ~NetstatCollectionManager();

            /**
             * @brief Set up collection parameters.
             * @param timeout Time before a request times out (in seconds).
             * @param maxRetries Maximum number of retries for a request.
             * @param waitTime Time to wait for the CH to obtain the netstat data of the cluster nodes before sending the response (in seconds).
             */
            void Setup(double timeout, uint32_t maxRetries, double waitTime);

            /**
             * @brief Start the periodic netstat data gathering process.
             * @param startTime The simulation time to start collecting netstat data.
             * @param interval The interval between each collection.
             */
            void StartGatherNetstat(double startTime, double interval);

            /**
             * @brief Collect netstat data at the given interval.
             * @param interval The collection interval in seconds.
             */
            void GatherNetstat(double interval);

            /**
             * @brief Handle an incoming netstat request packet.
             * @param app Pointer to the FANET application instance.
             * @param header Pointer to the received FANET header.
             * @param packet The received packet.
             * @param from Address of the sender.
             */
            void HandleRequest(Ptr<FANETApplication> app, FANETHeader* header, Ptr<Packet> packet, Address from);

            /**
             * @brief Handle an incoming netstat response packet.
             * @param app Pointer to the FANET application instance.
             * @param header Pointer to the received FANET header.
             * @param packet The received packet.
             * @param from Address of the sender.
             */
            void HandleResponse(Ptr<FANETApplication> app, FANETHeader* header, Ptr<Packet> packet, Address from);

            /**
             * @brief Send a netstat query request from the GDT to the cluster heads.
             * 
             * Cluster heads will then cluster broadcast to gather and collate the netstat data
             */
            void SendRequest();

            /**
             * @brief Send a netstat query response to the gdt.
             * 
             * This method only works for cluster nodes.
             */
            void SendResponse();

        private:
            /**
             * @brief Map of node IDs to their corresponding request timeout events.
             */
            std::map<uint32_t, RequestEvent> m_timeoutEvent;

            /**
             * @brief Timeout value for a netstat request (in seconds).
             */
            double m_timeout;

            /**
             * @brief Maximum number of retries allowed for a failed request.
             */
            uint32_t m_maxRetries;

            /**
             * @brief Wait time before retrying a request (in seconds).
             */
            double m_waitTime;

            /**
             * @brief Handle a timeout event for a specific node.
             * @param nodeId The ID of the node whose request timed out.
             */
            void HandleTimeout(uint32_t nodeId);

            /**
             * @brief Resend a netstat request to a node.
             * @param nodeId The ID of the node to resend the request to.
             */
            void ResendRequest(uint32_t nodeId);
    };

}

#endif