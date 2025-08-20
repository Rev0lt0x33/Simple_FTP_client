#include "../include/ClientFTP.h"


// MV d:/t/f/fromFTP.txt ftp:/test2/
// MV ftp:/test2/fromFTP.txt d:/t/f/
// CP d:/t/f/fromFTP.txt ftp:/test2/
// CP ftp:/test2/fromFTP.txt d:/t/f/



ClientFTP::ClientFTP() {
    WSADATA wsaData;
    if (WSAStartup(MAKEWORD(2, 2), &wsaData) != 0) {
        std::cerr << "WSAStartup failed." << std::endl;
        return;
    }

    _commandCh = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
    if (_commandCh == INVALID_SOCKET) {
        std::cerr << "Socket creation failed." << std::endl;
        WSACleanup();
        return;
    }
}

void ClientFTP::conn(LPSTR serverIp, int port) {
    _serverAddress.sin_family = AF_INET;
    _serverAddress.sin_port = htons(port);
    inet_pton(AF_INET, serverIp, &_serverAddress.sin_addr);

    if (connect(_commandCh, (sockaddr*)&_serverAddress, sizeof(_serverAddress)) != 0) {
        int err = WSAGetLastError();
        std::cerr << "Unable to connect to server: " << err << std::endl;
        closesocket(_commandCh);
        WSACleanup();
        return;
    }
    _isRunningCommand = true;

    std::cout << "Connected to server." << std::endl;

    std::thread commandListener(&ClientFTP::listenToServer, this, std::ref(_commandCh),std::ref(_isRunningCommand),TRUE);
    commandListener.detach();

    userInput();
}

void ClientFTP::listenToServer(SOCKET &clientSocket, bool &isRunning,bool outputToConsol) {
    std::cout << "Listening for server messages..." << std::endl;
    char buffer[1024];
    int bytesReceived = 0;

    while (isRunning) {
        bytesReceived = recv(clientSocket, buffer, sizeof(buffer) - 1, 0);

        if (bytesReceived > 0) {
            buffer[bytesReceived] = '\0';
            std::string command(buffer);
            if(outputToConsol == TRUE) {
                std::cout  << command << std::endl;
            }
            handleReceived(command);  // Process the received command
        } else if (bytesReceived == 0) {
            isRunning = false;
            break;

        } else if (bytesReceived == -1 && _pasiveMode) {
                std::this_thread::sleep_for(std::chrono::milliseconds(100));
        }
    }
}




void ClientFTP::handleReceived(const std::string& command) {
    std::string codeStr = command.substr(0, 3);
    CODES code = getFtpCode(codeStr);
    if(code == CODES::PASV) {
        _pasiveMode = true;
        _dataPort = getPortForPasV(command);
    }
    if(code == CODES::LOGGEDIN) {
        _logged = true;
    }
    //if(codeStr[0] == '5' || codeStr[0] == '4' ) return;
}

void ClientFTP::userInput() {
    std::string userInput;
    while (_isRunningCommand) {

        std::cout<<"ftp> ";
        std::getline(std::cin, userInput);

        auto [command,params] = parseCommand(userInput);

        if(params.size() == 1) {
            oneParamCommand(command,params[0]);
        }
        if(!_logged && command != "PASS" && command !="USER" ) {
            std::cout<< "Please login" << std::endl;
            continue;
        }


        if (command == "CP") {
            if (params.size() == 2) {
            std::string source = params[0];
            std::string destination = params[1];

            if (source.starts_with("ftp:/")) {  // Download from server to local
               download(source,destination);

            } else if (destination.starts_with("ftp:/")) {  // Upload from local to server
                upload(source,destination);
            }
            else {
                std::cerr << "Invalid paths. Use 'ftp:/' for remote paths." << std::endl;
                }
            }
            else {
                std::cerr << "Usage: cp <local_file|remote_file> <remote_file|local_file>" << std::endl;
            }
        }

        if (command == "MV") {
            if (params.size() == 2) {
                std::string source = params[0];
                std::string destination = params[1];
                command = "DELE";
                if (source.starts_with("ftp:/")) {  // Download from server to local
                    download(source,destination);
                    std::string remotePath = source.substr(5);
                    oneParamCommand(command,remotePath);

                } else if (destination.starts_with("ftp:/")) {  // Upload from local to server
                    upload(source,destination);
                    try {
                        if (std::filesystem::remove(source)) {
                            std::cout << "File deleted successfully: " << source << std::endl;
                        } else {
                            std::cerr << "File not found or could not be deleted: " << source << std::endl;
                        }
                    } catch (const std::filesystem::filesystem_error& e) {
                        std::cerr << "Error deleting file: " << e.what() << std::endl;
                    }
                }
                else {
                    std::cerr << "Invalid paths. Use 'ftp:/' for remote paths." << std::endl;
                }
            }
            else {
                std::cerr << "Usage: cp <local_file|remote_file> <remote_file|local_file>" << std::endl;
            }
        }



        if(command == "LIST") {
            std::string pasv = "PASV\r\n";
            sendToServer(pasv, _commandCh);
            std::this_thread::sleep_for(std::chrono::milliseconds(100));
            if(_dataPort == 0) {
                return;
            }
            createDataChannel(_dataPort,true);

            if(_isRunninDataCh == 0) {
                return;
            }
            std::string listCommand = "LIST";
            sendToServer(listCommand, _commandCh);
            char buffer[1024];
            int bytesReceived;
            while ((bytesReceived = recv(_dataCh, buffer, sizeof(buffer) - 1, 0)) > 0) {
                buffer[bytesReceived] = '\0';
                std::cout << buffer;  // Wyświetl otrzymane dane
            }

            if (bytesReceived == 0) {
                std::cout << "\nDirectory listing completed." << std::endl;
            } else if (bytesReceived < 0) {
                std::cerr << "Error receiving directory listing." << std::endl;
            }

            // Zamknij kanał danych
            closesocket(_dataCh);
        }



    }
    std::cout<<"stoped";
}


ClientFTP::~ClientFTP() {
    if (_isRunningCommand) {
        _isRunningCommand = false;
        std::this_thread::sleep_for(std::chrono::milliseconds(100));  // Allow threads to exit gracefully
    }
    if (_commandCh != INVALID_SOCKET) {
        closesocket(_commandCh);
        WSACleanup();
    }
}

void ClientFTP::sendToServer(std::string &message, SOCKET &socket) {
    message += "\r\n";
    int bytesSent = send(socket, message.c_str(), message.length(), 0);
    if (bytesSent == SOCKET_ERROR) {
        int err = WSAGetLastError();
        std::cerr << "Failed to send message: " << message << ". Error: " << err << std::endl;
    }
}


bool ClientFTP::createDataChannel(int port,bool outputConsole) {

    WSADATA wsaData;
    if (WSAStartup(MAKEWORD(2, 2), &wsaData) != 0) {
        std::cerr << "WSAStartup failed." << std::endl;
        return false;
    }

    _dataCh = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
    if (_dataCh == INVALID_SOCKET) {
        std::cerr << "Socket creation failed." << std::endl;
        WSACleanup();
        return false;
    }
    _dataAddress.sin_family = AF_INET;
    _dataAddress.sin_port = htons(port);
    inet_pton(AF_INET, "127.0.0.1", &_dataAddress.sin_addr);

    if (connect(_dataCh, (sockaddr*)&_dataAddress, sizeof(_dataAddress)) != 0) {
        int err = WSAGetLastError();
        std::cerr << "Unable to connect to server: " << err << std::endl;
        closesocket(_dataCh);
        WSACleanup();
        _isRunninDataCh = false;
        return false;
    }
    _isRunninDataCh = true;


    return true;
}

CODES ClientFTP::getFtpCode(const std::string &commandKey) {
    auto it = FtpCodesMap.find(commandKey);
    if (it != FtpCodesMap.end()) {
        return it->second;
    }
    return CODES::INVALID;
}



int ClientFTP::getPortForPasV(const std::string &response) {
    size_t start = response.find('(');
    size_t end = response.find(')');

    if (start != std::string::npos && end != std::string::npos && start < end) {

        std::string numbers = response.substr(start + 1, end - start - 1);


        std::stringstream ss(numbers);
        std::string segment;
        std::vector<int> values;

        while (std::getline(ss, segment, ',')) {
            values.push_back(std::stoi(segment));
        }
        if (values.size() == 6) {
            int port = (values[4] << 8) + values[5];
            return port;
        } else {
            std::cerr << "Error: Incorrect number of values in response." << std::endl;
        }
    } else {
        std::cerr << "Error: Unable to find parentheses in response." << std::endl;
    }
    return 0;
}

std::pair<std::string, std::vector<std::string>> ClientFTP::parseCommand(const std::string& input) {
    std::stringstream ss(input);
    std::string userCommand;
    std::vector<std::string> parameters;
    ss >> userCommand;
    std::transform(userCommand.begin(), userCommand.end(), userCommand.begin(), ::toupper);
    auto it = FtpCommands.find(userCommand);
    std::string translatedCommand;
    if (it != FtpCommands.end()) {
        translatedCommand = it->second;
    } else {
        translatedCommand = userCommand;  // Use the raw command if no mapping exists
    }
    std::string param;
    while (ss >> param) {
        parameters.push_back(param);
    }

    return {translatedCommand, parameters};
}



void ClientFTP::oneParamCommand(const std::string &command, const std::string &param) {
    std::string cmd = command + " " + param;
    sendToServer(cmd,_commandCh);
}

void ClientFTP::twoParamCommand(const std::string &command, const std::string &param1, const std::string &param2) {
    std::string cmd = command + " " + param1 + " " + param2;
    sendToServer(cmd,_commandCh);
}


bool ClientFTP::download(std::string &source, std::string &destination) {
    std::cout << "Downloading file from server to PC..." << std::endl;

    // Extract remote path
    std::string remotePath = source.substr(5);  // Remove "ftp:/"
    std::string filename = remotePath.substr(remotePath.find_last_of('/') + 1);


    if (!destination.ends_with("\\") && !destination.ends_with("/")) {
        destination += "/";
    }
    destination += filename;


    // Send PASV command to get the data connection
    std::string pasv = "PASV\r\n";
    sendToServer(pasv, _commandCh);
    std::this_thread::sleep_for(std::chrono::milliseconds(100));
    createDataChannel(_dataPort,false);
    if(_isRunninDataCh == false) {
        return false;
    }
    std::string retrCommand = "RETR " + remotePath;
    sendToServer(retrCommand, _commandCh);

    // Create the local file and receive the data
    std::ofstream file(destination, std::ios::binary);
    if (file) {

        char buffer[1024];
        int bytesReceived;
        while ((bytesReceived = recv(_dataCh, buffer, sizeof(buffer), 0)) > 0) {
            file.write(buffer, bytesReceived);
        }
        file.close();
        std::cout << "File downloaded successfully." << std::endl;
    } else {
        std::cerr << "Error creating local file: " << destination << std::endl;
        closesocket(_dataCh);
        return false;
    }

    closesocket(_dataCh);
    return true;
}

bool ClientFTP::upload(std::string &source, std::string &destination) {
    std::cout << "Uploading file from PC to server..." << std::endl;

    // Extract remote path


    // Open the local file and send it over the data channel
    std::ifstream file(source, std::ios::binary);
    if (file) {

        std::string remotePath = destination.substr(5);  // Remove "ftp:/"
        std::string filename = std::filesystem::path(source).filename().string();
        std::string pasv = "PASV\r\n";
        sendToServer(pasv, _commandCh);
        std::this_thread::sleep_for(std::chrono::milliseconds(100));
        createDataChannel(_dataPort,false);

        if(_isRunninDataCh == false) {
            return false;
        }
        if (!destination.ends_with("\\") && !destination.ends_with("/")) {
            remotePath += "/";
        }
        remotePath += filename;
        std::string storCommand = "STOR " + remotePath;
        sendToServer(storCommand, _commandCh);
        char buffer[1024];
        while (file.read(buffer, sizeof(buffer))) {
            send(_dataCh, buffer, file.gcount(), 0);
        }
        send(_dataCh, buffer, file.gcount(), 0);  // Send the remaining part of the file
        file.close();
        std::cout << "File uploaded successfully." << std::endl;
    } else {
        std::cerr << "Error opening local file: " << source << std::endl;
        closesocket(_dataCh);
        return false;
    }

    closesocket(_dataCh);
    return true;
}
