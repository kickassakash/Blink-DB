/**
 * @file storage_engine.h
 * @brief Header file for the BLINK DB storage engine
 *
 * This file contains the declaration of the StorageEngine class, which is responsible
 * for storing and retrieving data in the BLINK DB database.
 *
 * @date March 30, 2025
 */

 #ifndef STORAGE_ENGINE_H
 #define STORAGE_ENGINE_H
 
 #include <string>
 #include <unordered_map>
 #include <mutex>
 
 /**
  * @class StorageEngine
  * @brief Storage engine for BLINK DB
  *
  * This class provides methods for storing, retrieving, and deleting key-value pairs
  * in the BLINK DB database. It uses a mutex for thread-safety to support concurrent
  * operations from multiple clients.
  */
 class StorageEngine {
 public:
     /**
      * @brief Constructor for StorageEngine class
      */
     StorageEngine();
 
     /**
      * @brief Destructor for StorageEngine class
      */
     ~StorageEngine();
 
     /**
      * @brief Set a key-value pair in the database
      * @param key The key to set
      * @param value The value to set
      * @return true if successful, false otherwise
      */
     bool set(const std::string& key, const std::string& value);
 
     /**
      * @brief Get the value for a key from the database
      * @param key The key to look up
      * @param value Reference to store the retrieved value
      * @return true if the key was found, false otherwise
      */
     bool get(const std::string& key, std::string& value);
 
     /**
      * @brief Delete a key-value pair from the database
      * @param key The key to delete
      * @return true if the key was found and deleted, false otherwise
      */
     bool del(const std::string& key);
 
 private:
     /// Mutex for thread-safe access to the data store
     std::mutex mutex_;
 
     /// In-memory storage for key-value pairs
     std::unordered_map<std::string, std::string> data_;
 };
 
 #endif // STORAGE_ENGINE_H
 