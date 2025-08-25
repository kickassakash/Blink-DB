# BlinkDB: A High-Performance Key-Value Store

## Running the Project

### **Part 1: Core Storage Engine**
```bash
cd part1
make clean
make
make run
```

### **Part 2: Network Server**
```bash
cd part2
make clean
make
make run
```

BLINK DB: A High-Performance In-Memory Key-Value Database
Project Overview
BLINK DB is a high-performance, single-threaded, in-memory key-value database inspired by the architecture of Redis. The project was developed in two main stages: first, the creation of a standalone storage engine with a command-line interface, and second, the integration of a TCP networking layer to transform it into a full-fledged client-server database that communicates using the Redis Serialization Protocol (RESP2).

The primary goal of this project was to gain practical experience in database design, focusing on data structures, memory management, and high-concurrency network programming. The final implementation is a robust system capable of handling thousands of requests per second, benchmarked using the standard redis-benchmark utility.

Core Objectives
The project was guided by the following key objectives:

Database Design from Scratch: To understand the fundamental principles of database construction, including selecting appropriate data structures for efficient CRUD (Create, Read, Update, Delete) operations.

Memory Management: To implement an effective data eviction policy (LRU Cache) to manage memory usage and prevent overflow in a constrained in-memory environment.

Network Integration: To build a networking stack on top of the storage engine, enabling it to function as a server that can handle multiple client connections concurrently.

High-Concurrency Handling: To utilize modern I/O multiplexing techniques (epoll) to manage numerous simultaneous client requests on a single thread, ensuring high throughput and low latency.

Protocol Implementation: To correctly implement the RESP2 wire protocol, allowing compatibility with standard Redis clients and benchmarking tools.

Part 1: The Storage Engine
The first phase focused on building the core component of the database: the storage engine. This engine is responsible for all data manipulation.

Design and Implementation
Workload Optimization: The storage engine was optimized for a balanced workload. This choice was made because many real-world applications, such as content management systems and agile development tools, exhibit a relatively even mix of read and write operations. An architecture that doesn't heavily penalize any single operation type provides the most versatile performance.

Core Data Structure: A Hash Table (specifically std::unordered_map in C++) was chosen as the primary data structure.

Justification: The hash table provides an average time complexity of O(1) for SET (insert/update), GET (read), and DEL (delete) operations. This excellent performance across all fundamental operations makes it the ideal choice for a balanced workload, ensuring no single operation becomes a bottleneck.

Memory Management and Eviction Policy: To prevent the in-memory database from exhausting its allocated memory, a Least Recently Used (LRU) Cache eviction mechanism was implemented.

Mechanism: The LRU cache was built using a combination of a hash table and a doubly linked list.

The hash table stores keys and pointers to nodes in the doubly linked list, providing O(1) lookup.

The doubly linked list maintains the order of access. The most recently accessed item is at the head, and the least recently used item is at the tail.

Operation: When a key is accessed (GET or SET), its corresponding node is moved to the head of the list. If a new key is added and the database is at full capacity, the key-value pair at the tail of the list is evicted. This combination of data structures allows all cache operations (lookup, insertion, and eviction) to be performed in O(1) time.

REPL Interface: A simple REPL (Read-Eval-Print Loop) was created to test and demonstrate the storage engine's functionality. It accepted SET, GET, and DEL commands, providing an immediate way to interact with the database locally before the network layer was built.

Part 2: The Networked BLINK DB
The second phase involved evolving the storage engine into a fully functional server that could be accessed over a network.

Architecture and Design
Concurrency Model: The server was designed to be single-threaded but handle multiple clients concurrently using I/O Multiplexing with epoll (on Linux).

Justification: epoll is a highly scalable and efficient mechanism for handling a large number of simultaneous connections. Unlike a thread-per-client model, which can be resource-intensive and suffer from context-switching overhead, epoll allows a single thread to monitor many file descriptors (network sockets). The thread only wakes up to process I/O events (e.g., a new connection or incoming data), making it extremely efficient for I/O-bound workloads typical of a database server.

Communication Protocol: Communication between the client and server is handled exclusively through the Redis Serialization Protocol (RESP2).

Implementation: A robust parser and serializer for the RESP2 format were developed. This enables BLINK DB to correctly interpret commands from and send responses to any standard Redis client. Implementing this protocol was crucial for using redis-benchmark for evaluation.

Integration: The network layer was cleanly integrated with the storage engine. The main server loop uses epoll_wait() to listen for events. Upon receiving a request, the server reads the data from the client socket, parses the RESP2-encoded command, executes the corresponding storage engine function (set, get, or del), serializes the result back into RESP2 format, and writes it back to the client socket.

Performance Evaluation and Outcomes
The performance of BLINK DB was rigorously tested using the redis-benchmark utility, which simulates various workloads with multiple parallel connections.

Export to Sheets

Analysis: The results demonstrate the high throughput of BLINK DB, a direct consequence of the efficient data structures and the non-blocking I/O model. The performance remains strong even with a high number of parallel connections, showcasing the scalability of the epoll-based design.

Documentation
Comprehensive documentation for the source code was generated using Doxygen. Doxygen-style comments were integrated throughout the codebase, allowing for the automatic generation of both HTML and PDF documentation that details classes, methods, and their functionalities. This ensures the project is well-documented, maintainable, and easy for other developers to understand.

Conclusion and Future Work
This project successfully achieved its goal of building a high-performance, Redis-compatible in-memory database from the ground up. The design choices—a hash map for balanced workloads, an LRU cache for memory management, and epoll for concurrent I/O—proved effective in creating a fast and scalable system.

Potential areas for future development include:

Persistence: Implementing mechanisms like snapshotting (similar to Redis RDB) or an append-only file (AOF) to save data to disk and provide durability.

More Data Structures: Adding support for other complex data types found in Redis, such as Lists, Sets, and Hashes.

Replication: Introducing a primary-replica architecture to enhance data availability and read scalability.

Clustering: Evolving the single-node architecture into a distributed system to allow for horizontal scaling.