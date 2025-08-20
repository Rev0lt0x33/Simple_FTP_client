//
// Created by Rev0lt on 04.11.2024.
//

#ifndef TCPCLIENT_H
#define TCPCLIENT_H

#include <winsock2.h>
#include <ws2tcpip.h>
#include <iostream>
#include <thread>
#include <unordered_map>
#include <algorithm>
#include "FTPCodes.h"
#include <vector>
#include "../include/FTPCommands.h"
#include <fstream>
#include <filesystem>
#include <iostream>
#include <string>
#include <thread>
#include <chrono>
#include <winsock2.h>
#include <ws2tcpip.h>
class ClientFTP{
public:
    ClientFTP();
    ~ClientFTP();
    void conn(LPSTR serverIp,int port);
private:
    bool _isRunningCommand = false;
    bool _isRunninDataCh = false;
    bool _pasiveMode = false;
    bool _logged = false;
    sockaddr_in _serverAddress = {0};
    sockaddr_in _dataAddress = {0};
    SOCKET _dataCh;
    SOCKET _commandCh;
    int _dataPort = 0;
    void listenToServer(SOCKET &clientSocket,bool &isRunning,bool outputToConsole);
    void handleReceived(const std::string &command);
    void userInput();
    void sendToServer(std::string& message,SOCKET &socket);
    int  getPortForPasV(const std::string& response);
    bool createDataChannel(int port,bool output);
    CODES  getFtpCode(const std::string &command);
    bool download(std::string &source, std::string &destination);
    bool upload(std::string &source, std::string &destination);
    std::pair<std::string, std::vector<std::string>>parseCommand(const std::string& input);
    void oneParamCommand(const std::string &command,const std::string &param);
    void twoParamCommand(const std::string &command,const std::string &param1,const std::string &param2);
};
#endif //TCPCLIENT_H

