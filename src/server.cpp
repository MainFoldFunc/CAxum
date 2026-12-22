#include "server.hpp"

Server::ServerComponent::ServerComponent(int port) {
    port_ = port;
    epoll_fd_ = epoll_create1(0);
    if (epoll_fd_ == -1) {
        std::perror("epoll_create1");
        exit(EXIT_FAILURE);
    }
    std::cout << "Epoll file descriptor created\n";

    listen_socket_ = socket(AF_INET, SOCK_STREAM, 0);
    if (listen_socket_ == -1) {
        std::perror("socket");
        exit(EXIT_FAILURE);
    }
    int opt = 1;
    if (setsockopt(listen_socket_, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt)) == -1) {
        std::perror("setsockopt");
        exit(EXIT_FAILURE);
    }
    int flags = fcntl(listen_socket_, F_GETFL, 0);
    if (flags == -1 || fcntl(listen_socket_, F_SETFL, flags | O_NONBLOCK) == -1) {
        std::perror("fcntl");
        exit(EXIT_FAILURE);
    }
    sockaddr_in s{};
    s.sin_family = AF_INET;
    s.sin_port = htons(port_);
    s.sin_addr.s_addr = INADDR_ANY;

    if (bind(listen_socket_, reinterpret_cast<sockaddr*>(&s), sizeof(s)) == -1) {
        std::perror("bind");
        exit(EXIT_FAILURE);
    }
    if (listen(listen_socket_, 1024) == -1) {
        std::perror("listen");
        exit(EXIT_FAILURE);
    }

    ev_.events = (EPOLLIN | EPOLLET);
    ev_.data.fd = listen_socket_;

    if (epoll_ctl(epoll_fd_, EPOLL_CTL_ADD, listen_socket_, &ev_) == -1) {
        std::perror("epoll_ctl");
        exit(EXIT_FAILURE);
    }
}


void Server::ServerComponent::ServerEpollWait() {
    for (;;) {
        int n = epoll_wait(epoll_fd_, events_, MAX_EVENTS, -1);
        if (n == -1) {
            if (errno == EINTR) continue;
            std::perror("epoll_wait");
            exit(EXIT_FAILURE);
        }
        for (int i = 0;i<n;i++) {
            int fd = events_[i].data.fd;
            if (events_[i].events & EPOLLIN && fd == listen_socket_) {
                for (;;) {
                    sockaddr_in client_addr{};
                    socklen_t client_len = sizeof(client_addr);
                    int client_fd = accept(listen_socket_,
                                           reinterpret_cast<sockaddr*>(&client_addr),
                                           &client_len);
                    if (client_fd == -1) {
                        if (errno == EAGAIN || errno == EWOULDBLOCK) break;
                        std::perror("accept");
                        break;
                    }

                    int flags = fcntl(client_fd, F_GETFL, 0);
                    if (flags == -1 || fcntl(client_fd, F_SETFL, flags | O_NONBLOCK) == -1) {
                        std::perror("fcntl");
                        close(client_fd);
                        continue;
                    }
                    struct epoll_event client_ev{};
                    client_ev.data.fd = client_fd;
                    client_ev.events = (EPOLLIN | EPOLLET);
                    if (epoll_ctl(epoll_fd_, EPOLL_CTL_ADD, client_fd, &client_ev) == -1) {
                        std::perror("epoll_ctl");
                        close(client_fd);
                        continue;
                    }

                    std::cout << "Accepted new client file descriptor " << client_fd << "\n";
                }
            } else {
                std::cout << "Client file descriptor " << fd << "is ready to read\n";
            }
        }
    }
}

Server::ServerComponent::~ServerComponent() {
    if (epoll_fd_ != -1) {
        close(epoll_fd_);
        epoll_fd_ = -1;
    }
    if (listen_socket_ != -1) {
        close(listen_socket_);
        listen_socket_ = -1;
    }
}
