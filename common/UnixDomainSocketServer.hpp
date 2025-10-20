#pragma once
#include <signal.h>

#include <nlohmann/json.hpp>
#include <string>
using json = nlohmann::json;

namespace common {

/**
 * @brief Base class for a Unix domain socket server handling JSON requests.
 *
 * Provides methods to create, bind, and serve a Unix domain socket, and handle incoming JSON
 * requests.
 */
class UnixDomainSocketServer {
   public:
    /**
     * @brief Construct a new UnixDomainSocketServer object and bind to the given socket path.
     * @param socket_path Path to the Unix domain socket.
     */
    UnixDomainSocketServer(const std::string& socket_path);

    /**
     * @brief Destroy the UnixDomainSocketServer object and clean up resources.
     */
    ~UnixDomainSocketServer();

    /**
     * @brief Start serving requests on the socket.
     * @param should_exit Optional pointer to a flag for graceful shutdown.
     */
    void serve(volatile sig_atomic_t* should_exit = nullptr);

   protected:
    /**
     * @brief Handle a JSON request received from a client.
     * @param request The JSON request object.
     * @return JSON response to send back to the client.
     *
     * Default implementation echoes the request. Override in derived classes for custom behavior.
     */
    virtual json handle_json(const json& request);

   private:
    std::string socket_path_;  ///< Path to the Unix domain socket
    int server_fd_;            ///< File descriptor for the server socket
};

}  // namespace common
