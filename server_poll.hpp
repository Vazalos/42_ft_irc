#ifndef SERVER_HPP
# define SERVER_HPP

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/types.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <netdb.h>
#include <poll.h>
#include <iostream>
#include <cstring>
#include <vector>
#include <iterator>
#include <cerrno>

class server
{
    private:
        int     listenerFd; // listening socket fd
        std::vector<pollfd> polledFds;
        void    handleNewConnection();
        void    handleClientData(size_t *idx);
        void    addToPolledFds(int newFd);
        void    delFromPolledFds(int i);
        const char* inetNtop2(void *addr, char *buf, size_t size);

    public:
        void    initListener(void);
        int     pollListener(void);
        int     getListenerSocket(void);
        void    processConnections(void);
};

#endif