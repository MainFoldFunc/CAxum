#include "server.hpp"
int main() {
    Server::ServerComponent sc = Server::ServerComponent(6969);
    sc.ServerEpollWait();
    return 0;
}
