#include "server_poll.hpp"

int main(void)
{
    server s;
    
    if (s.getListenerSocket() < 0)
        exit(1);

    s.initListener();
    std::cout << "server: waiting for connections...\n";

    // Main loop, infinite
    for(;;)
    {
        int pollCount = s.pollListener();
        if (pollCount == -1)
        {
            std::cerr << "poll: " << strerror(errno) << " (errno: " << errno << ")\n";
            exit(1);
        }

        s.processConnections();
    }

    return 0;
}