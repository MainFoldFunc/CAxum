#pragma once
#include <iostream>
#include <sys/epoll.h>
#include <unistd.h>
#include <sys/socket.h>
#include <fcntl.h>
#include <arpa/inet.h>
constexpr int MAX_EVENTS = 1024;


namespace Server {

    class ServerComponent {
    public:
        ServerComponent(int port);

        void ServerEpollWait();

        ~ServerComponent();

    private:

        int port_;


        struct epoll_event ev_{};
        struct epoll_event events_[MAX_EVENTS];
        int epoll_fd_ = -1;
        int listen_socket_ = -1;
    };

}
