#ifndef FANET_COMMUNICATION_H
#define FANET_COMMUNICATION_H

#include "ns3/fanet-application.h"
#include "ns3/fanet-byte-tracker.h"
#include <zlib.h>
#include <string.h>
#include <stdexcept>

namespace ns3 
{
    /// @brief Provides utility functions for sending and receiving FANET packets.
    class FANETCommunication
    {
        public:
            /// @brief Tracks the number of bytes sent by each NetStat manager.
            static FANETByteTracker byteTracker;

            /// @brief Sends a packet from the given application to a destination address.
            /// @param app Pointer to the application sending the packet.
            /// @param packet Pointer to the packet to send (including headers and data).
            /// @param destAddr Destination IPv4 address.
            /// @return Number of bytes sent, or -1 if sending failed.
            static int SendPacket(Ptr<FANETApplication> app, Ptr<Packet> packet, Ipv4Address destAddr);

            /// @brief Handles a received packet.
            /// @param app Pointer to the receiving application.
            /// @param socket Pointer to the socket the packet arrived on.
            /// @details May introduce a small delay (in microseconds) before dispatching the packet to appropriate handlers.
            static void ReceivePacket(Ptr<FANETApplication> app, Ptr<Socket> socket);

            /// @brief Checks if the application has already received a given broadcast message.
            /// @param app Pointer to the application.
            /// @param header Pointer to the packet header.
            /// @return True if the broadcast has already been received; otherwise false.
            static bool HasReceivedNetworkBroadcast(Ptr<FANETApplication> app, FANETHeader* header);

            /// @brief Forwards a received broadcast message to neighboring nodes.
            /// @param app Pointer to the application.
            /// @param header Pointer to the packet header.
            /// @param packet Pointer to the packet payload.
            static void HandleNetworkBroadcast(Ptr<FANETApplication> app, FANETHeader* header, Ptr<Packet> packet);

            /// @brief Compresses a string to reduce packet size.
            /// @param str The input string to compress.
            /// @param level Compression level (default is maximum compression).
            /// @return Compressed string.
            static std::string CompressString(const std::string& str, int level = Z_BEST_COMPRESSION);

            /// @brief Decompresses a previously compressed string.
            /// @param str Compressed string.
            /// @return Original uncompressed string.
            static std::string DecompressString(const std::string& str);
        };
    }

#endif