#define WIN32_LEAN_AND_MEAN



#include "include/ClientFTP.h"

#pragma comment(lib, "Ws2_32.lib")


int main() {
    std::unique_ptr<ClientFTP> client(new ClientFTP);
    client->conn("127.0.0.1",21);


    return 0;
}
