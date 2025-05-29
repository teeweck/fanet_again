#ifndef FANET_ROUTING_HELPER_H
#define FANET_ROUTING_HELPER_H

#include "ns3/internet-module.h"
#include "ns3/ipv4-global-routing-helper.h"

namespace ns3
{
    /**
     * @enum RoutingProtocol
     * @brief Enumeration of supported routing protocols.
     */
    enum RoutingProtocol {
        AODV,
        OLSR,
        DSDV,
        DSR,
    };
    
    /**
     * @class FANETRoutingHelper
     * @brief Provides helper functions to configure routing protocols in FANET networks.
     */
    class FANETRoutingHelper : public Object {
        private:
            /// @brief Internet stack helper for protocol installation.
            InternetStackHelper internet;
            /// @brief List of routing protocols for the network.
            Ipv4ListRoutingHelper list;

            RoutingProtocol m_protocol;

            /**
             * @brief Installs the internet stack with the selected routing helper on all nodes.
             * @param nodes The container of nodes to install the stack on.
             */           
            void InstallInternetStackToAllNodes(NodeContainer nodes);

        public:
            /// @brief Constructor
            FANETRoutingHelper();

            /// @brief Destructor
            ~FANETRoutingHelper();

            static TypeId GetTypeId();

            /// @brief Method to set the routing protocol to be installed to the nodes
            /// @param protocol Routing protocol to use
            void SetRoutingProtocol(RoutingProtocol protocol);

            // Methods to set the routing protocol used
            /**
             * @brief Configures and installs the AODV routing protocol on the given nodes.
             * @param nodes The container of nodes to configure.
             */
            void SetAODV(NodeContainer nodes);

            /**
             * @brief Configures and installs the OLSR routing protocol on the given nodes.
             * @param nodes The container of nodes to configure.
             */
            void SetOLSR(NodeContainer nodes);

            /**
             * @brief Configures and installs the DSDV routing protocol on the given nodes.
             * @param nodes The container of nodes to configure.
             */
            void SetDSDV(NodeContainer nodes);
            
            /// @brief 
            /// @return 
            RoutingProtocol GetRoutingProtocol();

            void InstallRoutingProtocol(NodeContainer nodes);
    };
}

#endif