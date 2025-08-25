/**
 * @file server.cpp
 * @brief Implementation of the BLINK DB TCP server
 * 
 * This file implements the Server class defined in server.h, which handles client
 * connections and commands using the RESP protocol.
 * 
 * @date March 30, 2025
 */

#include "../include/server.h"
#include "../include/resp.h"
#include <iostream>
#include <string.h>
#include <unistd.h>
#include <fcntl.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <algorithm>

#ifdef __linux__
#include <sys/epoll.h>
#elif defined(__APPLE__) || defined(__FreeBSD__) || defined(__OpenBSD__) || defined(__NetBSD__)
#include <sys/event.h>
#endif

Server::Server(int port, StorageEngine* storage_engine)
    : port_(port), server_fd_(-1), running_(false), storage_engine_(storage_engine) {
}

Server::~Server() {
    stop();
}

int Server::init_server_socket() {
    // Create socket
    server_fd_ = socket(AF_INET, SOCK_STREAM, 0);
    if (server_fd_ < 0) {
        std::cerr << "Error creating socket: " << strerror(errno) << std::endl;
        return -1;
    }

    // Set socket options
    int opt = 1;
    if (setsockopt(server_fd_, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt)) < 0) {
        std::cerr << "Error setting socket options: " << strerror(errno) << std::endl;
        close(server_fd_);
        return -1;
    }

    // Set non-blocking
    int flags = fcntl(server_fd_, F_GETFL, 0);
    if (flags < 0) {
        std::cerr << "Error getting socket flags: " << strerror(errno) << std::endl;
        close(server_fd_);
        return -1;
    }
    if (fcntl(server_fd_, F_SETFL, flags | O_NONBLOCK) < 0) {
        std::cerr << "Error setting non-blocking socket: " << strerror(errno) << std::endl;
        close(server_fd_);
        return -1;
    }

    // Bind socket
    struct sockaddr_in address;
    memset(&address, 0, sizeof(address));
    address.sin_family = AF_INET;
    address.sin_addr.s_addr = INADDR_ANY;
    address.sin_port = htons(port_);

    if (bind(server_fd_, (struct sockaddr *)&address, sizeof(address)) < 0) {
        std::cerr << "Error binding socket: " << strerror(errno) << std::endl;
        close(server_fd_);
        return -1;
    }

    // Listen for connections
    if (listen(server_fd_, 10) < 0) {
        std::cerr << "Error listening on socket: " << strerror(errno) << std::endl;
        close(server_fd_);
        return -1;
    }

    std::cout << "Server socket initialized on port " << port_ << std::endl;
    return 0;
}

int Server::accept_connection() {
    struct sockaddr_in client_addr;
    socklen_t client_len = sizeof(client_addr);
    
    int client_fd = accept(server_fd_, (struct sockaddr *)&client_addr, &client_len);
    if (client_fd < 0) {
        if (errno == EAGAIN || errno == EWOULDBLOCK) {
            // No new connections
            return 0;
        }
        std::cerr << "Error accepting connection: " << strerror(errno) << std::endl;
        return -1;
    }

    // Set non-blocking
    int flags = fcntl(client_fd, F_GETFL, 0);
    if (flags < 0) {
        std::cerr << "Error getting client socket flags: " << strerror(errno) << std::endl;
        close(client_fd);
        return -1;
    }
    if (fcntl(client_fd, F_SETFL, flags | O_NONBLOCK) < 0) {
        std::cerr << "Error setting non-blocking client socket: " << strerror(errno) << std::endl;
        close(client_fd);
        return -1;
    }

    // Initialize client connection
    clients_[client_fd] = ClientConnection{client_fd, "", false};

    // Print client info
    char client_ip[INET_ADDRSTRLEN];
    inet_ntop(AF_INET, &client_addr.sin_addr, client_ip, INET_ADDRSTRLEN);
    std::cout << "New client connected: " << client_ip << ":" << ntohs(client_addr.sin_port) << std::endl;

    return client_fd;
}

int Server::handle_client_data(int fd) {
    char buf[4096];
    auto& client = clients_[fd];

    // Read data from client
    ssize_t n = read(fd, buf, sizeof(buf));
    if (n < 0) {
        if (errno == EAGAIN || errno == EWOULDBLOCK) {
            // No data available
            return 0;
        }
        std::cerr << "Error reading from client: " << strerror(errno) << std::endl;
        return -1;
    } else if (n == 0) {
        // Client disconnected
        std::cout << "Client disconnected" << std::endl;
        return -1;
    }

    // Append to client buffer
    client.buffer.append(buf, n);

    // Process all commands in the buffer
    std::vector<std::shared_ptr<resp::RespData>> commands = resp::parseMultipleCommands(client.buffer);
    for (const auto& command : commands) {
        std::string cmd;
        std::vector<std::string> args;
        if (resp::extractCommand(command, cmd, args)) {
            process_command(fd, args);
        } else {
            // Invalid command format
            std::string error = "Invalid command format";
            auto resp = resp::createErrorResponse(error);
            send_response(fd, resp->serialize());
        }
    }

    return 0;
}

int Server::process_command(int fd, const std::vector<std::string>& command) {
    if (command.empty()) {
        std::string error = "Empty command";
        auto resp = resp::createErrorResponse(error);
        return send_response(fd, resp->serialize());
    }

    std::string cmd = command[0];
    std::transform(cmd.begin(), cmd.end(), cmd.begin(), ::tolower);

    std::shared_ptr<resp::RespData> response;

    if (cmd == "ping") {
        if (command.size() > 1) {
            response = resp::createStringResponse(command[1]);
        } else {
            response = resp::createStringResponse("PONG");
        }
    } else if (cmd == "set") {
        if (command.size() < 3) {
            response = resp::createErrorResponse("ERR wrong number of arguments for 'set' command");
        } else {
            // Implement SET command using storage engine
            bool success = storage_engine_->set(command[1], command[2]);
            if (success) {
                response = resp::createOkResponse();
            } else {
                response = resp::createErrorResponse("ERR unable to set key");
            }
        }
    } else if (cmd == "get") {
        if (command.size() != 2) {
            response = resp::createErrorResponse("ERR wrong number of arguments for 'get' command");
        } else {
            // Implement GET command using storage engine
            std::string value;
            bool success = storage_engine_->get(command[1], value);
            if (success) {
                response = resp::createStringResponse(value);
            } else {
                response = resp::createNullResponse();
            }
        }
    } else if (cmd == "del") {
        if (command.size() < 2) {
            response = resp::createErrorResponse("ERR wrong number of arguments for 'del' command");
        } else {
            // Implement DEL command using storage engine
            int deleted = 0;
            for (size_t i = 1; i < command.size(); i++) {
                if (storage_engine_->del(command[i])) {
                    deleted++;
                }
            }
            response = resp::createIntegerResponse(deleted);
        }
    } else {
        response = resp::createErrorResponse("ERR unknown command '" + cmd + "'");
    }

    return send_response(fd, response->serialize());
}

int Server::send_response(int fd, const std::string& response) {
    ssize_t total_sent = 0;
    size_t remaining = response.size();

    while (total_sent < response.size()) {
        ssize_t sent = write(fd, response.c_str() + total_sent, remaining);
        if (sent < 0) {
            if (errno == EAGAIN || errno == EWOULDBLOCK) {
                // Would block, try again later
                return 0;
            }
            std::cerr << "Error sending response: " << strerror(errno) << std::endl;
            return -1;
        }
        total_sent += sent;
        remaining -= sent;
    }

    return 0;
}

void Server::close_connection(int fd) {
    clients_.erase(fd);
    close(fd);
}

int Server::start() {
    if (init_server_socket() < 0) {
        return -1;
    }

    running_ = true;
    std::cout << "Server started on port " << port_ << std::endl;
    return 0;
}

void Server::stop() {
    running_ = false;
    
    // Close all client connections
    for (const auto& client : clients_) {
        close(client.first);
    }
    clients_.clear();

    // Close server socket
    if (server_fd_ != -1) {
        close(server_fd_);
        server_fd_ = -1;
    }

    std::cout << "Server stopped" << std::endl;
}

void Server::run() {
    if (!running_) {
        std::cerr << "Server not started" << std::endl;
        return;
    }

#ifdef __linux__
    // Use epoll for Linux
    int epoll_fd = epoll_create1(0);
    if (epoll_fd < 0) {
        std::cerr << "Error creating epoll: " << strerror(errno) << std::endl;
        stop();
        return;
    }

    // Add server socket to epoll
    struct epoll_event event;
    memset(&event, 0, sizeof(event));
    event.events = EPOLLIN | EPOLLET; // Edge-triggered mode
    event.data.fd = server_fd_;
    if (epoll_ctl(epoll_fd, EPOLL_CTL_ADD, server_fd_, &event) < 0) {
        std::cerr << "Error adding server socket to epoll: " << strerror(errno) << std::endl;
        close(epoll_fd);
        stop();
        return;
    }

    // Event loop
    const int MAX_EVENTS = 64;
    struct epoll_event events[MAX_EVENTS];

    while (running_) {
        int num_events = epoll_wait(epoll_fd, events, MAX_EVENTS, -1);
        if (num_events < 0) {
            if (errno == EINTR) {
                // Interrupted by signal, continue
                continue;
            }
            std::cerr << "Error in epoll_wait: " << strerror(errno) << std::endl;
            break;
        }

        for (int i = 0; i < num_events; i++) {
            if (events[i].data.fd == server_fd_) {
                // New connection
                while (true) {
                    int client_fd = accept_connection();
                    if (client_fd <= 0) {
                        break;
                    }

                    // Add client socket to epoll
                    struct epoll_event client_event;
                    memset(&client_event, 0, sizeof(client_event));
                    client_event.events = EPOLLIN | EPOLLET; // Edge-triggered mode
                    client_event.data.fd = client_fd;
                    if (epoll_ctl(epoll_fd, EPOLL_CTL_ADD, client_fd, &client_event) < 0) {
                        std::cerr << "Error adding client socket to epoll: " << strerror(errno) << std::endl;
                        close_connection(client_fd);
                    }
                }
            } else {
                // Client data
                int result = handle_client_data(events[i].data.fd);
                if (result < 0) {
                    // Error or client disconnected
                    epoll_ctl(epoll_fd, EPOLL_CTL_DEL, events[i].data.fd, nullptr);
                    close_connection(events[i].data.fd);
                }
            }
        }
    }

    close(epoll_fd);

#elif defined(__APPLE__) || defined(__FreeBSD__) || defined(__OpenBSD__) || defined(__NetBSD__)
    // Use kqueue for Mac/BSD
    int kq = kqueue();
    if (kq < 0) {
        std::cerr << "Error creating kqueue: " << strerror(errno) << std::endl;
        stop();
        return;
    }

    // Add server socket to kqueue
    struct kevent ev;
    EV_SET(&ev, server_fd_, EVFILT_READ, EV_ADD | EV_ENABLE, 0, 0, NULL);
    if (kevent(kq, &ev, 1, NULL, 0, NULL) < 0) {
        std::cerr << "Error adding server socket to kqueue: " << strerror(errno) << std::endl;
        close(kq);
        stop();
        return;
    }

    // Event loop
    const int MAX_EVENTS = 64;
    struct kevent events[MAX_EVENTS];

    while (running_) {
        int num_events = kevent(kq, NULL, 0, events, MAX_EVENTS, NULL);
        if (num_events < 0) {
            if (errno == EINTR) {
                // Interrupted by signal, continue
                continue;
            }
            std::cerr << "Error in kevent: " << strerror(errno) << std::endl;
            break;
        }

        for (int i = 0; i < num_events; i++) {
            if (events[i].ident == (uintptr_t)server_fd_) {
                // New connection
                while (true) {
                    int client_fd = accept_connection();
                    if (client_fd <= 0) {
                        break;
                    }

                    // Add client socket to kqueue
                    struct kevent client_ev;
                    EV_SET(&client_ev, client_fd, EVFILT_READ, EV_ADD | EV_ENABLE, 0, 0, NULL);
                    if (kevent(kq, &client_ev, 1, NULL, 0, NULL) < 0) {
                        std::cerr << "Error adding client socket to kqueue: " << strerror(errno) << std::endl;
                        close_connection(client_fd);
                    }
                }
            } else {
                // Client data
                int result = handle_client_data(events[i].ident);
                if (result < 0) {
                    // Error or client disconnected
                    struct kevent client_ev;
                    EV_SET(&client_ev, events[i].ident, EVFILT_READ, EV_DELETE, 0, 0, NULL);
                    kevent(kq, &client_ev, 1, NULL, 0, NULL);
                    close_connection(events[i].ident);
                }
            }
        }
    }

    close(kq);
#else
    // Unsupported platform
    std::cerr << "Error: Unsupported platform. Please use Linux, Mac, or BSD." << std::endl;
    stop();
    return;
#endif
} 