#pragma once

#include <nlohmann/json.hpp>

#include "StreamHandler.hpp"
#include "UnixDomainSocketServer.hpp"

using json = nlohmann::json;

/**
 * @brief Socket server for handling JSON-based IPC commands and delegating to StreamHandler.
 */
class SocketServer : public common::UnixDomainSocketServer {
   public:
    /**
     * @brief Construct a SocketServer with a socket path and a reference to a StreamHandler.
     * @param socket_path The path to the Unix domain socket.
     * @param stream_handler Reference to the StreamHandler for command processing.
     */
    SocketServer(const std::string& socket_path, StreamHandler& stream_handler);

   protected:
    /**
     * @brief Handle a JSON request received over the socket.
     * @param request The JSON request object.
     * @return JSON response from the StreamHandler.
     */
    json handle_json(const json& request) override;

   private:
    StreamHandler& stream_handler_;  ///< Reference to the StreamHandler for command delegation
};
