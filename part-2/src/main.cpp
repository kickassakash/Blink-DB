/**
 * @file main.cpp
 * @brief Main file for BLINK DB server
 *
 * This file contains the main function for starting the BLINK DB server.
 *
 * @date March 30, 2025
 */

#include <iostream>
#include <signal.h>
#include <cstring>
#include <fstream>
#include <string>
#include "../include/server.h"
#include "../include/storage_engine.h"

// Global server pointer for signal handling
Server* g_server = nullptr;

/**
 * @brief Signal handler for graceful shutdown
 * @param signal The signal received
 */
void signal_handler(int signal) {
    std::cout << "Received signal " << signal << ", shutting down..." << std::endl;
    if (g_server) {
        g_server->stop();
    }
}

/**
 * @brief Print usage information
 * @param program_name The name of the program
 */
void print_usage(const char* program_name) {
    std::cout << "Usage: " << program_name << " [PORT] [COMMAND_FILE]" << std::endl;
    std::cout << "  PORT          The port to listen on (default: 9001)" << std::endl;
    std::cout << "  COMMAND_FILE  Path to a file containing commands to execute" << std::endl;
}

/**
 * @brief Execute commands from a file
 * @param filename Path to the command file
 * @param storage_engine Pointer to the storage engine
 * @return Number of commands executed or -1 on error
 */
int execute_command_file(const std::string& filename, StorageEngine* storage_engine) {
    std::ifstream file(filename);
    if (!file.is_open()) {
        std::cerr << "Error: Could not open command file: " << filename << std::endl;
        return -1;
    }

    int count = 0;
    std::string line;
    while (std::getline(file, line)) {
        // Skip empty lines
        if (line.empty()) {
            continue;
        }

        std::string command;
        std::string key;
        std::string value;

        // Parse the command
        size_t space_pos = line.find(' ');
        if (space_pos != std::string::npos) {
            command = line.substr(0, space_pos);
            std::string rest = line.substr(space_pos + 1);

            if (command == "SET") {
                // Format: SET key value
                size_t key_end = rest.find(' ');
                if (key_end != std::string::npos) {
                    key = rest.substr(0, key_end);
                    value = rest.substr(key_end + 1);
                    
                    // Remove quotes if present
                    if (value.size() >= 2 && value.front() == '"' && value.back() == '"') {
                        value = value.substr(1, value.size() - 2);
                    }
                    
                    storage_engine->set(key, value);
                    std::cout << "SET " << key << " successful" << std::endl;
                }
            } else if (command == "GET") {
                // Format: GET key
                key = rest;
                
                // Assuming StorageEngine::get returns bool and takes a reference parameter for the value
                std::string result_value;
                bool found = storage_engine->get(key, result_value);  // Pass result_value by reference
                
                if (found) {
                    std::cout << "GET " << key << ": " << result_value << std::endl;
                } else {
                    std::cout << "GET " << key << ": (nil)" << std::endl;
                }
            } else if (command == "DEL") {
                // Format: DEL key
                key = rest;
                bool success = storage_engine->del(key);
                std::cout << "DEL " << key << ": " << (success ? "successful" : "key not found") << std::endl;
            } else {
                std::cerr << "Unknown command: " << command << std::endl;
                continue;
            }
        } else {
            std::cerr << "Invalid command format: " << line << std::endl;
            continue;
        }

        count++;
    }

    file.close();
    std::cout << "Executed " << count << " commands from file" << std::endl;
    return count;
}

/**
 * @brief Main function
 * @param argc Number of command-line arguments
 * @param argv Array of command-line arguments
 * @return Exit code
 */
int main(int argc, char* argv[]) {
    // Default port
    int port = 9001;
    std::string command_file = "";

    // Parse command-line arguments
    if (argc > 1) {
        if (strcmp(argv[1], "--help") == 0 || strcmp(argv[1], "-h") == 0) {
            print_usage(argv[0]);
            return 0;
        }
        
        try {
            port = std::stoi(argv[1]);
            if (port < 1 || port > 65535) {
                std::cerr << "Error: Port must be between 1 and 65535" << std::endl;
                return 1;
            }
        } catch (const std::exception& e) {
            std::cerr << "Error: Invalid port number" << std::endl;
            print_usage(argv[0]);
            return 1;
        }
    }

    // Check if command file is provided
    if (argc > 2) {
        command_file = argv[2];
    }

    // Set up signal handlers
    signal(SIGINT, signal_handler);
    signal(SIGTERM, signal_handler);

    // Create storage engine
    StorageEngine storage_engine;

    // Execute command file if provided
    if (!command_file.empty()) {
        int result = execute_command_file(command_file, &storage_engine);
        if (result < 0) {
            return 1;
        }
    }

    // Create and start server
    Server server(port, &storage_engine);
    g_server = &server;

    if (server.start() < 0) {
        std::cerr << "Failed to start server" << std::endl;
        return 1;
    }

    // Run server
    server.run();

    return 0;
}