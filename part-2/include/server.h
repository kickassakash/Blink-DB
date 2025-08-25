/**
 * @file server.h
 * @brief Header file for the BLINK DB server
 *
 * This file contains the declaration of the Server class, which is responsible for
 * handling client connections and processing commands.
 *
 * @date March 30, 2025
 */

 #ifndef SERVER_H
 #define SERVER_H
 
 #include <string>
 #include <vector>
 #include <unordered_map>
 #include "storage_engine.h"
 
 /**
  * @struct ClientConnection
  * @brief Structure for storing client connection information
  */
 struct ClientConnection {
     int fd;             ///< Client socket file descriptor
     std::string buffer; ///< Buffer for incoming data
     bool write_pending; ///< Flag indicating if a write is pending
 };
 
 /**
  * @class Server
  * @brief Server class for BLINK DB
  *
  * This class provides methods for starting and running the BLINK DB server,
  * and handling client connections and commands.
  */
 class Server {
 public:
     /**
      * @brief Constructor
      * @param port The port to listen on
      * @param storage_engine Pointer to the storage engine
      */
     Server(int port, StorageEngine* storage_engine);
 
     /**
      * @brief Destructor
      */
     ~Server();
 
     /**
      * @brief Start the server
      * @return 0 on success, -1 on error
      */
     int start();
 
     /**
      * @brief Stop the server
      */
     void stop();
 
     /**
      * @brief Run the server loop
      */
     void run();
 
 private:
     /**
      * @brief Initialize the server socket
      * @return 0 on success, -1 on error
      */
     int init_server_socket();
 
     /**
      * @brief Accept a new client connection
      * @return The client socket file descriptor, 0 if no connection, -1 on error
      */
     int accept_connection();
 
     /**
      * @brief Handle client data
      * @param fd The client socket file descriptor
      * @return 0 on success, -1 on error or disconnect
      */
     int handle_client_data(int fd);
 
     /**
      * @brief Process a command
      * @param fd The client socket file descriptor
      * @param command The command to process
      * @return 0 on success, -1 on error
      */
     int process_command(int fd, const std::vector<std::string>& command);
 
     /**
      * @brief Send a response to a client
      * @param fd The client socket file descriptor
      * @param response The response to send
      * @return 0 on success, -1 on error
      */
     int send_response(int fd, const std::string& response);
 
     /**
      * @brief Close a client connection
      * @param fd The client socket file descriptor
      */
     void close_connection(int fd);
 
     int port_;                                    ///< Port to listen on
     int server_fd_;                               ///< Server socket file descriptor
     bool running_;                                ///< Flag indicating if the server is running
     StorageEngine* storage_engine_;               ///< Pointer to the storage engine
     std::unordered_map<int, ClientConnection> clients_; ///< Map of client connections
 };
 
 #endif // SERVER_H
 