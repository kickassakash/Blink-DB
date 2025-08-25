/**
 * @file resp.h
 * @brief Header file for RESP (Redis Serialization Protocol) implementation
 *
 * This file contains the declarations for parsing and serializing data according
 * to the Redis RESP-2 protocol specification.
 *
 * @date March 30, 2025
 */

 #ifndef RESP_H
 #define RESP_H
 
 #include <string>
 #include <vector>
 #include <memory>
 
 namespace resp {
 
 /**
  * @enum RespType
  * @brief Enumeration of RESP data types
  */
 enum class RespType {
     STRING,     ///< Simple string (+)
     ERROR,      ///< Error (-)
     INTEGER,    ///< Integer (:)
     BULK_STRING, ///< Bulk string ($)
     ARRAY,      ///< Array (*)
     NULL_VALUE  ///< Special case for null bulk string/array
 };
 
 /**
  * @class RespData
  * @brief Base class for RESP data types
  */
 class RespData {
 public:
     /**
      * @brief Destructor
      */
     virtual ~RespData() = default;
 
     /**
      * @brief Get the type of RESP data
      * @return The RESP data type
      */
     virtual RespType type() const = 0;
 
     /**
      * @brief Serialize the RESP data to a string
      * @return The serialized data in RESP format
      */
     virtual std::string serialize() const = 0;
 };
 
 /**
  * @class RespString
  * @brief Simple string in RESP format
  */
 class RespString : public RespData {
 public:
     /**
      * @brief Constructor
      * @param value The string value
      */
     explicit RespString(const std::string& value);
 
     /**
      * @brief Get the type of RESP data
      * @return RespType::STRING
      */
     RespType type() const override;
 
     /**
      * @brief Get the string value
      * @return The string value
      */
     const std::string& value() const;
 
     /**
      * @brief Serialize the RESP string
      * @return The serialized string in RESP format
      */
     std::string serialize() const override;
 
 private:
     std::string value_; ///< The string value
 };
 
 /**
  * @class RespError
  * @brief Error in RESP format
  */
 class RespError : public RespData {
 public:
     /**
      * @brief Constructor
      * @param message The error message
      */
     explicit RespError(const std::string& message);
 
     /**
      * @brief Get the type of RESP data
      * @return RespType::ERROR
      */
     RespType type() const override;
 
     /**
      * @brief Get the error message
      * @return The error message
      */
     const std::string& message() const;
 
     /**
      * @brief Serialize the RESP error
      * @return The serialized error in RESP format
      */
     std::string serialize() const override;
 
 private:
     std::string message_; ///< The error message
 };
 
 /**
  * @class RespInteger
  * @brief Integer in RESP format
  */
 class RespInteger : public RespData {
 public:
     /**
      * @brief Constructor
      * @param value The integer value
      */
     explicit RespInteger(long long value);
 
     /**
      * @brief Get the type of RESP data
      * @return RespType::INTEGER
      */
     RespType type() const override;
 
     /**
      * @brief Get the integer value
      * @return The integer value
      */
     long long value() const;
 
     /**
      * @brief Serialize the RESP integer
      * @return The serialized integer in RESP format
      */
     std::string serialize() const override;
 
 private:
     long long value_; ///< The integer value
 };
 
 /**
  * @class RespBulkString
  * @brief Bulk string in RESP format
  */
 class RespBulkString : public RespData {
 public:
     /**
      * @brief Constructor
      * @param value The string value
      */
     explicit RespBulkString(const std::string& value);
 
     /**
      * @brief Constructor for null bulk string
      */
     RespBulkString();
 
     /**
      * @brief Get the type of RESP data
      * @return RespType::BULK_STRING or RespType::NULL_VALUE
      */
     RespType type() const override;
 
     /**
      * @brief Check if the bulk string is null
      * @return true if null, false otherwise
      */
     bool isNull() const;
 
     /**
      * @brief Get the string value
      * @return The string value
      */
     const std::string& value() const;
 
     /**
      * @brief Serialize the RESP bulk string
      * @return The serialized bulk string in RESP format
      */
     std::string serialize() const override;
 
 private:
     std::string value_; ///< The string value
     bool isNull_; ///< Flag indicating if the bulk string is null
 };
 
 /**
  * @class RespArray
  * @brief Array in RESP format
  */
 class RespArray : public RespData {
 public:
     /**
      * @brief Constructor
      * @param elements The array elements
      */
     explicit RespArray(const std::vector<std::shared_ptr<RespData>>& elements);
 
     /**
      * @brief Constructor for null array
      */
     RespArray();
 
     /**
      * @brief Get the type of RESP data
      * @return RespType::ARRAY or RespType::NULL_VALUE
      */
     RespType type() const override;
 
     /**
      * @brief Check if the array is null
      * @return true if null, false otherwise
      */
     bool isNull() const;
 
     /**
      * @brief Get the array elements
      * @return The array elements
      */
     const std::vector<std::shared_ptr<RespData>>& elements() const;
 
     /**
      * @brief Serialize the RESP array
      * @return The serialized array in RESP format
      */
     std::string serialize() const override;
 
 private:
     std::vector<std::shared_ptr<RespData>> elements_; ///< The array elements
     bool isNull_; ///< Flag indicating if the array is null
 };
 
 /**
  * @brief Parse a RESP message
  * @param data The RESP message to parse
  * @param index The starting index (modified during parsing)
  * @return Pointer to the parsed RESP data, or nullptr on error
  */
 std::shared_ptr<RespData> parseMessage(const std::string& data, size_t& index);
 
 /**
  * @brief Parse RESP data from a buffer
  * @param buffer The buffer containing RESP data
  * @return Pointer to the parsed RESP data, or nullptr if incomplete or error
  */
 std::shared_ptr<RespData> parse(std::string& buffer);
 
 /**
  * @brief Parse multiple RESP commands from a buffer
  * @param buffer The buffer containing multiple RESP commands
  * @return Vector of parsed RESP commands
  */
 std::vector<std::shared_ptr<RespData>> parseMultipleCommands(std::string& buffer);
 
 /**
  * @brief Extract a command and arguments from RESP data
  * @param data The RESP data (should be a RESP array)
  * @param command Output parameter for the command
  * @param args Output parameter for the arguments
  * @return true if successful, false otherwise
  */
 bool extractCommand(std::shared_ptr<RespData> data, std::string& command, std::vector<std::string>& args);
 
 /**
  * @brief Create a string response
  * @param value The string value
  * @return Pointer to the RESP data
  */
 std::shared_ptr<RespData> createStringResponse(const std::string& value);
 
 /**
  * @brief Create an error response
  * @param message The error message
  * @return Pointer to the RESP data
  */
 std::shared_ptr<RespData> createErrorResponse(const std::string& message);
 
 /**
  * @brief Create an integer response
  * @param value The integer value
  * @return Pointer to the RESP data
  */
 std::shared_ptr<RespData> createIntegerResponse(long long value);
 
 /**
  * @brief Create a bulk string response
  * @param value The string value
  * @return Pointer to the RESP data
  */
 std::shared_ptr<RespData> createBulkStringResponse(const std::string& value);
 
 /**
  * @brief Create a null response
  * @return Pointer to the RESP data
  */
 std::shared_ptr<RespData> createNullResponse();
 
 /**
  * @brief Create an array response
  * @param elements The array elements
  * @return Pointer to the RESP data
  */
 std::shared_ptr<RespData> createArrayResponse(const std::vector<std::shared_ptr<RespData>>& elements);
 
 /**
  * @brief Create an OK response (+OK\r\n)
  * @return Pointer to the RESP data
  */
 std::shared_ptr<RespData> createOkResponse();
 
 } // namespace resp
 
 #endif // RESP_H
 