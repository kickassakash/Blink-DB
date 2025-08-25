/**
 * @file client.cpp
 * @brief Implementation of a simple RESP client for BLINK DB
 *
 * This file contains a simple command-line client for interacting with
 * the BLINK DB server using the RESP protocol.
 *
 * @date March 30, 2025
 */

 #include <iostream>
 #include <string>
 #include <cstring>
 #include <sys/socket.h>
 #include <netinet/in.h>
 #include <arpa/inet.h>
 #include <unistd.h>
 #include "../include/resp.h"
 #include <algorithm>
 
 /**
  * @brief Connect to a BLINK DB server
  * @param host The server host
  * @param port The server port
  * @return The socket file descriptor, or -1 on error
  */
 int connect_to_server(const std::string& host, int port) {
     int sock = socket(AF_INET, SOCK_STREAM, 0);
     if (sock < 0) {
         std::cerr << "Error creating socket: " << strerror(errno) << std::endl;
         return -1;
     }
 
     struct sockaddr_in server_addr;
     memset(&server_addr, 0, sizeof(server_addr));
     server_addr.sin_family = AF_INET;
     server_addr.sin_port = htons(port);
 
     if (inet_pton(AF_INET, host.c_str(), &server_addr.sin_addr) <= 0) {
         std::cerr << "Invalid address: " << strerror(errno) << std::endl;
         close(sock);
         return -1;
     }
 
     if (connect(sock, (struct sockaddr *)&server_addr, sizeof(server_addr)) < 0) {
         std::cerr << "Connection failed: " << strerror(errno) << std::endl;
         close(sock);
         return -1;
     }
 
     return sock;
 }
 
 /**
  * @brief Send a command to the server
  * @param sock The socket file descriptor
  * @param command The command to send
  * @param args The command arguments
  * @return 0 on success, -1 on error
  */
 int send_command(int sock, const std::string& command, const std::vector<std::string>& args) {
     // Create RESP array for the command
     std::vector<std::shared_ptr<resp::RespData>> elements;
     elements.push_back(resp::createBulkStringResponse(command));
     for (const auto& arg : args) {
         elements.push_back(resp::createBulkStringResponse(arg));
     }
     auto cmd = resp::createArrayResponse(elements);
 
     // Serialize and send
     std::string data = cmd->serialize();
     ssize_t sent = send(sock, data.c_str(), data.length(), 0);
     if (sent < 0) {
         std::cerr << "Error sending command: " << strerror(errno) << std::endl;
         return -1;
     } else if (sent < static_cast<ssize_t>(data.length())) {
         std::cerr << "Warning: Not all data sent" << std::endl;
     }
 
     return 0;
 }
 
 /**
  * @brief Receive and parse a response from the server
  * @param sock The socket file descriptor
  * @return 0 on success, -1 on error
  */
 int receive_response(int sock) {
     char buffer[4096];
     ssize_t received = recv(sock, buffer, sizeof(buffer) - 1, 0);
     if (received < 0) {
         std::cerr << "Error receiving response: " << strerror(errno) << std::endl;
         return -1;
     } else if (received == 0) {
         std::cout << "Server closed connection" << std::endl;
         return -1;
     }
 
     // Parse the response
     std::string data(buffer, received);
     size_t index = 0;
     auto response = resp::parseMessage(data, index);
     if (!response) {
         std::cerr << "Error parsing response" << std::endl;
         return -1;
     }
 
     // Print the response based on type
     switch (response->type()) {
         case resp::RespType::STRING: {
             auto str = std::dynamic_pointer_cast<resp::RespString>(response);
             std::cout << str->value() << std::endl;
             break;
         }
         case resp::RespType::ERROR: {
             auto err = std::dynamic_pointer_cast<resp::RespError>(response);
             std::cerr << "Error: " << err->message() << std::endl;
             break;
         }
         case resp::RespType::INTEGER: {
             auto num = std::dynamic_pointer_cast<resp::RespInteger>(response);
             std::cout << num->value() << std::endl;
             break;
         }
         case resp::RespType::BULK_STRING: {
             auto bstr = std::dynamic_pointer_cast<resp::RespBulkString>(response);
             if (bstr->isNull()) {
                 std::cout << "(nil)" << std::endl;
             } else {
                 std::cout << "\"" << bstr->value() << "\"" << std::endl;
             }
             break;
         }
         case resp::RespType::ARRAY: {
             auto arr = std::dynamic_pointer_cast<resp::RespArray>(response);
             if (arr->isNull()) {
                 std::cout << "(nil)" << std::endl;
             } else {
                 std::cout << "Array of " << arr->elements().size() << " elements" << std::endl;
                 for (size_t i = 0; i < arr->elements().size(); i++) {
                     std::cout << i + 1 << ") ";
                     if (arr->elements()[i]->type() == resp::RespType::BULK_STRING) {
                         auto elem = std::dynamic_pointer_cast<resp::RespBulkString>(arr->elements()[i]);
                         if (elem->isNull()) {
                             std::cout << "(nil)" << std::endl;
                         } else {
                             std::cout << "\"" << elem->value() << "\"" << std::endl;
                         }
                     } else {
                         std::cout << "..." << std::endl;
                     }
                 }
             }
             break;
         }
         case resp::RespType::NULL_VALUE:
             std::cout << "(nil)" << std::endl;
             break;
     }
 
     return 0;
 }
 
 /**
  * @brief Split a string into words
  * @param input The input string
  * @return Vector of words
  */
 std::vector<std::string> split(const std::string& input) {
     std::vector<std::string> result;
     std::string current;
     bool in_quotes = false;
 
     for (char c : input) {
         if (c == '"') {
             in_quotes = !in_quotes;
         } else if (c == ' ' && !in_quotes) {
             if (!current.empty()) {
                 result.push_back(current);
                 current.clear();
             }
         } else {
             current += c;
         }
     }
 
     if (!current.empty()) {
         result.push_back(current);
     }
 
     return result;
 }
 
 /**
  * @brief Main function
  * @param argc Number of command-line arguments
  * @param argv Array of command-line arguments
  * @return Exit code
  */
 int main(int argc, char* argv[]) {
     // Default host and port
     std::string host = "127.0.0.1";
     int port = 9001;
 
     // Parse command-line arguments
     if (argc > 1) {
         host = argv[1];
     }
     if (argc > 2) {
         port = std::stoi(argv[2]);
     }
 
     // Connect to server
     int sock = connect_to_server(host, port);
     if (sock < 0) {
         return 1;
     }
 
     std::cout << "Connected to BLINK DB server at " << host << ":" << port << std::endl;
     std::cout << "Type commands (e.g., SET key value, GET key, DEL key) or 'quit' to exit:" << std::endl;
 
     std::string line;
     while (true) {
         std::cout << "> ";
         std::getline(std::cin, line);
 
         if (line.empty()) {
             continue;
         }
 
         if (line == "quit" || line == "exit") {
             break;
         }
 
         auto words = split(line);
         if (words.empty()) {
             continue;
         }
 
         std::string command = words[0];
         std::transform(command.begin(), command.end(), command.begin(), ::toupper);
         std::vector<std::string> args(words.begin() + 1, words.end());
 
         if (send_command(sock, command, args) < 0) {
             break;
         }
 
         if (receive_response(sock) < 0) {
             break;
         }
     }
 
     close(sock);
     return 0;
 } 