/**
 * @file storage_engine.cpp
 * @brief Implementation of the BLINK DB storage engine
 * @details This file contains the implementation of a key-value based storage engine
 * which serves as the foundation for the BLINK DB project. It provides operations
 * for setting, getting, and deleting key-value pairs.
 *
 * @author Your Name
 * @date March 30, 2025
 */

 #include "storage_engine.h"
 #include <iostream>
 #include <sstream>
 #include <algorithm>
 #include <cstring>
 #include <cassert>
 #include <functional>
 #include <utility>
 
 /**
  * @brief Constructor for the StorageEngine class
  * @param maxMemorySize Maximum memory size for the storage engine in bytes
  * @param evictionPolicy The cache eviction policy to use (LRU by default)
  */
 StorageEngine::StorageEngine(size_t maxMemorySize, EvictionPolicy evictionPolicy)
     : maxMemorySize(maxMemorySize), currentMemorySize(0), evictionPolicy(evictionPolicy) {
     std::cout << "Storage Engine initialized with " << maxMemorySize
               << " bytes maximum capacity using "
               << (evictionPolicy == LRU ? "LRU" : "LFU") << " eviction policy." << std::endl;
 }
 
 /**
  * @brief Destructor for the StorageEngine class
  */
 StorageEngine::~StorageEngine() {
     // Clean up any resources
     keyValueStore.clear();
     accessList.clear();
     accessFrequency.clear();
     std::cout << "Storage Engine destroyed." << std::endl;
 }
 
 /**
  * @brief Set a key-value pair in the storage engine
  * @param key The key to set
  * @param value The value to associate with the key
  * @return true if the operation was successful, false otherwise
  */
 bool StorageEngine::set(const std::string& key, const std::string& value) {
     // Calculate the memory required for this entry
     size_t entrySize = key.size() + value.size() + sizeof(KeyValueEntry);
     
     // Check if key already exists
     auto it = keyValueStore.find(key);
     if (it != keyValueStore.end()) {
         // Update existing key
         currentMemorySize -= (it->first.size() + it->second.value.size() + sizeof(KeyValueEntry));
         it->second.value = value;
         it->second.lastAccessed = std::chrono::steady_clock::now();
         
         // Update the access list for LRU
         if (evictionPolicy == LRU) {
             updateAccessList(key);
         } else if (evictionPolicy == LFU) {
             accessFrequency[key]++;
         }
         
         currentMemorySize += entrySize;
     } else {
         // Check if we need to make room
         while (currentMemorySize + entrySize > maxMemorySize && !keyValueStore.empty()) {
             if (!evictOldest()) {
                 return false;
             }
         }
         
         // Add new key-value pair
         KeyValueEntry entry;
         entry.value = value;
         entry.lastAccessed = std::chrono::steady_clock::now();
         keyValueStore[key] = entry;
         
         // Update access information
         if (evictionPolicy == LRU) {
             accessList.push_front(key);
             keyIterators[key] = accessList.begin();
         } else if (evictionPolicy == LFU) {
             accessFrequency[key] = 1;
         }
         
         currentMemorySize += entrySize;
     }
     
     return true;
 }
 
 /**
  * @brief Set a key-value pair in the storage engine (C-string version)
  * @param key The key to set
  * @param value The value to associate with the key
  * @return true if the operation was successful, false otherwise
  */
 bool StorageEngine::set(const char* key, const char* value) {
     return set(std::string(key), std::string(value));
 }
 
 /**
  * @brief Get the value associated with a key
  * @param key The key to look up
  * @param value Reference to store the retrieved value
  * @return true if the key was found, false otherwise
  */
 bool StorageEngine::get(const std::string& key, std::string& value) {
     auto it = keyValueStore.find(key);
     if (it != keyValueStore.end()) {
         value = it->second.value;
         it->second.lastAccessed = std::chrono::steady_clock::now();
         
         // Update access information
         if (evictionPolicy == LRU) {
             updateAccessList(key);
         } else if (evictionPolicy == LFU) {
             accessFrequency[key]++;
         }
         
         return true;
     }
     
     return false;
 }
 
 /**
  * @brief Get the value for a key (C-string version)
  * @param key The key to look up
  * @return The value if found, nullptr otherwise
  */
 const char* StorageEngine::get(const char* key) {
     if (get(std::string(key), tempValue)) {
         return tempValue.c_str();
     }
     return nullptr;
 }
 
 /**
  * @brief Delete a key-value pair from the storage engine
  * @param key The key to delete
  * @return true if the key was found and deleted, false otherwise
  */
 bool StorageEngine::del(const std::string& key) {
     auto it = keyValueStore.find(key);
     if (it != keyValueStore.end()) {
         // Update memory usage
         currentMemorySize -= (it->first.size() + it->second.value.size() + sizeof(KeyValueEntry));
         
         // Remove from access tracking structures
         if (evictionPolicy == LRU) {
             accessList.erase(keyIterators[key]);
             keyIterators.erase(key);
         } else if (evictionPolicy == LFU) {
             accessFrequency.erase(key);
         }
         
         // Remove from main store
         keyValueStore.erase(it);
         return true;
     }
     
     return false;
 }
 
 /**
  * @brief Delete a key-value pair (C-string version)
  * @param key The key to delete
  * @return true if key found and deleted, false otherwise
  */
 bool StorageEngine::del(const char* key) {
     return del(std::string(key));
 }
 
 /**
  * @brief Get the current memory usage of the storage engine
  * @return The current memory usage in bytes
  */
 size_t StorageEngine::getMemoryUsage() const {
     return currentMemorySize;
 }
 
 /**
  * @brief Get statistics about the storage engine
  * @return A string containing statistics
  */
 std::string StorageEngine::getStats() const {
     std::stringstream ss;
     ss << "BLINK DB Storage Engine Stats:" << std::endl;
     ss << "Keys count: " << keyValueStore.size() << std::endl;
     ss << "Memory usage: " << currentMemorySize << " / " << maxMemorySize << " bytes" << std::endl;
     ss << "Memory utilization: " << (currentMemorySize * 100.0 / maxMemorySize) << "%" << std::endl;
     return ss.str();
 }
 
 /**
  * @brief Update the access list for LRU eviction
  * @param key The key that was accessed
  */
 void StorageEngine::updateAccessList(const std::string& key) {
     // Move the key to the front of the list
     accessList.erase(keyIterators[key]);
     accessList.push_front(key);
     keyIterators[key] = accessList.begin();
 }
 
 /**
  * @brief Evict the oldest entry based on the eviction policy
  * @return true if an entry was evicted, false otherwise
  */
 bool StorageEngine::evictOldest() {
     if (keyValueStore.empty()) {
         return false;
     }
     
     std::string keyToEvict;
     if (evictionPolicy == LRU) {
         // LRU: Evict the least recently used key
         keyToEvict = accessList.back();
         accessList.pop_back();
         keyIterators.erase(keyToEvict);
     } else if (evictionPolicy == LFU) {
         // LFU: Evict the least frequently used key
         auto minFreqIt = std::min_element(
             accessFrequency.begin(), accessFrequency.end(),
             [](const auto& a, const auto& b) { return a.second < b.second; }
         );
         if (minFreqIt != accessFrequency.end()) {
             keyToEvict = minFreqIt->first;
             accessFrequency.erase(minFreqIt);
         } else {
             return false;
         }
     }
     
     // Evict the key
     auto it = keyValueStore.find(keyToEvict);
     if (it != keyValueStore.end()) {
         currentMemorySize -= (it->first.size() + it->second.value.size() + sizeof(KeyValueEntry));
         keyValueStore.erase(it);
         return true;
     }
     
     return false;
 }
 