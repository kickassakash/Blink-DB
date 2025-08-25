/**
 * @file storage_engine.h
 * @brief Header file for the BLINK DB storage engine
 * @details This file contains the declarations for the key-value based storage engine
 * which serves as the foundation for the BLINK DB project.
 *
 * @author Your Name
 * @date March 30, 2025
 */

 #ifndef STORAGE_ENGINE_H
 #define STORAGE_ENGINE_H
 
 #include <string>
 #include <unordered_map>
 #include <list>
 #include <chrono>
 #include <memory>
 
 /**
  * @brief Eviction policies supported by the storage engine
  */
 enum EvictionPolicy {
     LRU, ///< Least Recently Used
     LFU  ///< Least Frequently Used
 };
 
 /**
  * @brief Structure to store value and metadata for each key-value entry
  */
 struct KeyValueEntry {
     std::string value; ///< The stored value
     std::chrono::steady_clock::time_point lastAccessed; ///< Last access timestamp
 };
 
 /**
  * @brief Main class for the BLINK DB storage engine
  */
 class StorageEngine {
 public:
     /**
      * @brief Constructor
      * @param maxMemorySize Maximum memory size in bytes
      * @param evictionPolicy Eviction policy to use (LRU by default)
      */
     StorageEngine(size_t maxMemorySize = 10 * 1024 * 1024, EvictionPolicy evictionPolicy = LRU);
 
     /**
      * @brief Destructor
      */
     ~StorageEngine();
 
     /**
      * @brief Set a key-value pair
      * @param key The key
      * @param value The value
      * @return true if successful, false otherwise
      */
     bool set(const std::string& key, const std::string& value);
     
     /**
      * @brief Set a key-value pair (C-string version)
      * @param key The key
      * @param value The value
      * @return true if successful, false otherwise
      */
     bool set(const char* key, const char* value);
 
     /**
      * @brief Get the value for a key
      * @param key The key to look up
      * @param value Reference to store the retrieved value
      * @return true if key found, false otherwise
      */
     bool get(const std::string& key, std::string& value);
     
     /**
      * @brief Get the value for a key (C-string version)
      * @param key The key to look up
      * @return The value if found, nullptr otherwise
      */
     const char* get(const char* key);
 
     /**
      * @brief Delete a key-value pair
      * @param key The key to delete
      * @return true if key found and deleted, false otherwise
      */
     bool del(const std::string& key);
     
     /**
      * @brief Delete a key-value pair (C-string version)
      * @param key The key to delete
      * @return true if key found and deleted, false otherwise
      */
     bool del(const char* key);
 
     /**
      * @brief Get current memory usage
      * @return Memory usage in bytes
      */
     size_t getMemoryUsage() const;
 
     /**
      * @brief Get statistics about the storage engine
      * @return String containing statistics
      */
     std::string getStats() const;
 
 private:
     size_t maxMemorySize; ///< Maximum memory size in bytes
     size_t currentMemorySize; ///< Current memory usage in bytes
     EvictionPolicy evictionPolicy; ///< Current eviction policy
     std::unordered_map<std::string, KeyValueEntry> keyValueStore; ///< Main key-value store
 
     // For LRU policy
     std::list<std::string> accessList; ///< List of keys in order of access (front = most recent)
     std::unordered_map<std::string, std::list<std::string>::iterator> keyIterators; ///< Iterators to keys in the access list
 
     // For LFU policy
     std::unordered_map<std::string, size_t> accessFrequency; ///< Frequency of accesses for each key
     
     // For C-string get method
     std::string tempValue; ///< Temporary storage for C-string return value
 
     /**
      * @brief Update the access list for LRU eviction
      * @param key The key that was accessed
      */
     void updateAccessList(const std::string& key);
 
     /**
      * @brief Evict the oldest entry based on the eviction policy
      * @return true if an entry was evicted, false otherwise
      */
     bool evictOldest();
 };
 
 #endif // STORAGE_ENGINE_H
 