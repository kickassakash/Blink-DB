/**
 * @file repl.cpp
 * @brief Implementation of a simple REPL (Read-Eval-Print Loop) for BLINK DB
 * @details This file contains the implementation of a simple command-line interface
 * to interact with the BLINK DB storage engine. It supports SET, GET, and DEL commands.
 *
 * @author Your Name
 * @date March 30, 2025
 */

 #include <iostream>
 #include <string>
 #include <vector>
 #include <sstream>
 #include <algorithm>
 #include "../include/storage_engine.h"
 
 // Function prototypes
 void printHelp();
 std::vector<std::string> tokenize(const std::string& input);
 void processCommand(const std::vector<std::string>& tokens, StorageEngine& engine);
 
 /**
  * @brief Main function to run the REPL
  * @return Exit code
  */
 int main() {
     // Initialize the storage engine (10MB default size, LRU eviction policy)
     StorageEngine engine(10 * 1024 * 1024, LRU);
     
     std::string input;
     std::cout << "=== BLINK DB Storage Engine REPL ===" << std::endl;
     std::cout << "Type 'HELP' for available commands or 'EXIT' to quit." << std::endl;
     
     // Main REPL loop
     while (true) {
         // Read
         std::cout << "User> ";
         std::getline(std::cin, input);
         
         // Check for exit command
         if (input == "EXIT" || input == "exit" || input == "quit" || input == "QUIT") {
             std::cout << "Exiting BLINK DB REPL..." << std::endl;
             break;
         }
         
         // Tokenize and process the command
         std::vector<std::string> tokens = tokenize(input);
         if (!tokens.empty()) {
             processCommand(tokens, engine);
         }
     }
     
     return 0;
 }
 
 /**
  * @brief Print help information
  */
 void printHelp() {
     std::cout << "Available commands:" << std::endl;
     std::cout << " SET <key> \"<value>\" - Set a key-value pair" << std::endl;
     std::cout << " GET <key> - Get the value for a key" << std::endl;
     std::cout << " DEL <key> - Delete a key-value pair" << std::endl;
     std::cout << " STATS - Show storage engine statistics" << std::endl;
     std::cout << " HELP - Show this help message" << std::endl;
     std::cout << " EXIT - Exit the REPL" << std::endl;
 }
 
 /**
  * @brief Tokenize an input string into a vector of tokens
  * @param input The input string to tokenize
  * @return A vector of tokens
  */
 std::vector<std::string> tokenize(const std::string& input) {
     std::vector<std::string> tokens;
     std::istringstream iss(input);
     std::string token;
     bool inQuotes = false;
     std::string quotedString;
     
     while (iss >> token) {
         // Check for quotes
         if (!inQuotes && token.front() == '"') {
             inQuotes = true;
             quotedString = token.substr(1); // Remove opening quote
             if (token.back() == '"' && token.size() > 1) {
                 // Case where quotes are in the same token
                 inQuotes = false;
                 quotedString = quotedString.substr(0, quotedString.size() - 1); // Remove closing quote
                 tokens.push_back(quotedString);
             }
         } else if (inQuotes && token.back() == '"') {
             // End of quoted string
             inQuotes = false;
             quotedString += " " + token.substr(0, token.size() - 1); // Remove closing quote
             tokens.push_back(quotedString);
         } else if (inQuotes) {
             // Middle of quoted string
             quotedString += " " + token;
         } else {
             tokens.push_back(token);
         }
     }
     
     // Handle unclosed quotes
     if (inQuotes) {
         tokens.push_back(quotedString);
     }
     
     return tokens;
 }
 
 /**
  * @brief Process a command
  * @param tokens The tokenized command
  * @param engine Reference to the storage engine
  */
 void processCommand(const std::vector<std::string>& tokens, StorageEngine& engine) {
     std::string command = tokens[0];
     // Convert command to uppercase
     for (char& c : command) {
         c = toupper(c);
     }
     
     if (command == "HELP") {
         printHelp();
     } else if (command == "SET") {
         if (tokens.size() < 3) {
             std::cout << "Error: SET command requires a key and a value." << std::endl;
             return;
         }
         
         const std::string& key = tokens[1];
         const std::string& value = tokens[2];
         if (engine.set(key, value)) {
             std::cout << "OK" << std::endl;
         } else {
             std::cout << "Error: Failed to set key-value pair." << std::endl;
         }
     } else if (command == "GET") {
         if (tokens.size() < 2) {
             std::cout << "Error: GET command requires a key." << std::endl;
             return;
         }
         
         const std::string& key = tokens[1];
         std::string value;
         if (engine.get(key, value)) {
             std::cout << value << std::endl;
         } else {
             std::cout << "NULL" << std::endl;
         }
     } else if (command == "DEL") {
         if (tokens.size() < 2) {
             std::cout << "Error: DEL command requires a key." << std::endl;
             return;
         }
         
         const std::string& key = tokens[1];
         if (engine.del(key)) {
             std::cout << "OK" << std::endl;
         } else {
             std::cout << "Does not exist." << std::endl;
         }
     } else if (command == "STATS") {
         std::cout << engine.getStats() << std::endl;
     } else {
         std::cout << "Unknown command: " << command << std::endl;
         printHelp();
     }
 }
 