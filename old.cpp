#include <sys/socket.h>
#include <sys/types.h>
#include <netinet/in.h>
#include <netdb.h>
#include <unistd.h>
#include <iostream>
#include <string.h>
#include <sys/wait.h>


// #include <stdio.h>
// #include <stdlib.h>
// #include <unistd.h>
// #include <errno.h>
// #include <string.h>
// #include <sys/types.h>
// #include <sys/socket.h>
// #include <netinet/in.h>
// #include <netdb.h>
// #include <arpa/inet.h>
// #include <sys/wait.h>
// #include <signal.h>


#define PORT 8888

#define BACKLOG 10

void sigChildHandler(int s)
{
    (void)s;

    int savedErrno = errno;

    while(waitpid(-1, NULL, WNOHANG));

    errno = savedErrno;
}

//get socket address independently of protocol ver.
void *getSocketAddr(struct sockaddr *sa)
{
    //IPv4
    if (sa->sa_family == AF_INET)
        return &(((struct sockaddr_in*)sa)->sin_addr);
    
    //IPv6
    return &(((struct sockaddr_in6*)sa)->sin6_addr);
}

int main()
{
    //main server fd, and fork fd for listening
    int serverFd, newFd;
    struct addrinfo hints, *servinfo, *p;
    struct sockaddr_storage their_addr; // address of the other side of the connection
    socklen_t sin_size;
    struct sigaction sa; //what be for
    bool yes = 1; //change name
    char s[INET6_ADDRSTRLEN]; //what be for
    int rv; //what be for

    memset(&hints, 0, sizeof(hints));
    hints.ai_family = AF_INET;
    hints.ai_socktype = SOCK_STREAM;
    hints.ai_flags = AI_PASSIVE; // use my own IP 

    

    //socket function returns an fd, recieves 3 int args
    //#1 domain AF_INET used for IPv4 (AF_INET6 -> IPPv6)
    //#2 type SOCK_STREAM for TCP 
    //#3 protocol 0 provides default for chosen domain and type
    int serverFd = socket(AF_INET, SOCK_STREAM, 0);
    if (serverFd == -1) {
        std::cerr << "Failed to create socket\n";
        return 1;
    }

    //sockaddr_in is specific to IPv4 ('sockaddr' can hold generic addresses)
    sockaddr_in serverAddress;
    //set size of .sin_zero([8]) with memset;
    serverAddress.sin_family = AF_INET;
    serverAddress.sin_port = htons(PORT); //htons converts PORT number into proper network byte order
    serverAddress.sin_addr.s_addr = INADDR_ANY; //accepts connection on any IP

    size_t addrSize = sizeof(serverAddress);

    //casts the specific sockaddr_in to the generic sockaddr
    if (bind(serverFd, (struct sockaddr*)&serverAddress, addrSize) < 0)
    {
        std::cerr << "Bind failed.\n";
        close(serverFd);
        return 1;
    }

    int queue = 3; //how many connections can wait to be accepted
    if (listen(serverFd, queue) < 0)
    {
        std::cerr << "Listen failed.\n";
        close(serverFd);
        return 1;
    }

    //'accept' waits for client to connect
    //what is socklen_t
    int clientSocket = accept(serverFd, (struct sockaddr*)&serverAddress, (socklen_t*)&addrSize);

    if (clientSocket < 0) {
        std::cerr << "Accept failed.\n";
        close(serverFd);
        return 1;
    }
    char buffer[1024] = {0};
    int bytesRead = read(clientSocket, buffer, sizeof(buffer) - 1);
    if (bytesRead > 0) {
        buffer[bytesRead] = '\0'; // null terminated just in case
        std::cout << "Received: " << buffer << std::endl;
    }
    else
        std::cerr << "Read failed.\n";

    const char* reply = "Get generic replied";
    send(clientSocket, reply, strlen(reply), 0);

    close(serverFd);
    close(clientSocket);
}