/**
 * @file resp.cpp
 * @brief Implementation of RESP (Redis Serialization Protocol)
 *
 * This file contains the implementation of the RESP protocol, which is used for
 * communication between the BLINK DB server and clients.
 *
 * @date March 30, 2025
 */

 #include "../include/resp.h"
 #include <sstream>
 #include <stdexcept>
 #include <algorithm>
 
 namespace resp {
 
 /* RespString implementation */
 
 RespString::RespString(const std::string& value) : value_(value) {}
 
 RespType RespString::type() const {
     return RespType::STRING;
 }
 
 const std::string& RespString::value() const {
     return value_;
 }
 
 std::string RespString::serialize() const {
     return "+" + value_ + "\r\n";
 }
 
 /* RespError implementation */
 
 RespError::RespError(const std::string& message) : message_(message) {}
 
 RespType RespError::type() const {
     return RespType::ERROR;
 }
 
 const std::string& RespError::message() const {
     return message_;
 }
 
 std::string RespError::serialize() const {
     return "-" + message_ + "\r\n";
 }
 
 /* RespInteger implementation */
 
 RespInteger::RespInteger(long long value) : value_(value) {}
 
 RespType RespInteger::type() const {
     return RespType::INTEGER;
 }
 
 long long RespInteger::value() const {
     return value_;
 }
 
 std::string RespInteger::serialize() const {
     return ":" + std::to_string(value_) + "\r\n";
 }
 
 /* RespBulkString implementation */
 
 RespBulkString::RespBulkString(const std::string& value) : value_(value), isNull_(false) {}
 
 RespBulkString::RespBulkString() : value_(""), isNull_(true) {}
 
 RespType RespBulkString::type() const {
     return isNull_ ? RespType::NULL_VALUE : RespType::BULK_STRING;
 }
 
 bool RespBulkString::isNull() const {
     return isNull_;
 }
 
 const std::string& RespBulkString::value() const {
     return value_;
 }
 
 std::string RespBulkString::serialize() const {
     if (isNull_) {
         return "$-1\r\n";
     }
     return "$" + std::to_string(value_.length()) + "\r\n" + value_ + "\r\n";
 }
 
 /* RespArray implementation */
 
 RespArray::RespArray(const std::vector<std::shared_ptr<RespData>>& elements) 
     : elements_(elements), isNull_(false) {}
 
 RespArray::RespArray() : isNull_(true) {}
 
 RespType RespArray::type() const {
     return isNull_ ? RespType::NULL_VALUE : RespType::ARRAY;
 }
 
 bool RespArray::isNull() const {
     return isNull_;
 }
 
 const std::vector<std::shared_ptr<RespData>>& RespArray::elements() const {
     return elements_;
 }
 
 std::string RespArray::serialize() const {
     if (isNull_) {
         return "*-1\r\n";
     }
     
     std::string result = "*" + std::to_string(elements_.size()) + "\r\n";
     for (const auto& element : elements_) {
         result += element->serialize();
     }
     return result;
 }
 
 /* Parsing functions */
 
 std::shared_ptr<RespData> parseMessage(const std::string& data, size_t& index) {
     if (index >= data.length()) {
         return nullptr;
     }
 
     char type = data[index++];
     switch (type) {
         case '+': { // Simple string
             size_t end = data.find("\r\n", index);
             if (end == std::string::npos) {
                 return nullptr; // Incomplete
             }
             std::string value = data.substr(index, end - index);
             index = end + 2; // Skip \r\n
             return std::make_shared<RespString>(value);
         }
         case '-': { // Error
             size_t end = data.find("\r\n", index);
             if (end == std::string::npos) {
                 return nullptr; // Incomplete
             }
             std::string message = data.substr(index, end - index);
             index = end + 2; // Skip \r\n
             return std::make_shared<RespError>(message);
         }
         case ':': { // Integer
             size_t end = data.find("\r\n", index);
             if (end == std::string::npos) {
                 return nullptr; // Incomplete
             }
             std::string num_str = data.substr(index, end - index);
             index = end + 2; // Skip \r\n
             try {
                 long long value = std::stoll(num_str);
                 return std::make_shared<RespInteger>(value);
             } catch (const std::exception& e) {
                 return nullptr; // Invalid integer
             }
         }
         case '$': { // Bulk string
             size_t end = data.find("\r\n", index);
             if (end == std::string::npos) {
                 return nullptr; // Incomplete
             }
             std::string length_str = data.substr(index, end - index);
             index = end + 2; // Skip \r\n
             try {
                 long long length = std::stoll(length_str);
                 if (length == -1) {
                     // Null bulk string
                     return std::make_shared<RespBulkString>();
                 } else if (length >= 0) {
                     // Check if we have enough data
                     if (index + length + 2 > data.length()) {
                         return nullptr; // Incomplete
                     }
                     std::string value = data.substr(index, length);
                     index += length + 2; // Skip the value and \r\n
                     return std::make_shared<RespBulkString>(value);
                 } else {
                     return nullptr; // Invalid length
                 }
             } catch (const std::exception& e) {
                 return nullptr; // Invalid length
             }
         }
         case '*': { // Array
             size_t end = data.find("\r\n", index);
             if (end == std::string::npos) {
                 return nullptr; // Incomplete
             }
             std::string length_str = data.substr(index, end - index);
             index = end + 2; // Skip \r\n
             try {
                 long long length = std::stoll(length_str);
                 if (length == -1) {
                     // Null array
                     return std::make_shared<RespArray>();
                 } else if (length >= 0) {
                     std::vector<std::shared_ptr<RespData>> elements;
                     for (long long i = 0; i < length; i++) {
                         auto element = parseMessage(data, index);
                         if (!element) {
                             return nullptr; // Incomplete
                         }
                         elements.push_back(element);
                     }
                     return std::make_shared<RespArray>(elements);
                 } else {
                     return nullptr; // Invalid length
                 }
             } catch (const std::exception& e) {
                 return nullptr; // Invalid length
             }
         }
         default:
             return nullptr; // Invalid type
     }
 }
 
 std::shared_ptr<RespData> parse(std::string& buffer) {
     size_t index = 0;
     auto result = parseMessage(buffer, index);
     if (result) {
         // Remove the parsed part from the buffer
         buffer.erase(0, index);
     }
     return result;
 }
 
 std::vector<std::shared_ptr<RespData>> parseMultipleCommands(std::string& buffer) {
     std::vector<std::shared_ptr<RespData>> commands;
     while (true) {
         auto cmd = parse(buffer);
         if (!cmd) {
             break;
         }
         commands.push_back(cmd);
     }
     return commands;
 }
 
 bool extractCommand(std::shared_ptr<RespData> data, std::string& command, std::vector<std::string>& args) {
     command.clear();
     args.clear();
 
     // Command should be a RESP array
     auto array = std::dynamic_pointer_cast<RespArray>(data);
     if (!array || array->isNull()) {
         return false;
     }
 
     const auto& elements = array->elements();
     if (elements.empty()) {
         return false;
     }
 
     // First element is the command
     auto cmd_str = std::dynamic_pointer_cast<RespBulkString>(elements[0]);
     if (!cmd_str || cmd_str->isNull()) {
         return false;
     }
     command = cmd_str->value();
 
     // Remaining elements are arguments
     for (size_t i = 0; i < elements.size(); i++) {
         auto arg = std::dynamic_pointer_cast<RespBulkString>(elements[i]);
         if (!arg || arg->isNull()) {
             continue;
         }
         args.push_back(arg->value());
     }
 
     return true;
 }
 
 /* Response creation functions */
 
 std::shared_ptr<RespData> createStringResponse(const std::string& value) {
     return std::make_shared<RespString>(value);
 }
 
 std::shared_ptr<RespData> createErrorResponse(const std::string& message) {
     return std::make_shared<RespError>(message);
 }
 
 std::shared_ptr<RespData> createIntegerResponse(long long value) {
     return std::make_shared<RespInteger>(value);
 }
 
 std::shared_ptr<RespData> createBulkStringResponse(const std::string& value) {
     return std::make_shared<RespBulkString>(value);
 }
 
 std::shared_ptr<RespData> createNullResponse() {
     return std::make_shared<RespBulkString>();
 }
 
 std::shared_ptr<RespData> createArrayResponse(const std::vector<std::shared_ptr<RespData>>& elements) {
     return std::make_shared<RespArray>(elements);
 }
 
 std::shared_ptr<RespData> createOkResponse() {
     return std::make_shared<RespString>("OK");
 }
 
 } // namespace resp 