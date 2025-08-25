/**
 * @file storage_engine.cpp
 * @brief Implementation of the StorageEngine class
 *
 * This file contains the implementation of the StorageEngine class, which provides
 * methods for storing, retrieving, and deleting key-value pairs in the BLINK DB database.
 *
 * @date March 30, 2025
 */

 #include "../include/storage_engine.h"

 /**
  * @brief Constructor for StorageEngine class
  */
 StorageEngine::StorageEngine() {
     // Initialize the storage engine
 }
 
 /**
  * @brief Destructor for StorageEngine class
  */
 StorageEngine::~StorageEngine() {
     // Clean up resources
 }
 
 /**
  * @brief Set a key-value pair in the database
  * @param key The key to set
  * @param value The value to set
  * @return true if successful, false otherwise
  */
 bool StorageEngine::set(const std::string& key, const std::string& value) {
     std::lock_guard<std::mutex> lock(mutex_);
     data_[key] = value;
     return true;
 }
 
 /**
  * @brief Get the value for a key from the database
  * @param key The key to look up
  * @param value Reference to store the retrieved value
  * @return true if the key was found, false otherwise
  */
 bool StorageEngine::get(const std::string& key, std::string& value) {
     std::lock_guard<std::mutex> lock(mutex_);
     auto it = data_.find(key);
     if (it == data_.end()) {
         return false;
     }
     value = it->second;
     return true;
 }
 
 /**
  * @brief Delete a key-value pair from the database
  * @param key The key to delete
  * @return true if the key was found and deleted, false otherwise
  */
 bool StorageEngine::del(const std::string& key) {
     std::lock_guard<std::mutex> lock(mutex_);
     return data_.erase(key) > 0;
 } 