#include "server_poll.hpp"

#define PORT "8888" // port we are listing on

int server::getListenerSocket(void)
{
    bool yes = true; // for opt_val in bind
    int retVal;

    struct addrinfo hints, *ai, *p;

    // get us a socket and bind it
    memset(&hints, 0, sizeof(hints));
    hints.ai_family = AF_INET;
    hints.ai_socktype = SOCK_STREAM;
    hints.ai_flags = AI_PASSIVE; // use my own IP
    if ((retVal = getaddrinfo(NULL, PORT, &hints, &ai)) != 0)
    {
        std::cerr << "pollserver: " << gai_strerror(retVal) << "\n";
        return -1;
    }

    for(p = ai; p != NULL; p = p->ai_next)
    {
        listenerFd = socket(p->ai_family, p->ai_socktype, p->ai_protocol);
        // std::cout << "lFd: " << listenerFd << "\n";
        if (listenerFd < 0)
            continue;

        setsockopt(listenerFd, SOL_SOCKET, SO_REUSEADDR, &yes, sizeof(int));

        if (bind(listenerFd, p->ai_addr, p->ai_addrlen) < 0) // NEED TO COMPREENDRE
        {
            close(listenerFd);
            continue;
        }

        break;
    }

    // reaching here means bind failed, we are not bound
    if (p == NULL)
    {
        std::cerr << "error getting listening socket\n"; //REPEATED BELOW, not great
        return -1;
    }

    freeaddrinfo(ai); // free the address list from GETADDRINFO

    // listen
    if (listen(listenerFd, 10) == -1)
    {
        std::cerr << "error getting listening socket\n";
        return -1;
    }

    return 0;
}

void server::initListener()
{
    pollfd listener;
    listener.fd = listenerFd;
    listener.events = POLLIN; // Alert when data is ready to recv() on this socket

    polledFds.push_back(listener);
}

int server::pollListener()
{
    return poll(&polledFds[0], polledFds.size(), -1);
}

void server::processConnections(void)
{
    for(size_t i = 0; i < polledFds.size(); i++)
    { // check whether anyone is ready to read
        if (polledFds[i].revents & (POLLIN | POLLHUP)) //RESEARCH
        {   // connection found
            if (polledFds[i].fd == listenerFd)
            { // we are the listener => it's a new connection
                handleNewConnection();
            }
            else
            { // we are just a regular client
                handleClientData(&i);
            }
        }
    }
}

void server::handleNewConnection()
{
    sockaddr_storage remoteAddr; // client address
    socklen_t addrLen;
    int newFd; // the socket descriptor we just accepted
    char remoteIP[INET6_ADDRSTRLEN];

    addrLen = sizeof(remoteAddr);
    newFd = accept(listenerFd, (struct sockaddr *)&remoteAddr, &addrLen);

    if(newFd == -1)
        std::cerr << "accept: " << strerror(errno)
            << " (errno: " << errno << ")\n";
    else
    {
        addToPolledFds(newFd);

        std::cout << "pollserver: new connection from "
            << inetNtop2(&remoteAddr, remoteIP, sizeof(remoteIP))
            << " on socket " << newFd << "\n";
    }
}

void server::handleClientData(size_t *idx)
{
    int i = *idx;
    char buffer[256]; // for client data
    int nBytes = recv(polledFds[i].fd, buffer, sizeof(buffer), 0);
    int senderFd = polledFds[i].fd;

    if (nBytes <= 0) // error or connection closed client-side
    {
        if (nBytes == 0) // connection closed
            std::cout << "pollserver: socket " << senderFd << " hung up\n"; 
        else
            std::cerr << "recv: " << strerror(errno)
                << " (errno: " << errno << ")\n";

        close(polledFds[i].fd);
        delFromPolledFds(i);

        idx--; //recheck index after this function resolves
    }
    else // proper data received from client
    {
        std::cout << "server: recv from fd " << senderFd << ": "; 
        std::cout.write(buffer, nBytes);
        std::cout << "\n";
        // Send to all others
        for (size_t j = 0; j < polledFds.size(); j++)
        {
            int destFd = polledFds[j].fd;
            // send to all but listener and self
            if (destFd != listenerFd && destFd != senderFd)
            {
                if (send(destFd, buffer, nBytes, 0) == -1)
                {
                    std::cerr << "send: " << strerror(errno)
                        << " (errno: " << errno << ")\n";
                }
            }
        }
    }
}

void server::addToPolledFds(int newFd)
{
    pollfd newConnect;
    newConnect.fd = newFd;
    newConnect.events = POLLIN;
    newConnect.revents = 0;

    polledFds.push_back(newConnect);
}

void server::delFromPolledFds(int i)
{
    std::vector<pollfd>::iterator idx = polledFds.begin() + i; // iterator on pos to erase

    polledFds.erase(idx);
}

const char* server::inetNtop2(void *addr, char *buf, size_t size)
{
    struct sockaddr_storage *sas = static_cast<sockaddr_storage *>(addr);
    struct sockaddr_in *sa4;
    struct sockaddr_in6 *sa6;
    void *src;

    switch (sas->ss_family)
    {
        case AF_INET:
            sa4 = static_cast<sockaddr_in *>(addr);
            src = &(sa4 -> sin_addr);
            break;
        case AF_INET6:
            sa6 = static_cast<sockaddr_in6 *>(addr);
            src = &(sa6 -> sin6_addr);
            break;
        default:
            return NULL;
    }

    return inet_ntop(sas->ss_family, src, buf, size);
}